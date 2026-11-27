// Build script for NCage. Bootstrap once with `cc -o nob nob.c`; after that
// `./nob` rebuilds itself whenever nob.c or nob.h changes. `./nob help` lists
// the commands.
#define NOB_IMPLEMENTATION
#define NOB_STRIP_PREFIX
#include "nob.h"

#include <string.h>

typedef enum
{
	VARIANT_RELEASE,
	VARIANT_DEBUG,
	VARIANT_ASAN,
} Variant;

typedef struct
{
	Variant variant;
	bool werror;
	const char* out_dir;  // build/, build/debug/ or build/asan/
	const char* app_dir;  // <out_dir>/NCage.app
	const char* cxx;      // compiler driver
	const char* sdk;      // macOS SDK root
	const char* glew;     // Homebrew GLEW prefix
	const char* root;     // absolute path of the repository
	File_Paths sources;   // everything under src/
} Build;

static const char* UNITS[] = {"src/main.cpp", "src/platform/PlatformMac.mm"};
static const char* UNIT_OBJECTS[] = {"main.o", "PlatformMac.o"};
#define UNIT_COUNT ARRAY_LEN(UNITS)

static const char* RESOURCES[] = {"shader.txt", "parameters.cfg"};

// First existing path among the Homebrew prefixes, or `fallback`.
static const char* brew_path(const char* suffix, const char* fallback)
{
	const char* prefixes[] = {"/opt/homebrew", "/usr/local"};
	for (size_t i = 0; i < ARRAY_LEN(prefixes); ++i)
	{
		const char* path = temp_sprintf("%s/%s", prefixes[i], suffix);
		if (file_exists(path) == 1) return path;
	}
	return fallback;
}

static const char* llvm_tool(const char* name)
{
	return brew_path(temp_sprintf("opt/llvm/bin/%s", name), name);
}

static bool ends_with(const char* s, const char* suffix)
{
	return sv_ends_with_cstr(sv_from_cstr(s), suffix);
}

// mkdir_if_not_exists, minus the log line when the directory is already there.
static bool ensure_dir(const char* path)
{
	return file_exists(path) == 1 || mkdir_if_not_exists(path);
}

static bool collect_source(Walk_Entry entry)
{
	File_Paths* sources = entry.data;
	if (entry.type != FILE_REGULAR) return true;
	if (ends_with(entry.path, ".h") || ends_with(entry.path, ".cpp") || ends_with(entry.path, ".mm"))
		da_append(sources, strdup(entry.path));
	return true;
}

static const char* sdk_path(const char* out_dir)
{
	const char* file = temp_sprintf("%s/sdk-path.txt", out_dir);
	Cmd cmd = {0};
	cmd_append(&cmd, "xcrun", "--show-sdk-path");
	if (!cmd_run(&cmd, .stdout_path = file)) return NULL;
	String_Builder sb = {0};
	if (!read_entire_file(file, &sb)) return NULL;
	String_View sv = sv_trim(sb_to_sv(sb));
	return strndup(sv.data, sv.count);
}

static bool setup(Build* b)
{
	switch (b->variant)
	{
		case VARIANT_RELEASE: b->out_dir = "build"; break;
		case VARIANT_DEBUG: b->out_dir = "build/debug"; break;
		case VARIANT_ASAN: b->out_dir = "build/asan"; break;
	}
	if (!ensure_dir("build") || !ensure_dir(b->out_dir)) return false;

	b->app_dir = temp_sprintf("%s/NCage.app", b->out_dir);
	// Apple clang's sanitizer runtime hangs at startup on recent macOS.
	b->cxx = b->variant == VARIANT_ASAN ? llvm_tool("clang++") : "clang++";
	b->glew = brew_path("opt/glew", NULL);
	if (!b->glew)
	{
		nob_log(ERROR, "GLEW not found; run `brew install glew`");
		return false;
	}
	b->sdk = sdk_path(b->out_dir);
	if (!b->sdk) return false;
	b->root = strdup(get_current_dir_temp());
	return walk_dir("src", collect_source, .data = &b->sources);
}

static void compile_flags(Build* b, Cmd* cmd, const char* unit)
{
	cmd_append(cmd, "-std=gnu++11", "-isysroot", b->sdk, "-Isrc");
	cmd_append(cmd, "-isystem", temp_sprintf("%s/include", b->glew));
	cmd_append(cmd, "-DGL_SILENCE_DEPRECATION");
	// Last-resort fallback for a binary started outside the bundle.
	cmd_append(cmd, temp_sprintf("-DNCAGE_SOURCE_RESOURCE_DIR=\"%s/resources\"", b->root));
	cmd_append(cmd, "-Wall", "-Wextra", "-Wno-sign-compare", "-Wno-unused-parameter");
	if (b->werror) cmd_append(cmd, "-Werror");
	// Bounds-checked standard containers; violations stop the program instead of corrupting memory.
	if (b->variant == VARIANT_RELEASE)
		cmd_append(cmd, "-O2", "-D_LIBCPP_HARDENING_MODE=_LIBCPP_HARDENING_MODE_FAST");
	else
		cmd_append(cmd, "-g", "-D_LIBCPP_HARDENING_MODE=_LIBCPP_HARDENING_MODE_EXTENSIVE");
	if (b->variant == VARIANT_ASAN)
	{
		cmd_append(cmd, "-O1", "-fsanitize=address,undefined", "-fno-omit-frame-pointer");
		// Homebrew clang emits ObjC selector stubs the system linker rejects.
		if (ends_with(unit, ".mm"))
			cmd_append(cmd, "-fno-objc-msgsend-selector-stubs", "-fno-objc-msgsend-class-selector-stubs");
	}
}

static void json_string(String_Builder* sb, const char* s)
{
	sb_append_cstr(sb, "\"");
	for (; *s; ++s)
	{
		if (*s == '"' || *s == '\\') da_append(sb, '\\');
		da_append(sb, *s);
	}
	sb_append_cstr(sb, "\"");
}

// clang-tidy reads the flags from here.
static bool write_compile_commands(Build* b)
{
	String_Builder sb = {0};
	sb_append_cstr(&sb, "[\n");
	for (size_t i = 0; i < UNIT_COUNT; ++i)
	{
		Cmd cmd = {0};
		cmd_append(&cmd, b->cxx);
		compile_flags(b, &cmd, UNITS[i]);
		cmd_append(&cmd, "-c", UNITS[i]);
		sb_append_cstr(&sb, "  {\"directory\": ");
		json_string(&sb, b->root);
		sb_append_cstr(&sb, ", \"file\": ");
		json_string(&sb, UNITS[i]);
		sb_append_cstr(&sb, ", \"arguments\": [");
		for (size_t j = 0; j < cmd.count; ++j)
		{
			if (j) sb_append_cstr(&sb, ", ");
			json_string(&sb, cmd.items[j]);
		}
		sb_append_cstr(&sb, i + 1 < UNIT_COUNT ? "]},\n" : "]}\n");
		cmd_free(cmd);
	}
	sb_append_cstr(&sb, "]\n");
	const char* path = temp_sprintf("%s/compile_commands.json", b->out_dir);
	bool ok = write_entire_file(path, sb.items, sb.count);
	sb_free(sb);
	return ok;
}

static bool copy_if_newer(const char* src, const char* dst)
{
	int stale = needs_rebuild1(dst, src);
	if (stale < 0) return false;
	return stale == 0 || copy_file(src, dst);
}

static bool bundle_resources(Build* b)
{
	const char* contents = temp_sprintf("%s/Contents", b->app_dir);
	const char* resources = temp_sprintf("%s/Resources", contents);
	const char* textures = temp_sprintf("%s/textures", resources);
	if (!ensure_dir(b->app_dir) || !ensure_dir(contents) || !ensure_dir(temp_sprintf("%s/MacOS", contents)) ||
	    !ensure_dir(resources) || !ensure_dir(textures))
		return false;

	if (!copy_if_newer("src/platform/Info.plist", temp_sprintf("%s/Info.plist", contents))) return false;
	for (size_t i = 0; i < ARRAY_LEN(RESOURCES); ++i)
		if (!copy_if_newer(temp_sprintf("resources/%s", RESOURCES[i]), temp_sprintf("%s/%s", resources, RESOURCES[i])))
			return false;

	File_Paths names = {0};
	if (!read_entire_dir("resources/textures", &names)) return false;
	for (size_t i = 0; i < names.count; ++i)
	{
		if (!ends_with(names.items[i], ".bmp")) continue;
		if (!copy_if_newer(temp_sprintf("resources/textures/%s", names.items[i]), temp_sprintf("%s/%s", textures, names.items[i])))
			return false;
	}
	return true;
}

static const char* executable(Build* b)
{
	return temp_sprintf("%s/Contents/MacOS/NCage", b->app_dir);
}

static bool build(Build* b)
{
	if (!write_compile_commands(b)) return false;

	// Every unit depends on every source file and on this script's flags.
	File_Paths inputs = {0};
	da_append_many(&inputs, b->sources.items, b->sources.count);
	da_append(&inputs, "nob.c");

	Procs procs = {0};
	const char* objects[UNIT_COUNT];
	bool relink = false;
	for (size_t i = 0; i < UNIT_COUNT; ++i)
	{
		objects[i] = temp_sprintf("%s/%s", b->out_dir, UNIT_OBJECTS[i]);
		int stale = needs_rebuild(objects[i], inputs.items, inputs.count);
		if (stale < 0) return false;
		if (!stale) continue;
		relink = true;
		Cmd cmd = {0};
		cmd_append(&cmd, b->cxx);
		compile_flags(b, &cmd, UNITS[i]);
		cmd_append(&cmd, "-c", UNITS[i], "-o", objects[i]);
		if (!cmd_run(&cmd, .async = &procs)) return false;
	}
	if (!procs_flush(&procs)) return false;

	if (!bundle_resources(b)) return false;

	const char* exe = executable(b);
	if (!relink && file_exists(exe) == 1) return true;
	Cmd cmd = {0};
	cmd_append(&cmd, b->cxx, "-isysroot", b->sdk, "-o", exe);
	for (size_t i = 0; i < UNIT_COUNT; ++i) cmd_append(&cmd, objects[i]);
	cmd_append(&cmd, temp_sprintf("-L%s/lib", b->glew), "-lGLEW");
	cmd_append(&cmd, "-framework", "OpenGL", "-framework", "GLUT", "-framework", "Cocoa");
	if (b->variant == VARIANT_ASAN) cmd_append(&cmd, "-fsanitize=address,undefined");
	return cmd_run(&cmd);
}

static bool format(Build* b, bool check)
{
	Cmd cmd = {0};
	cmd_append(&cmd, llvm_tool("clang-format"), "--style=file");
	if (check)
		cmd_append(&cmd, "--dry-run", "--Werror");
	else
		cmd_append(&cmd, "-i");
	da_append_many(&cmd, b->sources.items, b->sources.count);
	return cmd_run(&cmd);
}

static bool lint(Build* b)
{
	if (!write_compile_commands(b)) return false;
	Cmd cmd = {0};
	cmd_append(&cmd, llvm_tool("clang-tidy"), "-p", b->out_dir, "--quiet");
	if (b->werror) cmd_append(&cmd, "--warnings-as-errors=*");
	for (size_t i = 0; i < UNIT_COUNT; ++i) cmd_append(&cmd, UNITS[i]);
	return cmd_run(&cmd);
}

static void usage(const char* program)
{
	fprintf(stderr,
	        "usage: %s [command] [--debug | --asan] [--werror]\n"
	        "commands:\n"
	        "  build         build NCage.app (default)\n"
	        "  run           build, then run it in this terminal\n"
	        "  format        rewrite src/ with clang-format\n"
	        "  format-check  fail if anything in src/ is unformatted\n"
	        "  lint          clang-tidy\n"
	        "  clean         delete build/\n"
	        "flags:\n"
	        "  --debug       no optimisation, debug info, extensive libc++ checks -> build/debug/\n"
	        "  --asan        --debug plus AddressSanitizer and UBSan, built with Homebrew LLVM -> build/asan/\n"
	        "  --werror      treat compiler and clang-tidy warnings as errors\n",
	        program);
}

int main(int argc, char** argv)
{
	NOB_GO_REBUILD_URSELF_PLUS(argc, argv, "nob.h");

	const char* program = shift(argv, argc);
	const char* command = "build";
	Build b = {0};
	while (argc > 0)
	{
		const char* arg = shift(argv, argc);
		if (strcmp(arg, "--debug") == 0)
			b.variant = VARIANT_DEBUG;
		else if (strcmp(arg, "--asan") == 0)
			b.variant = VARIANT_ASAN;
		else if (strcmp(arg, "--werror") == 0)
			b.werror = true;
		else if (arg[0] != '-')
			command = arg;
		else
		{
			usage(program);
			return 1;
		}
	}

	if (strcmp(command, "help") == 0)
	{
		usage(program);
		return 0;
	}
	if (strcmp(command, "clean") == 0)
	{
		Cmd cmd = {0};
		cmd_append(&cmd, "rm", "-rf", "build");
		return cmd_run(&cmd) ? 0 : 1;
	}

	if (!setup(&b)) return 1;
	if (strcmp(command, "build") == 0) return build(&b) ? 0 : 1;
	if (strcmp(command, "run") == 0)
	{
		if (!build(&b)) return 1;
		Cmd cmd = {0};
		cmd_append(&cmd, executable(&b));
		return cmd_run(&cmd) ? 0 : 1;
	}
	if (strcmp(command, "format") == 0) return format(&b, false) ? 0 : 1;
	if (strcmp(command, "format-check") == 0) return format(&b, true) ? 0 : 1;
	if (strcmp(command, "lint") == 0) return lint(&b) ? 0 : 1;

	usage(program);
	return 1;
}
