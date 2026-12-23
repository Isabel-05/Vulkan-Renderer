#pragma once
#include <cstdint>

struct PickState 
{
	bool wasClicked = false;
	uint32_t x = 0;
	uint32_t y = 0;

	PickState(uint32_t _x, uint32_t _y) {
		x = _x;
		y = _y;
		wasClicked = false;
	}
};