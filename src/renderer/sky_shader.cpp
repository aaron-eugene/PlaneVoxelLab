
///////////////////////////////////////////////////////////////////////////////
// renderer/sky_shader.cpp
// =======================
//
// Implements procedural sky rendering using a fullscreen triangle.
//
///////////////////////////////////////////////////////////////////////////////

#include "renderer/sky_shader.h"

#include "renderer/shader.h"

#include <glad/glad.h>

#include <glm/gtc/type_ptr.hpp>

#include <cassert>

/***********************************************************
* Sky Shader Asset Paths
************************************************************/

static constexpr const char* SKY_VERTEX_SHADER_PATH =
"assets/shaders/sky.vert";

static constexpr const char* SKY_FRAGMENT_SHADER_PATH =
"assets/shaders/sky.frag";

/***********************************************************
* Sky Shader Lifecycle
************************************************************/

bool initializeSkyShader(
	SkyShader& shader)
{
	assert(shader.program.handle == 0);
	assert(shader.vertexArray == 0);

	ShaderSource source = {};

	if (!loadShaderSource(
		source,
		SKY_VERTEX_SHADER_PATH,
		SKY_FRAGMENT_SHADER_PATH))
	{
		return false;
	}

	const bool created =
		createShaderProgram(
			shader.program,
			source);

	clearShaderSource(source);

	if (!created)
	{
		return false;
	}

	//--------------------------------------------------
	// Retrieve Uniform Locations
	//--------------------------------------------------

	shader.inverseViewProjectionLocation =
		getShaderUniformLocation(
			shader.program,
			"uInverseSkyViewProjection");

	shader.horizonColorLocation =
		getShaderUniformLocation(
			shader.program,
			"uHorizonColor");

	shader.middleColorLocation =
		getShaderUniformLocation(
			shader.program,
			"uMiddleColor");

	shader.zenithColorLocation =
		getShaderUniformLocation(
			shader.program,
			"uZenithColor");

	if (shader.inverseViewProjectionLocation < 0 ||
		shader.horizonColorLocation < 0 ||
		shader.middleColorLocation < 0 ||
		shader.zenithColorLocation < 0)
	{
		shutdownSkyShader(shader);
		return false;
	}

	//--------------------------------------------------
	// Create Fullscreen Triangle VAO
	//--------------------------------------------------

	glCreateVertexArrays(
		1,
		&shader.vertexArray);

	if (shader.vertexArray == 0)
	{
		shutdownSkyShader(shader);
		return false;
	}

	return true;
}

void shutdownSkyShader(
	SkyShader& shader)
{
	if (shader.vertexArray != 0)
	{
		glDeleteVertexArrays(
			1,
			&shader.vertexArray);
	}

	destroyShaderProgram(
		shader.program);

	shader = {};
}

/***********************************************************
* Sky Rendering
************************************************************/

void renderSky(
	const SkyShader& shader,
	const SkyRenderSettings& settings,
	const glm::mat4& inverseSkyViewProjection)
{
	assert(shader.program.handle != 0);
	assert(shader.vertexArray != 0);

	//--------------------------------------------------
	// Preserve OpenGL State
	//--------------------------------------------------

	const GLboolean depthTestEnabled =
		glIsEnabled(GL_DEPTH_TEST);

	const GLboolean blendingEnabled =
		glIsEnabled(GL_BLEND);

	GLboolean depthWriteEnabled = GL_TRUE;

	glGetBooleanv(
		GL_DEPTH_WRITEMASK,
		&depthWriteEnabled);

	//--------------------------------------------------
	// Configure Sky Rendering
	//--------------------------------------------------

	glDisable(GL_DEPTH_TEST);
	glDisable(GL_BLEND);
	glDepthMask(GL_FALSE);

	glUseProgram(
		shader.program.handle);

	glUniformMatrix4fv(
		shader.inverseViewProjectionLocation,
		1,
		GL_FALSE,
		glm::value_ptr(
			inverseSkyViewProjection));

	glUniform3fv(
		shader.horizonColorLocation,
		1,
		glm::value_ptr(
			settings.horizonColor));

	glUniform3fv(
		shader.middleColorLocation,
		1,
		glm::value_ptr(
			settings.middleColor));

	glUniform3fv(
		shader.zenithColorLocation,
		1,
		glm::value_ptr(
			settings.zenithColor));

	//--------------------------------------------------
	// Draw Fullscreen Triangle
	//--------------------------------------------------

	glBindVertexArray(
		shader.vertexArray);

	glDrawArrays(
		GL_TRIANGLES,
		0,
		3);

	glBindVertexArray(0);
	glUseProgram(0);

	//--------------------------------------------------
	// Restore OpenGL State
	//--------------------------------------------------

	glDepthMask(depthWriteEnabled);

	if (depthTestEnabled)
	{
		glEnable(GL_DEPTH_TEST);
	}
	else
	{
		glDisable(GL_DEPTH_TEST);
	}

	if (blendingEnabled)
	{
		glEnable(GL_BLEND);
	}
	else
	{
		glDisable(GL_BLEND);
	}
}
