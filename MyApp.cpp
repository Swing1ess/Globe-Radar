#include "MyApp.h"
#include "ObjParser.h"
#include "SDL_GLDebugMessageCallback.h"

#include <imgui.h>
#include "Globe.h"
#include <iostream>
#include <ktx.h>
#include <chrono>
#include <exception>
#include <future>
#include <memory>
#include <vector>
#include <string>
#include "TextureLoader.h"
#include "APIParser.h"

CMyApp::CMyApp() : m_cameraManipulator(m_camera)
{
	if (curl_global_init(CURL_GLOBAL_DEFAULT) != CURLE_OK) {
		std::cerr << "Error during the initialization of curl." << std::endl;
	}
	std::ifstream DataFile("data.json");
	std::string data;
	if (!DataFile) {
		std::cerr << "Error opening data.json for reading." << std::endl;
	}
	std::string dataLine;
	while (std::getline(DataFile, dataLine)) {
		data += dataLine;
	}
	aircraftStates = ParseStatesJson(data);
	DataFile.close();
	std::cout << "Curl initialized successfully." << std::endl;
}

CMyApp::~CMyApp()
{
}

void CMyApp::SetupDebugCallback()
{
	GLint context_flags;
	glGetIntegerv(GL_CONTEXT_FLAGS, &context_flags);
	if (context_flags & GL_CONTEXT_FLAG_DEBUG_BIT) {
		glEnable(GL_DEBUG_OUTPUT);
		glEnable(GL_DEBUG_OUTPUT_SYNCHRONOUS);
		glDebugMessageControl(GL_DONT_CARE, GL_DONT_CARE, GL_DEBUG_SEVERITY_NOTIFICATION, 0, nullptr, GL_FALSE);
		glDebugMessageControl(GL_DONT_CARE, GL_DEBUG_TYPE_DEPRECATED_BEHAVIOR, GL_DONT_CARE, 0, nullptr, GL_FALSE);
		glDebugMessageCallback(SDL_GLDebugMessageCallback, nullptr);
	}
}

void CMyApp::InitShaders()
{
	m_globeProgramID = glCreateProgram();
	AttachShader(m_globeProgramID, GL_VERTEX_SHADER, "Shaders/Globe_Vert_Shader.vert");
	AttachShader(m_globeProgramID, GL_FRAGMENT_SHADER, "Shaders/Globe_Frag_Shader.frag");
	LinkProgram(m_globeProgramID);

	m_aircraftProgramID = glCreateProgram();
	AttachShader(m_aircraftProgramID, GL_VERTEX_SHADER, "Shaders/Aircraft_Vert_Shader.vert");
	AttachShader(m_aircraftProgramID, GL_FRAGMENT_SHADER, "Shaders/Aircraft_Frag_Shader.frag");
	LinkProgram(m_aircraftProgramID);
}

void CMyApp::CleanShaders()
{
	glDeleteProgram(m_globeProgramID);
	glDeleteProgram(m_aircraftProgramID);
	m_globeProgramID = 0;
	m_aircraftProgramID = 0;
}

void CMyApp::InitGeometry()
{
	const std::initializer_list<VertexAttributeDescriptor> vertexAttribList =
	{
		{0, offsetof(Vertex, position), 3, GL_FLOAT},
		{1, offsetof(Vertex, normal), 3, GL_FLOAT},
		{2, offsetof(Vertex, texcoord), 2, GL_FLOAT},
	};

	m_globeGPU = CreateGLObjectFromMesh(BuildSpherifiedCubesphere(m_gridSize), vertexAttribList);

	MeshObject<Vertex> mesh = ObjParser::parse("Assets/airplane.obj");
	m_planeGPU = CreateGLObjectFromMesh(mesh, vertexAttribList);
}

void CMyApp::CleanGeometry()
{
	CleanOGLObject(m_globeGPU);
	CleanOGLObject(m_planeGPU);
}

bool CMyApp::InitTextures()
{
	glCreateSamplers(1, &m_GlobeSamplerID);
	if (m_GlobeSamplerID == 0) {
		std::cerr << "Failed to create globe texture sampler." << std::endl;
		return false;
	}
	glSamplerParameteri(m_GlobeSamplerID, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glSamplerParameteri(m_GlobeSamplerID, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	glSamplerParameteri(m_GlobeSamplerID, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
	glSamplerParameteri(m_GlobeSamplerID, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

	std::vector<TextureData> ImageTextures = {
		{ "Assets/w1.jpg", &m_t1 },
		{ "Assets/w2.jpg", &m_t2 },
		{ "Assets/h1.png", &m_h1 },
		{ "Assets/h2.png", &m_h2 }
	};

	std::vector<TextureData> KTXtextures = {
		{ "Assets/height1.ktx2", &m_h1 },
		{ "Assets/height2.ktx2", &m_h2 },
		{ "Assets/diffuse1.ktx2", &m_t1 },
		{ "Assets/diffuse2.ktx2", &m_t2 },
	};

	//LoadTexture(ImageTextures, TextureLoadType::StandardImage_Parallel);
	LoadTexture(KTXtextures, TextureLoadType::Ktx2_Parallel);

	LoadImageTexture({"Assets/airplane_tex.png", &m_planeTexture});

	return true;
}

using KtxTexturePtr = std::unique_ptr<ktxTexture2, decltype(&ktxTexture2_Destroy)>;

void CMyApp::CleanTextures()
{
	GLuint textureIDs[] = { m_t1, m_t2, m_h1, m_h2, m_planeTexture };
	glDeleteTextures(static_cast<GLsizei>(std::size(textureIDs)), textureIDs);
	m_t1 = m_t2 = m_h1 = m_h2 = 0;

	glDeleteSamplers(1, &m_GlobeSamplerID);
	m_GlobeSamplerID = 0;
}

bool CMyApp::Init()
{
	SetupDebugCallback();

	glClearColor(0.125f, 0.25f, 0.5f, 1.0f);

	InitShaders();
	InitGeometry();
	if (!InitTextures()) {
		CleanShaders();
		CleanGeometry();
		return false;
	}

	glEnable(GL_CULL_FACE);
	glCullFace(GL_BACK);

	glEnable(GL_DEPTH_TEST);

	m_camera.SetView(
		glm::vec3(0.0, 20.0, 20.0),  // eye
		glm::vec3(0.0, 0.0, 0.0),  // at
		glm::vec3(0.0, 1.0, 0.0)); // up

	m_cameraManipulator.SetStateFromCamera();

	return true;
}

void CMyApp::Clean()
{
	CleanShaders();
	CleanGeometry();
	CleanTextures();
}

Ray CMyApp::CalculatePixelRay(glm::vec2 pixel) const
{
	glm::vec4 pickedNDC = glm::vec4(
		2.0f * (pixel.x + 0.5f) / m_windowSize.x - 1.0f,
		1.0f - 2.0f * (pixel.y + 0.5f) / m_windowSize.y, 0.0f,1.0);

	glm::vec4 pickedWorld = glm::inverse(m_camera.GetViewProj()) * pickedNDC;
	pickedWorld /= pickedWorld.w;

	Ray ray;

	ray.origin = m_camera.GetEye();
	ray.direction = glm::vec3(pickedWorld) - ray.origin;
	return ray;
}

void CMyApp::Update(const SUpdateInfo& updateInfo)
{
	m_ElapsedTimeInSec = updateInfo.ElapsedTimeInSec;
	m_deltaTime += updateInfo.DeltaTimeInSec;
	if (m_IsPicking) {
		Ray ray = CalculatePixelRay(glm::vec2(m_PickedPixel.x, m_PickedPixel.y));
		
        m_IsPicking = false;
	}

	m_cameraManipulator.Update(updateInfo.DeltaTimeInSec);

    m_objectWorldTransform = glm::translate( OBJECT_POS );
}

void CMyApp::SetSceneUniforms()
{
	glUniformMatrix4fv(ul("uViewProj"), 1, GL_FALSE, glm::value_ptr(m_camera.GetViewProj()));
	glUniform3fv(ul("uSunDir"), 1, glm::value_ptr(m_SunDir));
	glUniform1i(ul("Lighting"), m_lighting);
}

void CMyApp::DrawObject(OGLObject& obj, const glm::mat4& world)
{
	glUniformMatrix4fv(ul("uWorld"), 1, GL_FALSE, glm::value_ptr(world));
	glUniformMatrix4fv(ul("uWorldInvTransp"), 1, GL_FALSE, glm::value_ptr(glm::transpose(glm::inverse(world))));
	glBindVertexArray(obj.vaoID);
	glDrawElements(GL_TRIANGLES, obj.count, GL_UNSIGNED_INT, nullptr);
}

void CMyApp::RenderGlobe() {
	constexpr GLuint albedo1TextureUnit = 1;
	constexpr GLuint albedo2TextureUnit = 2;
	constexpr GLuint height1TextureUnit = 3;
	constexpr GLuint height2TextureUnit = 4;

	glUseProgram(m_globeProgramID);
	SetSceneUniforms();
	isKTXTexture ? glEnable(GL_FRAMEBUFFER_SRGB) : glDisable(GL_FRAMEBUFFER_SRGB);
	glUniform1i(ul("uAlbedoMap1"), static_cast<GLint>(albedo1TextureUnit));
	glUniform1i(ul("uAlbedoMap2"), static_cast<GLint>(albedo2TextureUnit));
	glUniform1i(ul("uHeightMap1"), static_cast<GLint>(height1TextureUnit));
	glUniform1i(ul("uHeightMap2"), static_cast<GLint>(height2TextureUnit));
	glUniform1f(ul("uBaseRadius"), m_BaseRadius);
	glUniform1f(ul("uHeightScale"), m_HeightScale);
	glBindTextureUnit(albedo1TextureUnit, m_t1);
	glBindTextureUnit(albedo2TextureUnit, m_t2);
	glBindTextureUnit(height1TextureUnit, m_h1);
	glBindTextureUnit(height2TextureUnit, m_h2);
	glBindSampler(albedo1TextureUnit, m_GlobeSamplerID);
	glBindSampler(albedo2TextureUnit, m_GlobeSamplerID);
	glBindSampler(height1TextureUnit, m_GlobeSamplerID);
	glBindSampler(height2TextureUnit, m_GlobeSamplerID);

	DrawObject(m_globeGPU, m_objectWorldTransform * m_globeTransform);
	glDisable(GL_FRAMEBUFFER_SRGB);
	glBindTextureUnit(albedo1TextureUnit, 0);
	glBindTextureUnit(albedo2TextureUnit, 0);
	glBindTextureUnit(height1TextureUnit, 0);
	glBindTextureUnit(height2TextureUnit, 0);

	glBindSampler(albedo1TextureUnit, 0);
	glBindSampler(albedo2TextureUnit, 0);
	glBindSampler(height1TextureUnit, 0);
	glBindSampler(height2TextureUnit, 0);
}

void CMyApp::RenderAircrafts() {
	glUseProgram(m_aircraftProgramID);
	SetSceneUniforms();
	glUniform1i(ul("uAircraftTexture"), 0);

	glUniform1f(ul("uBaseRadius"), m_BaseRadius);
	glUniform1f(ul("uAltScale"), m_PlaneAltScale);
	glUniform1f(ul("uPlaneScale"), m_PlaneScale);
	glUniform1f(ul("uVelocityScale"), m_VelocityScale);
	glUniform1f(ul("uSaturation"), m_Saturation);
	glUniform1f(ul("uLightness"), m_Lightness);

	glBindTextureUnit(0, m_planeTexture);
	glBindSampler(0, m_GlobeSamplerID);

	for (int i = 0; i < std::min(int(aircraftStates.size()), 10000); i++) { 
		const AircraftSample& plane = aircraftStates[i];
		aircraftData[i] = { plane.lat, 180.0f - plane.lon, plane.baroAlt, plane.velocity, plane.track };
	}

	glGenBuffers(1, &m_ssboAircraft);
	glBindBuffer(GL_SHADER_STORAGE_BUFFER, m_ssboAircraft);
	glBufferData(GL_SHADER_STORAGE_BUFFER, sizeof(AircraftData) * aircraftData.size(), aircraftData.data(), GL_DYNAMIC_DRAW);
	glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, m_ssboAircraft);

	glm::mat4 world = m_objectWorldTransform * m_globeTransform;
	glUniformMatrix4fv(ul("uWorld"), 1, GL_FALSE, glm::value_ptr(world));
	glUniformMatrix4fv(ul("uWorldInvTransp"), 1, GL_FALSE, glm::value_ptr(glm::transpose(glm::inverse(world))));
	glBindVertexArray(m_planeGPU.vaoID);
	glDrawElementsInstanced(GL_TRIANGLES, m_planeGPU.count, GL_UNSIGNED_INT, nullptr, static_cast<GLsizei>(aircraftData.size()));
	glDeleteBuffers(1, &m_ssboAircraft);

	glBindTextureUnit(0, 0);
	glBindSampler(0, 0);
}

void CMyApp::Render()
{
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

	m_globeTransform = m_rotate ?
		glm::rotate(float(glm::radians(23.5)), glm::vec3(1, 0, 0)) *
		glm::rotate(float(glm::radians(m_deltaTime)), glm::vec3(0, 1, 0)) :
		glm::rotate(float(m_globeRot.x), glm::vec3(1, 0, 0)) *
		glm::rotate(float(m_globeRot.y), glm::vec3(0, 1, 0)) *
		glm::rotate(float(m_globeRot.z), glm::vec3(0, 0, 1));

	RenderGlobe();

	if (m_renderAircraft) RenderAircrafts();

	glBindVertexArray(0);
	glUseProgram(0);
}

void CMyApp::RenderGUI()
{
	ImGui::Begin("Controls");
	ImGui::SliderInt("Grid Size", &m_gridSize, 1, 500);
	if (ImGui::Button("Rebuild Globe")){
		CleanGeometry();
		InitGeometry();
	}
	ImGui::SliderFloat3("Sun Direction", glm::value_ptr(m_SunDir), -1.0f, 1.0f);
	ImGui::SliderFloat3("Globe Rotation", glm::value_ptr(m_globeRot), -glm::pi<float>(), glm::pi<float>());
	ImGui::SliderFloat("Height Scale", &m_HeightScale, 0.0f, 5.0f);
	ImGui::SliderFloat("Globe Radius", &m_BaseRadius, 1.0f, 20.0f);
	ImGui::SliderFloat("Plane Altitude Scale", &m_PlaneAltScale, 0.5f, 3.0f);
	ImGui::SliderFloat("Plane Scale", &m_PlaneScale, 0.0001f, 0.2f);
	ImGui::SliderFloat("Plane Velocity Scale", &m_VelocityScale, 300.0f, 2500.0f);
	ImGui::SliderFloat("Plane Saturation", &m_Saturation, 0.0f, 1.0f);
	ImGui::SliderFloat("Plane Lightness", &m_Lightness, 0.0f, 1.0f);
	ImGui::Checkbox("Lighting", &m_lighting);
	ImGui::Checkbox("Rotate", &m_rotate);
	ImGui::Checkbox("Render Aircraft", &m_renderAircraft);
	ImGui::Text("OpenSky region:");
	ImGui::RadioButton("Globe", &m_apiUrlSelection, 0);
	ImGui::SameLine();
	ImGui::RadioButton("USA", &m_apiUrlSelection, 1);
	ImGui::SameLine();
	ImGui::RadioButton("Europe", &m_apiUrlSelection, 2);
	if (ImGui::Button("API Request")) {
		const std::string* urls[] = {
			&OpenSkyUrlGlobe,
			&OpenSkyUrlUSA,
			&OpenSkyUrlEurope
		};
		ParseAPIResponse(*urls[m_apiUrlSelection]);
	}
	ImGui::End();
	//ImGui::ShowDemoWindow();
}

// https://wiki.libsdl.org/SDL3/SDL_KeyboardEvent
// https://wiki.libsdl.org/SDL3/SDL_Keysym
// https://wiki.libsdl.org/SDL3/SDL_Keycode
// https://wiki.libsdl.org/SDL3/SDL_Keymod

void CMyApp::KeyboardDown(const SDL_KeyboardEvent& key)
{
	if (!key.repeat)
	{
		if (key.key == SDLK_F5 && key.mod & SDL_KMOD_CTRL)
		{
			CleanShaders();
			InitShaders();
		}
		if (key.key == SDLK_F1)
		{
			GLint polygonModeFrontAndBack[2] = {};
			// https://registry.khronos.org/OpenGL-Refpages/gl4/html/glGet.xhtml
			glGetIntegerv(GL_POLYGON_MODE, polygonModeFrontAndBack);
			GLenum polygonMode = (polygonModeFrontAndBack[0] != GL_FILL ? GL_FILL : GL_LINE);
			// https://registry.khronos.org/OpenGL-Refpages/gl4/html/glPolygonMode.xhtml
			glPolygonMode(GL_FRONT_AND_BACK, polygonMode);
		}

		if (key.key == SDLK_LCTRL || key.key == SDLK_RCTRL)
		{
			m_IsCtrlDown = true;
		}
	}
	m_cameraManipulator.KeyboardDown(key);
}

void CMyApp::KeyboardUp(const SDL_KeyboardEvent& key)
{
	m_cameraManipulator.KeyboardUp(key);
	if (key.key == SDLK_LCTRL || key.key == SDLK_RCTRL)
	{
		m_IsCtrlDown = false;
	}
}

// https://wiki.libsdl.org/SDL3/SDL_MouseMotionEvent

void CMyApp::MouseMove(const SDL_MouseMotionEvent& mouse)
{
	m_cameraManipulator.MouseMove(mouse);
}

// https://wiki.libsdl.org/SDL3/SDL_MouseButtonEvent

void CMyApp::MouseDown(const SDL_MouseButtonEvent& mouse)
{
	if (m_IsCtrlDown)
	{
		m_IsPicking = true;
	}
	m_PickedPixel = { mouse.x, mouse.y };
}

void CMyApp::MouseUp(const SDL_MouseButtonEvent& mouse)
{
}

// https://wiki.libsdl.org/SDL3/SDL_MouseWheelEvent

void CMyApp::MouseWheel(const SDL_MouseWheelEvent& wheel)
{
	m_cameraManipulator.MouseWheel(wheel);
}

void CMyApp::Resize(int _w, int _h)
{
	glViewport(0, 0, _w, _h);
	m_windowSize = glm::uvec2(_w, _h);
	m_camera.SetAspect(static_cast<float>(_w) / _h);
}

// https://wiki.libsdl.org/SDL3/SDL_Event

void CMyApp::OtherEvent(const SDL_Event& ev)
{

}