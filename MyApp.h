#pragma once

// GLM
#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <glm/gtx/transform.hpp>

#include <string>
#include <utility>
#include <vector>

// GLEW
#include <GL/glew.h>

// SDL
#include <SDL3/SDL.h>
#include <SDL3/SDL_opengl.h>

// Utils
#include "GLUtils.hpp"
#include "Camera.h"
#include "CameraManipulator.h"

struct SUpdateInfo
{
	float ElapsedTimeInSec = 0.0f;
	float DeltaTimeInSec = 0.0f;
};

class CMyApp
{
public:
	CMyApp();
	~CMyApp();

	bool Init();
	void Clean();

	void Update(const SUpdateInfo&);
	void Render();
	void RenderGUI();

	void KeyboardDown(const SDL_KeyboardEvent&);
	void KeyboardUp(const SDL_KeyboardEvent&);
	void MouseMove(const SDL_MouseMotionEvent&);
	void MouseDown(const SDL_MouseButtonEvent&);
	void MouseUp(const SDL_MouseButtonEvent&);
	void MouseWheel(const SDL_MouseWheelEvent&);
	void Resize(int, int);

	void OtherEvent(const SDL_Event&);

protected:
	void SetupDebugCallback();

	float m_ElapsedTimeInSec = 0.0f;
	float m_deltaTime = 0.0f;

	float m_PlaneAltScale = 0.001f;
	float m_BaseRadius = 10.0f;
	float m_HeightScale = 1.0f;
	int m_gridSize = 150;
	glm::vec3 m_SunDir = glm::normalize(glm::vec3(1.0f, 1.0f, 1.0f));

	glm::mat4 m_objectWorldTransform;

	static constexpr glm::vec3 OBJECT_POS = glm::vec3( 0.0f, 0.0f, 0.0f );

	glm::ivec2 m_PickedPixel = glm::ivec2( 0, 0 );
	bool m_IsPicking = false;
	bool m_IsCtrlDown = false;
	bool m_lighting = false;
	bool m_rotate = false;

	glm::uvec2 m_windowSize = glm::uvec2(0, 0);

	Ray CalculatePixelRay(glm::vec2 pickerPos) const;

	void DrawObject(OGLObject& obj, const glm::mat4& world, int renderState = DEFAULT_RENDER_STATE);

	Camera m_camera;
	CameraManipulator m_cameraManipulator;

	GLuint m_programID = 0;

	void InitShaders();
	void CleanShaders();

	void SetCommonUniforms();

	OGLObject m_globeGPU = {};
	OGLObject m_planeGPU = {};

	void InitGeometry();
	void CleanGeometry();

	GLuint m_GlobeSamplerID = 0;

	GLuint m_t1 = 0;
	GLuint m_t2 = 0;
	GLuint m_h1 = 0;
	GLuint m_h2 = 0;
	GLuint m_planeTexture = 10;

	bool InitTextures();
	void CleanTextures();

	static const int DEFAULT_RENDER_STATE = 0;
	static const int RENDER_STATE = DEFAULT_RENDER_STATE;
	static const int GLOBE_RENDER_STATE = 1;
	static const int PLANE_RENDER_STATE = 2;

};