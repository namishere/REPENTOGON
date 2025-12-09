#include "../CustomCallbacks.h"
#include "../CustomCallbacksASM.h"

#include "../../Patches/XMLData.h"
#include "../../Patches/EntityPlus.h"

#include "ASMPatcher.hpp"
#include "ASMDefinition.h"

#include "Log.h"

//PRE/POST_ADD_COLLECTIBLE (1004/1005)
void ProcessPostAddCollectible(int type, int charge, bool firsttime, int slot, int vardata, Entity_Player* player) {
	const int callbackid = 1005;
	if (CallbackState.test(callbackid - 1000)) {
		lua_State* L = g_LuaEngine->_state;
		lua::LuaStackProtector protector(L);
		lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);

		lua::LuaCaller(L).push(callbackid)
			.push(type)
			.push(type)
			.push(charge)
			.push(firsttime)
			.push(slot)
			.push(vardata)
			.push(player, lua::Metatables::ENTITY_PLAYER)
			.call(1);
	}
}

HOOK_METHOD(Entity_Player, AddCollectible, (int type, int charge, bool firsttime, int slot, int vardata, int unk) -> void) {
	const int callbackid = 1004;
	if (CallbackState.test(callbackid - 1000)) {

		lua_State* L = g_LuaEngine->_state;
		lua::LuaStackProtector protector(L);
		lua::LuaCaller caller(L);

		lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);

		lua::LuaResults res = caller.push(callbackid)
			.push(type)
			.push(type)
			.push(charge)
			.push(firsttime)
			.push(slot)
			.push(vardata)
			.push(this, lua::Metatables::ENTITY_PLAYER)
			.call(1);

		if (!res) {
			if (lua_istable(L, -1)) {
				int result[5] = { type, charge, firsttime, slot, vardata };
				for (int i = 1; i <= 5; i++) {
					lua_pushinteger(L, i);
					lua_gettable(L, -2);
					if (i == 3 && lua_isboolean(L, -1)) {  // I   need to check the type
						result[i - 1] = lua_toboolean(L, -1);
					}
					else if (i != 3 && lua_isinteger(L, -1)) {
						result[i - 1] = (int)lua_tointeger(L, -1);
					}
					lua_pop(L, 1);
				}
				super(result[0], result[1], result[2], result[3], result[4], unk);
				ProcessPostAddCollectible(result[0], result[1], result[2], result[3], result[4], this);
				return;
			}
			else if (lua_isboolean(L, -1))
			{
				if (!lua_toboolean(L, -1)) {
					return;
				}
			}
			else if (lua_isinteger(L, -1))
			{
				super((int)lua_tointeger(L, -1), charge, firsttime, slot, vardata, unk);
				ProcessPostAddCollectible((int)lua_tointeger(L, -1), charge, firsttime, slot, vardata, this);
				return;
			}
		}
	}

	super(type, charge, firsttime, slot, vardata, unk);
	ProcessPostAddCollectible(type, charge, firsttime, slot, vardata, this);
}

// PRE_PLAYER_TAKE_DMG
// (Runs before holy mantle, etc)
HOOK_METHOD(Entity_Player, TakeDamage, (float damage, unsigned long long damageFlags, EntityRef* source, int damageCountdown) -> bool) {
	const int callbackid = 1008;
	if (CallbackState.test(callbackid - 1000)) {
		lua_State* L = g_LuaEngine->_state;
		lua::LuaStackProtector protector(L);
		lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);
		lua::LuaResults lua_result = lua::LuaCaller(L).push(callbackid)
			.push(*this->GetVariant())
			.push(this, lua::Metatables::ENTITY_PLAYER)
			.push(damage)
			.push(damageFlags)
			.push(source, lua::Metatables::ENTITY_REF)
			.push(damageCountdown)
			.call(1);

		if (!lua_result && lua_isboolean(L, -1) && lua_toboolean(L, -1) == false) {
			return false;
		}
	}

	return super(damage, damageFlags, source, damageCountdown);
}

// PRE/POST_PLAYER_ADD_HEARTS
std::optional<int> PreAddHeartsCallbacks(Entity_Player* player, int hearts, int heartcallbackid, std::optional<bool> boolval) {
	const int callbackid = 1009;

	lua_State* L = g_LuaEngine->_state;
	lua::LuaStackProtector protector(L);

	lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);

	lua::LuaCaller caller = lua::LuaCaller(L).push(callbackid)
		.push(heartcallbackid)
		.push(player, lua::Metatables::ENTITY_PLAYER)
		.push(hearts)
		.push(heartcallbackid);

	if (boolval == std::nullopt) {
		caller = caller.pushnil();
	}
	else {
		caller = caller.push(boolval.value());
	}

	lua::LuaResults result = caller.call(1);

	if (!result) {
		if (lua_isinteger(L, -1)) {
			return (int)lua_tointeger(L, -1);
		}
	}
	return std::nullopt;
}

void PostAddHeartsCallbacks(Entity_Player* player, int hearts, int heartcallbackid, std::optional<bool> boolval) {
	const int callbackid = 1010;

	lua_State* L = g_LuaEngine->_state;
	lua::LuaStackProtector protector(L);

	lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);

	lua::LuaCaller caller = lua::LuaCaller(L).push(callbackid)
		.push(heartcallbackid)
		.push(player, lua::Metatables::ENTITY_PLAYER)
		.push(hearts)
		.push(heartcallbackid);

	if (boolval == std::nullopt) {
		caller = caller.pushnil();
	}
	else {
		caller = caller.push(boolval.value());
	}

	lua::LuaResults result = caller.call(1);

	return;
}

HOOK_METHOD(Entity_Player, AddHearts, (int hearts, bool unk, bool retBool) -> void) {	//red hp
	if (!CallbackState.test(1009 - 1000)) {
		super(hearts, unk, retBool);
	}
	else {
		std::optional<int> heartcount = PreAddHeartsCallbacks(this, hearts, 1 << 0, std::nullopt);	//do not pass unk
		hearts = heartcount.value_or(hearts);
		super(hearts, unk, retBool);
	}

	if (CallbackState.test(1010 - 1000)) {
		PostAddHeartsCallbacks(this, hearts, 1 << 0, std::nullopt);
	}
}

HOOK_METHOD(Entity_Player, AddMaxHearts, (int amount, bool ignoreKeeper) -> void) {	//max hearts
	if (CallbackState.test(1009 - 1000)) {
		std::optional<int> heartcount = PreAddHeartsCallbacks(this, amount, 1 << 1, ignoreKeeper);
		amount = heartcount.value_or(amount);
	}

	const int healthType = this->GetHealthType();
	const bool noHeartContainers = healthType == 1 || healthType == 2 || healthType == 4;
	if (noHeartContainers && amount < 0 && this->_maxHearts > 0) {
		// If the player has heart containers somehow when they shouldn't be able to, the game won't let you remove them.
		// This added logic allows "illegal" max hearts to be removed properly.
		// We do enforce that health type changes convert heart containers if necessary in the GetHealthType hook, but having
		// this logic as well allows mods to potentially convert the invalid health themselves if they want.
		trigger_max_hearts_removed(std::min(-amount, this->_maxHearts));
		this->_maxHearts = std::max(this->_maxHearts + amount, 0);
		this->_redHearts = std::min(this->_redHearts, this->_maxHearts + this->_boneHearts * 2);
		AdjustBlackHearts();
		update_greeds_gullet();
		update_red_hearts();
		update_golden_hearts(false);
		update_bone_hearts();
	}
	else {
		super(amount, ignoreKeeper);
	}

	if (CallbackState.test(1010 - 1000)) {
		PostAddHeartsCallbacks(this, amount, 1 << 1, ignoreKeeper);
	}
}

HOOK_METHOD(Entity_Player, AddSoulHearts, (int amount, bool unk) -> void) {	//soul hp
	if (CallbackState.test(1009 - 1000)) {
		std::optional<int> heartcount = PreAddHeartsCallbacks(this, amount, 1 << 2, std::nullopt);
		amount = heartcount.value_or(amount);
	}

	// Failsafe for the possibility of the forgotten having soul hearts, which is not supposed to happen since AddSoulHearts redirects to The Soul.
	// In this situation the soul hearts on The Forgotten would be impossible to remove for the same reason.
	// This was previously only known to happen via the Revive function, which was fixed, but still putting a failsafe here just in case.
	// Allow "illegal" soul hearts to be removed from the forgotten if they happen to exist. Ideally this should never happen.
	if (this->GetPlayerType() == PLAYER_THEFORGOTTEN && amount < 0 && this->_soulHearts > 0) {
		int illegalSoulHearts = this->_soulHearts;
		this->_soulHearts = 0;
		if (amount < -illegalSoulHearts) {
			super(amount + illegalSoulHearts, unk);
		}
	}
	else {
		super(amount, unk);
	}

	if (CallbackState.test(1010 - 1000)) {
		PostAddHeartsCallbacks(this, amount, 1 << 2, std::nullopt);
	}
	return;
}


HOOK_METHOD(Entity_Player, AddBlackHearts, (int amount) -> void) {	//black
	if (!CallbackState.test(1009 - 1000)) {
		super(amount);
	}
	else {
		std::optional<int> heartcount = PreAddHeartsCallbacks(this, amount, 1 << 3, std::nullopt);
		amount = heartcount.value_or(amount);
		super(amount);
	}
	if (CallbackState.test(1010 - 1000)) {
		PostAddHeartsCallbacks(this, amount, 1 << 3, std::nullopt);
	}
}

HOOK_METHOD(Entity_Player, AddEternalHearts, (int amount) -> void) {	//eternal
	if (!CallbackState.test(1009 - 1000) && !CallbackState.test(1010 - 1000)) {
		super(amount);
	}
	else {
		std::optional<int> heartcount = PreAddHeartsCallbacks(this, amount, 1 << 4, std::nullopt);
		amount = heartcount.value_or(amount);
		super(amount);
	}
	if (CallbackState.test(1010 - 1000)) {
		PostAddHeartsCallbacks(this, amount, 1 << 4, std::nullopt);
	}
}

HOOK_METHOD(Entity_Player, AddGoldenHearts, (int amount, bool retBool) -> void) {	//golden
	if (!CallbackState.test(1009 - 1000)) {
		super(amount, retBool);
	}
	else {
		std::optional<int> heartcount = PreAddHeartsCallbacks(this, amount, 1 << 5, std::nullopt);
		amount = heartcount.value_or(amount);
		super(amount, retBool);
	}
	if (CallbackState.test(1010 - 1000)) {
		PostAddHeartsCallbacks(this, amount, 1 << 5, std::nullopt);
	}
}

HOOK_METHOD(Entity_Player, AddBoneHearts, (int amount) -> void) {	//bone
	if (!CallbackState.test(1009 - 1000)) {
		super(amount);
	}
	else {
		std::optional<int> heartcount = PreAddHeartsCallbacks(this, amount, 1 << 6, std::nullopt);
		amount = heartcount.value_or(amount);
		super(amount);
	}
	if (CallbackState.test(1010 - 1000)) {
		PostAddHeartsCallbacks(this, amount, 1 << 6, std::nullopt);
	}
	return;
}

HOOK_METHOD(Entity_Player, AddRottenHearts, (int amount, bool unk) -> void) {	//rotten
	if (CallbackState.test(1009 - 1000)) {
		std::optional<int> heartcount = PreAddHeartsCallbacks(this, amount, 1 << 7, std::nullopt);	//do not pass unk
		amount = heartcount.value_or(amount);
	}

	// Fix a vanilla oversight where _rottenHearts can be set to a negative value.
	if (amount < -this->_rottenHearts) {
		super(-this->_rottenHearts, unk);
	}
	else {
		super(amount, unk);
	}

	if (CallbackState.test(1010 - 1000)) {
		PostAddHeartsCallbacks(this, amount, 1 << 7, std::nullopt);
	}
}

HOOK_METHOD(Entity_Player, AddBrokenHearts, (int amount) -> void) {	//broken
	if (!CallbackState.test(1009 - 1000)) {
		super(amount);
	}
	else {
		std::optional<int> heartcount = PreAddHeartsCallbacks(this, amount, 1 << 8, std::nullopt);
		amount = heartcount.value_or(amount);
		super(amount);
	}
	if (CallbackState.test(1010 - 1000)) {
		PostAddHeartsCallbacks(this, amount, 1 << 8, std::nullopt);
	}
}


//PRE/POST_ENTITY_THROW (1040/1041)
void ProcessPostEntityThrow(Vector* Velocity, Entity_Player* player, Entity* ent) {
	const int callbackid = 1041;
	if (CallbackState.test(callbackid - 1000)) {
		lua_State* L = g_LuaEngine->_state;
		lua::LuaStackProtector protector(L);
		lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);

		lua::LuaCaller(L).push(callbackid)
			//.push(ent->GetType())
			.pushnil()
			.push(player, lua::Metatables::ENTITY_PLAYER)
			.push(ent, lua::Metatables::ENTITY)
			.pushUserdataValue(*Velocity, lua::Metatables::VECTOR)
			.call(1);
	}
}

HOOK_METHOD(Entity_Player, ThrowHeldEntity, (Vector* Velocity) -> Entity*) {
	if (!CallbackState.test(1040 - 1000) && !CallbackState.test(1041 - 1000)) {
		return super(Velocity);
	}
	lua_State* L = g_LuaEngine->_state;
	Entity* heldEntity = this->GetHeldEntity();
	lua::LuaStackProtector protector(L);

	lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);

	lua::LuaResults results = lua::LuaCaller(L).push(1040)
		//.push((*heldEntity)->GetType())
		.pushnil()
		.push(this, lua::Metatables::ENTITY_PLAYER)
		.push(heldEntity, lua::Metatables::ENTITY)
		.pushUserdataValue(*Velocity, lua::Metatables::VECTOR)
		.call(1);

	if (!results) {
		if (lua_isuserdata(L, -1)) {
			Velocity = lua::GetLuabridgeUserdata<Vector*>(L, -1, lua::Metatables::VECTOR, "Vector");
			Entity* res = super(Velocity);
			ProcessPostEntityThrow(Velocity, this, res);
			return res;
		}
		else {
			Entity* res = super(Velocity);
			ProcessPostEntityThrow(Velocity, this, res);
			return res;
		}
	}
	else
	{
		return super(Velocity);
	}
}
//PRE/POST_ENTITY_THROW end

//PLAYER_INIT_POST_LEVEL_INIT_STATS (1042)
HOOK_METHOD(Entity_Player, InitPostLevelInitStats, () -> void) {
	const int callbackid = 1042;
	super();
	if (CallbackState.test(callbackid - 1000)) {
		lua_State* L = g_LuaEngine->_state;
		lua::LuaStackProtector protector(L);

		lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);

		Entity_Player* ent = (Entity_Player*)this;

		lua::LuaCaller(L).push(callbackid)
			.push(this->GetPlayerType())
			.push(ent, lua::Metatables::ENTITY_PLAYER)
			.call(1);
	}
}

//PRE_USE_CARD (id: 1064)
HOOK_METHOD(Entity_Player, UseCard, (int cardType, unsigned int useFlag) -> void) {
	const int callbackid = 1064;
	if (!CallbackState.test(callbackid - 1000)) { return super(cardType, useFlag); }
	lua_State* L = g_LuaEngine->_state;
	lua::LuaStackProtector protector(L);

	lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);

	Entity_Player* plr = (Entity_Player*)this;
	lua::LuaResults result = lua::LuaCaller(L).push(callbackid)
		.push(cardType)
		.push(cardType)
		.push(plr, lua::Metatables::ENTITY_PLAYER)
		.push(useFlag)
		.call(1);

	if (!result) {
		if (lua_isboolean(L, -1)) {
			if (lua_toboolean(L, -1)) {
				return;
			}
		}
		else {
			super(cardType, useFlag);
		}
	}
}


//(PRE_)USE_PILL (id: 1065/10)
HOOK_METHOD(Entity_Player, UsePill, (int pillEffect, int pillColor, unsigned int useFlag) -> void) {
	// MC_PRE_USE_PILL
	const int callbackid1 = 1065;
	lua_State* L = g_LuaEngine->_state;
	if (CallbackState.test(callbackid1 - 1000)) {

		lua::LuaStackProtector protector(L);

		lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);

		lua::LuaResults result = lua::LuaCaller(L).push(callbackid1)
			.push(pillEffect)
			.push(pillEffect)
			.push(pillColor)
			.push(this, lua::Metatables::ENTITY_PLAYER)
			.push(useFlag)
			.call(1);

		if (!result) {
			if (lua_isboolean(L, -1)) {
				if (lua_toboolean(L, -1)) {
					return;
				}
			}
		}
	}
	super(pillEffect, pillColor, useFlag);

	// MC_USE_PILL re-implementation
	const int callbackid2 = 10;
	if (VanillaCallbackState.test(10)) {
		lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);
		lua::LuaResults postResult = lua::LuaCaller(L).push(callbackid2)
			.push(pillEffect)
			.push(pillEffect)
			.push(this, lua::Metatables::ENTITY_PLAYER)
			.push(useFlag)
			.push(pillColor)
			.call(1);
	}
}

// Kill the original MC_USE_PILL callback.
HOOK_METHOD(LuaEngine, UsePill, (int pillEffect, Entity_Player* player, unsigned int useFlags) -> void) {}

// MC_PLAYER_GET_HEALTH_TYPE (1067) and MC_PRE_PLAYER_HEALTH_TYPE_CHANGE (1128)
HOOK_METHOD(Entity_Player, GetHealthType, () -> int) {
	int vanillaHealthType = super();
	int defaultHealthType = vanillaHealthType;

	// Check for HealthType specified in players.xml
	XMLAttributes& playerXML = XMLStuff.PlayerData->GetNodeById(this->GetPlayerType());
	if (!playerXML["healthtype"].empty()) {
		const int xmlHealthType = stoi(playerXML["healthtype"]);
		if (xmlHealthType >= 0 && xmlHealthType <= 4) {
			defaultHealthType = xmlHealthType;
		}
	}

	EntityPlayerPlus* playerPlus = GetEntityPlayerPlus(this);

	if (!playerPlus || playerPlus->disableHealthTypeModification) {
		return defaultHealthType;
	}
	else if (playerPlus->evaluatingHealthType) {
		// Prevent recursion.
		return playerPlus->previousHealthType > -1 ? playerPlus->previousHealthType : defaultHealthType;
	}

	playerPlus->evaluatingHealthType = true;

	int previousHealthType = vanillaHealthType;

	if (playerPlus->previousHealthType > -1) {
		previousHealthType = playerPlus->previousHealthType;
	}

	int healthType = defaultHealthType;

	if (playerPlus && playerPlus->customCacheResults.find("healthtype") != playerPlus->customCacheResults.end()) {
		const int cacheHealthType = (int)playerPlus->customCacheResults["healthtype"];
		if (cacheHealthType >= 0 && cacheHealthType <= 4) {
			healthType = cacheHealthType;
		}
	}

	// MC_PLAYER_GET_HEALTH_TYPE
	const int callbackid = 1067;
	if (CallbackState.test(callbackid - 1000)) {
		lua_State* L = g_LuaEngine->_state;
		lua::LuaStackProtector protector(L);

		lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);

		lua::LuaResults result = lua::LuaCaller(L).push(callbackid)
			.push(this->GetPlayerType())
			.push(this, lua::Metatables::ENTITY_PLAYER)
			.push(previousHealthType)
			.push(defaultHealthType)
			.call(1);

		if (!result && lua_isinteger(L, -1)) {
			const int luaHealthType = (int)lua_tointeger(L, -1);
			if (luaHealthType >= 0 && luaHealthType <= 4) {
				healthType = luaHealthType;
			}
		}
	}

	// If the player's health type changes dynamically, convert their health as necessary to avoid bugs from health they should not be able to have.
	if (healthType != previousHealthType) {
		// Update this right away to mitigate weirdness from any recursive calls.
		playerPlus->previousHealthType = healthType;

		bool convertHeartContainers = true;

		// MC_PLAYER_HEALTH_TYPE_CHANGE
		const int callbackid = 1128;
		if (CallbackState.test(callbackid - 1000)) {
			lua_State* L = g_LuaEngine->_state;
			lua::LuaStackProtector protector(L);

			lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);

			lua::LuaCaller(L).push(callbackid)
				.push(this->GetPlayerType())
				.push(this, lua::Metatables::ENTITY_PLAYER)
				.push(healthType)
				.push(previousHealthType)
				.push(defaultHealthType)
				.call(1);
		}

		if (healthType == 1) {  // Soul
			this->_redHearts = 0;
			this->_rottenHearts = 0;
			if (this->_maxHearts > 0) {
				const int oldMaxHearts = this->_maxHearts;
				this->trigger_max_hearts_removed(oldMaxHearts);
				this->_maxHearts = 0;
				if (convertHeartContainers) {
					this->_soulHearts += oldMaxHearts;
					// Shift masks to make it seem like the heart containers were converted "in place".
					const int shift = oldMaxHearts / 2;
					this->_blackHearts <<= shift;
					this->_boneHeartsMask <<= shift;
				}
				else if (this->_soulHearts == 0 && this->_boneHearts == 0) {
					this->_soulHearts = 1;
				}
			}
		}
		else if (healthType == 2) {  // No Health
			this->_rottenHearts = 0;
			this->_boneHeartsMask = 0;
			this->_boneHearts = 0;
			this->_eternalHearts = 0;
			this->_redHearts = 0;
			this->_blackHearts = 0;
			this->_soulHearts = 1;
			if (this->_maxHearts > 0) {
				this->trigger_max_hearts_removed(this->_maxHearts);
				this->_maxHearts = 0;
			}
		}
		else if (healthType == 3) {  // Coin
			this->_rottenHearts = 0;
			this->_boneHeartsMask = 0;
			this->_boneHearts = 0;
			this->_soulHearts = 0;
			this->_blackHearts = 0;
			if (this->_maxHearts == 0) {
				this->_maxHearts = 2;
			}
			if (this->_redHearts < 2) {
				this->_redHearts = 2;
			}
			else if (this->_redHearts % 2 != 0) {
				this->_redHearts++;
			}
		}
		else if (healthType == 4 && this->_maxHearts > 0) {  // Bone
			if (convertHeartContainers) {
				const int convertedBoneHearts = this->_maxHearts / 2;
				for (int i = 0; i < convertedBoneHearts; i++) {
					// Shift masks to make it seem like the heart containers were converted "in place".
					this->_boneHeartsMask <<= 1;
					this->_boneHeartsMask++;
					this->_boneHearts++;
				}
			}
			else if (this->_soulHearts == 0 && this->_boneHearts == 0) {
				if (this->_maxHearts > 2) {
					this->trigger_max_hearts_removed(this->_maxHearts - 2);
				}
				this->_boneHearts = 1;
				this->_boneHeartsMask = 1;
			}
			else {
				this->trigger_max_hearts_removed(this->_maxHearts);
			}
			this->_maxHearts = 0;

			const int newMax = this->_boneHearts * 2;
			if (this->_redHearts > newMax) {
				this->_redHearts = newMax;
			}
		}

		this->AdjustBlackHearts();
		this->update_greeds_gullet();
		this->update_red_hearts();
		this->update_bone_hearts();
		//this->update_golden_hearts();
	}

	playerPlus->evaluatingHealthType = false;

	return healthType;
}

HOOK_STATIC(LuaEngine, PostPlayerInit, (Entity_Player* player) -> void, _stdcall) {
	player->GetHealthType();  // Trigger GetHealthType callback on init.
	super(player);
}

//PRE_PLAYER_RENDER (id: 1082)
HOOK_METHOD(Entity_Player, Render, (Vector* offset) -> void) {
	const int callbackid = 1082;
	if (CallbackState.test(callbackid - 1000)) {
		lua_State* L = g_LuaEngine->_state;
		lua::LuaStackProtector protector(L);

		lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);

		lua::LuaResults result = lua::LuaCaller(L).push(callbackid)
			.push(*this->GetVariant())
			.push(this, lua::Metatables::ENTITY_PLAYER)
			.pushUserdataValue(*offset, lua::Metatables::VECTOR)
			.call(1);

		if (!result) {
			if (lua_isboolean(L, -1)) {
				if (!lua_toboolean(L, -1)) {
					return;
				}
			}
			else if (lua_isuserdata(L, -1)) {
				offset = lua::GetLuabridgeUserdata<Vector*>(L, -1, lua::Metatables::VECTOR, "Vector");
			}
		}
	}
	super(offset);
}

void postrenderbodyhead(const int callbackid, Entity_Player* playa, Vector* x) {
	if (CallbackState.test(callbackid - 1000)) {
		lua_State* L = g_LuaEngine->_state;
		lua::LuaStackProtector protector(L);

		lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);

		lua::LuaResults result = lua::LuaCaller(L).push(callbackid)
			.push(playa->GetPlayerType())
			.push(playa, lua::Metatables::ENTITY_PLAYER)
			.pushUserdataValue(*x, lua::Metatables::VECTOR)
			.call(1);
	}
}

//RenderHead Callback (id: 1038/1045)
HOOK_METHOD(Entity_Player, RenderHead, (Vector* x) -> void) {
	const int callbackid = 1038;
	if (CallbackState.test(callbackid - 1000)) {
		lua_State* L = g_LuaEngine->_state;
		lua::LuaStackProtector protector(L);

		lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);

		lua::LuaResults result = lua::LuaCaller(L).push(callbackid)
			.push(this->GetPlayerType())
			.push(this, lua::Metatables::ENTITY_PLAYER)
			.pushUserdataValue(*x, lua::Metatables::VECTOR)
			.call(1);

		if (!result) {
			if (lua_isuserdata(L, -1)) {
				Vector* p = lua::GetLuabridgeUserdata<Vector*>(L, -1, lua::Metatables::VECTOR, "Vector");
				super(p);
				postrenderbodyhead(1045, this, p);
				return;
			}
			else if (lua_isboolean(L, -1)) {
				if (!lua_toboolean(L, -1)) {
					return;
				}
			}
		}
	}
	super(x);
	postrenderbodyhead(1045, this, x);
}

//PRE_POST Renderbody Callback (id: 1039/1046)
HOOK_METHOD(Entity_Player, RenderBody, (Vector* x) -> void) {
	const int callbackid = 1039;
	if (CallbackState.test(callbackid - 1000)) {
		lua_State* L = g_LuaEngine->_state;
		lua::LuaStackProtector protector(L);

		lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);

		lua::LuaResults result = lua::LuaCaller(L).push(callbackid)
			.push(this->GetPlayerType())
			.push(this, lua::Metatables::ENTITY_PLAYER)
			.pushUserdataValue(*x, lua::Metatables::VECTOR)
			.call(1);

		if (!result) {
			if (lua_isuserdata(L, -1)) {
				Vector* p = lua::GetLuabridgeUserdata<Vector*>(L, -1, lua::Metatables::VECTOR, "Vector");
				super(p);
				postrenderbodyhead(1046, this, p);
				return;
			}
			else if (lua_isboolean(L, -1)) {
				if (!lua_toboolean(L, -1)) {
					return;
				}
			}
		}
	}
	super(x);
	postrenderbodyhead(1046, this, x);
}

//PRE/POST_PLAYER_TRIGGER_ROOM_CLEAR (id: 1069 / 1138)
HOOK_METHOD(Entity_Player, TriggerRoomClear, () -> void) {
	const int callbackid = 1069;
	if (CallbackState.test(callbackid - 1000)) {
		lua_State* L = g_LuaEngine->_state;
		lua::LuaStackProtector protector(L);

		lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);

		lua::LuaResults result = lua::LuaCaller(L).push(callbackid)
			.push(*this->GetVariant())
			.push(this, lua::Metatables::ENTITY_PLAYER)
			.call(1);


		if (!result) {
			if (lua_isboolean(L, -1)) {
				if (!lua_toboolean(L, -1)) {
					return;
				}
			}
		}

	}

	super();

	const int callbackid2 = 1138;
	if (CallbackState.test(callbackid2 - 1000)) {
		lua_State* L = g_LuaEngine->_state;
		lua::LuaStackProtector protector(L);

		lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);

		lua::LuaResults postResult = lua::LuaCaller(L).push(callbackid2)
			.push(*this->GetVariant())
			.push(this, lua::Metatables::ENTITY_PLAYER)
			.call(1);
	}
}

// MC_PLAYER_GET_ACTIVE_MAX_CHARGE (below) can get triggered multiple times in a single call to some functions.
// Some result caching is done here specifically for those functions, to reduce how many times the callback runs.
// Unfortunately these callbacks can still run quite a few times per frame in some situations.
bool cacheMaxChargeCallback = false;
std::unordered_map<int, int> cachedMaxCharge;

HOOK_METHOD(Entity_Player, ControlActiveItem, (int slot) -> void) {
	cacheMaxChargeCallback = true;
	cachedMaxCharge.clear();

	super(slot);

	cacheMaxChargeCallback = false;
	cachedMaxCharge.clear();
}

HOOK_METHOD(Entity_Player, AddActiveCharge, (int charge, int slot, bool flashHUD, bool overcharge, bool force) -> int) {
	cacheMaxChargeCallback = true;
	cachedMaxCharge.clear();

	const int result = super(charge, slot, flashHUD, overcharge, force);

	cacheMaxChargeCallback = false;
	cachedMaxCharge.clear();

	return result;
}

HOOK_METHOD(PlayerHUD, RenderActiveItem, (unsigned int activeSlot, const Vector& pos, int playerHudLayout, float size, float alpha, bool unused) -> void) {
	cacheMaxChargeCallback = true;
	cachedMaxCharge.clear();

	super(activeSlot, pos, playerHudLayout, size, alpha, unused);

	cacheMaxChargeCallback = false;
	cachedMaxCharge.clear();
}

//PLAYER_GET_ACTIVE_MAX_CHARGE (id: 1072)
HOOK_OVERLOADED_METHOD(Entity_Player, GetActiveMaxCharge, int, (int, int), (int item, int vardata) -> int) {
	const int normalMaxCharge = super(item, vardata);

	const int callbackid = 1072;
	if (item != 0 && CallbackState.test(callbackid - 1000)) {
		if (cacheMaxChargeCallback && cachedMaxCharge.find(item) != cachedMaxCharge.end()) {
			return cachedMaxCharge[item];
		}
		else {
			lua_State* L = g_LuaEngine->_state;
			lua::LuaStackProtector protector(L);

			lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);

			lua::LuaResults result = lua::LuaCaller(L).push(callbackid)
				.push(item)
				.push(item)
				.push(this, lua::Metatables::ENTITY_PLAYER)
				.push(vardata)
				.push(normalMaxCharge)
				.call(1);

			if (!result && lua_isinteger(L, -1)) {
				const int newMaxCharge = std::max((int)lua_tointeger(L, -1), 0);
				if (cacheMaxChargeCallback) {
					cachedMaxCharge[item] = newMaxCharge;
				}
				return newMaxCharge;
			}
		}
	}

	return normalMaxCharge;
}

//PLAYER_GET_ACTIVE_MIN_USABLE_CHARGE (id: 1073)
HOOK_METHOD(Entity_Player, GetActiveMinUsableCharge, (int slot) -> int) {
	const int normalMinCharge = super(slot);

	const int callbackid = 1073;
	if (this->GetActiveItem(slot) != 0 && CallbackState.test(callbackid - 1000)) {
		lua_State* L = g_LuaEngine->_state;
		lua::LuaStackProtector protector(L);

		lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);

		lua::LuaResults result = lua::LuaCaller(L).push(callbackid)
			.push(this->GetActiveItem(slot))
			.push(slot)
			.push(this, lua::Metatables::ENTITY_PLAYER)
			.push(normalMinCharge)
			.call(1);

		if (!result && lua_isinteger(L, -1)) {
			return std::max((int)lua_tointeger(L, -1), 0);
		}
	}

	return normalMinCharge;
}

//PLAYER_GET_HEART_LIMIT (id: 1074)
HOOK_METHOD(Entity_Player, GetHealthLimit, (bool keeper) -> int) {
	const int callbackid = 1074;
	if (CallbackState.test(callbackid - 1000)) {
		lua_State* L = g_LuaEngine->_state;
		lua::LuaStackProtector protector(L);

		lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);

		lua::LuaResults result = lua::LuaCaller(L).push(callbackid)
			.push(this->GetPlayerType())
			.push(this, lua::Metatables::ENTITY_PLAYER)
			.push(super(keeper))
			.push(keeper)
			.call(1);

		if (!result) {
			if (lua_isinteger(L, -1)) {
				return (int)lua_tointeger(L, -1);
			}
		}
	}
	return super(keeper);
}

//POST_PLAYER_NEW_ROOM_TEMP_EFFECTS (id: 1077)
HOOK_METHOD(Entity_Player, TriggerNewRoom_TemporaryEffects, () -> void) {
	super();

	const int callbackid = 1077;
	if (CallbackState.test(callbackid - 1000)) {
		lua_State* L = g_LuaEngine->_state;
		lua::LuaStackProtector protector(L);

		lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);

		lua::LuaResults result = lua::LuaCaller(L).push(callbackid)
			.push(this->GetPlayerType())
			.push(this, lua::Metatables::ENTITY_PLAYER)
			.call(1);
	}
}

//POST_PLAYER_NEW_LEVEL (id: 1078)
HOOK_METHOD(Entity_Player, TriggerNewStage, (bool FromPlayerUpdate) -> void) {

	super(FromPlayerUpdate);
	const int callbackid = 1078;
	if (CallbackState.test(callbackid - 1000)) {
		lua_State* L = g_LuaEngine->_state;
		lua::LuaStackProtector protector(L);

		lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);

		lua::LuaResults result = lua::LuaCaller(L).push(callbackid)
			.push(this->GetPlayerType())
			.push(this, lua::Metatables::ENTITY_PLAYER)
			.push(FromPlayerUpdate)
			.push(_postLevelInitFinished)
			.call(1);
	}
}

//PRE_PLAYER_APPLY_INNATE_COLLECTIBLE_NUM (1092)
HOOK_METHOD(Entity_Player, GetCollectibleNum, (int CollectibleID, bool OnlyCountTrueItems) -> int) {
	const int callbackid = 1092;
	int originalCount = super(CollectibleID, OnlyCountTrueItems);
	int modCount = 0;
	if (CallbackState.test(callbackid - 1000)) {
		lua_State* L = g_LuaEngine->_state;
		lua::LuaStackProtector protector(L);

		lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);

		lua::LuaResults result = lua::LuaCaller(L).push(callbackid)
			.pushnil()
			.push(modCount)
			.push(this, lua::Metatables::ENTITY_PLAYER)
			.push(CollectibleID)
			.push(OnlyCountTrueItems)
			.call(1);

		if (!result) {
			if (lua_isinteger(L, -1)) {
				modCount = (int)lua_tointeger(L, -1);
			}
		}
	}
	return originalCount + modCount;
}

//PRE_PLAYER_HAS_COLLECTIBLE (1093) [currently lags with enabled debug 12, unused]
/*HOOK_METHOD(Entity_Player, HasCollectible, (int CollectibleID, bool OnlyCountTrueItems) -> bool) {
	const int callbackid = 1093;

	if (CallbackState.test(callbackid - 1000)) {
		lua_State* L = g_LuaEngine->_state;
		lua::LuaStackProtector protector(L);

		lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);
		lua::LuaResults result = lua::LuaCaller(L).push(callbackid)
			.push(CollectibleID)
			.push(this, lua::Metatables::ENTITY_PLAYER)
			.push(CollectibleID)
			.push(OnlyCountTrueItems)
			.call(1);

		if (!result) {
			if (lua_isboolean(L, -1)) {
				return lua_toboolean(L, -1);
			}
		}
	}
	return super(CollectibleID, OnlyCountTrueItems);
}
*/

enum class eTriggerCollectibleRemovedFlags
{
	FLAG_REMOVE_FROM_PLAYER_FORM = 0,
	FLAG_WISP = 1,

	NUM_FLAGS
};

static constexpr uint32_t MC_TCR_FLAG_REMOVE_FROM_PLAYER_FORM = (uint32_t)eTriggerCollectibleRemovedFlags::FLAG_REMOVE_FROM_PLAYER_FORM;
static constexpr uint32_t MC_TCR_FLAG_WISP = (uint32_t)eTriggerCollectibleRemovedFlags::FLAG_WISP;
static constexpr uint32_t MC_TCR_NUM_FLAGS = (uint32_t)eTriggerCollectibleRemovedFlags::NUM_FLAGS;

static constexpr std::bitset<MC_TCR_NUM_FLAGS> DEFAULT_TRIGGER_COLLECTIBLE_REMOVED_CONTEXT = 1 << MC_TCR_FLAG_REMOVE_FROM_PLAYER_FORM;
static auto s_TriggerCollectibleRemovedContext = DEFAULT_TRIGGER_COLLECTIBLE_REMOVED_CONTEXT;

//POST_TRIGGER_COLLECTIBLE_REMOVED (1095) 
HOOK_METHOD(Entity_Player, TriggerCollectibleRemoved, (unsigned int collectibleID) -> void) {
	const auto flags = s_TriggerCollectibleRemovedContext;
	s_TriggerCollectibleRemovedContext = DEFAULT_TRIGGER_COLLECTIBLE_REMOVED_CONTEXT;

	super(collectibleID);
	const int callbackid = 1095;
	if (CallbackState.test(callbackid - 1000)) {
		lua_State* L = g_LuaEngine->_state;
		lua::LuaStackProtector protector(L);

		lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);

		lua::LuaResults result = lua::LuaCaller(L).push(callbackid)
			.push(collectibleID)
			.push(this, lua::Metatables::ENTITY_PLAYER)
			.push(collectibleID)
			.push(flags.test(MC_TCR_FLAG_REMOVE_FROM_PLAYER_FORM))
			.push(flags.test(MC_TCR_FLAG_WISP))
			.call(1);
	}
}

// __fastcall to simulate __thiscall
static void __fastcall asm_add_remove_collectible_context(Entity_Player& player, bool removeFromPlayerForm, uint32_t collectibleID) noexcept
{
	s_TriggerCollectibleRemovedContext.reset();
	s_TriggerCollectibleRemovedContext.set(MC_TCR_FLAG_REMOVE_FROM_PLAYER_FORM, removeFromPlayerForm);
	player.TriggerCollectibleRemoved(collectibleID);
}

static void Patch_PlayerRemoveCollectible_TriggerCollectibleRemoved() noexcept
{
	intptr_t addr = (intptr_t)sASMDefinitionHolder->GetDefinition(&AsmDefinitions::EntityPlayer_RemoveCollectible_TriggerCollectibleRemoved);
	ZHL::Log("[REPENTOGON] Patching Entity_Player::RemoveCollectible for MC_POST_TRIGGER_COLLECTIBLE_REMOVED at %p\n", addr);

	ASMPatch patch;

	intptr_t resumeAddr = addr + 5;
	constexpr size_t REMOVE_FROM_PLAYER_FORM_PARAM_NUMBER = 4;
	constexpr size_t REMOVE_FROM_PLAYER_FORM_EBP_OFFSET = REMOVE_FROM_PLAYER_FORM_PARAM_NUMBER * 4 + 4; // stack offset + function prologue

	patch.MoveFromMemory(ASMPatch::Registers::EBP, REMOVE_FROM_PLAYER_FORM_EBP_OFFSET, ASMPatch::Registers::EDX)
		.AddInternalCall(asm_add_remove_collectible_context)
		.AddRelativeJump((void*)resumeAddr);

	sASMPatcher.PatchAt((void*)addr, &patch);
}

// __fastcall to simulate __thiscall
static void __fastcall asm_add_remove_wisp_collectible_context(Entity_Player& player, void* unused_EDX, uint32_t collectibleID) noexcept
{
	s_TriggerCollectibleRemovedContext.reset();
	s_TriggerCollectibleRemovedContext.set(MC_TCR_FLAG_WISP, true);
	player.TriggerCollectibleRemoved(collectibleID);
}

static void Patch_PlayerRecomputeWispCollectibles_TriggerCollectibleRemoved() noexcept
{
	intptr_t addr = (intptr_t)sASMDefinitionHolder->GetDefinition(&AsmDefinitions::EntityPlayer_RecomputeWispCollectibles_TriggerCollectibleRemoved);
	ZHL::Log("[REPENTOGON] Patching Entity_Player::RecomputeWispCollectibles for MC_POST_TRIGGER_COLLECTIBLE_REMOVED at %p\n", addr);

	ASMPatch patch;
	patch.AddInternalCall(asm_add_remove_wisp_collectible_context);

	sASMPatcher.FlatPatch((void*)addr, &patch);
}

//POST_TRIGGER_TRINKET_ADDED (1096) 
HOOK_METHOD(Entity_Player, TriggerTrinketAdded, (unsigned int trinketID, bool firstTimePickingUp) -> void) {
	super(trinketID, firstTimePickingUp);
	const int callbackid = 1096;
	if (CallbackState.test(callbackid - 1000)) {
		lua_State* L = g_LuaEngine->_state;
		lua::LuaStackProtector protector(L);

		lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);

		lua::LuaResults result = lua::LuaCaller(L).push(callbackid)
			.push(trinketID)
			.push(this, lua::Metatables::ENTITY_PLAYER)
			.push(trinketID)
			.push(firstTimePickingUp)
			.call(1);
	}
}

//POST_TRIGGER_TRINKET_REMOVED (1097) 
HOOK_METHOD(Entity_Player, TriggerTrinketRemoved, (unsigned int trinketID) -> void) {
	super(trinketID);
	const int callbackid = 1097;
	if (CallbackState.test(callbackid - 1000)) {
		lua_State* L = g_LuaEngine->_state;
		lua::LuaStackProtector protector(L);

		lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);

		lua::LuaResults result = lua::LuaCaller(L).push(callbackid)
			.push(trinketID)
			.push(this, lua::Metatables::ENTITY_PLAYER)
			.push(trinketID)
			.call(1);
	}
}

//PLAYER_INIT_PRE_LEVEL_INIT_STATS (1127)
HOOK_METHOD(Entity_Player, InitPreLevelInitStats, () -> void) {
	const int callbackid = 1127;
	if (CallbackState.test(callbackid - 1000)) {
		lua_State* L = g_LuaEngine->_state;
		lua::LuaStackProtector protector(L);

		lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);

		Entity_Player* ent = (Entity_Player*)this;

		lua::LuaCaller(L).push(callbackid)
			.push(this->GetPlayerType())
			.push(ent, lua::Metatables::ENTITY_PLAYER)
			.call(1);
	}
	super();
}

// Prevent infinite loops in MC_EVALUATE_MULTI_SHOT_PARAMS
// If GetMultiShotParams is called while the callback is running for that player/weaponType already,
// skip the callback and return a vanilla MultiShotParams.
// (player index -> weapontype)
static std::unordered_map<int, std::set<int>> _getMultiShotParamsRecursionProtection;

// MC_EVALUATE_MULTI_SHOT_PARAMS (1289)
// Formerly MC_POST_PLAYER_GET_MULTI_SHOT_PARAMS (1251)
HOOK_METHOD(Entity_Player, GetMultiShotParams, (Weapon_MultiShotParams* params, int weaponType) -> Weapon_MultiShotParams*) {
	std::set<int>* recursionProtection = &_getMultiShotParamsRecursionProtection[this->_playerIndex];

	params = super(params, weaponType);

	if (recursionProtection->find(weaponType) != recursionProtection->end()) {
		return params;
	}

	recursionProtection->insert(weaponType);

	const int legacycallbackid = 1251;
	const int callbackid = 1289;
	if (CallbackState.test(callbackid - 1000) || CallbackState.test(legacycallbackid - 1000)) {
		lua_State* L = g_LuaEngine->_state;
		lua::LuaStackProtector protector(L);

		lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);

		lua::LuaCaller caller(L);
		caller.push(callbackid)
			.push(this->GetPlayerType())
			.push(this, lua::Metatables::ENTITY_PLAYER);
		Weapon_MultiShotParams* luaParams = caller.pushUd<Weapon_MultiShotParams>(lua::metatables::MultiShotParamsMT);
		*luaParams = *params;
		lua::LuaResults results = caller.push(weaponType).call(1);

		if (!results && lua_isuserdata(L, -1)) {
			auto* ud = lua::GetRawUserdata<Weapon_MultiShotParams*>(L, -1, lua::metatables::MultiShotParamsMT);

			if (!ud) {
				KAGE::LogMessage(2, "Invalid userdata returned in MC_EVALUATE_MULTI_SHOT_PARAMS!");
			}
			else {
				*params = *ud;
			}
		}
	}

	recursionProtection->erase(weaponType);

	return params;
}

//POST_FIRE_BOMB (id: 1253)
HOOK_METHOD(Entity_Player, FireBomb, (Vector* pos, Vector* vel, Entity* source) -> Entity_Bomb*) {
	Entity_Bomb* bomb = super(pos, vel, source);
	const int callbackid = 1253;

	if (CallbackState.test(callbackid - 1000)) {
		lua_State* L = g_LuaEngine->_state;
		lua::LuaStackProtector protector(L);

		lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);

		lua::LuaResults result = lua::LuaCaller(L).push(callbackid)
			.pushnil()
			.push(bomb, lua::Metatables::ENTITY_BOMB)
			.call(1);
	}

	return bomb;
}

//POST_FIRE_BONE_CLUB (id: 1254)
HOOK_METHOD(Entity_Player, FireBoneClub, (Entity* parent, uint32_t variant, bool unk, Weapon* weapon, float unk2) -> Entity_Knife*) {
	Entity_Knife* club = super(parent, variant, unk, weapon, unk2);
	const int callbackid = 1254;

	if (CallbackState.test(callbackid - 1000)) {
		lua_State* L = g_LuaEngine->_state;
		lua::LuaStackProtector protector(L);

		lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);

		lua::LuaResults result = lua::LuaCaller(L).push(callbackid)
			.pushnil()
			.push(club, lua::Metatables::ENTITY_KNIFE)
			.call(1);
	}

	return club;
}

//POST_FIRE_BRIMSTONE (id: 1255)
HOOK_STATIC(Weapon, FireBrimstone, (Entity* entity, const Vector& position, const Vector& direction, float damageMult, float unk1, uint32_t unk2)-> Entity_Laser*, __cdecl) {
	Entity_Laser* brimstone = super(entity, position, direction, damageMult, unk1, unk2);
	const int callbackid = 1255;

	if (CallbackState.test(callbackid - 1000)) {
		lua_State* L = g_LuaEngine->_state;
		lua::LuaStackProtector protector(L);

		lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);

		lua::LuaResults result = lua::LuaCaller(L).push(callbackid)
			.pushnil()
			.push(brimstone, lua::Metatables::ENTITY_LASER)
			.call(1);
	}

	return brimstone;
}

//POST_FIRE_BRIMSTONE_BALL (id: 1256)
HOOK_METHOD(Entity_Player, FireBrimstoneBall, (const Vector& pos, const Vector& vel, const Vector& offset, uint32_t unk1, uint32_t unk2, Entity* unk3) -> Entity_Effect*) {
	Entity_Effect* ball = super(pos, vel, offset, unk1, unk2, unk3);
	const int callbackid = 1256;

	if (CallbackState.test(callbackid - 1000)) {
		lua_State* L = g_LuaEngine->_state;
		lua::LuaStackProtector protector(L);

		lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);

		lua::LuaResults result = lua::LuaCaller(L).push(callbackid)
			.pushnil()
			.push(ball, lua::Metatables::ENTITY_EFFECT)
			.call(1);
	}

	return ball;
}

//POST_FIRE_KNIFE (id: 1257)
HOOK_METHOD(Entity_Player, FireKnife, (Entity* parent, uint32_t variant, float rotationOffset, bool cantOverwrite, uint32_t subType) -> Entity_Knife*) {
	Entity_Knife* knife = super(parent, variant, rotationOffset, cantOverwrite, subType);
	const int callbackid = 1257;

	if (CallbackState.test(callbackid - 1000)) {
		lua_State* L = g_LuaEngine->_state;
		lua::LuaStackProtector protector(L);

		lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);

		lua::LuaResults result = lua::LuaCaller(L).push(callbackid)
			.pushnil()
			.push(knife, lua::Metatables::ENTITY_KNIFE)
			.call(1);
	}

	return knife;
}

//POST_FIRE_SWORD (id: 1258)
HOOK_METHOD(Weapon, FireSword, (Entity* param_1, uint32_t param_2, float param_3, bool param_4, bool param_5, uint32_t param_6, Entity* param_7) -> Entity_Knife*) {
	Entity_Knife* sword = super(param_1, param_2, param_3, param_4, param_5, param_6, param_7);
	const int callbackid = 1258;

	if (CallbackState.test(callbackid - 1000)) {
		lua_State* L = g_LuaEngine->_state;
		lua::LuaStackProtector protector(L);

		lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);

		lua::LuaResults result = lua::LuaCaller(L).push(callbackid)
			.pushnil()
			.push(sword, lua::Metatables::ENTITY_KNIFE)
			.call(1);
	}

	return sword;
}

//POST_FIRE_TECH_LASER (id: 1259)
HOOK_METHOD(Entity_Player, FireTechLaser, (const Vector& pos, uint32_t offsetID, const Vector& dir, bool leftEye, bool oneHit, Entity* source, float damageScale) -> Entity_Laser*) {
	Entity_Laser* laser = super(pos, offsetID, dir, leftEye, oneHit, source, damageScale);
	const int callbackid = 1259;

	if (CallbackState.test(callbackid - 1000)) {
		lua_State* L = g_LuaEngine->_state;
		lua::LuaStackProtector protector(L);

		lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);

		lua::LuaResults result = lua::LuaCaller(L).push(callbackid)
			.pushnil()
			.push(laser, lua::Metatables::ENTITY_LASER)
			.call(1);
	}

	return laser;
}

//POST_FIRE_TECH_X_LASER (id: 1260)
HOOK_METHOD(Entity_Player, FireTechXLaser, (const Vector& pos, const Vector& dir, float radius, Entity* source, float damageMultiplier) -> Entity_Laser*) {
	Entity_Laser* laser = super(pos, dir, radius, source, damageMultiplier);
	const int callbackid = 1260;

	if (CallbackState.test(callbackid - 1000)) {
		lua_State* L = g_LuaEngine->_state;
		lua::LuaStackProtector protector(L);

		lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);

		lua::LuaResults result = lua::LuaCaller(L).push(callbackid)
			.pushnil()
			.push(laser, lua::Metatables::ENTITY_LASER)
			.call(1);
	}

	return laser;
}

//MC_POST_PLAYER_TRIGGER_EFFECT_REMOVED (1268)
HOOK_METHOD(Entity_Player, TriggerEffectRemoved, (ItemConfig_Item* item, int count) -> void) {
	super(item, count);
	const int callbackid = 1268;
	if (CallbackState.test(callbackid - 1000)) {
		lua_State* L = g_LuaEngine->_state;
		lua::LuaStackProtector protector(L);
		lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);
		lua::LuaCaller(L).push(callbackid)
			.push(item, lua::Metatables::ITEM)
			.push(this, lua::Metatables::ENTITY_PLAYER)
			.push(item, lua::Metatables::ITEM)
			.push(count)
			.call(1);
	}
}

//MC_PRE/POST_PLAYER_REVIVE (1482)
HOOK_METHOD(Entity_Player, Revive, () -> void) {
	const int precallbackid = 1481;
	if (CallbackState.test(precallbackid - 1000)) {
		lua_State* L = g_LuaEngine->_state;
		lua::LuaStackProtector protector(L);

		lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);

		Entity_Player* ent = (Entity_Player*)this;

		lua::LuaResults lua_result = lua::LuaCaller(L).push(precallbackid)
			.push(this->GetPlayerType())
			.push(ent, lua::Metatables::ENTITY_PLAYER)
			.call(1);

		if (!lua_result && lua_isboolean(L, -1) && lua_toboolean(L, -1) == false) {
			return;
		}
	}

	super();

	if (this->GetPlayerType() == PLAYER_THEFORGOTTEN) {
		// This function can leave the forgotten with half a soul heart, despite
		// it normally being impossible for the forgotten to have soul hearts.
		// (For vanilla revives the health is changed after Revive is called.)
		// This results in the half soul heart being impossible to remove, as
		// AddSoulHearts always redirects to The Soul.
		// Fix the forgotten's health here to revive them with an empty bone heart.
		this->_soulHearts = 0;
		if (this->_boneHearts < 1) {
			this->_boneHearts = 1;
			this->_boneHeartsMask = 1;
		}
	}

	const int postcallbackid = 1482;
	if (CallbackState.test(postcallbackid - 1000)) {
		lua_State* L = g_LuaEngine->_state;
		lua::LuaStackProtector protector(L);

		lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);

		Entity_Player* ent = (Entity_Player*)this;

		lua::LuaCaller(L).push(postcallbackid)
			.push(this->GetPlayerType())
			.push(ent, lua::Metatables::ENTITY_PLAYER)
			.call(1);
	}
}

inline bool IsCoopBaby(Entity_Player* player) {
	return player->_variant == 1 || player->_isCoopGhost;
}

//PRE/POST_PLAYER_ADD_COSTUME (1281/1283)
HOOK_METHOD(Entity_Player, AddCostume, (ItemConfig_Item* item, bool itemStateOnly) -> void) {
	if (IsCoopBaby(this)) {
		return;
	}

	const int preCallbackid = 1281;
	if (CallbackState.test(preCallbackid - 1000)) {
		lua_State* L = g_LuaEngine->_state;
		lua::LuaStackProtector protector(L);

		lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);

		lua::LuaResults result = lua::LuaCaller(L).push(preCallbackid)
			.pushnil()
			.push(item, lua::Metatables::ITEM)
			.push(this, lua::Metatables::ENTITY_PLAYER)
			.push(itemStateOnly)
			.call(1);

		if (!result) {
			if (lua_isuserdata(L, -1)) {
				auto* retItem = lua::GetLuabridgeUserdata<ItemConfig_Item*>(L, -1, lua::Metatables::ITEM, "Item");
				if (retItem) {
					item = retItem;
				}
			}
			else if (lua_isboolean(L, -1)) {
				if (lua_toboolean(L, -1)) {
					return;
				}
			}
		}
	}

	super(item, itemStateOnly);

	const int postCallbackid = 1283;
	if (CallbackState.test(postCallbackid - 1000)) {
		lua_State* L = g_LuaEngine->_state;
		lua::LuaStackProtector protector(L);

		lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);

		lua::LuaResults result = lua::LuaCaller(L).push(postCallbackid)
			.pushnil()
			.push(item, lua::Metatables::ITEM)
			.push(this, lua::Metatables::ENTITY_PLAYER)
			.push(itemStateOnly)
			.call(1);
	}
}

//PRE/POST_PLAYER_REMOVE_COSTUME (1282/1284)
HOOK_METHOD(Entity_Player, RemoveCostume, (ItemConfig_Item* item) -> void) {
	if (!item || IsCoopBaby(this)) {
		return;
	}

	const int preCallbackid = 1282;
	if (CallbackState.test(preCallbackid - 1000)) {
		lua_State* L = g_LuaEngine->_state;
		lua::LuaStackProtector protector(L);

		lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);

		lua::LuaResults result = lua::LuaCaller(L).push(preCallbackid)
			.pushnil()
			.push(item, lua::Metatables::ITEM)
			.push(this, lua::Metatables::ENTITY_PLAYER)
			.call(1);

		if (!result) {
			if (lua_isboolean(L, -1)) {
				if (lua_toboolean(L, -1)) {
					return;
				}
			}
		}
	}

	super(item);

	const int postCallbackid = 1284;
	if (CallbackState.test(postCallbackid - 1000)) {
		lua_State* L = g_LuaEngine->_state;
		lua::LuaStackProtector protector(L);

		lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);

		lua::LuaResults result = lua::LuaCaller(L).push(postCallbackid)
			.pushnil()
			.push(item, lua::Metatables::ITEM)
			.push(this, lua::Metatables::ENTITY_PLAYER)
			.call(1);

		if (!result) {
			if (lua_isboolean(L, -1)) {
				if (lua_toboolean(L, -1)) {
					return;
				}
			}
		}
	}
}

static std::unordered_map<int, std::set<int>> _getTearHitParamsRecursionProtection;

// MC_EVALUATE_TEAR_HIT_PARAMS (1490)
HOOK_METHOD(Entity_Player, GetTearHitParams, (TearParams* params, int weaponType, float damageScale, int tearDisplacement, Entity* source) -> TearParams*) {
	std::set<int>* recursionProtection = &_getTearHitParamsRecursionProtection[this->_playerIndex];

	params = super(params, weaponType, damageScale, tearDisplacement, source);

	if (recursionProtection->find(weaponType) != recursionProtection->end()) {
		return params;
	}

	recursionProtection->insert(weaponType);

	const int callbackid = 1490;
	if (CallbackState.test(callbackid - 1000)) {
		lua_State* L = g_LuaEngine->_state;
		lua::LuaStackProtector protector(L);

		lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);

		lua::LuaResults results = lua::LuaCaller(L).push(callbackid)
			.push(this->GetPlayerType())
			.push(this, lua::Metatables::ENTITY_PLAYER)
			.push(params, lua::Metatables::TEAR_PARAMS)
			.push(weaponType)
			.push(damageScale)
			.push(tearDisplacement)
			.push(source, lua::Metatables::ENTITY)
			.call(1);

		if (!results && lua_isuserdata(L, -1)) {
			auto* ud = lua::GetLuabridgeUserdata<TearParams*>(L, -1, lua::Metatables::TEAR_PARAMS, "TearParams");

			if (!ud) {
				KAGE::LogMessage(2, "Invalid userdata returned in MC_EVALUATE_TEAR_HIT_PARAMS!");
			}
			else {
				*params = *ud;
			}
		}
	}

	recursionProtection->erase(weaponType);


	return params;
}

//MC_POST_DISCHARGE_ACTIVE_ITEM (1140)
HOOK_METHOD(Entity_Player, DischargeActiveItem, (unsigned int slot, bool collectilbeRemoved) -> void) {
	super(slot, collectilbeRemoved);

	const int callbackid = 1140;

	if (CallbackState.test(callbackid - 1000)) {
		lua_State* L = g_LuaEngine->_state;
		lua::LuaStackProtector protector(L);

		lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);

		lua::LuaResults results = lua::LuaCaller(L).push(callbackid)
			.push(_activeDesc[slot]._item)
			.push(_activeDesc[slot]._item)
			.push(collectilbeRemoved)
			.push(this, lua::Metatables::ENTITY_PLAYER)
			.push(slot)
			.call(1);
	}
}

//MC_POST_PLAYER_DROP_TRINKET (id : 1144)
HOOK_METHOD(Entity_Player, DropTrinket, (Vector* DropPos, bool ReplaceTick) -> Entity_Pickup*) {
	Entity_Pickup* retTrinket = super(DropPos, ReplaceTick);

	const int callbackid = 1144;

	if (retTrinket && CallbackState.test(callbackid - 1000)) {
		lua_State* L = g_LuaEngine->_state;
		lua::LuaStackProtector protector(L);

		lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);

		const int trinketID = retTrinket->_subtype;

		bool isGoldenTrinket = (trinketID & TrinketType::TRINKET_GOLDEN_FLAG) > 0;
		const int maskedTrinket = trinketID & TrinketType::TRINKET_ID_MASK;

		lua::LuaResults results = lua::LuaCaller(L).push(callbackid)
			.push(maskedTrinket)
			.push(maskedTrinket)
			.pushUserdataValue(*DropPos, lua::Metatables::VECTOR)
			.push(this, lua::Metatables::ENTITY_PLAYER)
			.push(isGoldenTrinket)
			.push(ReplaceTick)
			.call(1);
	}

	return retTrinket;
}

void CustomCallbacks::ApplyPatches() noexcept
{
	Patch_PlayerRemoveCollectible_TriggerCollectibleRemoved();
	Patch_PlayerRecomputeWispCollectibles_TriggerCollectibleRemoved();
}