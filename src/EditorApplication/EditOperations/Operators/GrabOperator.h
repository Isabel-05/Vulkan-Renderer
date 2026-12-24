#pragma once
#include <glm/glm.hpp>
#include <memory>
#include <vector>

#include "IOperator.h"

class Scene;
class Camera;
class ICommand;

class GrabOperator : public IOperator
{
public:
	void begin(Scene& scene, Camera& camera, glm::vec2 cursorPos);
	void update(Scene& scene, Camera& camera, glm::vec2 cursorPos);
	std::unique_ptr<ICommand> confirm(Scene& scene);
	void cancel(Scene& scene);

	bool isActive() const { return active; }

private:
	void clear();

	bool active = false;
	glm::vec2 lastCursorPos{};
	glm::vec3 cameraUp{};
	glm::vec3 cameraRight{};

	glm::vec3 startObjectPosition{};
	std::vector<uint32_t> affectedVertexIds;
	std::vector<glm::vec3> startVertexPositions;

	float distScale = 1.0f;
};