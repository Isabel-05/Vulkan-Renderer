#include "MoveCommand.h"
#include "Camera.h"
#include "Scene.h"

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

void GrabState::begin(Scene& scene, Camera& camera, glm::vec2 cursorPos)
{
	active = true;
	cameraUp = camera.getUp();
	cameraRight = camera.getRight();
	lastCursorPos = cursorPos;

	std::shared_ptr<DMesh> dmesh = scene.getSelectedObj();
	startObjectPosition = dmesh->position;
	startVertexIds = dmesh->getSelectedVertIds();
	for (size_t i = 0; i < startVertexIds.size(); i++) {
		startVertexPositions.push_back(dmesh->positions.at(startVertexIds.at(i)));
	}
}

void GrabState::update(Scene& scene, Camera& camera, glm::vec2 cursorPos)
{
	std::shared_ptr<DMesh> dmesh = scene.getSelectedObj();
	
	if (dmesh && dmesh->type == EditorType::Edit)
	{
		for (size_t i = 0; i < startVertexIds.size(); i++) 
		{
			uint32_t id = dmesh->getSelectedVertIds()[i];
			float yrate = (lastCursorPos.y - cursorPos.y) * 0.005 * camera.factor;
			float xrate = (lastCursorPos.x - cursorPos.x) * 0.005 * camera.factor;
			dmesh->positions[id].x += ((xrate * cameraRight.x) + (yrate * cameraUp.x));
			dmesh->positions[id].y += ((xrate * cameraRight.y) + (yrate * cameraUp.y));
			dmesh->positions[id].z += ((xrate * cameraRight.z) + (yrate * cameraUp.z));
			dmesh->markPositionsDirty();
			lastCursorPos = cursorPos;
		}
	}
	else if (dmesh && dmesh->type == EditorType::Object)
	{
		float yrate = (lastCursorPos.y - cursorPos.y) * 0.005 * camera.factor;
		float xrate = (lastCursorPos.x - cursorPos.x) * 0.005 * camera.factor;
		dmesh->position.x += ((xrate * cameraRight.x) + (yrate * cameraUp.x));
		dmesh->position.y += ((xrate * cameraRight.y) + (yrate * cameraUp.y));
		dmesh->position.z += ((xrate * cameraRight.z) + (yrate * cameraUp.z));
		dmesh->markPositionsDirty();
		lastCursorPos = cursorPos;
	}
}

std::unique_ptr<ICommand> GrabState::confirm()
{
	active = false;
	return std::unique_ptr<ICommand>();
}

void GrabState::cancel()
{
	active = false;
}
