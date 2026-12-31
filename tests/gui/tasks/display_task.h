#pragma once
struct Display
{
	int states[8]{}, symbols[4][128]{};
	std::string labels[8];
	void clear()
	{
		for (auto &x : labels)
			x.clear();
	}
	void line_5x7(int x, int y, const char *s, int mode)
	{
		assert(y >= 0 && y < 8);
		if (x < 40)
		{
			labels[y] = s;
			states[y] = mode;
		}
	}
	void line_12x13(int, int y, const char *s, int)
	{
		assert(y >= 0 && y < 8);
		labels[y] = s;
	}
	void line_5x7_clean(int, int, const char *) {}
	void line_12x13_clean(int, int, int) {}
	void sym_5x7(int x, int y, int, int mode) { symbols[y][x] = mode; }
	void num_5x7(int, int y, int, int) { assert(y < 8); }
	void par_indic(int, int y, int) { assert(y < 8); }
	void pan_indic(int, int, int) {}
	void mix_indic(int, int, int, int) {}
	void prog_indic(int n, int, int) { assert(n >= 1 && n <= 49); }
	void icon_eff(int) {}
	void ic_print(int, int) {}
	void QuadPrint(int, int, int) {}
	void Strel_print(int, int, int) {}
	void EqInit()
	{
		clear();
		labels[0] = "Equalizer";
	}
	void EqInd(int, int, int, int) {}
	void TunInit()
	{
		clear();
		labels[0] = "Tuner";
	}
	void del_time_ind(int, int, int, int) {}
} screen, *display_task = &screen;
