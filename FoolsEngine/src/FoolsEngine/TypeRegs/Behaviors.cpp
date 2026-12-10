#include "Behaviors.h"

namespace fe::TypeRegs
{
	DynamicArena<Behaviors::Item> Behaviors::sItems;

	void Behaviors::Init()
	{
		sItems.Init();
	}

	void Behaviors::RegisterBehaviors()
	{
	}

	const Behaviors::Item* Behaviors::GetItemFromName(String name)
	{
		for (auto& item : sItems)
		{
			if (CompareStringsEqual(item.Name, name))
			{
				return &item;
			}
		}

		FE_CORE_ASSERT(false, "Behavior not found in registry");

		return nullptr;
	}
}