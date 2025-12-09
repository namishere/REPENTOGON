#include "../CustomCallbacks.h"

//MC_PRE/POST_MINIMAP_UPDATE (1477/1478)
HOOK_METHOD(Minimap, Update, () -> void) {
	const int precallbackid = 1477;
	if (CallbackState.test(precallbackid - 1000)) {
		lua_State* L = g_LuaEngine->_state;
		lua::LuaStackProtector protector(L);
		lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);
		lua::LuaCaller(L).push(precallbackid).call(1);
	}

	super();

	const int postcallbackid = 1478;
	if (CallbackState.test(postcallbackid - 1000)) {
		lua_State* L = g_LuaEngine->_state;
		lua::LuaStackProtector protector(L);
		lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);
		lua::LuaCaller(L).push(postcallbackid).call(1);
	}
}

//MC_PRE/POST_MINIMAP_RENDER (1479/1480)
HOOK_METHOD(Minimap, Render, () -> void) {
	const int precallbackid = 1479;
	if (CallbackState.test(precallbackid - 1000)) {
		lua_State* L = g_LuaEngine->_state;
		lua::LuaStackProtector protector(L);
		lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);
		lua::LuaCaller(L).push(precallbackid).call(1);
	}

	super();

	const int postcallbackid = 1480;
	if (CallbackState.test(postcallbackid - 1000)) {
		lua_State* L = g_LuaEngine->_state;
		lua::LuaStackProtector protector(L);
		lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);
		lua::LuaCaller(L).push(postcallbackid).call(1);
	}
}