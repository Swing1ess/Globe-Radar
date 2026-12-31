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

	float m_PlaneAltScale = 1.0f;
	float m_BaseRadius = 10.0f;
	float m_HeightScale = 1.0f;
	float m_PlaneScale = 0.02f;
	float m_VelocityScale = 500.0f;
	float m_Saturation = 1.0f;
	float m_Lightness = 0.5f;
	int m_gridSize = 150;
	glm::vec3 m_SunDir = glm::normalize(glm::vec3(1.0f, 1.0f, 1.0f));
	glm::mat4 m_objectWorldTransform;

	static constexpr glm::vec3 OBJECT_POS = glm::vec3( 0.0f, 0.0f, 0.0f );

	glm::ivec2 m_PickedPixel = glm::ivec2( 0, 0 );
	bool m_IsPicking = false;
	bool m_IsCtrlDown = false;
	bool m_lighting = false;
	bool m_renderAircraft = true;
	int m_apiUrlSelection = 0;

	glm::uvec2 m_windowSize = glm::uvec2(0, 0);

	Ray CalculatePixelRay(glm::vec2 pickerPos) const;

	void DrawObject(OGLObject& obj, const glm::mat4& world);

	Camera m_camera;
	CameraManipulator m_cameraManipulator;

	GLuint m_globeProgramID = 0;
	GLuint m_aircraftProgramID = 0;

	void InitShaders();
	void CleanShaders();

	void SetSceneUniforms();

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
	GLuint m_ssboAircraft = 0;


	bool InitTextures();
	void CleanTextures();
	void RenderGlobe();
	void RenderAircrafts();
};