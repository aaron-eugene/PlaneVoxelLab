///////////////////////////////////////////////////////////////////////////////
// main.cpp
// ========
//
// Application entry point for the Plane Voxel Lab.
//
// This file owns the platform/application shell:
// - GLFW window creation
// - GLAD initialization
// - ImGui initialization
// - renderer initialization
// - input/camera updates
// - fixed-step simulation timing
// - lab update/render calls
//
///////////////////////////////////////////////////////////////////////////////

#include "app/app_debug_ui.h"
#include "camera/dev_camera.h"
#include "camera/camera_math.h"
#include "input/input.h"
#include "lab/lab.h"
#include "renderer/renderer.h"

#include <glad/glad.h>
#include <glfw/glfw3.h>
#include <glm/mat3x3.hpp>
#include <glm/mat4x4.hpp>
#include <glm/gtc/matrix_inverse.hpp>

#include <imgui/imgui.h>
#include <imgui/backends/imgui_impl_glfw.h>
#include <imgui/backends/imgui_impl_opengl3.h>

#include <cassert>
#include <cstdio>

/***********************************************************
* GPU Preference (Windows)
************************************************************/

#ifdef _WIN32
typedef unsigned long DWORD;
extern "C"
{
	__declspec(dllexport) DWORD NvOptimusEnablement = 0x00000001;
	__declspec(dllexport) int AmdPowerXpressRequestHighPerformance = 1;
}
#endif

/***********************************************************
* Application Constants
************************************************************/

static constexpr int WINDOW_WIDTH = 1600;
static constexpr int WINDOW_HEIGHT = 900;

static constexpr const char* WINDOW_TITLE = "Plane Voxel Lab";
static constexpr const char* GLSL_VERSION = "#version 450";

/***********************************************************
* Application State
************************************************************/

namespace
{
	struct ApplicationState
	{
		GLFWwindow* window = nullptr;

		InputState input = {};
		Renderer renderer = {};
		DevelopmentCamera developmentCamera = {};

		Lab lab = {};

		bool cursorLocked = true;
	};

	struct FrameRenderInfo
	{
		int framebufferWidth = 0;
		int framebufferHeight = 0;

		float aspectRatio = 1.0f;

		bool drawable = false;
	};
}

/***********************************************************
* Application Initialization
************************************************************/

static bool initializeGlfw()
{
	if (!glfwInit())
	{
		std::printf("Failed to initialize GLFW.\n");
		return false;
	}

	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 5);
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

	return true;
}

static GLFWwindow* createApplicationWindow()
{
	GLFWwindow* window = glfwCreateWindow(
		WINDOW_WIDTH,
		WINDOW_HEIGHT,
		WINDOW_TITLE,
		nullptr,
		nullptr);

	if (window == nullptr)
	{
		std::printf("Failed to create GLFW window.\n");
		return nullptr;
	}

	glfwMakeContextCurrent(window);
	glfwSwapInterval(1);

	return window;
}

static bool initializeGlad()
{
	if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
	{
		std::printf("Failed to initialize GLAD.\n");
		return false;
	}

	return true;
}

static bool initializeImGui(GLFWwindow* window)
{
	assert(window != nullptr);

	IMGUI_CHECKVERSION();
	ImGui::CreateContext();

	ImGui::StyleColorsDark();

	if (!ImGui_ImplGlfw_InitForOpenGL(window, true))
	{
		std::printf("Failed to initialize ImGui GLFW backend.\n");
		ImGui::DestroyContext();
		return false;
	}

	if (!ImGui_ImplOpenGL3_Init(GLSL_VERSION))
	{
		std::printf("Failed to initialize ImGui OpenGL backend.\n");
		ImGui_ImplGlfw_Shutdown();
		ImGui::DestroyContext();
		return false;
	}

	return true;
}

static void initializeCamera(DevelopmentCamera& camera)
{
	initializeDevelopmentCamera(camera);
}

/***********************************************************
* Application Shutdown
************************************************************/

static void shutdownImGui()
{
	ImGui_ImplOpenGL3_Shutdown();
	ImGui_ImplGlfw_Shutdown();
	ImGui::DestroyContext();
}

static void shutdownGlfw(GLFWwindow* window)
{
	if (window != nullptr)
	{
		glfwDestroyWindow(window);
	}

	glfwTerminate();
}

/***********************************************************
* Frame Rendering
************************************************************/

static void beginImGuiFrame()
{
	ImGui_ImplOpenGL3_NewFrame();
	ImGui_ImplGlfw_NewFrame();
	ImGui::NewFrame();
}

static FrameRenderInfo beginAppRenderFrame(GLFWwindow* window)
{
	FrameRenderInfo frameRenderInfo = {};

	glfwGetFramebufferSize(
		window,
		&frameRenderInfo.framebufferWidth,
		&frameRenderInfo.framebufferHeight);

	if (frameRenderInfo.framebufferWidth <= 0 ||
		frameRenderInfo.framebufferHeight <= 0)
	{
		frameRenderInfo.drawable = false;
		return frameRenderInfo;
	}

	frameRenderInfo.drawable = true;

	frameRenderInfo.aspectRatio =
		static_cast<float>(frameRenderInfo.framebufferWidth) /
		static_cast<float>(frameRenderInfo.framebufferHeight);

	beginRenderFrame(
		frameRenderInfo.framebufferWidth,
		frameRenderInfo.framebufferHeight);

	return frameRenderInfo;
}

static void endAppRenderFrame(
	GLFWwindow* window,
	const FrameRenderInfo& frameRenderInfo)
{
	if (frameRenderInfo.drawable)
	{
		ImGui::Render();

		ImGui_ImplOpenGL3_RenderDrawData(
			ImGui::GetDrawData());
	}
	else
	{
		ImGui::EndFrame();
	}

	glfwSwapBuffers(window);
}

/***********************************************************
* Frame Timing
************************************************************/

namespace
{
	struct FrameTiming
	{
		double previousTime = 0.0;
		double currentTime = 0.0;
		double totalGameTime = 0.0;

		float frameDeltaTime = 0.0f;
		float simulationAccumulator = 0.0f;
	};

	constexpr float FIXED_SIMULATION_DELTA_TIME = 1.0f / 60.0f;
	constexpr float MAX_FRAME_DELTA_TIME = 0.25f;
}

static void initializeFrameTiming(FrameTiming& timing)
{
	timing.previousTime = glfwGetTime();
	timing.currentTime = timing.previousTime;
	timing.totalGameTime = 0.0;

	timing.frameDeltaTime = 0.0f;
	timing.simulationAccumulator = 0.0f;
}

static void updateFrameTiming(FrameTiming& timing)
{
	timing.currentTime = glfwGetTime();

	timing.frameDeltaTime =
		static_cast<float>(timing.currentTime - timing.previousTime);

	timing.previousTime = timing.currentTime;

	if (timing.frameDeltaTime > MAX_FRAME_DELTA_TIME)
	{
		timing.frameDeltaTime = MAX_FRAME_DELTA_TIME;
	}

	timing.simulationAccumulator += timing.frameDeltaTime;
	timing.totalGameTime += static_cast<double>(timing.frameDeltaTime);
}

/***********************************************************
* Application Input
************************************************************/

static DevelopmentCameraControls getDevelopmentCameraControls(
	const ApplicationState& app)
{
	DevelopmentCameraControls controls = {};

	if (isActionDown(app.input, InputAction::MoveForward))
	{
		controls.localMovement.z += 1.0f;
	}

	if (isActionDown(app.input, InputAction::MoveBackward))
	{
		controls.localMovement.z -= 1.0f;
	}

	if (isActionDown(app.input, InputAction::MoveRight))
	{
		controls.localMovement.x += 1.0f;
	}

	if (isActionDown(app.input, InputAction::MoveLeft))
	{
		controls.localMovement.x -= 1.0f;
	}

	if (isActionDown(app.input, InputAction::MoveUp))
	{
		controls.localMovement.y += 1.0f;
	}

	if (isActionDown(app.input, InputAction::MoveDown))
	{
		controls.localMovement.y -= 1.0f;
	}

	if (isActionDown(app.input, InputAction::SpeedBoost))
	{
		controls.speedBoost = true;
	}

	controls.lookDelta.x = app.input.mouseDeltaX;
	controls.lookDelta.y = app.input.mouseDeltaY;

	return controls;
}

static void setApplicationCursorLocked(
	ApplicationState& app,
	bool isCursorLocked)
{
	assert(app.window != nullptr);

	app.cursorLocked = isCursorLocked;

	glfwSetInputMode(
		app.window,
		GLFW_CURSOR,
		app.cursorLocked ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL);
}

/***********************************************************
* Application Update
************************************************************/

static bool updateFrame(
	ApplicationState& app,
	float deltaTime)
{
	if (isActionDown(
		app.input,
		InputAction::Quit))
	{
		glfwSetWindowShouldClose(
			app.window,
			GLFW_TRUE);

		return true;
	}

	if (wasActionPressed(
		app.input,
		InputAction::ToggleCursorLock))
	{
		setApplicationCursorLocked(
			app,
			!app.cursorLocked);
	}

	DevelopmentCameraControls controls = getDevelopmentCameraControls(app);

	if (app.cursorLocked)
	{
		updateDevelopmentCamera(
			app.developmentCamera,
			controls,
			deltaTime);
	}

	//--------------------------------------------------
	// Lab Update
	//--------------------------------------------------

	if (!updateLab(
		app.lab,
		app.input,
		deltaTime))
	{
		return false;
	}

	//--------------------------------------------------
	// Voxel Targeting
	//--------------------------------------------------

	const glm::vec3 cameraForward =
		calculateCameraForward(
			app.developmentCamera.yawRadians,
			app.developmentCamera.pitchRadians);

	updateLabVoxelSelection(
		app.lab.voxelSelection,
		app.lab.world.surfaceMap,
		app.developmentCamera.position,
		cameraForward);

	//--------------------------------------------------
	// Terrain Editing
	//--------------------------------------------------

	if (app.cursorLocked &&
		wasActionPressed(
			app.input,
			InputAction::ExcavateVoxel))
	{
		excavateLabTargetedVoxel(
			app.lab);
	}

	return true;
}

static void updateSimulation(ApplicationState& app, float fixedDeltaTime)
{
	(void)app;
	(void)fixedDeltaTime;

	// Fixed-step simulation updates will live here if the lab needs them.
}

/***********************************************************
* Application Rendering
************************************************************/

static void renderApp(
	ApplicationState& app,
	float interpolationAlpha,
	const FrameRenderInfo& frameRenderInfo,
	float timeSeconds)
{
	(void)interpolationAlpha;

	//--------------------------------------------------
	// Camera Matrices
	//--------------------------------------------------

	const glm::mat4 view =
		buildDevelopmentCameraViewMatrix(
			app.developmentCamera);

	const glm::mat4 projection =
		buildDevelopmentCameraProjectionMatrix(
			app.developmentCamera,
			frameRenderInfo.aspectRatio);

	const glm::mat4 viewProjection =
		projection * view;

	//--------------------------------------------------
	// Sky View Projection
	//--------------------------------------------------

	const glm::mat4 rotationOnlyView =
		glm::mat4(
			glm::mat3(view));

	const glm::mat4 inverseSkyViewProjection =
		glm::inverse(
			projection * rotationOnlyView);

	//--------------------------------------------------
	// Render Sky
	//--------------------------------------------------

	renderSky(
		app.renderer,
		inverseSkyViewProjection);

	//--------------------------------------------------
	// Update Camera-Dependent Render Settings
	//--------------------------------------------------

	app.lab.standardRenderSettings.viewForward =
		calculateCameraForward(
			app.developmentCamera.yawRadians,
			app.developmentCamera.pitchRadians);

	//--------------------------------------------------
	// Render Lab
	//--------------------------------------------------

	renderLab(
		app.lab,
		app.renderer,
		app.developmentCamera.position.chunk,
		viewProjection,
		timeSeconds);
}

/***********************************************************
* Main Loop
************************************************************/

static bool runGameLoop(ApplicationState& app)
{
	FrameTiming timing = {};
	initializeFrameTiming(timing);

	while (!glfwWindowShouldClose(app.window))
	{
		updateFrameTiming(timing);

		glfwPollEvents();

		updateInput(app.input, app.window);

		if (!updateFrame(
			app,
			timing.frameDeltaTime))
		{
			return false;
		}

		while (timing.simulationAccumulator >= FIXED_SIMULATION_DELTA_TIME)
		{
			updateSimulation(app, FIXED_SIMULATION_DELTA_TIME);

			timing.simulationAccumulator -= FIXED_SIMULATION_DELTA_TIME;
		}

		const float interpolationAlpha =
			timing.simulationAccumulator / FIXED_SIMULATION_DELTA_TIME;

		beginImGuiFrame();

		const FrameRenderInfo frameRenderInfo =
			beginAppRenderFrame(app.window);

		if (frameRenderInfo.drawable)
		{
			renderApp(
				app,
				interpolationAlpha,
				frameRenderInfo,
				static_cast<float>(
					timing.totalGameTime));

			renderAppDebugUi(
				app.lab,
				app.developmentCamera);
		}

		endAppRenderFrame(
			app.window,
			frameRenderInfo);
	}

	return true;
}

/***********************************************************
* Main
************************************************************/

int main()
{
	ApplicationState app = {};

	if (!initializeGlfw())
	{
		return -1;
	}

	app.window = createApplicationWindow();
	if (app.window == nullptr)
	{
		shutdownGlfw(app.window);
		return -1;
	}

	initializeInput(app.input, app.window);

	setApplicationCursorLocked(app, true);

	if (!initializeGlad())
	{
		shutdownGlfw(app.window);
		return -1;
	}

	if (!initializeRenderer(app.renderer))
	{
		shutdownGlfw(app.window);
		return -1;
	}

	initializeCamera(app.developmentCamera);

	if (!initializeLab(app.lab))
	{
		shutdownRenderer(app.renderer);
		shutdownGlfw(app.window);
		return -1;
	}

	if (!initializeImGui(app.window))
	{
		shutdownLab(app.lab);
		shutdownRenderer(app.renderer);
		shutdownGlfw(app.window);
		return -1;
	}

	const bool gameLoopSucceeded =
		runGameLoop(app);

	shutdownLab(app.lab);
	shutdownImGui();
	shutdownRenderer(app.renderer);
	shutdownGlfw(app.window);

	return gameLoopSucceeded ? 0 : -1;
}
