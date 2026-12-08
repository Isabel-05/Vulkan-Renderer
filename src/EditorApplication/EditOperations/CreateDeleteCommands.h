#pragma once
#include "ICommand.h"
#include "DMesh.h"
#include "Scene.h"

class CreateObjectCommand : public ICommand
{
public:
	CreateObjectCommand(Scene& scene, DMesh& dmesh);
	void execute();
	void unexecute();

private:
	std::shared_ptr<DMesh> object;
	Scene* scenePtr;
};


class DeleteObjectCommand : public ICommand
{
public:
	DeleteObjectCommand(Scene& scene, DMesh& dmesh);
	void execute();
	void unexecute();

private:
	std::shared_ptr<DMesh> object;
	Scene* scenePtr;
};