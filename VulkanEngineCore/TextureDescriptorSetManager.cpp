#include "TextureDescriptorSetManager.h"

TextureDescriptorSetManager::TextureDescriptorSetManager()
{
}

TextureDescriptorSetManager::~TextureDescriptorSetManager()
{
}

uint32 TextureDescriptorSetManager::AllocateTexture()
{
	if (!FreeIndices.empty())
	{
		uint32 index = FreeIndices.back();
		FreeIndices.pop_back();
		IsSlotActive[index] = 1;
		if (index + 1 > ActiveCount) ActiveCount = index + 1;
		return index;
	}
	if (ActiveCount == Capacity) Resize(Capacity == 0 ? 16 : Capacity * 2);

	uint32 index = ActiveCount++;
	IsSlotActive[index] = 1;
	return index;
}

void TextureDescriptorSetManager::FreeTexture(uint32 index)
{
	if (index >= Capacity || !IsSlotActive[index]) return;

	IsSlotActive[index] = 0;
	FreeIndices.push_back(index);
	while (ActiveCount > 0 && !IsSlotActive[ActiveCount - 1]) ActiveCount--;
}

void TextureDescriptorSetManager::Resize(uint32 newCapacity)
{
	if (newCapacity < ActiveCount) throw std::invalid_argument("New capacity can't be less than ActiveCount");

	Capacity = newCapacity;
	IsSlotActive.resize(newCapacity, 0);
}
