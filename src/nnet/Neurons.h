class TNConnect
{
public:
	int target;
	float weight;

	TNConnect() : target(0), weight(random1() * 1.5f - 0.5f) {}
	TNConnect(int itarget, float iweight) : target(itarget), weight(iweight) {}
};

class TNeuron
{
public:
	Vec2d Position;
	float color;
	vector<TNConnect> connections;

	TNeuron() : color(random1())
	{
		Position = Vec2d(random1(), random1());
	}

	static float Clamp01(float value)
	{
		if (value < 0) return 0;
		if (value > 1) return 1;
		return value;
	}

	float TakeOutput()
	{
		float out = Clamp01(color);
		color = 0;
		return out;
	}
};
