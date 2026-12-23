#pragma once
#include "DLL.h"
#include "Platform.h"
#include <glm/gtc/quaternion.hpp>

struct KeyFrame3d
{
	uint32				BoneId = UINT32_MAX;
	String				BoneName;
	Vector<vec3>		BonePosition;
	Vector<Quaternion>  BoneRotation;
	Vector<vec3>		BoneScale;
};

