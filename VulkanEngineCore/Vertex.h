#pragma once
#include "DLL.h"
#include <Platform.h>

struct alignas(16) PointVertex
{
	vec3  Position;
	float Radius;
	vec4  Color;
};

struct Vertex2d
{
	vec2 Position = vec2(0.0f);
	vec2 UV = vec2(0.0f);

	Vertex2d()
	{
		Position = vec2(0.0f);
		UV = vec2(0.0f);
	}
	Vertex2d(vec2 position, vec2 uv)
	{
		Position = position;
		UV = uv;
	}
};

struct TextVertex2d
{
	vec2 Position = vec2(0.0f);
	vec2 UV = vec2(0.0f);
	vec3 Color = vec3(1.0f);

	TextVertex2d()
	{
		Position = vec2(0.0f);
		UV = vec2(0.0f);
		Color = vec3(1.0f);
	}

	TextVertex2d(vec2 position, vec2 uv, vec3 color)
	{
		Position = position;
		UV = uv;
		Color = color;
	}
};

struct LineVertex2d
{
	vec2 Position = vec2(0.0f);
	vec4 Color = vec4(0.0f);

	LineVertex2d()
	{
		Position = vec2(0.0f);
		Color = vec4(0.0f, 0.0f, 0.0f, 1.0f);
	}

	LineVertex2d(vec2 position, vec4 color)
	{
		Position = position;
		Color = color;
	}
};

struct LineVertex3d
{
	vec3 Position = vec3(0.0f);
	vec4 Color = vec4(0.0f);

	LineVertex3d()
	{
		Position = vec3(0.0f);
		Color = vec4(0.0f, 0.0f, 0.0f, 1.0f);
	}

	LineVertex3d(vec3 position, vec4 color)
	{
		Position = position;
		Color = color;
	}
};

struct SkyboxVertex
{
	vec3 Position = glm::vec3(0.0f);
};

struct NullVertex
{
};