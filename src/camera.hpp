#ifndef GRAPHICS_CAMERA_HPP
#define GRAPHICS_CAMERA_HPP

  
#include <string>
#include <vector>
#include <memory>
#include <glm/glm.hpp>
#include "gl_core_3_3.h"

/*
 *
 * Camera will view the home page, garden, and the flower models. Thus, there
 * will exist three modes:
 * 1. Home Page mode
 * In the home page, the user will have the simple ability to switch between
 * the garden and flower mode. This camera mode is quite simple and views
 * a static page with some buttons. May use textual buttons for simple usage.
 *
 * 2. Garden Mode
 * The user should have the ability to set the seed of the Perlin noise for
 * generating the garden landscape. The user should have the ability to set
 * what flowers to use or not use within the garden landscape.
 *
 *
 * 3. Flower Mode
 * The user should have the ability to manipulate the text for generating the
 * flower model. The user should have the ability to move the camera around the
 * flower. The user should have the ability to save the model to use within the
 * garden.
 *
 */

namespace garden_3d {

struct FlowerData;

enum CameraType {
	FLOWER_VIEW,   // front view
	GARDEN_VIEW,  // orbit around the garden center
	GARDEN_GROUND_VIEW
};

class Camera {
public:
	// Ctor and Dtor:
	Camera(const CameraType cType = GARDEN_VIEW);
	Camera(const glm::vec3 eye, const glm::vec3 center, const glm::vec3 up, const CameraType cType = GARDEN_VIEW);
	~Camera() {}

	// Rotate around the current target; angles are in degrees.
	void orbit(float yaw_degrees, float pitch_degrees);
	void zoom(float scroll_steps);
	void look(float yaw_degrees, float pitch_degrees);
	void walk(float forward_distance, float right_distance);
	void frameFlower(const FlowerData& flower);

	// mouse control using Virtual Trackball method
	void onMouse(int button, int state, int x, int y);
  void onMotion(int x, int y);

	// access methods:
	inline void setWH(const int w, const int h) {  // update width and height
		width = (w > 0) ? w : 1;
		height = (h > 0) ? h : 1;
		updateViewProj();
	}
	inline int getW() { return width; }
	inline int getH() { return height; }
	inline float getFovy() { return fovy; }
	inline glm::vec3 getCoords() { return camCoords; }
	void setCoords(const GLfloat x, const GLfloat y, const GLfloat z) {
		camCoords.x = x;
		camCoords.y = y;
		camCoords.z = z;
		updateViewProj();
	}
	inline glm::mat4 getView() { return view; }
	inline glm::mat4 getProj() { return proj; }

protected:
	// Camera state
	CameraType camType;
	int width = 1, height = 1;	// Width and height of the window
	float fovy = 45.0f;			// Vertical field of view in degrees
	glm::vec3 camCoords;		// Camera coordinates
	glm::vec3 camCenter;		// the position the camera is looking at; used in glm::lookAt()
	glm::vec3 camUp{0.0f, 1.0f, 0.0f};	// up vector; used in glm::lookAt()
	glm::mat4 view, proj;		// view and projection matrices

	GLfloat rotStep = 2.0f;   // rotation step
	GLfloat moveStep = 0.2f;  // moving step

	void updateViewProj();  // update view and projection matrices whenever they change
	glm::mat4 calCameraMat(const glm::vec3 eye, const glm::vec3 center, const glm::vec3 up);  // calculate the camera view matrix
	// computations:
	glm::mat4 rotate(const float degree, const glm::vec3 axis);
	glm::mat4 translate(const glm::vec3 v);
};


};

#endif
