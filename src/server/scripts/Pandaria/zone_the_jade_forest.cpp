/*
 * This file is part of the TrinityCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the
 * Free Software Foundation; either version 2 of the License, or (at your
 * option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <http://www.gnu.org/licenses/>.
 */

/*
 * The Jade Forest (zone 5785, map 870). The second half of this file holds the quest scripts ported from the 7.3.5
 * references; see pandaria_zone_helpers.h for the partitioning rules every script here follows.
 */

#include "DB2Stores.h"
#include "GameObject.h"
#include "GameObjectAI.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "PhasingHandler.h"
#include "Player.h"
#include "QuestDef.h"
#include "SceneMgr.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "Spell.h"
#include "SpellAuraEffects.h"
#include "SpellScript.h"
#include "TemporarySummon.h"
#include "Unit.h"
#include "Vehicle.h"
#include "pandaria_zone_helpers.h"

namespace Scripts::Pandaria::TheJadeForest
{
namespace Points
{
    static constexpr uint32 RappellingRopeDestination = 1;
}

namespace Positions
{
    static constexpr std::array<Position, 3> RappellingRopeSpawns =
    {{
        { 3133.9192f, -750.8542f, 298.9847f },
        { 3156.4932f, -742.7101f, 297.54916f },
        { 3169.0479f, -737.92017f, 298.42493f }
    }};

    static constexpr std::array<Position, 3> RappellingRopeDestinations =
    {{
        { 3133.9475f, -749.46844f, 240.00467f },
        { 3156.2786f, -742.8666f, 239.32095f },
        { 3168.5525f, -738.01764f, 240.19081f }
    }};
}

namespace Quests
{
    static constexpr uint32 PaintItRed                = 31765;
}

namespace Spells
{
    // Into the Mists & The Mission
    static constexpr uint32 CancelBlackout            = 130812;
    static constexpr uint32 CutToBlack                = 122343;

    // Into the Mists
    static constexpr uint32 TeleportPrepHorde         = 130810;
    static constexpr uint32 TeleportPlayerToCrashSite = 102930;
    static constexpr uint32 WakeUpDead                = 122344;

    // The Mission
    static constexpr uint32 TeleportPrepAlliance      = 130832;
    static constexpr uint32 TheMissionTeleportPlayer  = 130321;
    static constexpr uint32 TheMissionSceneJF         = 131057;

    // Paint it Red!
    static constexpr uint32 AbandonVehicle            = 92678;
    static constexpr uint32 CannonExplosionTrigger    = 130234;
    static constexpr uint32 BarrelExplosionTrigger    = 130247;

    // Touching Ground
    static constexpr uint32 ReverseCastRideSeat1      = 85299;
    static constexpr uint32 RappellingRope            = 130960;
}

// 121545 - Into the Mists Scene - JF
class spell_into_the_mists_scene_jf : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({
            Spells::CancelBlackout
        });
    }

    void HandleHitTarget(SpellEffIndex /*effIndex*/) const
    {
        Unit* hitUnit = GetHitUnit();

        hitUnit->CancelMountAura();
        hitUnit->CastSpell(nullptr, Spells::CancelBlackout, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_into_the_mists_scene_jf::HandleHitTarget, EFFECT_2, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 130723 - Into the Mists Scene End
class spell_into_the_mists_scene_end : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({
            Spells::TeleportPlayerToCrashSite,
            Spells::CutToBlack,
            Spells::WakeUpDead
        });
    }

    void HandleHitTarget(SpellEffIndex /*effIndex*/) const
    {
        Unit* hitUnit = GetHitUnit();

        CastSpellExtraArgs const& castSpellExtraArgs = CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        };
        hitUnit->CastSpell(nullptr, Spells::TeleportPlayerToCrashSite, castSpellExtraArgs);
        hitUnit->CastSpell(nullptr, Spells::CutToBlack, castSpellExtraArgs);
        hitUnit->CastSpell(nullptr, Spells::WakeUpDead, castSpellExtraArgs);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_into_the_mists_scene_end::HandleHitTarget, EFFECT_1, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 131057 - The Mission Scene - JF
class spell_the_mission_scene_jf : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({
            Spells::CancelBlackout
        });
    }

    void HandleHitTarget(SpellEffIndex /*effIndex*/) const
    {
        Unit* hitUnit = GetHitUnit();

        hitUnit->CancelMountAura();
        hitUnit->CastSpell(nullptr, Spells::CancelBlackout, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_the_mission_scene_jf::HandleHitTarget, EFFECT_3, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 131059 - The Mission Scene End
class spell_the_mission_scene_end : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({
            Spells::TheMissionSceneJF,
            Spells::TheMissionTeleportPlayer,
            Spells::CutToBlack
        });
    }

    void HandleHitTarget(SpellEffIndex /*effIndex*/) const
    {
        Unit* hitUnit = GetHitUnit();

        // EFFECT_0 is incorrectly removing Horde aura
        hitUnit->RemoveAurasDueToSpell(Spells::TheMissionSceneJF);

        CastSpellExtraArgs const& castSpellExtraArgs = CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        };
        hitUnit->CastSpell(nullptr, Spells::TheMissionTeleportPlayer, castSpellExtraArgs);
        hitUnit->CastSpell(nullptr, Spells::CutToBlack, castSpellExtraArgs);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_the_mission_scene_end::HandleHitTarget, EFFECT_1, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 130812 - Cancel Blackout
class spell_cancel_blackout : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({
            Spells::TeleportPrepHorde,
            Spells::TeleportPrepAlliance
        });
    }

    void HandleAfterEffectRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        GetTarget()->RemoveAurasDueToSpell(Spells::TeleportPrepHorde);
        GetTarget()->RemoveAurasDueToSpell(Spells::TeleportPrepAlliance);
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_cancel_blackout::HandleAfterEffectRemove, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 130996 - Summon Gunship Turret, Left
// 130997 - Summon Gunship Turret, Middle
// 130998 - Summon Gunship Turret, Right
class spell_summon_gunship_turret : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({
            Spells::AbandonVehicle
        });
    }

    void OnPeriodic(AuraEffect const* /*aurEff*/) const
    {
        if (Player* playerTarget = GetTarget()->ToPlayer())
            if (playerTarget->GetQuestStatus(Quests::PaintItRed) == QUEST_STATUS_COMPLETE)
                playerTarget->CastSpell(nullptr, Spells::AbandonVehicle, CastSpellExtraArgsInit{
                    .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR
                });
    }

    void AfterApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        PhasingHandler::OnConditionChange(GetTarget());
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_summon_gunship_turret::OnPeriodic, EFFECT_1, SPELL_AURA_PERIODIC_DUMMY);
        AfterEffectApply += AuraEffectApplyFn(spell_summon_gunship_turret::AfterApply, EFFECT_1, SPELL_AURA_PERIODIC_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 130233 - Cannon Explosion Reversecast
class spell_cannon_explosion_reversecast : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({
            Spells::CannonExplosionTrigger
        });
    }

    void HandleHitTarget(SpellEffIndex /*effIndex*/) const
    {
        GetHitUnit()->CastSpell(GetCaster(), Spells::CannonExplosionTrigger, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR
        });
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_cannon_explosion_reversecast::HandleHitTarget, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 130246 - Barrel Explosion Reversecast
class spell_barrel_explosion_reversecast : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({
            Spells::BarrelExplosionTrigger
        });
    }

    void HandleHitTarget(SpellEffIndex /*effIndex*/) const
    {
        GetHitUnit()->CastSpell(GetCaster(), Spells::BarrelExplosionTrigger, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR
        });
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_barrel_explosion_reversecast::HandleHitTarget, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 66640 - Rappelling Rope
struct npc_rappelling_rope : public ScriptedAI
{
    npc_rappelling_rope(Creature* creature) : ScriptedAI(creature) {}

    void PassengerBoarded(Unit* passenger, int8 /*seatId*/, bool apply) override
    {
        if (apply)
        {
            passenger->SetDisableGravity(true);
            _scheduler.Schedule(1500ms, [this](TaskContext /*context*/)
            {
                auto closestPosition = std::ranges::min_element(Positions::RappellingRopeDestinations, std::ranges::less(),
                    [this](Position const& pos) { return me->GetDistance(pos); });

                me->GetMotionMaster()->MovePoint(Points::RappellingRopeDestination, *closestPosition);
            });
        }
        else
            passenger->SetDisableGravity(false);
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type == POINT_MOTION_TYPE && id == Points::RappellingRopeDestination)
        {
            if (Vehicle* vehicle = me->GetVehicleKit())
                vehicle->RemoveAllPassengers();

            me->DespawnOrUnsummon(1s);
        }
    }

    void UpdateAI(uint32 diff) override
    {
        _scheduler.Update(diff);
    }

private:
    TaskScheduler _scheduler;
};

// 130960 - Rappelling Rope
class spell_rappelling_rope : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({
            Spells::ReverseCastRideSeat1
        });
    }

    void HandleHitTarget(SpellEffIndex effIndex)
    {
        PreventHitDefaultEffect(effIndex);

        Unit* caster = GetCaster();
        uint32 creatureId = uint32(GetEffectInfo().MiscValue);
        SummonPropertiesEntry const* summonProperties = sSummonPropertiesStore.LookupEntry(uint32(GetEffectInfo().MiscValueB));
        Milliseconds duration = Milliseconds(GetSpellInfo()->CalcDuration(caster));
        auto closestPosition = std::ranges::min_element(Positions::RappellingRopeSpawns, std::ranges::less(),
            [caster](Position const& pos) { return caster->GetDistance(pos); });

        if (Creature* rappellingRope = caster->GetMap()->SummonCreature(creatureId, *closestPosition, summonProperties, duration, caster, GetSpellInfo()->Id))
        {
            if (TempSummon* summon = rappellingRope->ToTempSummon())
                summon->SetCanFollowOwner(false);

            rappellingRope->CastSpell(caster, Spells::ReverseCastRideSeat1, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
                .TriggeringSpell = GetSpell()
            });
        }
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_rappelling_rope::HandleHitTarget, EFFECT_0, SPELL_EFFECT_SUMMON);
    }
};

// 130970 - Rappelling Rope Aura
class spell_rappelling_rope_aura : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({
            Spells::RappellingRope
        });
    }

    void HandleAfterEffectRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        GetTarget()->RemoveAurasDueToSpell(Spells::RappellingRope);
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_rappelling_rope_aura::HandleAfterEffectRemove, EFFECT_1, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

using Zones::ChallengerAbility;
using Zones::ChallengerTarget;
using Zones::CreditPlayerFrom;
using Zones::DoWithPair;
using Zones::PandariaChallengerAI;

namespace QuestData
{
    // Getting Permission
    static constexpr uint32 QuestGettingPermission      = 29920;
    static constexpr uint32 NpcPandriarchWindfur        = 56206;
    static constexpr uint32 NpcPandriarchBramblestaff   = 56209;
    static constexpr uint32 NpcPandriarchGoldendraft    = 56210;
    static constexpr uint32 BroadcastChallengePandriarch = 54783; // "Challenge the Pandriarch."

    // The Pearlfin Situation (speak to the four), A Perfect Match, Family Heirlooms
    static constexpr uint32 QuestThePearlfinSituation   = 29883;
    static constexpr uint32 QuestAPerfectMatch          = 29903;
    static constexpr uint32 NpcKillCreditAtTheHeart     = 56601;
    static constexpr uint32 QuestFamilyHeirlooms        = 29762;
    static constexpr uint32 ItemPearlfinHeirloom        = 79811;

    // Freeing Our Brothers
    static constexpr uint32 QuestFreeingOurBrothers     = 29559;
    static constexpr uint32 ItemHozenCageKey            = 74260;
    static constexpr uint32 NpcJinyuPrisoner            = 55201;

    // A Tangled Web
    static constexpr uint32 QuestATangledWeb            = 31707;
    static constexpr uint32 NpcFreedSriLaVillager       = 65647;

    // The Jade Serpent
    static constexpr uint32 QuestTheJadeSerpent         = 30000;
    static constexpr uint32 NpcKillCreditJadeSerpent    = 57243;
    static constexpr uint32 ScenePackageJadeSerpent     = 202;  // "Jade Forest - Serpent Scene - PRK"

    // Order of the Cloud Serpent
    static constexpr uint32 QuestItsA                   = 30142;
    static constexpr uint32 NpcKillCreditSkythorn       = 58315;
    static constexpr std::array<uint32, 3> SerpentEggItems = { 78960, 78961, 78962 };
    static constexpr uint32 QuestTheyGrowLikeWeeds      = 30143;
    static constexpr uint32 NpcKillCreditWindblade      = 58572;
    static constexpr uint32 QuestRingRoundUp            = 30144;
    static constexpr uint32 NpcCloudRing                = 58426;
    static constexpr uint32 DisplayCloudRing            = 11686;
    static constexpr uint32 SpellCloudRingVisual        = 129282;
    static constexpr std::array<uint32, 3> QuestsRidingTheSkies = { 30188, 31810, 31811 };
    static constexpr uint32 NpcKillCreditJoinTheOrder   = 58594;
    static constexpr uint32 FactionOrderOfTheCloudSerpent = 1271;

    // The Trainer's Challenge: quest, challenger Elder Anli summons, its defeat credit
    struct TrainerChallenge
    {
        uint32 QuestId;
        uint32 Challenger;
        uint32 Credit;
    };

    static constexpr std::array<TrainerChallenge, 5> TrainerChallenges =
    {{
        { 31717, 66025, 58506 }, // Ace Longpaw
        { 31718, 66026, 58508 }, // Big Bao
        { 31719, 66027, 58509 }, // Ningna Darkwheel
        { 31720, 66029, 58510 }, // Suchi the Sweet
        { 31721, 66028, 58511 }  // Qua-Ro Whitebrow
    }};
    static constexpr uint32 BroadcastChallengeStudent   = 67163; // "Let's see which one of us is the better student. ..."
}

namespace QuestPositions
{
    static constexpr Position TrainerChallengerSpawn = { 1559.40f, -2558.67f, 151.244f, 4.83016f };

    static constexpr std::array<Position, 11> CloudRings =
    {{
        { 1614.22f, -2733.17f, 172.235f, 4.50949f },
        { 1643.95f, -2798.85f, 129.329f, 5.16687f },
        { 1647.11f, -2772.71f, 161.497f, 5.72295f },
        { 1705.37f, -2815.74f, 141.012f, 5.60907f },
        { 1739.69f, -2935.46f, 103.094f, 5.06008f },
        { 1853.05f, -2963.5f, 96.546f, 5.59807f },
        { 1716.28f, -3080.08f, 39.4494f, 3.61493f },
        { 1788.15f, -2927.51f, 112.879f, 1.18805f },
        { 1736.29f, -2780.32f, 162.346f, 4.06654f },
        { 1752.44f, -2701.74f, 137.955f, 3.12799f },
        { 1786.51f, -2722.46f, 142.96f, 0.141875f }
    }};
}

// Gives a "speak to" objective credit when the player opens the NPC's gossip, then shows the normal gossip
struct JadeForestTalkCreditAI : public ScriptedAI
{
    JadeForestTalkCreditAI(Creature* creature, uint32 questId, uint32 credit) : ScriptedAI(creature), _questId(questId), _credit(credit) { }

    bool OnGossipHello(Player* player) override
    {
        if (player->GetQuestStatus(_questId) == QUEST_STATUS_INCOMPLETE)
            player->KilledMonsterCredit(_credit);
        return false;
    }

private:
    uint32 const _questId;
    uint32 const _credit;
};

// 56206 - Pandriarch Windfur
struct npc_pandriarch_windfur : public PandariaChallengerAI
{
    npc_pandriarch_windfur(Creature* creature) : PandariaChallengerAI(creature, QuestData::QuestGettingPermission,
        QuestData::NpcPandriarchWindfur, QuestData::BroadcastChallengePandriarch,
        {
            { 109497, 5s, 10s, ChallengerTarget::Victim },   // Thundering Palm
            { 113504, 9s, 15s, ChallengerTarget::Victim },   // Wind Sword
            { 105497, 13s, 20s, ChallengerTarget::Victim }   // Windfur Punch
        }) { }
};

// 56209 - Pandriarch Bramblestaff
struct npc_pandriarch_bramblestaff : public PandariaChallengerAI
{
    npc_pandriarch_bramblestaff(Creature* creature) : PandariaChallengerAI(creature, QuestData::QuestGettingPermission,
        QuestData::NpcPandriarchBramblestaff, QuestData::BroadcastChallengePandriarch,
        {
            { 113512, 5s, 10s, ChallengerTarget::Victim },   // Roll
            { 84647, 9s, 10s, ChallengerTarget::Victim },    // Staff Strike
            { 106763, 15s, 10s, ChallengerTarget::Victim }   // Throw Bramblestaff
        }) { }
};

// 56210 - Pandriarch Goldendraft
struct npc_pandriarch_goldendraft : public PandariaChallengerAI
{
    npc_pandriarch_goldendraft(Creature* creature) : PandariaChallengerAI(creature, QuestData::QuestGettingPermission,
        QuestData::NpcPandriarchGoldendraft, QuestData::BroadcastChallengePandriarch,
        {
            { 104909, 5s, 10s, ChallengerTarget::Victim },   // Explosive Lager
            { 105091, 9s, 10s, ChallengerTarget::Victim }    // Fire Ale
        }) { }
};

// 66025 Ace Longpaw, 66026 Big Bao, 66027 Ningna Darkwheel, 66028 Qua-Ro Whitebrow, 66029 Suchi the Sweet:
// The Trainer's Challenge opponents, summoned by Elder Anli for one player
struct npc_jade_forest_trainer_challenger : public PandariaChallengerAI
{
    npc_jade_forest_trainer_challenger(Creature* creature) : PandariaChallengerAI(creature, FindChallenge(creature->GetEntry()).QuestId,
        FindChallenge(creature->GetEntry()).Credit, QuestData::BroadcastChallengeStudent, { }, 10, true) { }

    static QuestData::TrainerChallenge FindChallenge(uint32 entry)
    {
        for (QuestData::TrainerChallenge const& challenge : QuestData::TrainerChallenges)
            if (challenge.Challenger == entry)
                return challenge;
        return { 0, 0, 0 };
    }
};

// 58564 - Elder Anli
struct npc_elder_anli : public ScriptedAI
{
    npc_elder_anli(Creature* creature) : ScriptedAI(creature) { }

    bool OnGossipHello(Player* player) override
    {
        // Riding the Skies: joining the order is done by speaking to her, once exalted
        if (player->GetReputationRank(QuestData::FactionOrderOfTheCloudSerpent) == REP_EXALTED)
            for (uint32 questId : QuestData::QuestsRidingTheSkies)
                if (player->GetQuestStatus(questId) == QUEST_STATUS_INCOMPLETE)
                    player->KilledMonsterCredit(QuestData::NpcKillCreditJoinTheOrder);

        return false;
    }

    void OnQuestAccept(Player* player, Quest const* quest) override
    {
        for (QuestData::TrainerChallenge const& challenge : QuestData::TrainerChallenges)
            if (challenge.QuestId == quest->GetQuestId())
                player->SummonCreature(challenge.Challenger, QuestPositions::TrainerChallengerSpawn, TEMPSUMMON_TIMED_DESPAWN, 10min, 0, 0,
                    player->GetGUID());
    }
};

// 59058 Pearlkeeper Fujin, 56693 Ot-Temmdo, 56690 Instructor Sharpfin, 54960 Elder Lusshan
struct npc_pearlfin_situation : public JadeForestTalkCreditAI
{
    npc_pearlfin_situation(Creature* creature) : JadeForestTalkCreditAI(creature, QuestData::QuestThePearlfinSituation, creature->GetEntry()) { }
};

// 54959, 56585, 56591, 56592 - Pearlfin Aqualyte (A Perfect Match: equip them by speaking to them)
struct npc_pearlfin_aqualyte : public ScriptedAI
{
    npc_pearlfin_aqualyte(Creature* creature) : ScriptedAI(creature) { }

    bool OnGossipHello(Player* player) override
    {
        if (player->GetQuestStatus(QuestData::QuestAPerfectMatch) != QUEST_STATUS_INCOMPLETE)
            return false;

        CloseGossipMenuFor(player);
        player->KilledMonsterCredit(QuestData::NpcKillCreditAtTheHeart);
        me->RemoveNpcFlag(UNIT_NPC_FLAG_GOSSIP);
        me->DespawnOrUnsummon(2s);
        return true;
    }
};

// 56233 - Pearlfin Villager (Family Heirlooms: each villager hands over one heirloom)
struct npc_pearlfin_villager : public ScriptedAI
{
    npc_pearlfin_villager(Creature* creature) : ScriptedAI(creature) { }

    bool OnGossipHello(Player* player) override
    {
        if (player->GetQuestStatus(QuestData::QuestFamilyHeirlooms) != QUEST_STATUS_INCOMPLETE)
            return false;

        CloseGossipMenuFor(player);
        if (player->AddItem(QuestData::ItemPearlfinHeirloom, 1))
        {
            me->RemoveNpcFlag(UNIT_NPC_FLAG_GOSSIP);
            me->DespawnOrUnsummon(2s);
        }
        return true;
    }
};

// 209586 - Hozen Cage (Freeing Our Brothers): the key frees the Jinyu Prisoner inside
struct go_hozen_cage : public GameObjectAI
{
    go_hozen_cage(GameObject* go) : GameObjectAI(go) { }

    bool OnGossipHello(Player* player) override
    {
        if (player->GetQuestStatus(QuestData::QuestFreeingOurBrothers) != QUEST_STATUS_INCOMPLETE
            || !player->HasItemCount(QuestData::ItemHozenCageKey))
            return true;

        player->DestroyItemCount(QuestData::ItemHozenCageKey, 1, true);
        player->KilledMonsterCredit(QuestData::NpcJinyuPrisoner);

        if (Creature* prisoner = me->FindNearestCreature(QuestData::NpcJinyuPrisoner, 5.0f))
            DoWithPair(me, prisoner, [](WorldObject* /*cage*/, WorldObject* target)
            {
                target->ToCreature()->DespawnOrUnsummon(2s);
            });
        return false;
    }
};

// 65634 - Widow's Web (A Tangled Web): a Sri-La villager is freed from every web the player destroys
struct npc_widows_web : public ScriptedAI
{
    npc_widows_web(Creature* creature) : ScriptedAI(creature)
    {
        SetCombatMovement(false);
    }

    void JustDied(Unit* killer) override
    {
        Player* player = killer ? killer->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr;
        if (!player)
            return;

        DoWithPair(me, player, [](WorldObject* web, WorldObject* target)
        {
            Player* killerPlayer = target->ToPlayer();
            if (killerPlayer->GetQuestStatus(QuestData::QuestATangledWeb) != QUEST_STATUS_INCOMPLETE)
                return;

            web->SummonCreature(QuestData::NpcFreedSriLaVillager, *web, TEMPSUMMON_TIMED_DESPAWN, 3s);
            killerPlayer->KilledMonsterCredit(QuestData::NpcFreedSriLaVillager);
        });
    }
};

// 56784 - Fei (The Jade Serpent)
struct npc_fei_jade_serpent : public ScriptedAI
{
    npc_fei_jade_serpent(Creature* creature) : ScriptedAI(creature) { }

    void OnQuestAccept(Player* player, Quest const* quest) override
    {
        if (quest->GetQuestId() != QuestData::QuestTheJadeSerpent)
            return;

        player->GetSceneMgr().PlaySceneByPackageId(QuestData::ScenePackageJadeSerpent, SceneFlag::None);
        player->KilledMonsterCredit(QuestData::NpcKillCreditJadeSerpent);
    }
};

// 58228 - Instructor Skythorn (It's A...: hand over the serpent egg)
struct npc_instructor_skythorn : public ScriptedAI
{
    npc_instructor_skythorn(Creature* creature) : ScriptedAI(creature) { }

    void OnQuestAccept(Player* player, Quest const* quest) override
    {
        if (quest->GetQuestId() != QuestData::QuestItsA)
            return;

        for (uint32 egg : QuestData::SerpentEggItems)
        {
            if (!player->HasItemCount(egg))
                continue;

            player->DestroyItemCount(egg, 1, true);
            player->KilledMonsterCredit(QuestData::NpcKillCreditSkythorn);
            break;
        }
    }
};

// 58420 - Instructor Windblade (They Grow Like Weeds, Flight Training: Ring Round-Up)
struct npc_instructor_windblade : public JadeForestTalkCreditAI
{
    npc_instructor_windblade(Creature* creature) : JadeForestTalkCreditAI(creature, QuestData::QuestTheyGrowLikeWeeds,
        QuestData::NpcKillCreditWindblade) { }

    void OnQuestAccept(Player* player, Quest const* quest) override
    {
        if (quest->GetQuestId() != QuestData::QuestRingRoundUp)
            return;

        for (Position const& pos : QuestPositions::CloudRings)
            player->SummonCreature(QuestData::NpcCloudRing, pos, TEMPSUMMON_TIMED_DESPAWN, 30min, 0, 0, player->GetGUID());
    }
};

// 58426 - Cloud Ring: one of the rings of Ring Round-Up, seen only by the player it was summoned for
struct npc_cloud_ring : public ScriptedAI
{
    npc_cloud_ring(Creature* creature) : ScriptedAI(creature) { }

    static constexpr float PassRadius = 4.0f;

    void InitializeAI() override
    {
        me->SetReactState(REACT_PASSIVE);
        me->SetDisplayId(QuestData::DisplayCloudRing);
        DoCastSelf(QuestData::SpellCloudRingVisual);
    }

    void IsSummonedBy(WorldObject* summoner) override
    {
        if (summoner->IsPlayer())
            _playerGuid = summoner->GetGUID();

        _scheduler.Schedule(250ms, [this](TaskContext task)
        {
            Player* player = ObjectAccessor::GetPlayer(*me, _playerGuid);
            if (!player)
            {
                me->DespawnOrUnsummon();
                return;
            }

            DoWithPair(me, player, [](WorldObject* ring, WorldObject* target)
            {
                Player* flyer = target->ToPlayer();
                QuestStatus status = flyer->GetQuestStatus(QuestData::QuestRingRoundUp);
                if (status == QUEST_STATUS_INCOMPLETE && ring->IsWithinDist3d(flyer, PassRadius))
                    flyer->KilledMonsterCredit(QuestData::NpcCloudRing);
                else if (status == QUEST_STATUS_INCOMPLETE)
                    return;

                ring->ToCreature()->DespawnOrUnsummon();
            });
            task.Repeat();
        });
    }

    void UpdateAI(uint32 diff) override
    {
        _scheduler.Update(diff);
    }

private:
    TaskScheduler _scheduler;
    ObjectGuid _playerGuid;
};
}

void AddSC_zone_the_jade_forest()
{
    using namespace Scripts::Pandaria::TheJadeForest;

    // Creatures
    RegisterCreatureAI(npc_rappelling_rope);
    RegisterCreatureAI(npc_pandriarch_windfur);
    RegisterCreatureAI(npc_pandriarch_bramblestaff);
    RegisterCreatureAI(npc_pandriarch_goldendraft);
    RegisterCreatureAI(npc_jade_forest_trainer_challenger);
    RegisterCreatureAI(npc_elder_anli);
    RegisterCreatureAI(npc_pearlfin_situation);
    RegisterCreatureAI(npc_pearlfin_aqualyte);
    RegisterCreatureAI(npc_pearlfin_villager);
    RegisterCreatureAI(npc_widows_web);
    RegisterCreatureAI(npc_fei_jade_serpent);
    RegisterCreatureAI(npc_instructor_skythorn);
    RegisterCreatureAI(npc_instructor_windblade);
    RegisterCreatureAI(npc_cloud_ring);

    // Gameobjects
    RegisterGameObjectAI(go_hozen_cage);

    // Spells
    RegisterSpellScript(spell_into_the_mists_scene_jf);
    RegisterSpellScript(spell_into_the_mists_scene_end);
    RegisterSpellScript(spell_the_mission_scene_jf);
    RegisterSpellScript(spell_the_mission_scene_end);
    RegisterSpellScript(spell_cancel_blackout);
    RegisterSpellScript(spell_summon_gunship_turret);
    RegisterSpellScript(spell_cannon_explosion_reversecast);
    RegisterSpellScript(spell_barrel_explosion_reversecast);
    RegisterSpellScript(spell_rappelling_rope);
    RegisterSpellScript(spell_rappelling_rope_aura);
}
