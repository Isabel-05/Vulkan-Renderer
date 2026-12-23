#include "MoveCommand.h"
#include "Camera.h"
#include "Scene.h"

MoveObjectCommand::MoveObjectCommand(std::shared_ptr<DMesh> inDmesh, glm::vec3 og_position, glm::vec3 target_position)
	: dmesh(inDmesh), targetPosition(target_position), ogPosition(og_position)
{
}

void MoveObjectCommand::execute()
{
	dmesh->position = targetPosition;
	dmesh->markPositionsDirty();
}

void MoveObjectCommand::unexecute()
{
	dmesh->position = ogPosition;
	dmesh->markPositionsDirty();
}



MoveVerticesCommand::MoveVerticesCommand(std::shared_ptr<DMesh> inDmesh, std::vector<uint32_t> _indices,
	std::vector<glm::vec3> og_positions, std::vector<glm::vec3> target_positions)
	: dmesh(inDmesh), indices(_indices), targetPositions(target_positions), ogPositions(og_positions)
{
}

void MoveVerticesCommand::execute()
{
	for (size_t i = 0; i < indices.size(); i++)
	{
		dmesh->positions.at(indices.at(i)) = targetPositions.at(i);
	}
	dmesh->markPositionsDirty();
}

void MoveVerticesCommand::unexecute()
{ 
	for (size_t i = 0; i < indices.size(); i++)
	{
		dmesh->positions.at(indices.at(i)) = ogPositions.at(i);
	}
	dmesh->markPositionsDirty();
}
