#include "../CustomCallbacks.h"

//HUD_UPDATE (id: 1020)

HOOK_METHOD(HUD, Update, () -> void) {
	const int callbackid = 1020;
	if (CallbackState.test(callbackid - 1000)) {
		lua_State* L = g_LuaEngine->_state;
		lua::LuaStackProtector protector(L);

		lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);

		lua::LuaCaller(L).push(callbackid).call(1);
	}
	super();
}

//HUD_UPDATE callback end

//HUD_POST_UPDATE (id: 1021)

HOOK_METHOD(HUD, PostUpdate, () -> void) {
	const int callbackid = 1021;
	if (CallbackState.test(callbackid - 1000)) {
		lua_State* L = g_LuaEngine->_state;
		lua::LuaStackProtector protector(L);

		lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);

		lua::LuaCaller(L).push(callbackid).call(1);
	}
	super();
}

//HUD_POST_UPDATE callback end

//HUD_RENDER (1022) and POST_HUD_RENDER (1024)

HOOK_METHOD(HUD, Render, () -> void) {
	const int precallbackid = 1022;
	if (CallbackState.test(precallbackid - 1000)) {
		lua_State* L = g_LuaEngine->_state;
		lua::LuaStackProtector protector(L);
		lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);
		lua::LuaCaller(L).push(precallbackid).call(1);
	}

	super();

	const int postcallbackid = 1024;
	if (CallbackState.test(postcallbackid - 1000)) {
		lua_State* L = g_LuaEngine->_state;
		lua::LuaStackProtector protector(L);
		lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);
		lua::LuaCaller(L).push(postcallbackid).call(1);
	}
}

//(POST_)HUD_RENDER callbacks end

// PRE/POST_RENDER_ACTIVE_ITEM moved to ASMCallbacks

//PRE/POST_PLAYERHUD_RENDER_HEARTS (1118/1091)
HOOK_METHOD(PlayerHUD, RenderHearts, (Vector* unk, ANM2* sprite, int playerHudLayout, float scale, Vector pos) -> void) {
	lua_State* L = g_LuaEngine->_state;

	Vector posToSend = pos;

	// Fix the render position sent to the callback for the compact esau layout.
	if (this->_playerHudIndex > 3 && playerHudLayout == 3) {
		posToSend.y += 34;
	}

	const int callbackid1 = 1118;
	if (CallbackState.test(callbackid1 - 1000)) {
		lua::LuaStackProtector protector(L);

		lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);

		lua::LuaResults result = lua::LuaCaller(L).push(callbackid1)
			.pushnil()
			.push(unk, lua::Metatables::VECTOR)
			.push(sprite, lua::Metatables::SPRITE)
			.pushUserdataValue(posToSend, lua::Metatables::VECTOR)
			.push(scale)
			.push(_player, lua::Metatables::ENTITY_PLAYER)
			.call(1);

		if (!result) {
			if (lua_isboolean(L, -1)) {
				if (lua_toboolean(L, -1)) {
					return;
				}
			}
		}
	}
	super(unk, sprite, playerHudLayout, scale, pos);

	const int callbackid2 = 1091;
	if (CallbackState.test(callbackid2 - 1000)) {
		lua::LuaStackProtector protector(L);

		lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);

		lua::LuaCaller(L).push(callbackid2)
			.pushnil()
			.push(unk, lua::Metatables::VECTOR)
			.push(sprite, lua::Metatables::SPRITE)
			.pushUserdataValue(posToSend, lua::Metatables::VECTOR)
			.push(scale)
			.push(_player, lua::Metatables::ENTITY_PLAYER)
			.call(1);
	}
}

// MC_PRE_FORTUNE_DISPLAY (1483)
HOOK_METHOD(HUD, ShowFortuneText, (int** param_1) -> void) {
	const int callbackId = 1483;
	if (CallbackState.test(callbackId - 1000)) {
		lua_State* L = g_LuaEngine->_state;
		lua::LuaStackProtector protector(L);

		lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);

		lua::LuaResults result = lua::LuaCaller(L).push(callbackId)
			.pushnil()
			.call(1);

		if (!result) {
			if (lua_isboolean(L, -1)) {
				if (!lua_toboolean(L, -1)) {
					return;
				}
			}
		}
	}

	super(param_1);
}