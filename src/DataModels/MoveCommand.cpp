#include "MoveCommand.h"

MoveObjectCommand::MoveObjectCommand(DMesh* inDmesh, glm::vec3 target_position)
	: dmesh(inDmesh), targetPosition(target_position)
{
	ogPosition = dmesh->position;
}

void MoveObjectCommand::excecute()
{
	dmesh->position = targetPosition;
}

void MoveObjectCommand::unexcecute()
{
	dmesh->position = ogPosition;
}

MoveVerticesCommand::MoveVerticesCommand(DMesh* inDmesh, std::vector<uint32_t> _indices, std::vector<glm::vec3> target_positions)
	: dmesh(inDmesh), indices(_indices), targetPositions(target_positions)
{
	for (size_t i = 0; i < _indices.size(); i++)
	{
		ogPositions.push_back(dmesh->positions.at(_indices.at(i)));
	}
}

void MoveVerticesCommand::excecute()
{
	for (size_t i = 0; i < indices.size(); i++)
	{
		dmesh->positions.at(indices.at(i)) = targetPositions.at(i);
	}
}

void MoveVerticesCommand::unexcecute()
{ 
	for (size_t i = 0; i < indices.size(); i++)
	{
		dmesh->positions.at(indices.at(i)) = ogPositions.at(i);
	}
}
