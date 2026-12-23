#pragma once
#include <KeyFrame3d.h>

struct Animation3d
{
	float			   AnimationTime = 0.0f;
	float			   TicksPerSecond = 0.0f;
	Vector<KeyFrame3d> BoneKeyFrameList;
};

