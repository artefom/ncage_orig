// On-screen debug overlay and live GL texture count.
class TDebug
{
public:
	int texture_allocation_total;
	bool showinfo;

	TDebug()
	{
		texture_allocation_total = 0;
		showinfo = 0;
	};

	void Draw()
	{
		if (!showinfo) return;
		Vec2i window_pos = Vec2i(0, 22);
		Vec2i window_size = Vec2i(200, 60);
		int left_padding = 10;
		int top_padding = 10;
		int font_height = MainFont_Height;
		char buf[100];
		Vec2i textpos = Vec2i(left_padding, top_padding + font_height);

		glPushMatrix();
		glTranslatef(window_pos.x, window_pos.y, 0);

		glColor4f(0.1, 0.1, 0.1, 0.3);
		drawrect(0, window_size);

		snprintf(buf, sizeof(buf), "Textures: %d", texture_allocation_total);
		glColor4f(1, 1, 1, 0.6);
		drawtext(textpos.x, textpos.y, buf);
		glPopMatrix();
	};

	void AllocTexture()
	{
		++texture_allocation_total;
	};

	void DeallocTexture()
	{
		--texture_allocation_total;
	};

	void ShowInfo(bool ib)
	{
		showinfo = ib;
	};
};

TDebug Debug;

#ifdef Debugging
#define glGenTextures(a, b)   \
	{                         \
		Debug.AllocTexture(); \
		glGenTextures(a, b);  \
	}
#define glDeleteTextures(a, b)  \
	{                           \
		Debug.DeallocTexture(); \
		glDeleteTextures(a, b); \
	}
#endif

void debug_showinfo(bool ib)
{
	Debug.ShowInfo(ib);
};

void debug_info_on()
{
	Debug.ShowInfo(true);
};

void debug_info_off()
{
	Debug.ShowInfo(false);
};

ConsoleRegisterFunction(debug_showinfo, "show info on the screen");

ConsoleRegisterFunctionCustomName(debug_info_on, "+debug_info", 0);
ConsoleRegisterFunctionCustomName(debug_info_off, "-debug_info", 0);
