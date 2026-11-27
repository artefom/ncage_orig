bool barrier = 0;
int barrier_width = 0;
void PlaceRock(Vec2i pos)
{
	if (World.GetCellContent(pos)) return;
	TRock* rock = new TRock();
	rock->InitPos(pos);
	rock->Spawn();
}

void barrier_create(int width)
{
	const int& bounds = World.bounds;
	if (width < 0) width = 0;
	if (width > bounds / 2) width = bounds / 2;
	barrier_width = width;
	for (int i = 0; i != barrier_width; ++i)
	{
		for (int j = i + 1; j < bounds - i; ++j)
		{
			PlaceRock(Vec2i(i, j));
			PlaceRock(Vec2i(bounds - i - 1, bounds - j - 1));
			PlaceRock(Vec2i(bounds - j - 1, i));
			PlaceRock(Vec2i(j, bounds - i - 1));
		};
	};
	barrier = true;
};
ConsoleRegisterFunction(barrier_create, "builds barrier");
void barrier_destroy()
{
	if (!barrier) return;
	TBaseEntity* rocks;
	const int& bounds = World.bounds;
	for (int i = 0; i != barrier_width; ++i)
	{
		for (int j = i + 1; j < bounds - i; ++j)
		{
			rocks = World.GetCellContent(Vec2i(i, j));
			if (dynamic_cast<TRock*>(rocks)) delete rocks;
			rocks = World.GetCellContent(Vec2i(bounds - i - 1, bounds - j - 1));
			if (dynamic_cast<TRock*>(rocks)) delete rocks;
			rocks = World.GetCellContent(Vec2i(bounds - j - 1, i));
			if (dynamic_cast<TRock*>(rocks)) delete rocks;
			rocks = World.GetCellContent(Vec2i(j, bounds - i - 1));
			if (dynamic_cast<TRock*>(rocks)) delete rocks;
		};
	};
	barrier = false;
	barrier_width = 0;
};
ConsoleRegisterFunction(barrier_destroy, "destroys barrier");
