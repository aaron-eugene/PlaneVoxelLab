
///////////////////////////////////////////////////////////////////////////////
// renderer/sky_shader.h
// =====================
//
// Declares procedural sky rendering resources and settings.
//
///////////////////////////////////////////////////////////////////////////////

#pragma once

#include "renderer/shader.h"

#include <glm/ext/matrix_float4x4.hpp>
#include <glm/vec3.hpp>

#include <cstdint>

/***********************************************************
* Sky Shader Types
************************************************************/

struct SkyShader
{
	ShaderProgram program = {};

	uint32_t vertexArray = 0;

	int inverseViewProjectionLocation = -1;

	int horizonColorLocation = -1;
	int middleColorLocation = -1;
	int zenithColorLocation = -1;
};

/***********************************************************
* Sky Render Settings
************************************************************/

struct SkyRenderSettings
{
	glm::vec3 horizonColor =
		glm::vec3(218.0f, 226.0f, 216.0f) / 255.0f;

	glm::vec3 middleColor =
		glm::vec3(163.0f, 197.0f, 216.0f) / 255.0f;

	glm::vec3 zenithColor =
		glm::vec3(102.0f, 143.0f, 184.0f) / 255.0f;
};

/***********************************************************
* Sky Shader Lifecycle
************************************************************/

bool initializeSkyShader(
	SkyShader& shader);

void shutdownSkyShader(
	SkyShader& shader);

/***********************************************************
* Sky Rendering
************************************************************/

void renderSky(
	const SkyShader& shader,
	const SkyRenderSettings& settings,
	const glm::mat4& inverseSkyViewProjection);
