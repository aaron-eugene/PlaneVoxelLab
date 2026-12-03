
///////////////////////////////////////////////////////////////////////////////
// assets/shaders/surface.frag
// ===========================
//
// Renders surfaces using interpolated material weights and blended
// terrain atlas textures, with configurable geometric/continuous normals
// and directional lighting.
//
// Supports unlit visualization of normals and legacy vertex colors.
//
///////////////////////////////////////////////////////////////////////////////

#version 450 core

/***********************************************************
* Fragment Inputs
************************************************************/

flat in vec3 flatNormal;
in vec3 smoothNormal;
in vec3 vertexColor;
in vec2 tileUv;
in vec4 materialWeights;
in vec3 coveragePosition;

/***********************************************************
* Uniforms
************************************************************/

uniform sampler2D uTexture;

uniform vec3 uLightDirection;
uniform float uAmbientStrength;
uniform float uDiffuseStrength;

uniform float uNormalBlend;

uniform bool uVisualizeNormals;
uniform bool uVisualizeDebugColors;

uniform int uMaterialBlendMode;

/***********************************************************
* Terrain Atlas Constants
************************************************************/

const float TILE_SIZE_PIXELS = 256.0;
const float TILE_COUNT = 4.0;

const int GRASS_TILE = 0;
const int SAND_TILE = 1;
const int ROCK_TILE = 2;
const int SNOW_TILE = 3;

/***********************************************************
* Material Blend Modes
************************************************************/

const int MATERIAL_BLEND_LINEAR = 0;
const int MATERIAL_BLEND_COVERAGE = 1;

/***********************************************************
* Fragment Output
************************************************************/

layout(location = 0) out vec4 outColor;

/***********************************************************
* Terrain Atlas Helpers
************************************************************/

vec2 getTerrainAtlasUv(
    vec2 localUv,
    int tileIndex)
{
    float atlasWidth =
        TILE_SIZE_PIXELS * TILE_COUNT;

    float tileMinU =
        (float(tileIndex) * TILE_SIZE_PIXELS + 0.5) /
        atlasWidth;

    float tileMaxU =
        (float(tileIndex + 1) * TILE_SIZE_PIXELS - 0.5) /
        atlasWidth;

    float tileMinV =
        0.5 / TILE_SIZE_PIXELS;

    float tileMaxV =
        1.0 - tileMinV;

    vec2 uv = clamp(
        localUv,
        vec2(0.0),
        vec2(1.0));

    return vec2(
        mix(tileMinU, tileMaxU, uv.x),
        mix(tileMinV, tileMaxV, uv.y));
}

vec3 sampleTerrainTile(
    vec2 localUv,
    int tileIndex)
{
    return texture(
        uTexture,
        getTerrainAtlasUv(
            localUv,
            tileIndex)).rgb;
}


/***********************************************************
* Material Coverage Noise
************************************************************/

float hashCoveragePosition(vec3 position)
{
    return fract(
        sin(dot(
            position,
            vec3(127.1, 311.7, 74.7))) *
        43758.5453);
}

float getCoverageValueNoise(vec3 position)
{
    vec3 cell = floor(position);
    vec3 local = fract(position);

    vec3 fade =
        local * local * (3.0 - 2.0 * local);

    float n000 = hashCoveragePosition(cell);
    float n100 = hashCoveragePosition(cell + vec3(1, 0, 0));
    float n010 = hashCoveragePosition(cell + vec3(0, 1, 0));
    float n110 = hashCoveragePosition(cell + vec3(1, 1, 0));

    float n001 = hashCoveragePosition(cell + vec3(0, 0, 1));
    float n101 = hashCoveragePosition(cell + vec3(1, 0, 1));
    float n011 = hashCoveragePosition(cell + vec3(0, 1, 1));
    float n111 = hashCoveragePosition(cell + vec3(1, 1, 1));

    float lower = mix(
        mix(n000, n100, fade.x),
        mix(n010, n110, fade.x),
        fade.y);

    float upper = mix(
        mix(n001, n101, fade.x),
        mix(n011, n111, fade.x),
        fade.y);

    return mix(lower, upper, fade.z);
}

float getMaterialCoverageMask(vec3 position)
{
    float broad =
        getCoverageValueNoise(position * 1.5);

    float detail =
        getCoverageValueNoise(position * 5.0);

    return broad * 0.75 + detail * 0.25;
}

/***********************************************************
* Material Blending
************************************************************/

vec3 getBlendedTerrainColor(
    vec2 localUv,
    vec4 weights)
{
    vec4 normalizedWeights =
        max(weights, vec4(0.0));

    float weightSum =
        dot(
            normalizedWeights,
            vec4(1.0));

    if (weightSum <= 0.0)
    {
        return vec3(1.0, 0.0, 1.0);
    }

    normalizedWeights /= weightSum;

    vec3 color =
        sampleTerrainTile(localUv, GRASS_TILE) *
        normalizedWeights.x;

    color +=
        sampleTerrainTile(localUv, SAND_TILE) *
        normalizedWeights.y;

    color +=
        sampleTerrainTile(localUv, ROCK_TILE) *
        normalizedWeights.z;

    color +=
        sampleTerrainTile(localUv, SNOW_TILE) *
        normalizedWeights.w;

    return color;
}

/***********************************************************
* Material Coverage Blending
************************************************************/

vec3 getCoverageTerrainColor(
    vec2 localUv,
    vec4 weights,
    vec3 position)
{
    vec4 w = max(weights, vec4(0.0));

    float weightSum =
        dot(w, vec4(1.0));

    if (weightSum <= 0.0)
    {
        return vec3(1.0, 0.0, 1.0);
    }

    w /= weightSum;

    float coverage =
        getMaterialCoverageMask(position);

    // Cumulative material-selection thresholds.
    float grassThreshold = w.x;
    float sandThreshold = w.x + w.y;
    float rockThreshold = w.x + w.y + w.z;

    // Antialias each coverage boundary.
    float grassEdge = max(
        fwidth(coverage - grassThreshold),
        0.005);

    float sandEdge = max(
        fwidth(coverage - sandThreshold),
        0.005);

    float rockEdge = max(
        fwidth(coverage - rockThreshold),
        0.005);

    float afterGrass = smoothstep(
        grassThreshold - grassEdge,
        grassThreshold + grassEdge,
        coverage);

    float afterSand = smoothstep(
        sandThreshold - sandEdge,
        sandThreshold + sandEdge,
        coverage);

    float afterRock = smoothstep(
        rockThreshold - rockEdge,
        rockThreshold + rockEdge,
        coverage);

    vec4 coverageWeights = vec4(
        1.0 - afterGrass,
        afterGrass - afterSand,
        afterSand - afterRock,
        afterRock);

    vec3 color =
        sampleTerrainTile(localUv, GRASS_TILE) *
        coverageWeights.x;

    color +=
        sampleTerrainTile(localUv, SAND_TILE) *
        coverageWeights.y;

    color +=
        sampleTerrainTile(localUv, ROCK_TILE) *
        coverageWeights.z;

    color +=
        sampleTerrainTile(localUv, SNOW_TILE) *
        coverageWeights.w;

    return color;
}

/***********************************************************
* Fragment Shader
************************************************************/

void main()
{
    vec3 normal = normalize(
        mix(
            normalize(flatNormal),
            normalize(smoothNormal),
            clamp(uNormalBlend, 0.0, 1.0)));

    if (uVisualizeNormals)
    {
        outColor = vec4(
            normal * 0.5 + 0.5,
            1.0);

        return;
    }

    if (uVisualizeDebugColors)
    {
        outColor = vec4(vertexColor, 1.0);
        return;
    }

    vec3 lightDirection =
        normalize(-uLightDirection);

    float diffuse =
        max(
            dot(normal, lightDirection),
            0.0);

    float lighting =
        clamp(
            uAmbientStrength +
            uDiffuseStrength * diffuse,
            0.0,
            1.0);

    vec3 texelColor;

    if (uMaterialBlendMode == MATERIAL_BLEND_COVERAGE)
    {
        texelColor =
            getCoverageTerrainColor(
                tileUv,
                materialWeights,
                coveragePosition);
    }
    else
    {
        texelColor =
            getBlendedTerrainColor(
                tileUv,
                materialWeights);
    }

    vec3 finalColor =
        texelColor * lighting;

    outColor = vec4(finalColor, 1.0);
}
