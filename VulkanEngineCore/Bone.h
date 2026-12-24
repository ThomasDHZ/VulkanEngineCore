#pragma once
#include "DLL.h"
#include "Platform.h"

struct Bone
{
	uint32 BoneId = UINT32_MAX;
	String BoneName;
	mat4   OffsetMatrix = mat4(1.0f);
	mat4   FinalTransformMatrix = mat4(1.0f);
};