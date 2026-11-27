class TWF_Console : public TUI_WFrame
{
public:
	TUI_Edit* edit;
	TUI_Memo* memo;

	int last_command;

	TWF_Console(TUI_ParentLess* parent) : TUI_WFrame(parent)
	{
		caption = "Console";
		Size = Vec2i(150, 200);
		bstyle = 3; // 0 - unscaleable, 1 - vertical, 2-horizontal 3 - both.
		EnableGlobalHooks();

		memo = new TUI_Memo(this);
		memo->SetBounds(0, 10);
		memo->InitLines(&Console.lines);

		edit = new TUI_Edit(this);
		edit->SetBounds(10, 20);
		edit->sevents.Connect(HOOK_OnEnter, this, &TWF_Console::OnEnter);
		edit->sevents.Connect(HOOK_OnChange, this, &TWF_Console::UpdateContext);

		last_command = -1;
	};

	virtual void OnResize()
	{
		memo->SetBounds(0, Vec2i(Size.x, Size.y - 20));
		edit->SetBounds(Vec2i(0, Size.y - 20), Vec2i(Size.x, 20));
	};

	virtual void OnEnter()
	{
		Console.EnterText(edit->GetText());
		edit->clear();
	}

	virtual void OnConsoleEnter(const char* text)
	{
		memo->Update();
	}

	static const int max_suggestions = 10;

	virtual void UpdateContext()
	{
		edit->ClearContext();
		string text = edit->GetText();
		if (text.empty() || text.find(' ') != string::npos) return;
		const vector<const char*>& names = Console.functions_names;
		auto it = lower_bound(names.begin(), names.end(), text, [](const char* name, const string& prefix)
		                      { return name < prefix; });
		for (int shown = 0; it != names.end() && shown < max_suggestions; ++it, ++shown)
		{
			if (string(*it).compare(0, text.size(), text) != 0) break;
			edit->AddContext(*it);
		}
	}
};

UI_Hook(HOOK_GC_OnEnterText, TWF_Console, OnConsoleEnter);
//UI_Hook(HOOK_GC_OnMove,TWF_Console,OnConsoleMove);
