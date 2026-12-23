#include "CreateDeleteCommands.h"

CreateObjectCommand::CreateObjectCommand(Scene& scene, DMesh& dmesh)
{
	object = std::make_shared<DMesh>(dmesh);
	scenePtr = &scene;
}

void CreateObjectCommand::execute()
{
	scenePtr->addObj(*object);
}

void CreateObjectCommand::unexecute()
{
	scenePtr->removeObj(object->id);
}

DeleteObjectCommand::DeleteObjectCommand(Scene& scene, DMesh& dmesh)
{
	object = std::make_shared<DMesh>(dmesh);
	scenePtr = &scene;
}

void DeleteObjectCommand::execute()
{
	scenePtr->removeObj(object->id);
	scenePtr->setSelectedObjId(0);
}

void DeleteObjectCommand::unexecute()
{
	scenePtr->addObj(*object);
}
