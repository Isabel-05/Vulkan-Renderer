#pragma once
#include "ICommand.h"
#include "DMesh.h"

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