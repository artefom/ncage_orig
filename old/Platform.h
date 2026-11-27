#pragma once
// Platform abstraction: GL/GLUT/GLEW includes and minimal Win32 stand-ins.

#ifdef _WIN32
	#include <GL/glew.h>
	#include <GL/gl.h>
	#include <GL/freeglut.h>
	#include <GL/freeglut_ext.h>
	#include <windows.h>
#else
	#ifndef GL_SILENCE_DEPRECATION
		#define GL_SILENCE_DEPRECATION
	#endif
	#include <GL/glew.h>
	#ifdef __APPLE__
		#include <OpenGL/gl.h>
		#include <GLUT/glut.h>
	#else
		#include <GL/gl.h>
		#include <GL/freeglut.h>
	#endif

	#include <stdint.h>
	#include <unistd.h>

	typedef uint32_t DWORD;

	inline void Sleep(unsigned int ms) { usleep(ms * 1000); }

	#define SM_CXSCREEN 0
	#define SM_CYSCREEN 1
	inline int GetSystemMetrics(int which)
	{
		return glutGet(which == SM_CXSCREEN ? GLUT_SCREEN_WIDTH : GLUT_SCREEN_HEIGHT);
	}

	// ===== BEGIN resource directory (packaging) =====
	// The game opens ./shader.txt, ./Textures/*.bmp and parameters.cfg relative
	// to the CWD (and TConsole::ProcessCommandsFromFile spins forever on a file
	// that fails to open), so at startup we chdir to wherever those live:
	//   1. NCage.app/Contents/Resources  (executable is in Contents/MacOS)
	//   2. the executable's own directory (plain build: resources copied there)
	//   3. the current directory, if it already has them
	//   4. NCAGE_SOURCE_RESOURCE_DIR (the source tree's old/, set by CMake)
	// _NSGetExecutablePath is used instead of CFBundle so that MacTypes.h
	// (Point, Rect, Size, ...) never enters this single translation unit.
	#include <limits.h>
	#include <stdlib.h>
	#include <string.h>
	#include <string>
	#ifdef __APPLE__
		#include <mach-o/dyld.h>
	#endif

	inline bool Platform_HasResources(const std::string &dir)
	{
		return access((dir + "/shader.txt").c_str(), R_OK) == 0;
	}

	inline std::string Platform_ExecutableDir()
	{
		char raw[PATH_MAX * 2];
		raw[0] = 0;
	#ifdef __APPLE__
		uint32_t size = sizeof(raw);
		if (_NSGetExecutablePath(raw, &size) != 0) return std::string();
	#else
		ssize_t n = readlink("/proc/self/exe", raw, sizeof(raw) - 1);
		if (n <= 0) return std::string();
		raw[n] = 0;
	#endif
		char resolved[PATH_MAX];
		std::string path = realpath(raw, resolved) ? resolved : raw;
		size_t slash = path.rfind('/');
		return slash == std::string::npos ? std::string(".") : path.substr(0, slash);
	}

	// Returns true if the resources were found (CWD now points at them).
	inline bool Platform_ChdirToResources()
	{
		std::string exeDir = Platform_ExecutableDir();
		std::string candidates[3];
		int count = 0;
		const std::string macos = "/Contents/MacOS";
		if (exeDir.size() > macos.size() &&
			exeDir.compare(exeDir.size() - macos.size(), macos.size(), macos) == 0)
			candidates[count++] = exeDir.substr(0, exeDir.size() - 6) + "/Resources";
		if (!exeDir.empty()) candidates[count++] = exeDir;
		for (int i = 0; i < count; i++)
			if (Platform_HasResources(candidates[i]) && chdir(candidates[i].c_str()) == 0)
				return true;
		if (Platform_HasResources(".")) return true;
	#ifdef NCAGE_SOURCE_RESOURCE_DIR
		if (Platform_HasResources(NCAGE_SOURCE_RESOURCE_DIR) && chdir(NCAGE_SOURCE_RESOURCE_DIR) == 0)
			return true;
	#endif
		return false;
	}
	// ===== END resource directory (packaging) =====
#endif

// ---------------------------------------------------------------------------
// Keyboard helpers.
// The game uses Windows virtual-key (VK_*) codes internally; see toVirtual()
// in glutfunc.h for the portable char -> VK mapping.
//
// Shift state: GLUT has no asynchronous key query and glutGetModifiers() is
// only valid inside keyboard/special/mouse callbacks, so every such callback
// in main.cpp calls UpdateModifierState() first and IsShiftDown() returns the
// state recorded at the most recent input event.
// ---------------------------------------------------------------------------
#ifdef _WIN32
	inline void UpdateModifierState() {}
	inline bool IsShiftDown() { return (GetAsyncKeyState(VK_SHIFT) & 0x8000) != 0; }
#else
	#define VK_BACK       0x08
	#define VK_TAB        0x09
	#define VK_RETURN     0x0D
	#define VK_SHIFT      0x10
	#define VK_CONTROL    0x11
	#define VK_MENU       0x12
	#define VK_ESCAPE     0x1B
	#define VK_SPACE      0x20
	#define VK_LEFT       0x25
	#define VK_UP         0x26
	#define VK_RIGHT      0x27
	#define VK_DOWN       0x28
	#define VK_DELETE     0x2E
	#define VK_OEM_1      0xBA  // ;:
	#define VK_OEM_PLUS   0xBB  // =+
	#define VK_OEM_COMMA  0xBC  // ,<
	#define VK_OEM_MINUS  0xBD  // -_
	#define VK_OEM_PERIOD 0xBE  // .>
	#define VK_OEM_2      0xBF  // /?
	#define VK_OEM_3      0xC0  // `~
	#define VK_OEM_4      0xDB  // [{
	#define VK_OEM_5      0xDC  // \|
	#define VK_OEM_6      0xDD  // ]}
	#define VK_OEM_7      0xDE  // '"

	inline bool& PlatformShiftState() { static bool shift = false; return shift; }
	inline void UpdateModifierState()
	{
		PlatformShiftState() = (glutGetModifiers() & GLUT_ACTIVE_SHIFT) != 0;
	}
	inline bool IsShiftDown() { return PlatformShiftState(); }
#endif
