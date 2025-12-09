#pragma once

#include <lua.hpp>

#include "IsaacRepentance.h"
#include "LuaCore.h"
#include "HookSystem.h"

//Callback tracking for optimizations
extern std::bitset<500> CallbackState;
extern std::bitset<75> VanillaCallbackState;