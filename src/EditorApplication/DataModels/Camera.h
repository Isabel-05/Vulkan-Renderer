#pragma once
#define GLM_FORCE_RADIANS
#define GLM_FORCE_DEPTH_ZERO_TO_ONE
#include <glm/glm.hpp>
#include <glm/mat4x4.hpp>
#include <glm/gtc/matrix_transform.hpp>


class Camera
{
public:

    Camera() = default;
    ~Camera() = default;

    void update();

    glm::mat4 getViewMatrix() const;
    glm::mat4 getProjectionMatrix(float aspectRatio, float nearPlane = 0.1f, float farPlane = 100.0f) const;

    void processMouseMovement(float xOffset, float yOffset, float deltaTime);
    void processMouseScroll(float yOffset);
    
    bool mousePressed = false;
    bool shiftPressed = false;

    float getDistanceFactor() { return distance * 0.314f; }
    float getYOrientation() const { return verticalOrientation.y; }
    glm::vec3 getPosition() const { return position; }
    glm::vec3 getFront();
    glm::vec3 getRight();
    glm::vec3 getUp();

private:
    glm::vec3 pivot{0.0f};
    glm::vec3 position{1.0f};
    float horizontalAngle = 23.0f;
	float verticalAngle = 65.0f;
    float distance = 8.0f;

    glm::vec3 verticalOrientation{ 0.0f, 1.0f, 0.0f };
    float rotateSens = 0.2f;
    float zoomSens = 0.7f;
	float fov = 45.0f;

    bool positionOod = true;
};