#include "ZoneGameplayTags.h"

namespace ZoneGameplayTags
{
	UE_DEFINE_GAMEPLAY_TAG(Data_Damage, "Data.Damage");
	UE_DEFINE_GAMEPLAY_TAG(Data_Healing, "Data.Healing");
	UE_DEFINE_GAMEPLAY_TAG(Data_Radiation, "Data.Radiation");
	UE_DEFINE_GAMEPLAY_TAG(Data_RadiationRemoval, "Data.RadiationRemoval");
	UE_DEFINE_GAMEPLAY_TAG(Data_RadiationResistance, "Data.RadiationResistance");

	UE_DEFINE_GAMEPLAY_TAG(Damage_Type_Bullet, "Damage.Type.Bullet");
	UE_DEFINE_GAMEPLAY_TAG(Damage_Type_Fall, "Damage.Type.Fall");

	UE_DEFINE_GAMEPLAY_TAG(Hazard_Radiation, "Hazard.Radiation");
	UE_DEFINE_GAMEPLAY_TAG(Immunity_Hazard_Radiation, "Immunity.Hazard.Radiation");
	UE_DEFINE_GAMEPLAY_TAG(State_Hazard_Radiation, "State.Hazard.Radiation");

	UE_DEFINE_GAMEPLAY_TAG(Hazard_Electro, "Hazard.Electro");
	UE_DEFINE_GAMEPLAY_TAG(Immunity_Hazard_Electro, "Immunity.Hazard.Electro");

	UE_DEFINE_GAMEPLAY_TAG(State_Dead, "State.Dead");
	UE_DEFINE_GAMEPLAY_TAG(State_Sprinting, "State.Sprinting");
	UE_DEFINE_GAMEPLAY_TAG(State_UsingItem, "State.UsingItem");

	UE_DEFINE_GAMEPLAY_TAG(Ability_UseConsumable, "Ability.UseConsumable");
	UE_DEFINE_GAMEPLAY_TAG(Ability_ThrowBolt, "Ability.ThrowBolt");
}
