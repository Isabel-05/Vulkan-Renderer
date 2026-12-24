#include "GrabOperator.h"
#include "Scene.h"
#include "Camera.h"
#include "MoveCommand.h"


void GrabOperator::begin(Scene& scene, Camera& camera, glm::vec2 cursorPos)
{
	active = true;
	cameraUp = camera.getUp();
	cameraRight = camera.getRight();
	lastCursorPos = cursorPos;

	std::shared_ptr<DMesh> dmesh = scene.getSelectedObj();
	startObjectPosition = dmesh->position;
	affectedVertexIds = dmesh->getSelectedVertIds();
	for (size_t i = 0; i < affectedVertexIds.size(); i++) {
		startVertexPositions.push_back(dmesh->positions.at(affectedVertexIds.at(i)));
	}

	if (dmesh && dmesh->type == EditorType::Edit) {
		glm::vec3 avg{ 0.0f };
		size_t i = 0;
		for (i = 0; i < startVertexPositions.size(); i++) {
			avg += startVertexPositions.at(i);
		}
		avg /= i + 1;
		distScale = glm::length(avg - camera.getPosition()) * 0.3;
	}
	else {
		distScale = glm::length(startObjectPosition - camera.getPosition()) * 0.5;
	}
}

void GrabOperator::update(Scene& scene, Camera& camera, glm::vec2 cursorPos)
{
	std::shared_ptr<DMesh> dmesh = scene.getSelectedObj();

	if (dmesh && dmesh->type == EditorType::Edit)
	{
		std::vector<uint32_t> verts = dmesh->getSelectedVertIds();
		float yrate = (lastCursorPos.y - cursorPos.y) * -camera.getYOrientation() * distScale * 0.002;
		float xrate = (lastCursorPos.x - cursorPos.x) * -camera.getYOrientation() * distScale * 0.002;

		for (size_t i = 0; i < affectedVertexIds.size(); i++)
		{
			uint32_t id = verts[i];
			dmesh->positions[id].x += ((xrate * cameraRight.x) + (yrate * cameraUp.x));
			dmesh->positions[id].y += ((xrate * cameraRight.y) + (yrate * cameraUp.y));
			dmesh->positions[id].z += ((xrate * cameraRight.z) + (yrate * cameraUp.z));
			dmesh->markPositionsDirty();
		}
		lastCursorPos = cursorPos;
	}
	else if (dmesh && dmesh->type == EditorType::Object)
	{
		float yrate = (lastCursorPos.y - cursorPos.y) * -camera.getYOrientation() * distScale * 0.002;
		float xrate = (lastCursorPos.x - cursorPos.x) * -camera.getYOrientation() * distScale * 0.002;
		dmesh->position.x += ((xrate * cameraRight.x) + (yrate * cameraUp.x));
		dmesh->position.y += ((xrate * cameraRight.y) + (yrate * cameraUp.y));
		dmesh->position.z += ((xrate * cameraRight.z) + (yrate * cameraUp.z));
		dmesh->markPositionsDirty();
		lastCursorPos = cursorPos;
	}
}

std::unique_ptr<ICommand> GrabOperator::confirm(Scene& scene)
{
	active = false;

	std::shared_ptr<DMesh> dmesh = scene.getSelectedObj();

	if (dmesh->type == EditorType::Object) {
		MoveObjectCommand cmd{ dmesh, startObjectPosition, dmesh->position };
		clear();
		return std::make_unique<MoveObjectCommand>(cmd);
	}
	else {
		std::vector<glm::vec3> finalPositions{};
		for (size_t i = 0; i < affectedVertexIds.size(); i++) {
			finalPositions.push_back(dmesh->positions.at(affectedVertexIds.at(i)));
		}
		MoveVerticesCommand cmd{ dmesh, affectedVertexIds, startVertexPositions, finalPositions };
		clear();
		return std::make_unique<MoveVerticesCommand>(cmd);
	}
}

void GrabOperator::cancel(Scene& scene)
{
	//todo reset to initial position
	active = false;
}

void GrabOperator::clear()
{
	affectedVertexIds.clear();
	startVertexPositions.clear();
}