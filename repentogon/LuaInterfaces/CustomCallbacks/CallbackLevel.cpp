#include "../CustomCallbacks.h"

#include "../Level.h"
#include "../../ImGuiFeatures/LogViewer.h"

//PRE_LEVEL_INIT Callback (id: 1060 enum pending)
HOOK_METHOD(Level, Init, (bool unk) -> void) {
	levelASM.ForceSpecialQuest = 0;

	const int callbackid = 1060;
	if (CallbackState.test(callbackid - 1000)) {
		lua_State* L = g_LuaEngine->_state;
		lua::LuaStackProtector protector(L);

		lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);

		lua::LuaResults result = lua::LuaCaller(L).push(callbackid)
			.call(1);
	}
	super(unk);
}

//PRE_CHANGE_ROOM (id :1061)
HOOK_METHOD(Level, ChangeRoom, (int roomId, int dimension) -> void) {
	const int callbackid = 1061;
	if (!CallbackState.test(callbackid - 1000)) { return super(roomId, dimension); }
	lua_State* L = g_LuaEngine->_state;

	lua::LuaStackProtector protector(L);
	lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);

	lua::LuaResults result = lua::LuaCaller(L).push(callbackid)
		.pushnil()
		.push(roomId)
		.push(dimension)
		.call(1);

	if (!result) {
		if (lua_istable(L, -1)) {
			if (lua_rawlen(L, -1) == 2) {
				const int changedRoomId = lua::callbacks::ToInteger(L, 1);
				const int changedDimension = lua::callbacks::ToInteger(L, 2);

				RoomDescriptor* roomDesc = GetRoomByIdx(changedRoomId, changedDimension);

				if (!roomDesc || !roomDesc->Data) {
					logViewer.AddLog(LogViewer::Game, "MC_PRE_CHANGE_ROOM: Tried to switch to room with Idx %d and dimension %d, but it doesn't exist\n", changedRoomId, changedDimension);
					super(roomId, dimension);
				}
				else {
					g_Game->_leaveDoor = -1;
					super(changedRoomId, changedDimension);
				}

			}
		}
		else {
			super(roomId, dimension);
		}
	}
}

// PRE_LEVEL_SELECT (1104)
HOOK_METHOD(Level, SetStage, (int levelType, int stageType) -> void) {
	// logViewer.AddLog("[REPENTOGON]", "Level::SetStage: stageid: %d, alt: %d\n", levelType, stageType);
	const int callbackId = 1104;
	if (CallbackState.test(callbackId - 1000)) {
		lua_State* L = g_LuaEngine->_state;
		int startTop = lua_gettop(L);
		lua::LuaStackProtector protector(L);
		lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);

		lua::LuaResults results = lua::LuaCaller(L).push(callbackId)
			.pushnil()
			.push(levelType)
			.push(stageType)
			.call(LUA_MULTRET);

		int resTop = lua_gettop(L);
		if (startTop == resTop) {
			super(levelType, stageType);
			return;
		}
		else {
			if (resTop == startTop + 1) {
				if (lua_istable(L, -1)) {
					lua_len(L, -1);
					int len = (int)lua_tointeger(L, -1);
					lua_pop(L, 1);

					if (len != 2) {
						logViewer.AddLog(LogViewer::Game, "MC_PRE_LEVEL_SELECT: Invalid return value, table contains %d elements, expected 2\n", len);
						goto error;
					}

					lua_rawgeti(L, -1, 1);
					int level = (int)lua_tointeger(L, -1);
					lua_pop(L, 1);
					if (g_Game->IsGreedMode()) {
						if (level < 1 || level > 7) {
							logViewer.AddLog(LogViewer::Game, "MC_PRE_LEVEL_SELECT: Invalid level stage, received %d, should be in range [1; 7] (detected greed(ier) mode)\n", level);
							goto error;
						}
					}
					else {
						if (level < 1 || level > 14) {
							logViewer.AddLog(LogViewer::Game, "MC_PRE_LEVEL_SELECT: Invalid level stage, received %d, should be in range [1; 14] (detected normal/hard mode)\n", level);
							goto error;
						}
					}

					lua_rawgeti(L, -1, 2);
					int type = (int)lua_tointeger(L, -1);
					lua_pop(L, 1);
					if (type < 0 || type == 3 || type > 5) {
						logViewer.AddLog(LogViewer::Game, "MC_PRE_LEVEL_SELECT: Invalid stage type, received value %d, expected 0, 1, 2, 4 or 5\n", type);
						goto error;
					}

					super(level, type);
					return;
				}
			}
			else {
				logViewer.AddLog(LogViewer::Game, "MC_PRE_LEVEL_SELECT: Invalid number of return values, got %d, expected 1\n", resTop - startTop);
				goto error;
			}
		}

	error:
		super(levelType, stageType);
	}
	else {
		super(levelType, stageType);
	}
}

//MC_PRE_BOSS_SELECT (1280)
HOOK_METHOD(BossPool, GetBossId, (int leveltype, int levelvariant, RNG* unusedRNG) -> int) {
	int bossId = super(leveltype, levelvariant, unusedRNG);

	const int callbackid = 1280;
	const auto stageId = RoomConfig::GetStageID(leveltype, levelvariant, -1);

	if (CallbackState.test(callbackid - 1000)) {
		lua_State* L = g_LuaEngine->_state;
		lua::LuaStackProtector protector(L);

		lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);

		lua::LuaResults result = lua::LuaCaller(L).push(callbackid)
			.push(bossId)
			.push(bossId)
			.push(&_pool[stageId], lua::metatables::BossPoolMT)
			.push(leveltype)
			.push(levelvariant)
			.call(1);

		if (!result) {
			if (lua_isinteger(L, -1)) {
				bossId = (int)lua_tointeger(L, -1);
			}
		}
	}
	return bossId;
}

//PRE_GET_RANDOM_ROOM_INDEX (1290)
HOOK_METHOD(Level, GetRandomRoomIndex, (bool IAmErrorRoom, unsigned int Seed) -> int) {
	int ret = super(IAmErrorRoom, Seed);

	const int callbackid = 1290;
	if (CallbackState.test(callbackid - 1000)) {
		lua_State* L = g_LuaEngine->_state;
		lua::LuaStackProtector protector(L);

		lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);

		lua::LuaResults result = lua::LuaCaller(L).push(callbackid)
			.pushnil()
			.push(ret)
			.push(IAmErrorRoom)
			.push(Seed)
			.call(1);

		if (!result) {
			if (lua_isinteger(L, -1)) {
				return (int)lua_tointeger(L, -1);
			}
		}
	}
	return ret;
}

// POST_SWAP_ROOMS (1306)
HOOK_METHOD(Level, swap_rooms, (int leftIdx, int rightIdx) -> void)
{
	super(leftIdx, rightIdx);

	constexpr int callbackId = 1306;
	if (!CallbackState.test(callbackId - 1000)) {
		return;
	}

	lua_State* L = g_LuaEngine->_state;
	lua::LuaStackProtector protector(L);

	lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);

	auto* left = this->GetRoomByIdx(leftIdx, DIMENSION_CURRENT);
	auto* right = this->GetRoomByIdx(rightIdx, DIMENSION_CURRENT);

	lua::LuaResults result = lua::LuaCaller(L).push(callbackId)
		.pushnil()
		.push(left, lua::Metatables::ROOM_DESCRIPTOR)
		.push(right, lua::Metatables::ROOM_DESCRIPTOR)
		.call(1);
}