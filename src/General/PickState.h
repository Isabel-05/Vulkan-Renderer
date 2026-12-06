#pragma once
#include <cstdint>

struct PickState 
{
	bool wasClicked = false;
	uint32_t x = 0;
	uint32_t y = 0;
};