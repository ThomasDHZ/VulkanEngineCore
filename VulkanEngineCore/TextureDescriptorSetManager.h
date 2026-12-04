#pragma once
#include "DLL.h"
#include "Platform.h"

class CORE_DLL_EXPORT TextureDescriptorSetManager
{
private:
	uint32              ActiveCount = 0;
	uint32              Capacity = 0;
	Vector<byte>        IsSlotActive;   // 0 = inactive, 1 = active
	Vector<uint32>      FreeIndices;

	void Resize(uint32 newCapacity);

public:
	TextureDescriptorSetManager();
	~TextureDescriptorSetManager();

	uint32 AllocateTexture();
	void FreeTexture(uint32 index);
};

