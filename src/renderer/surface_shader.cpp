///////////////////////////////////////////////////////////////////////////////
// renderer/surface_shader.cpp
// ===========================
//
// Implements textured surface rendering with configurable geometric and
// continuous normal blending, directional lighting, and debug visualization.
//
///////////////////////////////////////////////////////////////////////////////

#include "renderer/surface_shader.h"

#include "renderer/gpu_mesh.h"
#include "renderer/standard_render_settings.h"
#include "renderer/texture_2d.h"
#include "spatial/spatial_constants.h"

#include <glad/glad.h>

#include <glm/geometric.hpp>
#include <glm/ext/matrix_float4x4.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <cassert>

/***********************************************************
* Surface Shader Lifecycle
************************************************************/

bool initializeSurfaceShader(
	SurfaceShader& shader)
{
	assert(shader.program.handle == 0);

	ShaderSource source = {};

	if (!loadShaderSource(
		source,
		"assets/shaders/surface.vert",
		"assets/shaders/surface.frag"))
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

	shader.modelLocation =
		getShaderUniformLocation(
			shader.program,
			"uModel");

	shader.viewProjectionLocation =
		getShaderUniformLocation(
			shader.program,
			"uViewProjection");

	shader.textureLocation =
		getShaderUniformLocation(
			shader.program,
			"uTexture");

	shader.lightDirectionLocation =
		getShaderUniformLocation(
			shader.program,
			"uLightDirection");

	shader.ambientColorLocation =
		getShaderUniformLocation(
			shader.program,
			"uAmbientColor");

	shader.lightColorLocation =
		getShaderUniformLocation(
			shader.program,
			"uLightColor");

	shader.ambientStrengthLocation =
		getShaderUniformLocation(
			shader.program,
			"uAmbientStrength");

	shader.diffuseStrengthLocation =
		getShaderUniformLocation(
			shader.program,
			"uDiffuseStrength");

	shader.normalBlendLocation =
		getShaderUniformLocation(
			shader.program,
			"uNormalBlend");

	shader.visualizeNormalsLocation =
		getShaderUniformLocation(
			shader.program,
			"uVisualizeNormals");

	shader.visualizeDebugColorsLocation =
		getShaderUniformLocation(
			shader.program,
			"uVisualizeDebugColors");

	shader.voxelSizeLocation =
		getShaderUniformLocation(
			shader.program,
			"uVoxelSizeMeters");

	shader.voxelBevelWidthLocation =
		getShaderUniformLocation(
			shader.program,
			"uVoxelBevelWidth");

	shader.voxelBevelStrengthLocation =
		getShaderUniformLocation(
			shader.program,
			"uVoxelBevelStrength");

	shader.viewForwardLocation =
		getShaderUniformLocation(
			shader.program,
			"uViewForward");
	
	if (shader.modelLocation < 0 ||
		shader.viewProjectionLocation < 0 ||
		shader.textureLocation < 0 ||
		shader.lightDirectionLocation < 0 ||
		shader.ambientColorLocation < 0 ||
		shader.lightColorLocation < 0 ||
		shader.ambientStrengthLocation < 0 ||
		shader.diffuseStrengthLocation < 0 ||
		shader.normalBlendLocation < 0 ||
		shader.visualizeNormalsLocation < 0 ||
		shader.visualizeDebugColorsLocation < 0 ||
		shader.voxelSizeLocation < 0 ||
		shader.voxelBevelWidthLocation < 0 ||
		shader.voxelBevelStrengthLocation < 0 ||
		shader.viewForwardLocation < 0)
	{
		shutdownSurfaceShader(
			shader);

		return false;
	}
	
	return true;
}

void shutdownSurfaceShader(
	SurfaceShader& shader)
{
	destroyShaderProgram(
		shader.program);

	shader = {};
}

/***********************************************************
* Surface Rendering
************************************************************/

void renderSurfaceMesh(
	const SurfaceShader& shader,
	const GpuMesh& mesh,
	const SurfaceRenderSettings& surfaceSettings,
	const StandardRenderSettings& renderSettings,
	const Texture2D& texture,
	const glm::mat4& model,
	const glm::mat4& viewProjection)
{
	assert(shader.program.handle != 0);

	assert(mesh.vertexArray != 0);
	assert(mesh.indexCount > 0);
	assert(mesh.primitiveType == GpuPrimitiveType::Triangles);

	assert(texture.handle != 0);

	assert(renderSettings.ambientStrength >= 0.0f);
	assert(renderSettings.diffuseStrength >= 0.0f);

	assert(surfaceSettings.normalBlend >= 0.0f);
	assert(surfaceSettings.normalBlend <= 1.0f);

	assert(surfaceSettings.voxelBevelWidth > 0.0f);
	assert(surfaceSettings.voxelBevelWidth <= 0.5f);

	assert(surfaceSettings.voxelBevelStrength >= 0.0f);
	assert(surfaceSettings.voxelBevelStrength <= 1.0f);

	assert(
		glm::dot(
			renderSettings.viewForward,
			renderSettings.viewForward) > 0.000001f);

	constexpr GLuint textureUnit = 0;

	glUseProgram(
		shader.program.handle);

	glUniformMatrix4fv(
		shader.modelLocation,
		1,
		GL_FALSE,
		glm::value_ptr(model));

	glUniformMatrix4fv(
		shader.viewProjectionLocation,
		1,
		GL_FALSE,
		glm::value_ptr(viewProjection));

	glUniform3fv(
		shader.lightDirectionLocation,
		1,
		glm::value_ptr(
			renderSettings.lightDirection));
	
	glUniform3fv(
		shader.viewForwardLocation,
		1,
		glm::value_ptr(
			renderSettings.viewForward));

	glUniform3fv(
		shader.ambientColorLocation,
		1,
		glm::value_ptr(
			renderSettings.ambientColor));

	glUniform3fv(
		shader.lightColorLocation,
		1,
		glm::value_ptr(
			renderSettings.lightColor));

	glUniform1f(
		shader.ambientStrengthLocation,
		renderSettings.ambientStrength);

	glUniform1f(
		shader.diffuseStrengthLocation,
		renderSettings.diffuseStrength);

	glUniform1f(
		shader.normalBlendLocation,
		surfaceSettings.normalBlend);

	glUniform1i(
		shader.visualizeNormalsLocation,
		surfaceSettings.visualizeNormals ? 1 : 0);

	glUniform1i(
		shader.visualizeDebugColorsLocation,
		surfaceSettings.visualizeDebugColors ? 1 : 0);

	glUniform1f(
		shader.voxelBevelWidthLocation,
		surfaceSettings.voxelBevelWidth);

	glUniform1f(
		shader.voxelBevelStrengthLocation,
		surfaceSettings.voxelBevelStrength);

	glUniform1f(
		shader.voxelSizeLocation,
		VOXEL_SIZE_METERS);

	glBindTextureUnit(
		textureUnit,
		texture.handle);

	glUniform1i(
		shader.textureLocation,
		static_cast<GLint>(
			textureUnit));

	glBindVertexArray(
		mesh.vertexArray);

	glDrawElements(
		GL_TRIANGLES,
		mesh.indexCount,
		GL_UNSIGNED_INT,
		nullptr);

	glBindVertexArray(0);

	glBindTextureUnit(
		textureUnit,
		0);

	glUseProgram(0);
}
