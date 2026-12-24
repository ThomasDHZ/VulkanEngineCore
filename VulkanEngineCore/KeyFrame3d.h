#pragma once
#include "DLL.h"
#include "Platform.h"
#include <glm/gtc/quaternion.hpp>

struct KeyFramePosition
{
	float KeyFramePositionTime;
	vec3  BonePosition;
};

struct KeyFrameRotation
{
	float		KeyFrameRotationTime;
	Quaternion  BoneRotation;
};

struct KeyFrameScale
{
	float KeyFrameScaleTime;
	vec3  BoneScale;
};

struct KeyFrame3d
{
	uint32					 BoneId = UINT32_MAX;
	String					 BoneName;
	Vector<KeyFramePosition> BonePosition;
	Vector<KeyFrameRotation> BoneRotation;
	Vector<KeyFrameScale>	 BoneScale;
};

