#pragma once
#include "ICommand.h"
#include "DMesh.h"
#include <memory>

class Scene;
class Camera;

class MoveObjectCommand : public ICommand
{
public:
	MoveObjectCommand(DMesh* inDmesh, glm::vec3 target_position);
	virtual void excecute();
	virtual void unexcecute();

private:
	DMesh* dmesh;
	glm::vec3 targetPosition;
	glm::vec3 ogPosition;
};

class MoveVerticesCommand : public ICommand
{
public:
	MoveVerticesCommand(DMesh* inDmesh, std::vector<uint32_t> _indices, std::vector<glm::vec3> target_positions);
	virtual void excecute();
	virtual void unexcecute();

private:
	DMesh* dmesh;
	std::vector<uint32_t> indices;
	std::vector<glm::vec3> targetPositions;
	std::vector<glm::vec3> ogPositions;
};

class GrabState
{
public:
	void begin(Scene& scene, Camera& camera, glm::vec2 cursorPos);
	void update(Scene& scene, Camera& camera, glm::vec2 cursorPos);
	std::unique_ptr<ICommand> confirm();
	void cancel();

	bool isActive() const { return active; }

private:
	bool active = false;
	glm::vec2 lastCursorPos{};
	glm::vec3 cameraUp{};
	glm::vec3 cameraRight{};

	glm::vec3 startObjectPosition{};
	std::vector<uint32_t> startVertexIds;
	std::vector<glm::vec3> startVertexPositions;
};