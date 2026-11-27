int& food_satiety = Console.RegisterVar(500, "food_satiety");
int& bot_satiety_start = Console.RegisterVar(500, "bot_satiety_start");
float& bot_satiety_thinkloss = Console.RegisterVar(0.0005f, "bot_satiety_thinkloss");
float& bot_mutation_rate = Console.RegisterVar(0.2f, "bot_mutation_rate");

class TBot : public TBaseSingleCell
{
public:
	MColorID;

	static const int sensor_radius = 3;
	static const int sensor_side = sensor_radius * 2 + 1;
	static const int input_num = sensor_side * sensor_side;
	static const int output_num = 4;

	// Byte sizes of a neuron and a connection in the original 32-bit build; thinking costs satiety per brain byte.
	static const int neuron_cost = 20;
	static const int connection_cost = 8;

	bool driving;
	int lastmove;
	float satiety;
	float thinkloss;
	float startsatiety;
	float breedsatiety;
	float mutation_rate;
	TNNetwork network;

	TBot()
	{
		Init();
		satiety = bot_satiety_start;
		breedsatiety = satiety * 0.5f;
		startsatiety = breedsatiety * 0.5f;
		mutation_rate = bot_mutation_rate;
		network.Build(input_num, output_num);
		UpdateThinkloss();
	}

	TBot(const TBot& cpy) : TBaseSingleCell(), network(cpy.network) // NOLINT(bugprone-copy-constructor-init)
	{
		Init();
		satiety = bot_satiety_start;
		breedsatiety = cpy.breedsatiety;
		startsatiety = cpy.startsatiety;
		mutation_rate = cpy.mutation_rate;
		UpdateThinkloss();
	}

	static TBot* Find(uint64_t serial)
	{
		auto it = Live().find(serial);
		return it == Live().end() ? 0 : it->second;
	}

	~TBot() { Live().erase(network.serial); }

	virtual void OnSpawn() { Register(World.thinkers); }

	void UpdateThinkloss()
	{
		int brain_bytes = (int)network.neurons.size() * neuron_cost + network.ConnectionCount() * connection_cost;
		thinkloss = brain_bytes * bot_satiety_thinkloss;
	}

	void UpdateSensors()
	{
		Vec2i start = Position - Vec2i(sensor_radius, sensor_radius);
		Vec2i end = Position + Vec2i(sensor_radius + 1, sensor_radius + 1);
		if (start.x < 0 || start.y < 0 || end.x >= World_Bounds || end.y >= World_Bounds) return;

		int input = 0;
		for (int x = start.x; x != end.x; ++x)
			for (int y = start.y; y != end.y; ++y)
			{
				TBaseEntity* cont = World.GetCellContent(Vec2i(x, y));
				float value = 0;
				if (cont)
				{
					value = 0.5f;
					if (cont->flags & ENT_EDIBLE) value = (cont->flags & ENT_POISON) ? 0.2f : 1.0f;
				}
				network.neurons[input++].color = value;
			}
		network.neurons[input_num / 2].color = random1();
	}

	void Calculate()
	{
		UpdateSensors();
		network.Propagate();
		satiety -= thinkloss;
	}

	void Eat(TBaseEntity* food)
	{
		if (food->flags & ENT_POISON) satiety -= food_satiety;
		else satiety += food_satiety;

		Vec2i pos = static_cast<TBaseSingleCell*>(food)->GetPos();
		bool breed = satiety > breedsatiety;
		if (breed) satiety -= startsatiety;
		delete food;
		if (breed) Breed(pos);
	}

	void Mutate()
	{
		mutation_rate += 0.05f - random1() * 0.1f;
		if (mutation_rate < 0) mutation_rate = 0;
		breedsatiety += mutation_rate * (0.5f - random1());
		startsatiety += mutation_rate * (0.5f - random1());
	}

	void Breed(Vec2i pos)
	{
		pos = World.BoundsClamp(pos);
		if (World.GetCellContent(pos)) return;

		TBot* child = new TBot(*this);
		if ((fr_random() & 3) == 3) child->network.AddNeurons(1, 2, 2, mutation_rate);
		else child->network.MutateWeights(mutation_rate);
		child->Mutate();
		child->UpdateThinkloss();
		child->satiety = startsatiety;
		child->InitPos(pos);
		child->Spawn();
	}

	Vec2i DriveVector()
	{
		Vec2i move(0, 0);
		if (CurTime() <= lastmove + 1) return move;
		short step = IsShiftDown() ? 2 : 1;
		if (IsKeyHeld('W')) move += Vec2i(0, -step);
		if (IsKeyHeld('A')) move += Vec2i(-step, 0);
		if (IsKeyHeld('S')) move += Vec2i(0, step);
		if (IsKeyHeld('D')) move += Vec2i(step, 0);
		lastmove = CurTime();
		return move;
	}

	void Think()
	{
		if (satiety <= 0)
		{
			delete this;
			return;
		}

		Vec2i move;
		if (driving) move = DriveVector();
		else
		{
			Calculate();
			move.x = (int)((network.Output(0) - network.Output(1)) * 2.5f);
			move.y = (int)((network.Output(2) - network.Output(3)) * 2.5f);
			satiety -= move.Length();
		}

		Vec2i half(move.x / 2, move.y / 2);
		if (!SetPos(Position + move))
		{
			SetPos(Position + half);
			return;
		}
		if (half.x == 0 && half.y == 0) return;

		Vec2i passed = World.BoundsClamp_cheap(Position - half);
		TBaseEntity* ent = World.GetCellContent(passed);
		if (ent && (ent->flags & ENT_EDIBLE))
		{
			Eat(ent);
			Breed(passed);
		}
	}

	void Drive() { driving = !driving; }

	void OpenNView()
	{
		TWF_NRender* window = UI_CreateWindow<TWF_NRender>();
		window->RenderFrame->SetNetwork(network.serial);
		window->SetWindowSize(Vec2i(400, 200));
	}

	void OnClick();

private:
	void Init()
	{
		flags = ENT_ALIVE;
		InitColor(colorID);
		driving = false;
		lastmove = 0;
		Live()[network.serial] = this;
	}

	static map<uint64_t, TBot*>& Live()
	{
		// Never destroyed, so bots freed during shutdown can still unregister.
		static map<uint64_t, TBot*>* live = new map<uint64_t, TBot*>();
		return *live;
	}
};
DefaultColor(TBot, 255, 50, 100);

// Acts on the bot whose menu was opened last, if it is still alive.
class TBotMenu
{
public:
	uint64_t target = 0;

	void OpenNView()
	{
		if (TBot* bot = TBot::Find(target)) bot->OpenNView();
	}

	void Drive()
	{
		if (TBot* bot = TBot::Find(target)) bot->Drive();
	}
};
TBotMenu BotMenu;

void TBot::OnClick()
{
	BotMenu.target = network.serial;
	TUI_Menu* menu = new TUI_Menu(&UI);
	menu->Position = MousePos;
	menu->EnableCloseOnPick();

	TUI_Button* btn = new TUI_Button(menu);
	btn->SetCaption("Open network view");
	btn->AutoSize();
	btn->sevents.Connect(HOOK_OnClick, &BotMenu, &TBotMenu::OpenNView);

	btn = new TUI_Button(menu);
	btn->SetCaption(driving ? "Stop driving" : "Drive (WASD)");
	btn->AutoSize();
	btn->sevents.Connect(HOOK_OnClick, &BotMenu, &TBotMenu::Drive);

	menu->Init();
}
Hook(HOOK_OnClick, TBot, OnClick);

bool RandomFreeCell(int radius, Vec2i& out)
{
	for (int attempt = 0; attempt != 100; ++attempt)
	{
		Vec2i pos(World_Bounds / 2 + (int)((random1() * 2 - 1) * radius), World_Bounds / 2 + (int)((random1() * 2 - 1) * radius));
		pos = World.BoundsClamp(pos);
		if (!World.GetCellContent(pos))
		{
			out = pos;
			return true;
		}
	}
	return false;
}

template <class T>
void SpawnScattered(int count, int radius)
{
	Vec2i pos;
	for (int i = 0; i < count && RandomFreeCell(radius, pos); ++i)
	{
		T* ent = new T();
		ent->InitPos(pos);
		ent->Spawn();
	}
}

void debug_spawnbot() { SpawnScattered<TBot>(1, 8); };
ConsoleRegisterFunction(debug_spawnbot, "spawns a bot near the centre");

void spawn_bots(int count) { SpawnScattered<TBot>(count, 100); };
ConsoleRegisterFunction(spawn_bots, "spawns <count> bots around the centre");

void spawn_food(int count) { SpawnScattered<TFood>(count, 100); };
ConsoleRegisterFunction(spawn_food, "spawns <count> food around the centre");
