// From Game Programming in C++ by Sanjay Madhav Copyright (C) 2017 Sanjay Madhav. All rights
// reserved.

#pragma  once
#include <cstdint>
#include <random>
#include "Math.h"

class Random
{
public:
	static void Init();

	// Seed the generator with the specified int note: You should generally not need to manually use
	// this.
	static void Seed(unsigned int seed);

	// Get a float from the specified range.
	static float GetFloatRange(float min, float max);

	// Get an int from the specified range.
	static int GetIntRange(int min, int max);

	/// Um numero sem sinal de 31 bits, para semear o que se sorteia fora daqui.
	static std::uint32_t GetSeed();

private:
	static std::mt19937 sGenerator;
};
