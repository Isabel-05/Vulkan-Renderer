#pragma once
#include "ICommand.h"
#include "DMesh.h"
#include <memory>

class Scene;
class Camera;

class MoveObjectCommand : public ICommand
{
public:
	MoveObjectCommand(std::shared_ptr<DMesh> inDmesh, glm::vec3 og_position, glm::vec3 target_position);
	virtual void execute();
	virtual void unexecute();

private:
	std::shared_ptr<DMesh> dmesh;
	glm::vec3 targetPosition;
	glm::vec3 ogPosition;
};

class MoveVerticesCommand : public ICommand
{
public:
	MoveVerticesCommand(std::shared_ptr<DMesh> inDmesh, std::vector<uint32_t> _indices, std::vector<glm::vec3> og_positions, std::vector<glm::vec3> target_positions);
	virtual void execute();
	virtual void unexecute();

private:
	std::shared_ptr<DMesh> dmesh;
	std::vector<uint32_t> indices;
	std::vector<glm::vec3> targetPositions;
	std::vector<glm::vec3> ogPositions;
};

class GrabState
{
public:
	void begin(Scene& scene, Camera& camera, glm::vec2 cursorPos);
	void update(Scene& scene, Camera& camera, glm::vec2 cursorPos, float deltaTime);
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
};