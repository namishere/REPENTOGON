#include "../CustomCallbacks.h"

// 1010 used to have GRID_ROCK_UPDATE, now free

int ProtectedCallbackIntAssign(lua_State* L, int var, int pos) {
	if (lua::callbacks::CheckInteger(L, pos))
		var = lua::callbacks::ToInteger(L, pos);
	return var;
}

bool noInfLoop = false;
//PRE_GRID_ENTITY_SPAWN (id: 1100)
HOOK_METHOD(Room, SpawnGridEntity, (int idx, unsigned int type, unsigned int variant, unsigned int seed, int vardata) -> bool) {
	const int callbackid = 1100;
	if (!noInfLoop && CallbackState.test(callbackid - 1000)) {
		lua_State* L = g_LuaEngine->_state;
		lua::LuaStackProtector protector(L);

		lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);

		lua::LuaResults result = lua::LuaCaller(L).push(callbackid)
			.push(type)
			.push(type)
			.push(variant)
			.push(vardata)
			.push(idx)
			.push(seed)
			.pushnil() // no GridEntityDesc
			.call(1);

		if (!result) {
			if (lua_istable(L, -1)) {
				type = (GridEntityType)ProtectedCallbackIntAssign(L, type, 1);
				variant = ProtectedCallbackIntAssign(L, variant, 2);
				vardata = ProtectedCallbackIntAssign(L, vardata, 3);
				seed = ProtectedCallbackIntAssign(L, seed, 4);
			}
			else if (lua_isuserdata(L, -1)) {
				GridEntityDesc* desc = lua::GetLuabridgeUserdata<GridEntityDesc*>(L, -1, lua::Metatables::GRID_ENTITY_DESC, "GridEntityDesc");
				noInfLoop = true;
				return g_Game->_room->SpawnGridEntityDesc(idx, desc);
			}
			else if (lua_isboolean(L, -1) && !lua_toboolean(L, -1))
			{
				return false;
			}
		}
	}
	noInfLoop = false;
	return super(idx, type, variant, seed, vardata);
}

//also PRE_GRID_ENTITY_SPAWN (id: 1100), but for the override
HOOK_METHOD(Room, SpawnGridEntityDesc, (int idx, GridEntityDesc* desc) -> bool) {
	const int callbackid = 1100;
	if (!noInfLoop && CallbackState.test(callbackid - 1000)) {
		lua_State* L = g_LuaEngine->_state;
		lua::LuaStackProtector protector(L);

		lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);

		lua::LuaResults result = lua::LuaCaller(L).push(callbackid)
			.push(desc->_type)
			.push(desc->_type)
			.push(desc->_variant)
			.push(desc->_varData)
			.push(idx)
			.push(desc->_spawnSeed)
			.push(desc, lua::Metatables::GRID_ENTITY_DESC) // yes GridEntityDesc
			.call(1);

		if (!result) {
			if (lua_isuserdata(L, -1)) {
				desc = lua::GetLuabridgeUserdata<GridEntityDesc*>(L, -1, lua::Metatables::GRID_ENTITY_DESC, "GridEntityDesc");
			}
			else if (lua_istable(L, -1)) {
				int type = (GridEntityType)ProtectedCallbackIntAssign(L, desc->_type, 1);
				int variant = ProtectedCallbackIntAssign(L, desc->_variant, 2);
				int varData = ProtectedCallbackIntAssign(L, desc->_varData, 3);
				int spawnSeed = ProtectedCallbackIntAssign(L, desc->_spawnSeed, 4);

				noInfLoop = true;
				return g_Game->_room->SpawnGridEntity(idx, type, variant, spawnSeed, varData);
			}
			else if (lua_isboolean(L, -1) && !lua_toboolean(L, -1))
			{
				return false;
			}
		}
	}
	noInfLoop = false;
	return super(idx, desc);
}

//POST_GRID_ENTITY_SPAWN (id: 1101)
//GridEntity::Init doesn't appear to be inlined anymore, so it doesn't have to be patched in
HOOK_METHOD(GridEntity, Init, (unsigned int Seed) -> void) {
	super(Seed);

	const int callbackid = 1101;
	lua_State* L = g_LuaEngine->_state;
	if (CallbackState.test(callbackid - 1000)) {
		lua::LuaStackProtector protector(L);
		lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);

		lua::LuaResults postResult = lua::LuaCaller(L).push(callbackid)
			.push(this->GetDesc()->_type)
			.push(this, lua::Metatables::GRID_ENTITY)
			.call(1);
	}
};

//POST_GRID_ROCK_DESTROY (1011)
void ProcessGridRockDestroy(GridEntity_Rock* gridRock, bool Immediate, EntityRef* Source, int type) {
	const int callbackid = 1011;
	if (CallbackState.test(callbackid - 1000)) {
		lua_State* L = g_LuaEngine->_state;
		lua::LuaStackProtector protector(L);

		lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);

		lua::LuaCaller(L).push(callbackid)
			.push(type)
			.push(gridRock, lua::Metatables::GRID_ENTITY_ROCK)
			.push(type)
			.push(Immediate)
			.push(Source, lua::Metatables::ENTITY_REF)
			.call(1);
	}
}


HOOK_METHOD(GridEntity_Rock, Destroy, (bool Immediate, EntityRef* Source) -> bool) {
	bool result = super(Immediate, Source);
	GridEntity_Rock* gridRock = (GridEntity_Rock*)this;
	int gridType = gridRock->GetDesc()->_type;
	if (result) ProcessGridRockDestroy(gridRock, Immediate, Source, gridType);
	return result;

}

//(POST_)GRID_HURT_DAMAGE (1012/1013)
void ProcessPostGridHurtDamage(GridEntity* gridEnt, int type, Entity* ent, int damage, uint64_t damageFlags, float enemyDamage, bool ignoreGridCol) {
	const int callbackid = 1013;
	if (CallbackState.test(callbackid - 1000)) {
		lua_State* L = g_LuaEngine->_state;
		lua::LuaStackProtector protector(L);

		lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);

		lua::LuaCaller(L).push(callbackid)
			.push(type)
			.push(gridEnt, lua::Metatables::GRID_ENTITY)
			.push(ent, lua::Metatables::ENTITY)
			.push(damage)
			.push(damageFlags)
			.push(enemyDamage)
			.push(ignoreGridCol)
			.call(1);
	}
}

HOOK_METHOD(GridEntity, hurt_func, (Entity* ent, float enemyDamage, int playerDamage, uint64_t damageFlags, bool ignoreGridCol) -> void) {
	const int callbackid = 1012;
	if (!(CallbackState.test(callbackid - 1000) || CallbackState.test((callbackid + 1) - 1000))) { super(ent, enemyDamage, playerDamage, damageFlags, ignoreGridCol); return; }
	int gridType = this->GetDesc()->_type;

	lua_State* L = g_LuaEngine->_state;
	lua::LuaStackProtector protector(L);

	lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);

	lua::LuaResults result = lua::LuaCaller(L).push(callbackid)
		.push(gridType)
		.push(this, lua::Metatables::GRID_ENTITY)
		.push(ent, lua::Metatables::ENTITY)
		.push(playerDamage)
		.push(damageFlags)
		.push(enemyDamage)
		.push(ignoreGridCol)
		.call(1);

	if (!result) {
		if (lua_isboolean(L, -1)) {
			if (lua_toboolean(L, -1)) {
				return;
			}
		}
		else {
			super(ent, enemyDamage, playerDamage, damageFlags, ignoreGridCol);
			ProcessPostGridHurtDamage(this, gridType, ent, playerDamage, damageFlags, enemyDamage, ignoreGridCol);
		}
	}
}

/////////////////////////////////////////////////

struct GridEntityRenderInputs {
	GridEntity* grid;
	const Vector& renderOffset;

	lua::Metatables vanilla_metatable = lua::Metatables::GRID_ENTITY;
	const char* luabridge_metatable = nullptr;

	void SetMetatable(const lua::Metatables metatable) {
		vanilla_metatable = metatable;
	}
	void SetMetatable(const char* metatable) {
		luabridge_metatable = metatable;
	}
};

struct PreGridEntityResult {
	bool skip_internal_code = false;
	Vector renderOffset;
};

lua::LuaResults RunGridRenderCallback(const GridEntityRenderInputs& inputs, const int callbackid, bool pushOffset, lua_State* L) {
	int discriminator = inputs.grid->GetDesc()->_type;
	lua::LuaCaller& lua_caller = lua::LuaCaller(L).push(callbackid).push(discriminator);
	if (inputs.luabridge_metatable != nullptr) {
		lua_caller.pushLuabridge(inputs.grid, inputs.luabridge_metatable);
	}
	else {
		lua_caller.push(inputs.grid, inputs.vanilla_metatable);
	}
	if (pushOffset)
	{
		lua_caller.pushUserdataValue(inputs.renderOffset, lua::Metatables::VECTOR);
	}
	return lua_caller.call(1);
}

PreGridEntityResult ProcessPreGridRenderCallback(const GridEntityRenderInputs& inputs, const int callbackid) {
	PreGridEntityResult result{ false, inputs.renderOffset };

	if (CallbackState.test(callbackid - 1000)) {
		lua_State* L = g_LuaEngine->_state;
		lua::LuaStackProtector protector(L);

		lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);

		lua::LuaResults lua_result = RunGridRenderCallback(inputs, callbackid, true, L);

		if (!lua_result) {
			if (lua_isboolean(L, -1)) {
				// Vanilla boolean returns always skip internal code.
				result.skip_internal_code = true;
			}
			else if (lua_isuserdata(L, -1)) {
				result.renderOffset = *lua::GetLuabridgeUserdata<Vector*>(L, -1, lua::Metatables::VECTOR, "Vector");
			}
		}
	}

	return result;
}

void ProcessPostGridRenderCallback(const GridEntityRenderInputs& inputs, const int callbackid) {
	if (CallbackState.test(callbackid - 1000)) {
		lua_State* L = g_LuaEngine->_state;
		lua::LuaStackProtector protector(L);
		lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);
		RunGridRenderCallback(inputs, callbackid, false, L);
	}
}

void HandleGridRenderCallbacks(const GridEntityRenderInputs& inputs, const int precallbackid, const int postcallbackid, std::function<void(Vector&)> super_lambda) {
	const PreGridEntityResult pre_render_result = ProcessPreGridRenderCallback(inputs, precallbackid);

	if (!pre_render_result.skip_internal_code) {
		Vector offset = pre_render_result.renderOffset;
		super_lambda(offset);
		ProcessPostGridRenderCallback(inputs, postcallbackid);
	}
}

#define _GRIDRENDER_SUPER_LAMBDA() [this](Vector& offset) { super(offset); }
#define HOOK_GRIDRENDER_CALLBACKS(_type, _metatable, _precallback, _postcallback) \
HOOK_METHOD(_type, Render, (Vector& offset) -> void) { \
	GridEntityRenderInputs inputs = {this, offset}; \
	inputs.SetMetatable(_metatable); \
	HandleGridRenderCallbacks(inputs, _precallback, _postcallback, _GRIDRENDER_SUPER_LAMBDA()); \
}

HOOK_GRIDRENDER_CALLBACKS(GridEntity_Decoration, lua::metatables::GridDecorationMT, 1444, 1445);
HOOK_GRIDRENDER_CALLBACKS(GridEntity_Door, lua::Metatables::GRID_ENTITY_DOOR, 1446, 1447);
HOOK_GRIDRENDER_CALLBACKS(GridEntity_Fire, lua::metatables::GridFireMT, 1448, 1449);
HOOK_GRIDRENDER_CALLBACKS(GridEntity_Pit, lua::Metatables::GRID_ENTITY_PIT, 1454, 1455);
HOOK_GRIDRENDER_CALLBACKS(GridEntity_Poop, lua::Metatables::GRID_ENTITY_POOP, 1456, 1457);
HOOK_GRIDRENDER_CALLBACKS(GridEntity_Rock, lua::Metatables::GRID_ENTITY_ROCK, 1458, 1459);
HOOK_GRIDRENDER_CALLBACKS(GridEntity_PressurePlate, lua::Metatables::GRID_ENTITY_PRESSURE_PLATE, 1460, 1461);
HOOK_GRIDRENDER_CALLBACKS(GridEntity_Wall, lua::metatables::GridWallMT, 1462, 1463);

struct GridRenderCallback {
	GridEntityType type;
	lua::Metatables vanilla_metatable;
	const char* luabridge_metatable;
	int precallback, postcallback;
};

// Statue vtable will need to be patched, it has no Render function at all
struct GridRenderCallback callbacks[8] = {
	{GRID_SPIKES, lua::Metatables::GRID_ENTITY_SPIKES, nullptr, 1432, 1433},
	{GRID_SPIKES_ONOFF, lua::Metatables::GRID_ENTITY_SPIKES, nullptr, 1432, 1433},
	{GRID_SPIDERWEB, lua::Metatables::GRID_ENTITY, lua::metatables::GridWebMT, 1434, 1435},
	{GRID_TNT, lua::Metatables::GRID_ENTITY, lua::metatables::GridTNT_MT, 1436, 1437},
	{GRID_TRAPDOOR, lua::Metatables::GRID_ENTITY, lua::metatables::GridTrapDoorMT, 1438, 1439},
	{GRID_STAIRS, lua::Metatables::GRID_ENTITY, lua::metatables::GridStairsMT, 1440, 1441},
	{GRID_LOCK, lua::Metatables::GRID_ENTITY, lua::metatables::GridLockMT, 1450, 1451},
	{GRID_TELEPORTER, lua::Metatables::GRID_ENTITY, lua::metatables::GridTeleporterMT, 1452, 1453},
};

HOOK_METHOD(GridEntity_Lock, Render, (Vector& offset) -> void) {
	GridEntityType gridType = (GridEntityType)this->GetDesc()->_type;
	for (int i = 6; i < 8; i++) {
		if (gridType == callbacks[i].type)
		{
			GridEntityRenderInputs inputs = { this, offset };
			if (callbacks[i].luabridge_metatable != nullptr) {
				inputs.SetMetatable(callbacks[i].luabridge_metatable);
			}
			else
			{
				inputs.SetMetatable(callbacks[i].vanilla_metatable);
			}

			HandleGridRenderCallbacks(inputs, callbacks[i].precallback, callbacks[i].postcallback, _GRIDRENDER_SUPER_LAMBDA());
			return;
		}
	}

	super(offset);

}

HOOK_METHOD(GridEntity, Render, (Vector& offset) -> void) {
	GridEntityType gridType = (GridEntityType)this->GetDesc()->_type;
	for (int i = 0; i < 6; i++) {
		if (gridType == callbacks[i].type)
		{
			GridEntityRenderInputs inputs = { this, offset };
			if (callbacks[i].luabridge_metatable != nullptr) {
				inputs.SetMetatable(callbacks[i].luabridge_metatable);
			}
			else
			{
				inputs.SetMetatable(callbacks[i].vanilla_metatable);
			}

			HandleGridRenderCallbacks(inputs, callbacks[i].precallback, callbacks[i].postcallback, _GRIDRENDER_SUPER_LAMBDA());
			return;
		}
	}

	super(offset);

}

/* ////////////////////////
// Grid Callbacks START!!
*/ ////////////////////////

struct GridEntityUpdateInputs {
	GridEntity* grid;

	lua::Metatables vanilla_metatable = lua::Metatables::GRID_ENTITY;
	const char* luabridge_metatable = nullptr;

	void SetMetatable(const lua::Metatables metatable) {
		vanilla_metatable = metatable;
	}
	void SetMetatable(const char* metatable) {
		luabridge_metatable = metatable;
	}
};

lua::LuaResults RunGridUpdateCallback(const GridEntityUpdateInputs& inputs, const int callbackid, lua_State* L) {
	int discriminator = inputs.grid->GetDesc()->_type;
	lua::LuaCaller& lua_caller = lua::LuaCaller(L).push(callbackid).push(discriminator);
	if (inputs.luabridge_metatable != nullptr) {
		lua_caller.pushLuabridge(inputs.grid, inputs.luabridge_metatable);
	}
	else {
		lua_caller.push(inputs.grid, inputs.vanilla_metatable);
	}
	return lua_caller.call(1);
}

void ProcessPostGridUpdateCallback(const GridEntityUpdateInputs& inputs, const int callbackid) {
	if (CallbackState.test(callbackid - 1000)) {
		lua_State* L = g_LuaEngine->_state;
		lua::LuaStackProtector protector(L);
		lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);
		RunGridUpdateCallback(inputs, callbackid, L);
	}
}

bool ProcessPreGridUpdateCallback(const GridEntityUpdateInputs& inputs, const int callbackid) {
	bool skipUpdate = false;

	if (CallbackState.test(callbackid - 1000)) {
		lua_State* L = g_LuaEngine->_state;
		lua::LuaStackProtector protector(L);

		lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);

		lua::LuaResults lua_result = RunGridUpdateCallback(inputs, callbackid, L);

		if (!lua_result) {
			if (lua_isboolean(L, -1)) {
				// Vanilla boolean returns always skip internal code.
				skipUpdate = true;
			}
		}
	}

	return skipUpdate;
}

void HandleGridUpdateCallbacks(const GridEntityUpdateInputs& inputs, const int precallbackid, const int postcallbackid, std::function<void()> super_lambda) {
	const bool pre_update_result = ProcessPreGridUpdateCallback(inputs, precallbackid);

	if (!pre_update_result) {
		super_lambda();
		ProcessPostGridUpdateCallback(inputs, postcallbackid);
	}
}

#define _GRIDUPDATE_SUPER_LAMBDA() [this] () { super(); }
#define HOOK_GRIDUPDATE_CALLBACKS(_type, _metatable, _precallback, _postcallback) \
HOOK_METHOD(_type, Update, () -> void) { \
	GridEntityUpdateInputs inputs = {this}; \
	inputs.SetMetatable(_metatable); \
	HandleGridUpdateCallbacks(inputs, _precallback, _postcallback, _GRIDUPDATE_SUPER_LAMBDA()); \
}

HOOK_GRIDUPDATE_CALLBACKS(GridEntity_Decoration, lua::metatables::GridDecorationMT, 1400, 1401);
HOOK_GRIDUPDATE_CALLBACKS(GridEntity_Door, lua::Metatables::GRID_ENTITY_DOOR, 1402, 1403);
HOOK_GRIDUPDATE_CALLBACKS(GridEntity_Fire, lua::metatables::GridFireMT, 1404, 1405);
HOOK_GRIDUPDATE_CALLBACKS(GridEntity_Gravity, lua::metatables::GridGravityMT, 1406, 1407);
HOOK_GRIDUPDATE_CALLBACKS(GridEntity_Lock, lua::metatables::GridLockMT, 1408, 1409);
HOOK_GRIDUPDATE_CALLBACKS(GridEntity_Pit, lua::Metatables::GRID_ENTITY_PIT, 1410, 1411);
HOOK_GRIDUPDATE_CALLBACKS(GridEntity_Poop, lua::Metatables::GRID_ENTITY_POOP, 1412, 1413);
HOOK_GRIDUPDATE_CALLBACKS(GridEntity_PressurePlate, lua::Metatables::GRID_ENTITY_PRESSURE_PLATE, 1414, 1415);
HOOK_GRIDUPDATE_CALLBACKS(GridEntity_Rock, lua::Metatables::GRID_ENTITY_ROCK, 1416, 1417);
HOOK_GRIDUPDATE_CALLBACKS(GridEntity_Spikes, lua::Metatables::GRID_ENTITY_SPIKES, 1418, 1419);
HOOK_GRIDUPDATE_CALLBACKS(GridEntity_Stairs, lua::metatables::GridStairsMT, 1420, 1421);
HOOK_GRIDUPDATE_CALLBACKS(GridEntity_Statue, lua::metatables::GridStatueMT, 1422, 1423);
HOOK_GRIDUPDATE_CALLBACKS(GridEntity_Teleporter, lua::metatables::GridTeleporterMT, 1424, 1425);
HOOK_GRIDUPDATE_CALLBACKS(GridEntity_TrapDoor, lua::metatables::GridTrapDoorMT, 1426, 1427);
HOOK_GRIDUPDATE_CALLBACKS(GridEntity_Web, lua::metatables::GridWebMT, 1428, 1429);
HOOK_GRIDUPDATE_CALLBACKS(GridEntity_TNT, lua::metatables::GridTNT_MT, 1430, 1431);

/* ////////////////////////
// Grid Callbacks END!!
*/ ////////////////////////