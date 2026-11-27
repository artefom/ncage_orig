// Layered network: inputs first, hidden neurons next, outputs last.
class TNNetwork
{
public:
	vector<TNeuron> neurons;
	int input_count;
	int output_count;
	uint64_t serial;

	TNNetwork() : input_count(0), output_count(0), serial(NextSerial()) { Registry()[serial] = this; }

	TNNetwork(const TNNetwork& cpy) : neurons(cpy.neurons), input_count(cpy.input_count), output_count(cpy.output_count), serial(NextSerial())
	{
		Registry()[serial] = this;
	}

	TNNetwork& operator=(const TNNetwork& cpy)
	{
		neurons = cpy.neurons;
		input_count = cpy.input_count;
		output_count = cpy.output_count;
		return *this;
	}

	~TNNetwork() { Registry().erase(serial); }

	// Looks up a live network; null once its owner is gone.
	static TNNetwork* Find(uint64_t serial)
	{
		auto it = Registry().find(serial);
		return it == Registry().end() ? 0 : it->second;
	}

	int InputEnd() const { return input_count; }
	int OutputBegin() const { return (int)neurons.size() - output_count; }

	int ConnectionCount() const
	{
		int count = 0;
		for (const TNeuron& n : neurons) count += (int)n.connections.size();
		return count;
	}

	void Build(int inputs, int outputs)
	{
		int layers_num = (fr_random() & 3) + 4;
		vector<int> layers(layers_num);
		layers[0] = inputs;
		layers[layers_num - 1] = outputs;
		for (int i = 1; i != layers_num - 1; ++i) layers[i] = 3 + (fr_random() & 3);

		input_count = inputs;
		output_count = outputs;
		neurons.clear();

		float stepx = 1.0f / (layers_num - 1);
		int layer_begin = 0;
		for (int l = 0; l != layers_num; ++l)
		{
			float stepy = 1.0f / (layers[l] + 1);
			int next_begin = layer_begin + layers[l];
			int next_size = (l + 1 < layers_num) ? layers[l + 1] : 0;
			for (int i = 0; i != layers[l]; ++i)
			{
				TNeuron n;
				n.Position = Vec2d(stepx * l, stepy * (i + 1));
				if (next_size)
				{
					int count = (fr_random() & 3) + 2;
					if (count > next_size) count = next_size;
					vector<int> unconnected(next_size);
					for (int k = 0; k != next_size; ++k) unconnected[k] = next_begin + k;
					int left = next_size;
					for (int c = 0; c != count; ++c)
					{
						int pick = fr_random() % left;
						n.connections.push_back(TNConnect(unconnected[pick], random1() * 1.5f - 0.5f));
						unconnected[pick] = unconnected[--left];
					}
				}
				neurons.push_back(n);
			}
			layer_begin = next_begin;
		}
	}

	void Propagate()
	{
		int hidden_end = OutputBegin();
		for (int i = 0; i != input_count; ++i) Send(i, neurons[i].color);
		for (int i = input_count; i < hidden_end; ++i) Send(i, neurons[i].TakeOutput());
	}

	float Output(int index) { return neurons[OutputBegin() + index].TakeOutput(); }

	void MutateWeights(float rate)
	{
		for (TNeuron& n : neurons)
			for (TNConnect& c : n.connections) c.weight += rate * (0.5f - random1());
	}

	// Inserts hidden neurons right after the inputs, each fed by `inputs_per` random
	// earlier neurons and feeding `outputs_per` random later ones.
	void AddNeurons(int count, int inputs_per, int outputs_per, float rate)
	{
		int old_size = (int)neurons.size();
		int source_range = OutputBegin();
		int target_range = old_size - input_count;
		if (source_range == 0 || target_range == 0) return;

		vector<int> sources(count * inputs_per);
		for (int& s : sources) s = fr_random() % source_range;

		for (TNeuron& n : neurons)
			for (TNConnect& c : n.connections)
			{
				if (c.target >= input_count) c.target += count;
				c.weight += rate * (0.5f - random1());
			}

		vector<TNeuron> added(count);
		for (TNeuron& n : added)
		{
			n.color = 0;
			for (int o = 0; o != outputs_per; ++o) n.connections.push_back(TNConnect(input_count + (int)(fr_random() % target_range), random1()));
		}
		neurons.insert(neurons.begin() + input_count, added.begin(), added.end());

		for (int i = 0; i != count; ++i)
			for (int j = 0; j != inputs_per; ++j)
			{
				int source = sources[i * inputs_per + j];
				if (source >= input_count) source += count;
				neurons[source].connections.push_back(TNConnect(input_count + i, random1()));
			}
	}

private:
	void Send(int from, float value)
	{
		for (const TNConnect& c : neurons[from].connections) neurons[c.target].color += value * c.weight;
	}

	static uint64_t NextSerial()
	{
		static uint64_t next = 0;
		return ++next;
	}

	static map<uint64_t, TNNetwork*>& Registry()
	{
		// Never destroyed, so networks freed during shutdown can still unregister.
		static map<uint64_t, TNNetwork*>* registry = new map<uint64_t, TNNetwork*>();
		return *registry;
	}
};
