#include "../CustomCallbacks.h"

// PRE/POST_X_COLLISION callbacks START
struct CollisionInputs {
	Entity* entity;
	Entity* collider;
	bool low;
	bool override_vanilla_pre_collision;

	lua::Metatables vanilla_metatable = lua::Metatables::ENTITY;
	const char* luabridge_metatable = nullptr;

	void SetMetatable(const lua::Metatables metatable) {
		vanilla_metatable = metatable;
	}
	void SetMetatable(const char* metatable) {
		luabridge_metatable = metatable;
	}
};

struct PreCollisionResult {
	bool skip_internal_code = false;
	std::optional<bool> override_result = std::nullopt;
};

// Runs either a PRE_X_COLLISION or POST_X_COLLISION callback (they push the same parameters).
lua::LuaResults RunCollisionCallback(const CollisionInputs& inputs, const int callbackid, lua_State* L) {
	int discriminator = *inputs.entity->GetVariant();
	if (inputs.vanilla_metatable == lua::Metatables::ENTITY_NPC) {
		discriminator = *inputs.entity->GetType();
	}
	else if (inputs.vanilla_metatable == lua::Metatables::ENTITY_KNIFE) {
		discriminator = *inputs.entity->GetSubType();
	}

	lua::LuaCaller& lua_caller = lua::LuaCaller(L).push(callbackid).push(discriminator);
	if (inputs.luabridge_metatable != nullptr) {
		lua_caller.pushLuabridge(inputs.entity, inputs.luabridge_metatable);
	}
	else {
		lua_caller.push(inputs.entity, inputs.vanilla_metatable);
	}
	return lua_caller.push(inputs.collider, lua::Metatables::ENTITY)
		.push(inputs.low)
		.call(1);
}

// New PRE_X_COLLISION code with table return functionality.
PreCollisionResult ProcessPreCollisionCallback(const CollisionInputs& inputs, const int callbackid) {
	PreCollisionResult result;

	if (inputs.override_vanilla_pre_collision ? VanillaCallbackState.test(callbackid) : CallbackState.test(callbackid - 1000)) {
		lua_State* L = g_LuaEngine->_state;
		lua::LuaStackProtector protector(L);

		lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);

		lua::LuaResults lua_result = RunCollisionCallback(inputs, callbackid, L);

		if (!lua_result) {
			if (lua_isboolean(L, -1)) {
				// Vanilla boolean returns always skip internal code.
				result.skip_internal_code = true;
				result.override_result = lua_toboolean(L, -1);
			}
			else if (lua_istable(L, -1)) {
				// New table return format.
				lua_pushnil(L);
				while (lua_next(L, -2) != 0) {
					if (lua_isstring(L, -2) && lua_isboolean(L, -1)) {
						const std::string key = lua_tostring(L, -2);
						const bool value = lua_toboolean(L, -1);
						if (key == "SkipCollisionEffects") {
							result.skip_internal_code = value;
						}
						else if (key == "Collide") {
							result.override_result = !value;
						}
					}
					lua_pop(L, 1);
				}
			}
		}
	}

	return result;
}

// POST_X_COLLISION
void ProcessPostCollisionCallback(const CollisionInputs& inputs, const int callbackid) {
	if (CallbackState.test(callbackid - 1000)) {
		lua_State* L = g_LuaEngine->_state;
		lua::LuaStackProtector protector(L);
		lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);
		RunCollisionCallback(inputs, callbackid, L);
	}
}

// Handles both PRE_X_COLLISION and POST_X_COLLISION and decides whether or not to collide/execute the internal collision code.
bool HandleCollisionCallbacks(const CollisionInputs& inputs, const int precallbackid, const int postcallbackid, std::function<bool(Entity*, bool)> super_lambda) {
	const PreCollisionResult pre_collision_result = ProcessPreCollisionCallback(inputs, precallbackid);

	bool result = false;

	if (!pre_collision_result.skip_internal_code) {
		// Call the internal collision code.
		result = super_lambda(inputs.collider, inputs.low);
		// Only run POST_X_COLLISION if the internal collision code ran.
		ProcessPostCollisionCallback(inputs, postcallbackid);
	}
	if (pre_collision_result.override_result.has_value()) {
		result = *pre_collision_result.override_result;
	}
	return result;
}

// "super" is wrapped into a lambda so that I can share the logic for all the collision callbacks without shoving it all into the macro.
#define _COLLISION_SUPER_LAMBDA() [this](Entity* collider, bool low) { return super(collider, low); }
#define HOOK_COLLISION_CALLBACKS(_type, _metatable, _overridevanillaprecollision, _precallback, _postcallback) \
HOOK_METHOD(_type, HandleCollision, (Entity* collider, bool low) -> bool) { \
	CollisionInputs inputs = { this, collider, low, _overridevanillaprecollision }; \
	inputs.SetMetatable(_metatable); \
	return HandleCollisionCallbacks(inputs, _precallback, _postcallback, _COLLISION_SUPER_LAMBDA()); \
}

HOOK_COLLISION_CALLBACKS(Entity_Player, lua::Metatables::ENTITY_PLAYER, true, 33, 1231)
HOOK_COLLISION_CALLBACKS(Entity_Tear, lua::Metatables::ENTITY_TEAR, true, 42, 1233)
HOOK_COLLISION_CALLBACKS(Entity_Familiar, lua::Metatables::ENTITY_FAMILIAR, true, 26, 1235)
HOOK_COLLISION_CALLBACKS(Entity_Bomb, lua::Metatables::ENTITY_BOMB, true, 60, 1237)
HOOK_COLLISION_CALLBACKS(Entity_Pickup, lua::Metatables::ENTITY_PICKUP, true, 38, 1239)
HOOK_COLLISION_CALLBACKS(Entity_Knife, lua::Metatables::ENTITY_KNIFE, true, 53, 1243)
HOOK_COLLISION_CALLBACKS(Entity_Projectile, lua::Metatables::ENTITY_PROJECTILE, true, 46, 1245)
HOOK_COLLISION_CALLBACKS(Entity_NPC, lua::Metatables::ENTITY_NPC, true, 30, 1247)
HOOK_COLLISION_CALLBACKS(Entity_Slot, lua::metatables::EntitySlotMT, false, 1240, 1241)

// Nullify the vanilla pre-collision callbacks.
HOOK_METHOD(LuaEngine, PrePlayerCollide, (Entity_Player* player, Entity* collider, bool low) -> int) { return 0; }
HOOK_METHOD(LuaEngine, PreTearCollision, (Entity_Tear* tear, Entity* collider, bool low) -> int) { return 0; }
HOOK_METHOD(LuaEngine, PreFamiliarCollision, (Entity_Familiar* fam, Entity* collider, bool low) -> int) { return 0; }
HOOK_METHOD(LuaEngine, PreBombCollision, (Entity_Bomb* bomb, Entity* collider, bool low) -> int) { return 0; }
HOOK_METHOD(LuaEngine, PrePickupCollision, (Entity_Pickup* pickup, Entity* collider, bool low) -> int) { return 0; }
HOOK_METHOD(LuaEngine, PreKnifeCollision, (Entity_Knife* knife, Entity* collider, bool low) -> int) { return 0; }
HOOK_METHOD(LuaEngine, PreProjectileCollision, (Entity_Projectile* proj, Entity* collider, bool low) -> int) { return 0; }
HOOK_METHOD(LuaEngine, PreNPCCollision, (Entity_NPC* npc, Entity* collider, bool low) -> int) { return 0; }
// PRE/POST_X_COLLISION callbacks END

// POST_LASER_COLLISION (1249) (PRE_LASER_COLLISION lives in ASMPatches land)
HOOK_METHOD(Entity_Laser, DoDamage, (Entity* entity, float damage) -> void) {
	super(entity, damage);

	const int callbackid = 1249;
	if (CallbackState.test(callbackid - 1000)) {
		lua_State* L = g_LuaEngine->_state;
		lua::LuaStackProtector protector(L);

		lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);

		lua::LuaCaller(L).push(callbackid)
			.push(*this->GetVariant())
			.push(this, lua::Metatables::ENTITY_LASER)
			.push(entity, lua::Metatables::ENTITY)
			.call(1);
	}
}

// Returns true if the Update logic should be skipped.
bool RunPreUpdateCallback(Entity* entity, const lua::Metatables metatable, const int callbackid) {
	if (CallbackState.test(callbackid - 1000)) {
		lua_State* L = g_LuaEngine->_state;
		lua::LuaStackProtector protector(L);

		lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);

		lua::LuaCaller& lua_caller = lua::LuaCaller(L).push(callbackid);
		if (metatable == lua::Metatables::ENTITY_KNIFE) {
			lua_caller.push(*entity->GetSubType());
		}
		else {
			lua_caller.push(*entity->GetVariant());
		}
		lua::LuaResults result = lua_caller.push(entity, metatable).call(1);

		if (!result && lua_isboolean(L, -1)) {
			return lua_toboolean(L, -1);
		}
	}
	return false;
}

// Still call Entity::Update() if we skip the subclass' update,
// since that aligns with how MC_PRE_NPC_UPDATE works.
#define HOOK_PRE_UPDATE_CALLBACK(_type, _metatable, _callbackid) \
HOOK_METHOD(_type, Update, () -> void) { \
	if (!RunPreUpdateCallback(this, _metatable, _callbackid)) { \
		super(); \
	} else { \
		((Entity*)this)->Original_Update(); \
	} \
}

// PRE_X_UPDATE (1160 ~ 1168) (PRE_SLOT_UPDATE is 1169)
HOOK_PRE_UPDATE_CALLBACK(Entity_Player, lua::Metatables::ENTITY_PLAYER, 1160)
HOOK_PRE_UPDATE_CALLBACK(Entity_Tear, lua::Metatables::ENTITY_TEAR, 1161)
HOOK_PRE_UPDATE_CALLBACK(Entity_Familiar, lua::Metatables::ENTITY_FAMILIAR, 1162)
HOOK_PRE_UPDATE_CALLBACK(Entity_Bomb, lua::Metatables::ENTITY_BOMB, 1163)
HOOK_PRE_UPDATE_CALLBACK(Entity_Pickup, lua::Metatables::ENTITY_PICKUP, 1164)
HOOK_PRE_UPDATE_CALLBACK(Entity_Knife, lua::Metatables::ENTITY_KNIFE, 1165)
HOOK_PRE_UPDATE_CALLBACK(Entity_Projectile, lua::Metatables::ENTITY_PROJECTILE, 1166)
HOOK_PRE_UPDATE_CALLBACK(Entity_Laser, lua::Metatables::ENTITY_LASER, 1167)
HOOK_PRE_UPDATE_CALLBACK(Entity_Effect, lua::Metatables::ENTITY_EFFECT, 1168)

//PRE/POST_ENTITY_SET_COLOR (1486/1487)
HOOK_METHOD(Entity, SetColor, (ColorMod* color, int duration, int priority, bool fadeOut, bool share) -> void) {
	const int preCallbackId = 1486;
	ColorMod colorCopy;

	if (CallbackState.test(preCallbackId - 1000)) {
		lua_State* L = g_LuaEngine->_state;
		lua::LuaStackProtector protector(L);

		lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);

		lua::LuaResults result = lua::LuaCaller(L).push(preCallbackId)
			.push(this->_type)
			.push(this, lua::Metatables::ENTITY)
			.push(color, lua::Metatables::COLOR)
			.push(duration)
			.push(priority)
			.push(fadeOut)
			.push(share)
			.call(1);

		if (!result) {
			if (lua_isboolean(L, -1) && !lua_toboolean(L, -1)) {
				return;
			}
			else if (lua_isuserdata(L, -1)) {
				// We need to copy the returned color in case the Lua stack is cleaned up in order to avoid unexpected behavior.
				ColorMod* returnedColor = lua::GetLuabridgeUserdata<ColorMod*>(L, -1, lua::Metatables::COLOR, "Color");
				colorCopy = *returnedColor;
				color = &colorCopy;
			}
		}
	}

	super(color, duration, priority, fadeOut, share);

	const int postCallbackId = 1487;

	if (CallbackState.test(postCallbackId - 1000)) {
		lua_State* L = g_LuaEngine->_state;
		lua::LuaStackProtector protector(L);

		lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);

		lua::LuaResults result = lua::LuaCaller(L).push(postCallbackId)
			.push(this->_type)
			.push(this, lua::Metatables::ENTITY)
			.push(color, lua::Metatables::COLOR)
			.push(duration)
			.push(priority)
			.push(fadeOut)
			.push(share)
			.call(1);
	}
}

// GET_STATUS_EFFECT_TARGET (1485)
HOOK_METHOD(Entity, GetStatusEffectTarget, () -> Entity*) {
	const int callbackid = 1485;

	if (CallbackState.test(callbackid - 1000)) {
		lua_State* L = g_LuaEngine->_state;
		lua::LuaStackProtector protector(L);

		lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);

		lua::LuaResults results = lua::LuaCaller(L).push(callbackid)
			.push(this->_type)
			.push(this, lua::Metatables::ENTITY)
			.call(1);

		if (!results) {
			if (lua_isuserdata(L, -1)) {
				return lua::GetLuabridgeUserdata<Entity*>(L, -1, lua::Metatables::ENTITY, "Entity");
			}
		}
	}
	return super();
}

// PRE/POST_STATUS_EFFECT_APPLY (1465/1466)
struct StatusEffectApplyInputs {
	Entity* entity;
	EntityRef source;
	int duration;
	bool ignoreBossStatusCooldown;
};

void HandleStatusApplyCallback(int statusId, StatusEffectApplyInputs& inputs, std::function<void(const EntityRef&, int, bool)> super) {
	const int preCallbackId = 1465;

	if (CallbackState.test(preCallbackId - 1000)) {
		lua_State* L = g_LuaEngine->_state;
		lua::LuaStackProtector protector(L);
		lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);

		lua::LuaResults results = lua::LuaCaller(L).push(preCallbackId)
			.push(statusId)
			.push(statusId)
			.push(inputs.entity, lua::Metatables::ENTITY)
			.push(&(inputs.source), lua::Metatables::ENTITY_REF)
			.push(inputs.duration)
			.push(inputs.ignoreBossStatusCooldown)
			.call(1);

		if (!results) {
			if (lua_istable(L, -1)) {
				const uint32_t len = (uint32_t)lua_rawlen(L, -1);
				if (len > 0)
					inputs.duration = lua::callbacks::ToInteger(L, 1);
				if (len > 1)
					inputs.ignoreBossStatusCooldown = (bool)lua::callbacks::ToBoolean(L, 2);
			}
			else if (lua_isinteger(L, -1)) {
				inputs.duration = (int)lua_tointeger(L, -1);
			}
			else if (lua_isboolean(L, -1))
			{
				if (!lua_toboolean(L, -1)) {
					return;
				}
			}
		}
	}

	super(inputs.source, inputs.duration, inputs.ignoreBossStatusCooldown);

	const int postCallbackId = 1466;

	if (CallbackState.test(postCallbackId - 1000)) {
		lua_State* L = g_LuaEngine->_state;
		lua::LuaStackProtector protector(L);
		lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);

		lua::LuaResults result = lua::LuaCaller(L).push(postCallbackId)
			.push(statusId)
			.push(statusId)
			.push(inputs.entity, lua::Metatables::ENTITY)
			.push(&(inputs.source), lua::Metatables::ENTITY_REF)
			.push(inputs.duration)
			.push(inputs.ignoreBossStatusCooldown)
			.call(1);
	}
}

#define _APPLY_STATUS_EFFECT_LAMBDA() [this](const EntityRef& ref, int duration, bool ignoreBossStatusCooldown) { return super(ref, duration, ignoreBossStatusCooldown); }
#define HOOK_STATUS_APPLY_CALLBACKS(_method, statusId) \
HOOK_METHOD(Entity, _method, (const EntityRef& ref, int duration, bool ignoreBossStatusCooldown) -> void) { \
	StatusEffectApplyInputs inputs = {this, ref, duration, ignoreBossStatusCooldown}; \
	HandleStatusApplyCallback(statusId, inputs, _APPLY_STATUS_EFFECT_LAMBDA()); \
}

#define _APPLY_TWOBOOL_STATUS_EFFECT_LAMBDA() [this, otherbool](const EntityRef& ref, int duration, bool ignoreBossStatusCooldown) { return super(ref, duration, ignoreBossStatusCooldown, otherbool); }
#define HOOK_TWOBOOL_STATUS_APPLY_CALLBACKS(_method, statusId) \
HOOK_METHOD(Entity, _method, (const EntityRef& ref, int duration, bool ignoreBossStatusCooldown, bool otherbool) -> void) { \
	StatusEffectApplyInputs inputs = {this, ref, duration, ignoreBossStatusCooldown}; \
	HandleStatusApplyCallback(statusId, inputs, _APPLY_TWOBOOL_STATUS_EFFECT_LAMBDA()); \
}

#define _APPLY_NOBOOL_STATUS_EFFECT_LAMBDA() [this](const EntityRef& ref, int duration, bool ignoreBossStatusCooldown) { return super(ref, duration); }
#define HOOK_NOBOOL_STATUS_APPLY_CALLBACKS(_method, statusId) \
HOOK_METHOD(Entity, _method, (const EntityRef& ref, int duration) -> void) { \
	StatusEffectApplyInputs inputs = {this, ref, duration, false}; \
	HandleStatusApplyCallback(statusId, inputs, _APPLY_NOBOOL_STATUS_EFFECT_LAMBDA()); \
}

struct DamageStatusEffectApplyInputs {
	Entity* entity;
	EntityRef source;
	int duration;
	float damage;
	bool ignoreBossStatusCooldown;
};

void HandleDamageStatusApplyCallback(int statusId, DamageStatusEffectApplyInputs& inputs, std::function<void(const EntityRef&, int, float, bool)> super) {
	const int preCallbackId = 1465;

	if (CallbackState.test(preCallbackId - 1000)) {
		lua_State* L = g_LuaEngine->_state;
		lua::LuaStackProtector protector(L);
		lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);

		lua::LuaResults results = lua::LuaCaller(L).push(preCallbackId)
			.push(statusId)
			.push(statusId)
			.push(inputs.entity, lua::Metatables::ENTITY)
			.push(&(inputs.source), lua::Metatables::ENTITY_REF)
			.push(inputs.duration)
			.push(inputs.damage)
			.push(inputs.ignoreBossStatusCooldown)
			.call(1);

		if (!results) {
			if (lua_istable(L, -1)) {
				const uint32_t len = (uint32_t)lua_rawlen(L, -1);
				if (len > 0)
					inputs.duration = lua::callbacks::ToInteger(L, 1);
				if (len > 1)
					inputs.damage = (float)lua::callbacks::ToNumber(L, 2);
				if (len > 2)
					inputs.ignoreBossStatusCooldown = (bool)lua::callbacks::ToBoolean(L, 3);
			}
			else if (lua_isinteger(L, -1)) {
				inputs.duration = (int)lua_tointeger(L, -1);
			}
			else if (lua_isboolean(L, -1))
			{
				if (!lua_toboolean(L, -1)) {
					return;
				}
			}
		}
	}

	super(inputs.source, inputs.duration, inputs.damage, inputs.ignoreBossStatusCooldown);

	const int postCallbackId = 1466;

	if (CallbackState.test(postCallbackId - 1000)) {
		lua_State* L = g_LuaEngine->_state;
		lua::LuaStackProtector protector(L);
		lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);

		lua::LuaResults result = lua::LuaCaller(L).push(postCallbackId)
			.push(statusId)
			.push(statusId)
			.push(inputs.entity, lua::Metatables::ENTITY)
			.push(&(inputs.source), lua::Metatables::ENTITY_REF)
			.push(inputs.duration)
			.push(inputs.damage)
			.push(inputs.ignoreBossStatusCooldown)
			.call(1);
	}
}

#define _APPLY_DAMAGE_STATUS_EFFECT_LAMBDA() [this](const EntityRef& ref, int duration, float damage, bool ignoreBossStatusCooldown) { return super(ref, duration, damage, ignoreBossStatusCooldown); }
#define HOOK_DAMAGE_STATUS_APPLY_CALLBACKS(_method, statusId) \
HOOK_METHOD(Entity, _method, (const EntityRef& ref, int duration, float damage, bool ignoreBossStatusCooldown) -> void) { \
	DamageStatusEffectApplyInputs inputs = {this, ref, duration, damage, ignoreBossStatusCooldown}; \
	HandleDamageStatusApplyCallback(statusId, inputs, _APPLY_DAMAGE_STATUS_EFFECT_LAMBDA()); \
}

// As of rep+, these all take a "ignoreBossStatusCooldown" boolean.
HOOK_STATUS_APPLY_CALLBACKS(AddConfusion, 5);
HOOK_STATUS_APPLY_CALLBACKS(AddFear, 6);
HOOK_STATUS_APPLY_CALLBACKS(AddFreeze, 7);
HOOK_STATUS_APPLY_CALLBACKS(AddMidasFreeze, 11);

// AddCharmed and AddShrink got new boolean params in 1.9.7.11
HOOK_TWOBOOL_STATUS_APPLY_CALLBACKS(AddCharmed, 4);
HOOK_TWOBOOL_STATUS_APPLY_CALLBACKS(AddShrink, 13);

// These ones take a boolean parameter but it is unused.
HOOK_STATUS_APPLY_CALLBACKS(AddBaited, 0);
HOOK_STATUS_APPLY_CALLBACKS(AddBleeding, 1);
HOOK_STATUS_APPLY_CALLBACKS(AddMagnetized, 10);

HOOK_NOBOOL_STATUS_APPLY_CALLBACKS(AddBrimstoneMark, 2);
HOOK_NOBOOL_STATUS_APPLY_CALLBACKS(AddIce, 8);
HOOK_NOBOOL_STATUS_APPLY_CALLBACKS(AddWeakness, 15);

HOOK_DAMAGE_STATUS_APPLY_CALLBACKS(AddBurn, 3);
HOOK_DAMAGE_STATUS_APPLY_CALLBACKS(AddPoison, 12);

HOOK_METHOD(Entity, AddKnockback, (const EntityRef& ref, const Vector& pushDirection, int duration, bool takeImpactDamage) -> void) {
	Vector pushVector(pushDirection);

	const int preCallbackId = 1465;
	const int statusId = 9;

	if (CallbackState.test(preCallbackId - 1000)) {
		lua_State* L = g_LuaEngine->_state;
		lua::LuaStackProtector protector(L);
		lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);

		lua::LuaResults results = lua::LuaCaller(L).push(preCallbackId)
			.push(statusId)
			.push(statusId)
			.push(this, lua::Metatables::ENTITY)
			.push((EntityRef*)(&ref), lua::Metatables::ENTITY_REF)
			.push(duration)
			.push(&pushVector, lua::Metatables::VECTOR)
			.push(takeImpactDamage)
			.call(1);

		if (!results) {
			if (lua_istable(L, -1)) {
				const uint32_t len = (uint32_t)lua_rawlen(L, -1);
				if (len > 0)
					duration = lua::callbacks::ToInteger(L, 1);
				if (len > 1) {
					lua_pushinteger(L, 2);
					lua_gettable(L, -2);
					pushVector = *lua::GetLuabridgeUserdata<Vector*>(L, -1, lua::Metatables::VECTOR, "Vector");
					lua_pop(L, 1);
				}
				if (len > 2)
					takeImpactDamage = lua::callbacks::ToBoolean(L, 3);
			}
			else if (lua_isinteger(L, -1)) {
				duration = (int)lua_tointeger(L, -1);
			}
			else if (lua_isboolean(L, -1))
			{
				if (!lua_toboolean(L, -1)) {
					return;
				}
			}
		}
	}

	super(ref, pushVector, duration, takeImpactDamage);

	const int postCallbackId = 1466;

	if (CallbackState.test(postCallbackId - 1000)) {
		lua_State* L = g_LuaEngine->_state;
		lua::LuaStackProtector protector(L);
		lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);

		lua::LuaResults result = lua::LuaCaller(L).push(postCallbackId)
			.push(statusId)
			.push(statusId)
			.push(this, lua::Metatables::ENTITY)
			.push((EntityRef*)(&ref), lua::Metatables::ENTITY_REF)
			.push(duration)
			.push(&pushVector, lua::Metatables::VECTOR)
			.push(takeImpactDamage)
			.call(1);
	}
}

HOOK_METHOD(Entity, AddSlowing, (const EntityRef& ref, int duration, float amount, ColorMod color, bool ignoreBossStatusCooldown) -> void) {
	const int preCallbackId = 1465;
	const int statusId = 14;

	if (CallbackState.test(preCallbackId - 1000)) {
		lua_State* L = g_LuaEngine->_state;
		lua::LuaStackProtector protector(L);
		lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);

		lua::LuaResults results = lua::LuaCaller(L).push(preCallbackId)
			.push(statusId)
			.push(statusId)
			.push(this, lua::Metatables::ENTITY)
			.push((EntityRef*)(&ref), lua::Metatables::ENTITY_REF)
			.push(duration)
			.push(amount)
			.push(&color, lua::Metatables::COLOR)
			.push(ignoreBossStatusCooldown)
			.call(1);

		if (!results) {
			if (lua_istable(L, -1)) {
				const uint32_t len = (uint32_t)lua_rawlen(L, -1);
				if (len > 0)
					duration = lua::callbacks::ToInteger(L, 1);
				if (len > 1)
					amount = (float)lua::callbacks::ToNumber(L, 2);
				if (len > 2) {
					lua_pushinteger(L, 3);
					lua_gettable(L, -2);
					color = *lua::GetLuabridgeUserdata<ColorMod*>(L, -1, lua::Metatables::COLOR, "Color");
					lua_pop(L, 1);
				}
				if (len > 3)
					ignoreBossStatusCooldown = (bool)lua::callbacks::ToBoolean(L, 4);
			}
			else if (lua_isinteger(L, -1)) {
				duration = (int)lua_tointeger(L, -1);
			}
			else if (lua_isboolean(L, -1))
			{
				if (!lua_toboolean(L, -1)) {
					return;
				}
			}
		}
	}

	super(ref, duration, amount, color, ignoreBossStatusCooldown);

	const int postCallbackId = 1466;

	if (CallbackState.test(postCallbackId - 1000)) {
		lua_State* L = g_LuaEngine->_state;
		lua::LuaStackProtector protector(L);
		lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);

		lua::LuaResults results = lua::LuaCaller(L).push(postCallbackId)
			.push(statusId)
			.push(statusId)
			.push(this, lua::Metatables::ENTITY)
			.push((EntityRef*)(&ref), lua::Metatables::ENTITY_REF)
			.push(duration)
			.push(amount)
			.push(&color, lua::Metatables::COLOR)
			.push(ignoreBossStatusCooldown)
			.call(1);
	}
}

EntityRef* lastSource = nullptr;

HOOK_METHOD(Entity, Kill, (EntityRef* source) -> void) {
	lastSource = source;
	super(source);
	lastSource = nullptr;
}

//POST_ENTITY_KILL reimplementation (id: 68)
HOOK_STATIC(LuaEngine, PostEntityKill, (Entity* ent) -> void, __stdcall) {
	const int callbackid = 68;
	if (VanillaCallbackState.test(callbackid)) {
		lua_State* L = g_LuaEngine->_state;
		lua::LuaStackProtector protector(L);

		lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);

		lua::LuaResults result = lua::LuaCaller(L).push(callbackid)
			.push(ent->_type)
			.push(ent, lua::Metatables::ENTITY)
			.push(lastSource, lua::Metatables::ENTITY_REF)
			.call(1);
	}
}