#include "../CustomCallbacks.h"

//PRE_FORCE_ADD_PILL_EFFECT (1128), temporarily disabled
HOOK_METHOD(ItemPool, ForceAddPillEffect, (int32_t ID)->int) {
	int ret = -1;
	int callbackid = 1128;
	// if (CallbackState.test(callbackid - 1000)) {
	// 	lua_State* L = g_LuaEngine->_state;
	// 	lua::LuaStackProtector protector(L);

	// 	lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);

	// 	lua::LuaResults result = lua::LuaCaller(L).push(callbackid)
	// 		.pushnil()
	// 		.push(ID)
	// 		.call(1);

	// 	if (!result) {
	// 		if (lua_isinteger(L, -1)) {
	// 			ret = (int)lua_tointeger(L, -1);
	// 		};
	// 	}
	// };

	if (ret == -1) {
		ret = super(ID);
	};

	//POST_FORCE_PILL_EFFECT (1129)
	callbackid = 1129;
	if (CallbackState.test(callbackid - 1000)) {
		lua_State* L = g_LuaEngine->_state;
		lua::LuaStackProtector protector(L);

		lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);

		lua::LuaResults result = lua::LuaCaller(L).push(callbackid)
			.pushnil()
			.push(ID)
			.push(ret)
			.call(1);
	};

	return ret;
};

//GET_PILL_EFFECT reimplementation (id: 65)
HOOK_METHOD(ItemPool, GetPillEffect, (unsigned int pillColor, Entity_Player* player) -> int) {
	int selectedPillEffect = super(pillColor, player);
	const int callbackid = 65;
	if (VanillaCallbackState.test(callbackid)) {
		lua_State* L = g_LuaEngine->_state;
		lua::LuaStackProtector protector(L);

		lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);

		lua::LuaResults result = lua::LuaCaller(L).push(callbackid)
			.push(selectedPillEffect)
			.push(selectedPillEffect)
			.push(pillColor & PILL_COLOR_MASK)
			.push(player, lua::Metatables::ENTITY_PLAYER)
			.call(1);

		if (!result) {
			if (lua_isinteger(L, -1)) {
				const int resultEffect = (int)lua_tointeger(L, -1);
				if (resultEffect != -1) {
					selectedPillEffect = resultEffect;
				}
			}
		}
	}
	return selectedPillEffect;
}

//nuke GET_PILL_EFFECT original implementation
HOOK_STATIC(LuaEngine, GetPillEffect, (int pillEffect, int pillColor) -> int, __stdcall) { return -1; }