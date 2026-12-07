#pragma once
#include <cstdint>

struct ViewportState
{
	uint32_t width = 100;
	uint32_t height = 100;
	bool isHovered = false;
	float screenPosX = 0.0f;
	float screenPosY = 0.0f;

	void* textureHandle = nullptr;
};