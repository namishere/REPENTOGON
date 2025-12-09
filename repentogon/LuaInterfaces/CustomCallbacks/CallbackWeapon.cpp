#include "../CustomCallbacks.h"

#include "../LuaWeapon.h"

//POST_TRIGGER_WEAPON_FIRED (1098)
HOOK_METHOD(Weapon, TriggerTearFired, (const Vector& dir, int FireAmount) -> void) {
	super(dir, FireAmount);
	const int callbackid = 1098;
	Entity* ent = this->GetOwner();
	if (CallbackState.test(callbackid - 1000)) {
		lua_State* L = g_LuaEngine->_state;
		lua::LuaStackProtector protector(L);

		lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);

		lua::LuaCaller caller(L);
		caller.push(callbackid)
			.push(GetWeaponType())
			.pushUserdataValue(dir, lua::Metatables::VECTOR)
			.push(FireAmount)
			.push(ent, lua::Metatables::ENTITY);

		WeaponData* data = new (caller.pushUd(sizeof(WeaponData), lua::metatables::WeaponMT)) WeaponData;
		data->weapon = this;
		if (Entity_Familiar* familiar = ent->ToFamiliar()) {
			data->owner = familiar;
		}
		else if (Entity_Player* player = ent->ToPlayer()) {
			data->owner = player;
			for (int i = 0; i < 4; ++i) {
				if (*(player->GetWeapon(i)) == this) {
					data->slot = i;
					break;
				}
			}
		}

		lua::LuaResults result = caller.call(1);
	}
}

//POST_WEAPON_FIRE (1105)
HOOK_METHOD(Weapon, Fire, (const Vector& dir, bool isShooting, bool isInterpolated)-> void) {
	super(dir, isShooting, isInterpolated);
	const int callbackid = 1105;
	Entity* ent = this->GetOwner();
	if (CallbackState.test(callbackid - 1000)) {
		lua_State* L = g_LuaEngine->_state;
		lua::LuaStackProtector protector(L);

		lua_rawgeti(L, LUA_REGISTRYINDEX, g_LuaEngine->runCallbackRegistry->key);

		lua::LuaCaller caller(L);
		caller.push(callbackid)
			.push(this->GetWeaponType());
		WeaponData* data = new (caller.pushUd(sizeof(WeaponData), lua::metatables::WeaponMT)) WeaponData;
		data->weapon = this;
		if (Entity_Familiar* familiar = ent->ToFamiliar()) {
			data->owner = familiar;
		}
		else if (Entity_Player* player = ent->ToPlayer()) {
			data->owner = player;
			for (int i = 0; i < 4; ++i) {
				if (*(player->GetWeapon(i)) == this) {
					data->slot = i;
					break;
				}
			}
		}
		caller.pushUserdataValue(dir, lua::Metatables::VECTOR)
			.push(isShooting)
			.push(isInterpolated)
			.call(1);
	}
}