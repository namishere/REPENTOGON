#include "../CustomCallbacks.h"

//MC_POST_PLAYER/ROOM_ADD_EFFECT (1273/1274)
HOOK_METHOD(TemporaryEffects, AddEffect, (TemporaryEffect* effect, bool addCostume, int count) -> void) {
	super(effect, addCostume, count);
	if (!this->_disabled && count != 0 && effect->_item) {
		if (this == &g_Game->_room->_temporaryEffects) {
			const int callbackid = 1274;
			if (CallbackState.test(callbackid - 1000)) {
				lua_State* L = g_LuaEngine->_state;
				lua::LuaStackProtector protector(L);
				lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);
				lua::LuaCaller(L).push(callbackid)
					.push(effect->_item, lua::Metatables::ITEM)
					.push(effect->_item, lua::Metatables::ITEM)
					.call(1);
			}
		}
		else if (this->_player) {
			const int callbackid = 1273;
			if (CallbackState.test(callbackid - 1000)) {
				lua_State* L = g_LuaEngine->_state;
				lua::LuaStackProtector protector(L);
				lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);
				lua::LuaCaller(L).push(callbackid)
					.push(effect->_item, lua::Metatables::ITEM)
					.push(this->_player, lua::Metatables::ENTITY_PLAYER)
					.push(effect->_item, lua::Metatables::ITEM)
					.push(addCostume)
					.push(count)
					.call(1);
			}
		}
	}
}