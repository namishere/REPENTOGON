#include "CustomCallbacks.h"

std::bitset<500> CallbackState;  // For new REPENTOGON callbacks. I dont think we will add 500 callbacks but lets set it there for now
std::bitset<75> VanillaCallbackState;  // For vanilla callbacks & reimplementations of them.

HOOK_STATIC(Isaac, SetBuiltInCallbackState, (const int callbackid, bool enable)-> void, __cdecl) {
	size_t id = static_cast<size_t>(callbackid);

	if (id < VanillaCallbackState.size())
	{
		VanillaCallbackState.set(id, enable);
		super(id, enable);
		return;
	}

	id = id - 1000;
	if (id < CallbackState.size())
	{
		CallbackState.set(id, enable);
	}
}

// This grew really inflated so things are in separate files now, BYE