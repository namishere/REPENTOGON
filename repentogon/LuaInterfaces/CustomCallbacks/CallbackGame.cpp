#include "../CustomCallbacks.h"

static int get_glowing_hourglass_slot(GameState* gameState) { //g_Game->_currentGlowingHourglassSlot should always contain the slot that is currently being saved/restored, but I'm doing this just to be safe.
	if (gameState == &g_Game->_glowingHourglassStates[0]._gameState) {
		return 0;
	}

	if (gameState == &g_Game->_glowingHourglassStates[1]._gameState) {
		return 1;
	}

	return -1;
}

//PRE/POST_GLOWING_HOURGLASS_SAVE (1300 - 1302)
HOOK_METHOD(Game, SaveState, (GameState* gameState) -> void) {
	int currentSlot = get_glowing_hourglass_slot(gameState);

	const int preCallbackId = 1302;
	if (CallbackState.test(preCallbackId - 1000)) {
		lua_State* L = g_LuaEngine->_state;
		lua::LuaStackProtector protector(L);

		lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);

		lua::LuaResults result = lua::LuaCaller(L).push(preCallbackId)
			.pushnil()
			.push(currentSlot)
			.call(1);
	}

	super(gameState);

	if (currentSlot == -1) {
		return;
	}

	const int postCallbackId = 1300;
	if (CallbackState.test(postCallbackId - 1000)) {
		lua_State* L = g_LuaEngine->_state;
		lua::LuaStackProtector protector(L);

		lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);

		lua::LuaResults result = lua::LuaCaller(L).push(postCallbackId)
			.pushnil()
			.push(currentSlot)
			.call(1);
	}
	return;
}

//PRE/POST_GLOWING_HOURGLASS_LOAD (1301 - 1303)
HOOK_METHOD(Game, RestoreState, (GameState* gameState, bool startGame) -> void) {
	int currentSlot = get_glowing_hourglass_slot(gameState);

	if (currentSlot != -1)
	{
		const int preCallbackId = 1303;
		if (CallbackState.test(preCallbackId - 1000)) {
			lua_State* L = g_LuaEngine->_state;
			lua::LuaStackProtector protector(L);

			lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);

			lua::LuaResults result = lua::LuaCaller(L).push(preCallbackId)
				.pushnil()
				.push(currentSlot)
				.call(1);
		}
	}

	super(gameState, startGame);

	if (currentSlot == -1) {
		return;
	}

	const int postCallbackId = 1301;
	if (CallbackState.test(postCallbackId - 1000)) {
		lua_State* L = g_LuaEngine->_state;
		lua::LuaStackProtector protector(L);

		lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);

		lua::LuaResults result = lua::LuaCaller(L).push(postCallbackId)
			.pushnil()
			.push(currentSlot)
			.call(1);
	}
	return;
}

static inline void run_post_backwards_room_save(lua_State* L, int stage, RoomDescriptor& roomDesc, const char* key, int index)
{
	constexpr int callbackId = 1307;

	lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);
	lua::LuaResults result = lua::LuaCaller(L).push(callbackId)
		.pushnil()
		.push(stage)
		.push(&roomDesc, lua::Metatables::ROOM_DESCRIPTOR)
		.pushfstring("%s_%d", key, index)
		.call(1);
}

// POST_BACKWARDS_ROOM_SAVE (1307)
HOOK_METHOD(Game, SaveBackwardsStage, (int stage) -> void)
{
	super(stage);
	constexpr int callbackId = 1307;
	if (!CallbackState.test(callbackId - 1000)) {
		return;
	}

	BackwardsStageDesc& backwardsStage = g_Game->_backwardsStages[stage - 1];
	lua_State* L = g_LuaEngine->_state;
	lua::LuaStackProtector protector(L);

	for (size_t i = 0; i < backwardsStage._bossRoomsCount; i++)
	{
		assert(i < 2); // Game doesn't save more than two rooms currently, either game logic changed or the structure is misaligned
		RoomDescriptor& savedRoomDesc = backwardsStage._bossRooms[i];
		RoomDescriptor& roomDesc = g_Game->_gridRooms[savedRoomDesc.ListIndex];
		assert(roomDesc.ListIndex == savedRoomDesc.ListIndex);
		run_post_backwards_room_save(L, stage, roomDesc, "boss", i);
	}

	for (size_t i = 0; i < backwardsStage._treasureRoomsCount; i++)
	{
		assert(i < 2); // Game doesn't save more than two rooms currently, either game logic changed or the structure is misaligned
		RoomDescriptor& savedRoomDesc = backwardsStage._treasureRooms[i];
		RoomDescriptor& roomDesc = g_Game->_gridRooms[savedRoomDesc.ListIndex];
		assert(roomDesc.ListIndex == savedRoomDesc.ListIndex);
		run_post_backwards_room_save(L, stage, roomDesc, "treasure", i);
	}
}

// MC_POST_BOMB_DAMAGE (1275)
HOOK_METHOD(Game, BombDamage, (Vector* pos, float damage, float radius, bool lineCheck, Entity* source, BitSet128 tearFlags, uint64_t damageFlags, bool damageSource) -> void) {
	super(pos, damage, radius, lineCheck, source, tearFlags, damageFlags, damageSource);

	const int callbackid = 1275;
	if (CallbackState.test(callbackid - 1000)) {
		lua_State* L = g_LuaEngine->_state;
		lua::LuaStackProtector protector(L);
		lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);

		lua::LuaCaller caller(L);
		caller.push(callbackid);
		if (source) {
			caller.push(source->_type);
		}
		else {
			caller.pushnil();
		}
		caller.push(pos, lua::Metatables::VECTOR)
			.push(damage)
			.push(radius)
			.push(lineCheck);
		if (source) {
			caller.push(source, lua::Metatables::ENTITY);
		}
		else {
			caller.pushnil();
		}
		caller.push(&tearFlags, lua::Metatables::BITSET_128)
			.push(damageFlags)
			.push(damageSource)
			.call(1);
	}
}

//MC_POST_BOMB_TEARFLAG_EFFECTS (1276)
HOOK_METHOD(Game, BombTearflagEffects, (Vector* pos, float radius, BitSet128 tearFlags, Entity* source, float radiusMult) -> void) {
	super(pos, radius, tearFlags, source, radiusMult);

	const int callbackid = 1276;
	if (CallbackState.test(callbackid - 1000)) {
		lua_State* L = g_LuaEngine->_state;
		lua::LuaStackProtector protector(L);
		lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);

		lua::LuaCaller caller(L);
		caller.push(callbackid);
		if (source) {
			caller.push(source->_type);
		}
		else {
			caller.pushnil();
		}
		caller.push(pos, lua::Metatables::VECTOR)
			.push(radius)
			.push(&tearFlags, lua::Metatables::BITSET_128);
		if (source) {
			caller.push(source, lua::Metatables::ENTITY);
		}
		else {
			caller.pushnil();
		}
		caller.push(radiusMult).call(1);
	}
}