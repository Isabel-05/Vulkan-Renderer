#include "Scene.h"

void Scene::addObj(DMesh& dmesh)
{
	objList.push_back(std::make_shared<DMesh>(dmesh));
	isDirty = true;
}

void Scene::removeObj(uint32_t index)
{
	for (int i=0; i<objList.size(); i++)
	{
		if (objList[i]->id == index)
		{
			objList.erase(objList.begin() + i);
		}
	}

	isDirty = true;
}

uint32_t Scene::getSelectedObjId()
{
	return selectedObjId;
}

void Scene::setSelectedObjId(uint32_t value)
{
	selectedObjId = value;
}

std::shared_ptr<DMesh> Scene::getSelectedObj()
{
	for (int i = 0; i < objList.size(); i++)
	{
		if (objList[i]->id == selectedObjId)
		{
			return objList[i];
		}
	}
	return nullptr;
}

uint32_t Scene::getNextObjectId()
{
	uint32_t newId = 1;
	for (auto& obj : objList)
	{
		if (obj->id >= newId) newId = obj->id + 1;
	}
	return newId;
}

void Scene::updateSelection(uint32_t id)
{
	std::shared_ptr<DMesh> selectedObj = getSelectedObj();
	EditorType type = selectedObj ? selectedObj->type : EditorType::Object;

	if (id != 0)
	{
		switch (type)
		{
		case EditorType::Object:
			setSelectedObjId(id);
			break;
		case EditorType::Edit:
			std::shared_ptr<DMesh> selectedObj = getSelectedObj();
			selectedObj->clearSelection();
			selectedObj->vertSelected[id - 1] = 1;
			selectedObj->markSelectionDirty();
		}
	}
	else
	{
		switch (type)
		{
		case EditorType::Object:
			setSelectedObjId(0);
			break;
		case EditorType::Edit:
			std::shared_ptr<DMesh> selectedObj = getSelectedObj();
			selectedObj->clearSelection();
			selectedObj->markSelectionDirty();
		}
	}
}
