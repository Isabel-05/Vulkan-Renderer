#pragma once
#include <glm/glm.hpp>
#include <memory>

class Scene;
class Camera;
class ICommand;

class IOperator
{
public:
    virtual ~IOperator() = default;

    virtual void begin(Scene& scene, Camera& camera, glm::vec2 cursorPos) = 0;
    virtual void update(Scene& scene, Camera& camera, glm::vec2 cursorPos, float deltaTime) = 0;
    virtual std::unique_ptr<ICommand> confirm(Scene& scene) = 0;
    virtual void cancel(Scene& scene) = 0;

    virtual bool isActive() const = 0;
};
