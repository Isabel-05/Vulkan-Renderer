#include "Camera.h"

constexpr glm::vec3 worldUp{ 0.0f, 1.0f, 0.0f };

void Camera::update()
{
	if (positionOod) {
		glm::vec3 front = getFront();
		position.x = pivot.x + distance * cos(glm::radians(horizontalAngle)) * sin(glm::radians(verticalAngle));
		position.z = pivot.z + (distance)*sin(glm::radians(horizontalAngle)) * sin(glm::radians(verticalAngle));
		position.y = pivot.y + distance * cos(glm::radians(verticalAngle));
		positionOod = false;
	}
}

glm::mat4 Camera::getViewMatrix() const
{
    return glm::lookAt(position, pivot, verticalOrientation);
}

glm::mat4 Camera::getProjectionMatrix(float aspectRatio, float nearPlane, float farPlane) const
{
    return glm::perspective(glm::radians(fov), aspectRatio, nearPlane, farPlane);
}

void Camera::processMouseMovement(float xOffset, float yOffset, float deltaTime)
{
	if (!mousePressed)
		return;

	if (!shiftPressed) {
		horizontalAngle += xOffset * rotateSens;
		verticalAngle += yOffset * rotateSens;

		if (horizontalAngle < 0) {
			horizontalAngle += 360.0f;
		}
		else if (horizontalAngle > 360.0f) {
			horizontalAngle -= 360.0f;
		}

		if (verticalAngle < 0) {
			verticalAngle += 360.0f;
		}
		else if (verticalAngle > 360.0f) {
			verticalAngle -= 360.0f;
		}

		//if the camera flips upside down
		if (verticalAngle > 180.0f) {
			verticalOrientation = glm::vec3(0.0f, -1.0f, 0.0f);
		}
		else {
			verticalOrientation = glm::vec3(0.0f, 1.0f, 0.0f);
		}
	}
	else {
		float yrate = yOffset * deltaTime * 0.5 * getYOrientation() * getDistanceFactor();
		float xrate = xOffset * deltaTime * 0.5 * getYOrientation() * getDistanceFactor();
		glm::vec3 cameraRight = -getRight();
		glm::vec3 cameraUp = getUp();
		pivot.x += ((xrate * cameraRight.x) + (yrate * cameraUp.x));
		pivot.y += ((xrate * cameraRight.y) + (yrate * cameraUp.y));
		pivot.z += ((xrate * cameraRight.z) + (yrate * cameraUp.z));
	}

	positionOod = true;
}

void Camera::processMouseScroll(float yOffset)
{
	//distance based zoom
	distance -= yOffset * zoomSens;
	if (distance < 4.0f)
		distance = 4.0f;
	if (distance > 50.0f)
		distance = 50.0f;

	positionOod = true;
}

glm::vec3 Camera::getFront()
{
	return glm::normalize(pivot - position);
}

glm::vec3 Camera::getRight()
{
	return glm::normalize(glm::cross(getFront(), worldUp));
}

glm::vec3 Camera::getUp()
{
	return glm::normalize(glm::cross(getFront(), getRight()));
}
