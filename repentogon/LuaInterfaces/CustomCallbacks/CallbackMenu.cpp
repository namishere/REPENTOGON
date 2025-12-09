#include "../CustomCallbacks.h"

//#include "../../Patches/MainMenuBlock.h"

//Character menu render Callback(id:1023
//Moved to ASMCallbacks
/*HOOK_METHOD(MenuManager, RenderButtonLayout, () -> void) {
	super();
	const int callbackid = 1023;
	MainMenuInputBlock::_enabled = false;
	if (CallbackState.test(callbackid - 1000)) {
		lua_State* L = g_LuaEngine->_state;
		lua::LuaStackProtector protector(L);
		lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);

		lua::LuaCaller(L).push(callbackid).call(1);
	}
	MainMenuInputBlock::_enabled = true;
	if ((this->_state | (1 << 8)) == this->_state) {
		MainMenuInputBlock::_enabled = false;	//kill off if we are in the game transition
	};
}*/

//Character menu render Callback end

HOOK_STATIC(ModManager, RenderCustomCharacterMenu, (int CharacterId, Vector* RenderPos, ANM2* DefaultSprite) -> void, __stdcall) {
	super(CharacterId, RenderPos, DefaultSprite);
	const int callbackid = 1333;
	if (CallbackState.test(callbackid - 1000)) {
		lua_State* L = g_LuaEngine->_state;
		lua::LuaStackProtector protector(L);

		lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);

		lua::LuaCaller(L).push(callbackid)
			.push(CharacterId)
			.push(CharacterId)
			.pushUserdataValue(*RenderPos, lua::Metatables::VECTOR)
			.push(DefaultSprite, lua::Metatables::SPRITE)
			.call(1);
	}
}

//COMPLETION_MARK_GET 1047
//POST_COMPLETION_MARK_GET 1048 // There are in CompletionTracker.cpp for convenience
//(PRE/POST)_COMPLETION_EVENT (1049/1052) 
HOOK_STATIC(Manager, RecordPlayerCompletion, (int completion) -> void, __stdcall) {
	const int callbackid1 = 1049;
	const int callbackid2 = 1052;
	lua_State* L = g_LuaEngine->_state;
	if (CallbackState.test(callbackid1 - 1000)) {

		lua::LuaStackProtector protector(L);

		lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);

		lua::LuaResults result = lua::LuaCaller(L).push(callbackid1)
			.push(completion)
			.push(completion)
			.call(1);

		if (!result)
		{
			if (lua_isboolean(L, -1)) {
				if (lua_toboolean(L, -1) == false)
					return;
			}
			else if (lua_isinteger(L, -1)) {
				int retCompletion = (int)lua_tointeger(L, -1);
				if (retCompletion >= 0 && retCompletion <= 17)
					completion = retCompletion;
				else
					return;
			}
		}
	}

	super(completion);

	if (CallbackState.test(callbackid2 - 1000)) {
		lua_State* L = g_LuaEngine->_state;
		lua::LuaStackProtector protector(L);

		lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);

		lua::LuaCaller(L).push(callbackid2)
			.push(completion)
			.push(completion)
			.call(1);
	}
}

HOOK_METHOD(LuaCallbackCaller, CallInputAction, (LuaEngine* engine, Entity* entity, int hook, int action) -> LuaCallbackCallerResult) {
	const int repentogonCallbackId = 1464;
	if (!Isaac::IsInGame()) {
		callbackId = repentogonCallbackId;
	}

	return super(engine, entity, hook, action);
}

//MC_POST_SAVESLOT_LOAD (1470)
bool saveslotselected = false;
bool waszero = false;
HOOK_METHOD_PRIORITY(Manager, SetSaveSlot, -9999, (unsigned int slot) -> void) {
	super(slot);
	unsigned int saveslot = 1;
	if (slot > 0) {
		saveslot = slot;
		if (waszero) { saveslotselected = true; }
	}
	else { waszero = true; }

	const int callbackid1 = 1470;
	lua_State* L = g_LuaEngine->_state;
	if (CallbackState.test(callbackid1 - 1000)) {

		lua::LuaStackProtector protector(L);

		lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);

		lua::LuaResults result = lua::LuaCaller(L).push(callbackid1)
			.push(saveslot)
			.push(saveslot)
			.push(saveslotselected)
			.push(slot)
			.call(1);

	}


}