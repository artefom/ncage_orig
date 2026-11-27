// Draws a bot's network in unit coordinates scaled to the frame; neurons can be dragged.
class TUI_NRenderFrame : public TUI_SimpleFrame
{
public:
	uint64_t serial;
	int dragging;
	Vec2d drag_offset;
	vector<Vec2d> speeds;
	vector<Vec2d> poses;

	TUI_NRenderFrame(TUI_ParentLess* parent) : TUI_SimpleFrame(parent), serial(0), dragging(-1)
	{
		EnableGlobalHooks();
	}

	void SetNetwork(uint64_t iserial)
	{
		serial = iserial;
		dragging = -1;
		ResetLayoutState();
	}

	TNNetwork* Network() { return TNNetwork::Find(serial); }

	void ResetLayoutState()
	{
		TNNetwork* net = Network();
		speeds.clear();
		poses.clear();
		if (!net) return;
		for (TNeuron& n : net->neurons)
		{
			speeds.push_back(Vec2d(0, 0));
			poses.push_back(n.Position);
		}
	}

	Vec2d MouseLocal()
	{
		return Vec2d((float)(MousePos.x - GPos1.x) / Size.x, (float)(MousePos.y - GPos1.y) / Size.y);
	}

	virtual void OnDraw()
	{
		glColor(UI_BG_Medium2);
		drawrect(0, Size);
		TNNetwork* net = Network();
		if (!net) return;
		if (poses.size() != net->neurons.size()) ResetLayoutState();

		Vec2d size = Size;
		for (TNeuron& n : net->neurons)
			for (TNConnect& c : n.connections)
			{
				float w = c.weight;
				if (w > 0) glColor4f(0.1f, 0.3f, w + 0.1f, w * 0.6f + 0.2f);
				else glColor4f(-w + 0.1f, 0.3f, 0.1f, -w * 0.6f + 0.2f);
				Vec2d from(n.Position.x * size.x, n.Position.y * size.y);
				Vec2d to(net->neurons[c.target].Position.x * size.x, net->neurons[c.target].Position.y * size.y);
				drawarrow(from, to, 5);
			}

		for (TNeuron& n : net->neurons)
		{
			float v = TNeuron::Clamp01(n.color);
			glColor3f(v, v, v);
			fcircle(n.Position.x * size.x, n.Position.y * size.y, 5);
		}

		int hidden_end = net->OutputBegin();
		for (int i = 0; i != (int)net->neurons.size(); ++i)
		{
			if (i < net->InputEnd()) glColor3f(1, 0.5f, 0.2f);
			else if (i < hidden_end) glColor3f(0.2f, 1, 0.5f);
			else glColor3f(0.2f, 0.5f, 1);
			circle(net->neurons[i].Position.x * size.x, net->neurons[i].Position.y * size.y, 5);
		}
		Update();
	}

	void OnMouseDown(MouseRes res)
	{
		TNNetwork* net = Network();
		if (!net) return;
		Vec2d pos = MouseLocal();
		float radius = (5.0f / Size.x + 5.0f / Size.y) * 0.8f;
		float best = radius;
		for (int i = 0; i != (int)net->neurons.size(); ++i)
		{
			float len = (net->neurons[i].Position - pos).Length();
			if (len < best)
			{
				best = len;
				dragging = i;
				drag_offset = net->neurons[i].Position - pos;
			}
		}
	}

	void OnMouseUp(MouseRes res) { dragging = -1; }

	void OnMouseMove(MouseRes res)
	{
		TNNetwork* net = Network();
		if (!net || dragging < 0 || dragging >= (int)net->neurons.size()) return;
		net->neurons[dragging].Position = MouseLocal() + drag_offset;
	}

	void Relax()
	{
		TNNetwork* net = Network();
		if (!net) return;
		const float distance = 0.1f;
		for (TNeuron& n : net->neurons)
			for (TNConnect& c : n.connections)
			{
				TNeuron& other = net->neurons[c.target];
				Vec2d pull = other.Position - n.Position;
				pull = pull * (pull.Length() - distance);
				if (pull.Length() > 2) pull = pull.Normalize() * 2;
				n.Position += pull;
				other.Position -= pull;
			}
	}

	void Simulate()
	{
		TNNetwork* net = Network();
		if (!net) return;
		if (poses.size() != net->neurons.size()) ResetLayoutState();
		const float time_delta = 0.2f;
		const float distance = 0.1f;
		vector<TNeuron>& ns = net->neurons;

		for (int i = 0; i != (int)ns.size(); ++i)
			for (TNConnect& c : ns[i].connections)
			{
				Vec2d pull = ns[c.target].Position - ns[i].Position;
				pull = pull * (pull.Length() - distance);
				pull = pull - (speeds[i] - speeds[c.target]) * 0.3f;
				if (pull.Length() > 2) pull = pull.Normalize() * 2;
				ns[i].Position += pull;
				ns[c.target].Position -= pull;
			}

		for (TNeuron& a : ns)
			for (TNeuron& b : ns)
			{
				Vec2d push = b.Position - a.Position;
				float length = push.Length();
				if (length < 0.1f) length = 0.1f;
				push = push.Normalize() / length / length * 0.00001f;
				a.Position = a.Position - push;
				b.Position = b.Position + push;
			}

		for (int i = 0; i != (int)ns.size(); ++i)
		{
			speeds[i] += (ns[i].Position - poses[i]) * time_delta;
			speeds[i] = speeds[i] * 0.99f;
			ns[i].Position = poses[i] + speeds[i] * time_delta;
			poses[i] = ns[i].Position;
		}

		if (dragging >= 0 && dragging < (int)ns.size())
		{
			ns[dragging].Position = MouseLocal() + drag_offset;
			poses[dragging] = ns[dragging].Position;
			speeds[dragging] = 0;
		}
	}

	void ResetSpeeds()
	{
		TNNetwork* net = Network();
		if (!net) return;
		if (poses.size() != net->neurons.size()) ResetLayoutState();
		for (int i = 0; i != (int)poses.size(); ++i)
		{
			speeds[i] = 0;
			Vec2d& p = poses[i];
			p.x = TNeuron::Clamp01(p.x);
			p.y = TNeuron::Clamp01(p.y);
			net->neurons[i].Position = p;
		}
	}
};

UI_Hook(HOOK_OnMouseDown, TUI_NRenderFrame, OnMouseDown);
UI_Hook(HOOK_OnMouseUp, TUI_NRenderFrame, OnMouseUp);
UI_Hook(HOOK_OnMouseMove, TUI_NRenderFrame, OnMouseMove);

class TWF_NRender : public TUI_WFrame
{
public:
	TUI_NRenderFrame* RenderFrame;
	TUI_MenuPanel* Panel;
	TUI_Button* rbtn;
	TUI_Button* sbtn;
	bool relaxing;
	bool simulating;

	TWF_NRender(TUI_ParentLess* parent) : TUI_WFrame(parent), relaxing(false), simulating(false)
	{
		caption = "NView";
		bstyle = 3;
		RenderFrame = new TUI_NRenderFrame(this);

		Panel = new TUI_MenuPanel(this);

		rbtn = new TUI_Button(Panel);
		rbtn->SetCaption("Relax");
		rbtn->AutoSize();
		rbtn->sevents.Connect(HOOK_OnClick, this, &TWF_NRender::ToggleRelax);

		sbtn = new TUI_Button(Panel);
		sbtn->SetCaption("Simulate");
		sbtn->AutoSize();
		sbtn->sevents.Connect(HOOK_OnClick, this, &TWF_NRender::ToggleSimulate);

		TUI_Button* btn = new TUI_Button(Panel);
		btn->SetCaption("RSpd");
		btn->AutoSize();
		btn->sevents.Connect(HOOK_OnClick, RenderFrame, &TUI_NRenderFrame::ResetSpeeds);

		Panel->Init();
	}

	void ToggleRelax()
	{
		relaxing = !relaxing;
		rbtn->toggle = relaxing;
	}

	void ToggleSimulate()
	{
		simulating = !simulating;
		sbtn->toggle = simulating;
	}

	virtual void OnDraw()
	{
		if (relaxing) RenderFrame->Relax();
		else if (simulating) RenderFrame->Simulate();
		TUI_WFrame::OnDraw();
	}

	virtual void OnResize()
	{
		RenderFrame->SetBounds(0, Vec2i(Size.x, Size.y - Panel->Size.y));
		Panel->SetPos(Vec2i(0, RenderFrame->Size.y));
	};
};
