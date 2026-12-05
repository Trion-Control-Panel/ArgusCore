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
 * Odyn, first encounter of the Trial of Valor.
 *
 * Stage 1: the raid fights Hymdall and Hyrja while Odyn watches from his throne and casts Draw Power.
 * Stage 2: once both are held at 25% health they withdraw and Odyn leaps into the room. On Heroic and Mythic
 *          Hymdall and Hyrja come back in turn (Test of the Ages) and leave again at 85% health.
 * Stage 3: at 55% health Odyn trades the Spear of Light for the storm abilities.
 * The encounter ends at 10% health; Odyn does not die.
 *
 * Sources:
 *  - spell ids, effects, durations, radii, target counts: 7.3.5 client data
 *  - mechanics: the dungeon journal text of the encounter
 *  - timers, rune count per difficulty, stage 2 order: the BigWigs module for this encounter (its author marks
 *    Heroic and Mythic as confirmed on live, Looking For Raid and Normal as unconfirmed)
 *  - Runebearer, leap, withdraw and return positions, rune colour pairing, fragment ring: the LegionCore (uWoW) and
 *    DestinyCore scripts, which agree with each other; not checked against a sniff by this project
 *
 * Not implemented, see ARGUSCORE_FIXES.md:
 *  - a Spear of Light shattering when a player touches it, and Shatter Spears (areatrigger shape and cast time unknown)
 *  - Cleansing Flame uses the one polygon that is known for all three of its casts; whether the real three differ
 *    (rotation of the gap) is not known
 *  - the conversation of the intro (3821); only Odyn's three lines are spoken, with estimated pauses
 */

#include "AreaTrigger.h"
#include "AreaTriggerAI.h"
#include "Containers.h"
#include "CreatureAI.h"
#include "CreatureAIImpl.h"
#include "GameObject.h"
#include "InstanceScript.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "PassiveAI.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "ScriptMgr.h"
#include "SharedDefines.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "SpellScript.h"
#include "TemporarySummon.h"
#include "trial_of_valor.h"

enum OdynSpells
{
    // Odyn
    SPELL_DRAW_POWER                    = 227503,
    SPELL_UNERRING_BLAST                = 227629,
    SPELL_UNERRING_BLAST_MISSILE        = 230989, // triggers 230990
    SPELL_UNERRING_BLAST_WIPE_MISSILE   = 231277, // triggers 231278, used when all five runes are still active
    SPELL_PROTECTED                     = 229584, // Mythic
    SPELL_RUNIC_BRAND                   = 231297, // Mythic, stage 3
    SPELL_RUNIC_BRAND_ENERGY            = 231384,
    SPELL_RADIANT_SMITE                 = 231350,
    SPELL_RADIANT_SMITE_DAMAGE          = 231355,
    SPELL_ECHO_OF_RADIANCE              = 231357,
    SPELL_TEST_OF_THE_CHOSEN            = 232301, // Mythic: the mark of the achievement "The Chosen"
    SPELL_ODYNS_TEST                    = 227626,
    SPELL_SPEAR_OF_LIGHT                = 228870, // missile, triggers 227712 (damage + summons 114467)
    SPELL_GLOWING_FRAGMENT_AT           = 227782,
    SPELL_GLOWING_FRAGMENT              = 227781,
    SPELL_ARCING_STORM                  = 229254,
    SPELL_ARCING_STORM_DAMAGE           = 229255,
    SPELL_ARCING_STORM_STACK            = 229256,
    SPELL_STORMFORGED_SPEAR             = 228914,
    SPELL_STORMFORGED_SPEAR_DEBUFF      = 228932,
    SPELL_STORM_OF_JUSTICE              = 227807,
    SPELL_RAGING_TEMPEST_AT             = 227804,
    SPELL_RAGING_TEMPEST                = 227811,
    SPELL_SPEAR_TRANSITION_HOLY         = 228734,
    SPELL_SPEAR_TRANSITION_THUNDER      = 228740,
    SPELL_CLEANSING_FLAME_1             = 227448, // areatrigger 8767
    SPELL_CLEANSING_FLAME_2             = 227455, // areatrigger 8769
    SPELL_CLEANSING_FLAME_3             = 227456, // areatrigger 8771
    SPELL_CLEANSING_FLAME_PERIODIC      = 227475, // triggers the damage 228683 and its stacking debuff 228686
    SPELL_CLEANSING_FLAME_DEBUFF        = 228686,
    SPELL_SKY_JUMP                      = 231166, // teleports to Helheim

    // Valarjar Runebearer
    SPELL_RUNEBEARER_SPAWN              = 230415,

    // Hymdall
    SPELL_DANCING_BLADE                 = 228003, // missile, triggers 228004 (damage + summons 114560)
    SPELL_DANCING_BLADE_AT              = 228006,
    SPELL_DANCING_BLADE_PERIODIC        = 228007,
    SPELL_HORN_OF_VALOR                 = 228012,
    SPELL_HORN_OF_VALOR_RESONANCE       = 228874,

    // Hyrja
    SPELL_EXPEL_LIGHT                   = 228029,
    SPELL_EXPEL_LIGHT_DAMAGE            = 228030,
    SPELL_SHIELD_OF_LIGHT               = 228162,

    // Hymdall and Hyrja
    SPELL_VALARJARS_BOND                = 228018,
    SPELL_VALARJARS_BOND_ODYN           = 229529, // stage 2, lasts 1.5 seconds and is refreshed while they stand together
    SPELL_REVIVIFY                      = 228171
};

enum OdynEvents
{
    // Odyn
    EVENT_DRAW_POWER = 1,
    EVENT_LEAP_INTO_BATTLE,
    EVENT_SPEAR_OF_LIGHT,
    EVENT_TEST_OF_THE_AGES,
    EVENT_STORMFORGED_SPEAR,
    EVENT_STORM_OF_JUSTICE,
    EVENT_CLEAR_DRAW_POWER,
    EVENT_CLEANSING_FLAME,
    EVENT_INTRO_CHECK,
    EVENT_PROTECTED_CHECK,
    EVENT_RUNIC_BRAND,
    EVENT_RADIANT_SMITE,
    EVENT_INTRO_2,
    EVENT_INTRO_3,

    // Hymdall
    EVENT_DANCING_BLADE,
    EVENT_HORN_OF_VALOR,

    // Hyrja
    EVENT_EXPEL_LIGHT,
    EVENT_SHIELD_OF_LIGHT,

    // Hymdall and Hyrja
    EVENT_CHECK_BOND,

    // Valarjar Runebearer
    EVENT_CHECK_RUNE
};

enum OdynTexts
{
    // Odyn
    SAY_ODYN_STAGE_2                = 0, // Well done... so far! But I will judge for myself whether you are worthy!
    SAY_ODYN_STAGE_3                = 1, // It seems I have been too gentle. Have at thee!
    SAY_ODYN_UNERRING_BLAST         = 2, // A shocking weakness!
    SAY_ODYN_STORMFORGED_SPEAR      = 3, // Odyn targets you with a Stormforged Spear!
    SAY_ODYN_STORM_OF_JUSTICE       = 4, // Feel the fury of the storm!
    SAY_ODYN_DEFEATED               = 5, // ENOUGH! Your worth is proven! ...
    SAY_ODYN_INTRO_1                = 6, // Champions! You have spilled the blood of Helya's minions. ...
    SAY_ODYN_INTRO_2                = 7, // Hymdall! Hyrja! Test the mettle of these mortals. ...
    SAY_ODYN_INTRO_3                = 8, // The battle is yours to begin, heroes!

    // Hymdall
    SAY_HYMDALL_HORN_ANNOUNCE       = 0,
    SAY_HYMDALL_HORN                = 1, // Only cowards fear the call of battle!

    // Hyrja
    SAY_HYRJA_AGGRO                 = 0, // Fall in line!
    SAY_HYRJA_SHIELD_ANNOUNCE       = 1
};

enum OdynActions
{
    ACTION_LIEUTENANT_ENGAGED = 1,  // Hymdall or Hyrja -> Odyn
    ACTION_LIEUTENANT_EVADED,       // Hymdall or Hyrja -> Odyn
    ACTION_LIEUTENANT_SUBDUED,      // Hymdall or Hyrja -> Odyn, sent when one of them drops to 25% health
    ACTION_DRAW_POWER_ENDED,        // Draw Power aura -> Odyn
    ACTION_UNERRING_BLAST_CAST,     // Unerring Blast -> Odyn
    ACTION_WITHDRAW,                // Odyn -> Hymdall and Hyrja
    ACTION_TEST_OF_THE_AGES,        // Odyn -> Hymdall or Hyrja: join the fight in stage 2
    ACTION_ENCOUNTER_RESET,         // Odyn -> Hymdall and Hyrja
    ACTION_ENCOUNTER_DONE,          // Odyn -> Hymdall and Hyrja
    ACTION_INTRO_DONE               // Odyn -> Hymdall and Hyrja: they may be attacked now
};

enum OdynMisc
{
    POINT_LEAP_INTO_BATTLE  = 1,
    POINT_WITHDRAW          = 2,
    POINT_REJOIN            = 3,

    DATA_RUNE_INDEX         = 1,
    DATA_SUBDUED            = 2,
    DATA_INTRO_DONE         = 3,

    STAGE_NOT_STARTED       = 0,
    STAGE_VALARJAR          = 1,
    STAGE_ODYN              = 2,
    STAGE_STORM             = 3,
    STAGE_DONE              = 4
};

uint32 const RuneCount = 5;

struct RuneData
{
    uint32 GameObjectData;
    uint32 RunicShieldSpell;
    uint32 BrandedSpell;
    uint32 DrawPowerSpell;
    uint32 PlayerBrandSpell;        // Mythic, stages 1 and 2: attuned to this rune
    uint32 RunicBrandSpell;         // Mythic, stage 3: Runic Brand of this colour
};

// green, blue, yellow, orange, purple; the pairing is the same in LegionCore, DestinyCore and the rune positions
RuneData const Runes[RuneCount] =
{
    { DATA_VALARJAR_RUNE_GREEN,  227594, 227500, 227976, 229583, 231346 },
    { DATA_VALARJAR_RUNE_BLUE,   227595, 227499, 227975, 229582, 231345 },
    { DATA_VALARJAR_RUNE_YELLOW, 227596, 227498, 227974, 229581, 231344 },
    { DATA_VALARJAR_RUNE_ORANGE, 227597, 227491, 227973, 229580, 231342 },
    { DATA_VALARJAR_RUNE_PURPLE, 227598, 227490, 227961, 229579, 231311 }
};

// LegionCore (uWoW) values; DestinyCore has four of the same five points
Position const RunebearerPositions[RuneCount] =
{
    { 2465.967f, 484.0451f, 749.0782f, 2.251475f },
    { 2409.139f, 485.3073f, 749.0782f, 1.117011f },
    { 2496.684f, 556.941f,  749.0782f, 3.525565f },
    { 2466.094f, 573.3021f, 749.0782f, 4.014257f },
    { 2496.595f, 501.7517f, 749.0782f, 2.740167f }
};

Position const OdynLeapPosition     = { 2399.73f,  528.816f, 748.997f, 0.0f };
Position const HymdallWithdrawPos   = { 2402.68f,  477.41f,  772.893f, 0.0f };
Position const HyrjaWithdrawPos     = { 2403.665f, 582.083f, 772.89f,  0.0f };
// where they land when they return in stage 2 (LegionCore values)
Position const HymdallRejoinPos     = { 2410.51f,   508.8186f, 748.9946f, 0.91346f };
Position const HyrjaRejoinPos       = { 2414.0634f, 552.47f,   748.9953f, 4.82082f };

float const ValarjarsBondRange      = 35.0f; // 228018 effect 1
float const RuneRadius              = 4.5f;  // radius of the rune areatriggers 8784-8788
Position const RoomCenter           = { 2428.83f, 528.594f, 748.995f, 0.0f };
Position const SpoilsPosition       = { 2412.42f, 528.691f, 748.995f, 0.0f };
int32 const LieutenantSubduedPct    = 25;
int32 const OdynStormPct            = 55;
int32 const OdynDefeatedPct         = 10;
int32 const LieutenantLeavePct      = 85;

// Looking For Raid and Normal share their timers
bool IsEasyRaid(Difficulty difficulty)
{
    return difficulty == DIFFICULTY_LFR_NEW || difficulty == DIFFICULTY_NORMAL_RAID;
}

namespace
{
void GetAlivePlayers(Creature const* me, std::vector<Player*>& players)
{
    me->GetMap()->DoOnPlayers([&](Player* player)
    {
        if (player->IsAlive() && !player->IsGameMaster() && me->IsWithinDist(player, 200.0f))
            players.push_back(player);
    });
}
}

// 114263 - Odyn
struct boss_odyn_tov : public BossAI
{
    boss_odyn_tov(Creature* creature) : BossAI(creature, DATA_ODYN), _stage(STAGE_NOT_STARTED), _defeated(false), _runeActive() { }

    void JustAppeared() override
    {
        me->SetMaxPower(POWER_ENERGY, 100); // power is set to 0 in Creature::UpdateMaxPower
        me->SetReactState(REACT_PASSIVE);
        me->SetFaction(FACTION_FRIENDLY);
        _defeated = false;
        _lastMeleeTarget.Clear();

        if (instance->GetBossState(DATA_ODYN) == DONE)
        {
            _stage = STAGE_DONE;
            me->SetNpcFlag(UNIT_NPC_FLAG_GOSSIP);
        }
        else
        {
            _stage = STAGE_NOT_STARTED;
            me->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE);

            // the intro is only held once; after a wipe Hymdall and Hyrja are ready at once
            events.Reset();
            if (_introDone)
                ReleaseLieutenants();
            else
                events.ScheduleEvent(EVENT_INTRO_CHECK, 1s);
        }
    }

    void ReleaseLieutenants()
    {
        for (uint32 data : { DATA_HYMDALL, DATA_HYRJA })
            if (Creature* lieutenant = instance->GetCreature(data))
                lieutenant->AI()->DoAction(ACTION_INTRO_DONE);
    }

    uint32 GetData(uint32 type) const override
    {
        return type == DATA_INTRO_DONE ? uint32(_introDone) : 0;
    }

    // Before the encounter: Odyn greets the raid when it enters the hall and then lets it start the fight.
    // The pauses between his three lines are estimated.
    void UpdateIntro(uint32 diff)
    {
        events.Update(diff);

        switch (events.ExecuteEvent())
        {
            case EVENT_INTRO_CHECK:
            {
                bool playerInHall = false;
                me->GetMap()->DoOnPlayers([&](Player* player)
                {
                    if (player->IsAlive() && !player->IsGameMaster() && player->IsWithinDist2d(&RoomCenter, 75.0f))
                        playerInHall = true;
                });

                if (!playerInHall)
                {
                    events.ScheduleEvent(EVENT_INTRO_CHECK, 1s);
                    break;
                }

                Talk(SAY_ODYN_INTRO_1);
                events.ScheduleEvent(EVENT_INTRO_2, 14s);
                break;
            }
            case EVENT_INTRO_2:
                Talk(SAY_ODYN_INTRO_2);
                events.ScheduleEvent(EVENT_INTRO_3, 11s);
                break;
            case EVENT_INTRO_3:
                Talk(SAY_ODYN_INTRO_3);
                _introDone = true;
                ReleaseLieutenants();
                break;
            default:
                break;
        }
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_LIEUTENANT_ENGAGED:
                if (_stage == STAGE_NOT_STARTED)
                    StartEncounter();
                break;
            case ACTION_LIEUTENANT_EVADED:
                if (_stage == STAGE_VALARJAR)
                    ResetEncounter();
                break;
            case ACTION_LIEUTENANT_SUBDUED:
            {
                if (_stage != STAGE_VALARJAR)
                    break;

                // both have to be held at 25% health at the same time
                Creature* hymdall = instance->GetCreature(DATA_HYMDALL);
                Creature* hyrja = instance->GetCreature(DATA_HYRJA);
                if (hymdall && hyrja && hymdall->AI()->GetData(DATA_SUBDUED) && hyrja->AI()->GetData(DATA_SUBDUED))
                    StartStageTwo();
                break;
            }
            case ACTION_DRAW_POWER_ENDED:
                if (_stage != STAGE_VALARJAR && _stage != STAGE_ODYN)
                    break;
                for (uint32 i = 0; i < RuneCount; ++i)
                    if (_runeActive[i])
                        DoCastSelf(Runes[i].DrawPowerSpell, true);
                Talk(SAY_ODYN_UNERRING_BLAST);
                DoCastSelf(SPELL_UNERRING_BLAST);
                break;
            case ACTION_UNERRING_BLAST_CAST:
                // the damage of each missile is calculated when it lands, keep the rune bonus until then
                events.ScheduleEvent(EVENT_CLEAR_DRAW_POWER, 5s);
                // 35 seconds (45 on the easy difficulties) from the start of the 3 second cast
                if (_stage == STAGE_VALARJAR || _stage == STAGE_ODYN)
                    events.RescheduleEvent(EVENT_DRAW_POWER, IsEasyRaid(GetDifficulty()) ? 42s : 32s);
                break;
            default:
                break;
        }
    }

    void StartEncounter()
    {
        _stage = STAGE_VALARJAR;
        _introDone = true;
        me->setActive(true);
        instance->SetBossState(DATA_ODYN, IN_PROGRESS);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me, 1);

        events.Reset();
        if (IsEasyRaid(GetDifficulty()))
            events.ScheduleEvent(EVENT_DRAW_POWER, 45s);
        else
            events.ScheduleEvent(EVENT_DRAW_POWER, IsMythic() ? 35s : 40s);
    }

    void StartStageTwo()
    {
        _stage = STAGE_ODYN;

        for (uint32 data : { DATA_HYMDALL, DATA_HYRJA })
            if (Creature* lieutenant = instance->GetCreature(data))
                lieutenant->AI()->DoAction(ACTION_WITHDRAW);

        Talk(SAY_ODYN_STAGE_2);

        // Mythic: everyone present is marked for the achievement run through the rest of the raid
        if (IsMythic())
        {
            std::vector<Player*> players;
            GetAlivePlayers(me, players);
            for (Player* player : players)
                me->AddAura(SPELL_TEST_OF_THE_CHOSEN, player);
        }

        events.CancelEvent(EVENT_DRAW_POWER);
        events.ScheduleEvent(EVENT_LEAP_INTO_BATTLE, 8s);
    }

    void StartStageThree()
    {
        _stage = STAGE_STORM;
        Talk(SAY_ODYN_STAGE_3);

        events.CancelEvent(EVENT_DRAW_POWER);
        events.CancelEvent(EVENT_SPEAR_OF_LIGHT);
        events.CancelEvent(EVENT_TEST_OF_THE_AGES);
        me->RemoveAurasDueToSpell(SPELL_DRAW_POWER);
        ClearDrawPower();

        for (uint32 data : { DATA_HYMDALL, DATA_HYRJA })
            if (Creature* lieutenant = instance->GetCreature(data))
                lieutenant->AI()->DoAction(ACTION_WITHDRAW);

        me->RemoveAurasDueToSpell(SPELL_SPEAR_TRANSITION_HOLY);
        DoCastSelf(SPELL_SPEAR_TRANSITION_THUNDER, true);
        DoCastSelf(SPELL_ARCING_STORM, true);

        _stormOfJusticeCount = 0;
        _stormforgedSpearCount = 0;
        _cleansingFlameCount = 0;
        events.ScheduleEvent(EVENT_CLEANSING_FLAME, 1s);
        if (IsMythic())
            events.ScheduleEvent(EVENT_RUNIC_BRAND, 21s);
        events.ScheduleEvent(EVENT_STORM_OF_JUSTICE, 4s);
        events.ScheduleEvent(EVENT_STORMFORGED_SPEAR, 9s);
    }

    void FinishEncounter()
    {
        _stage = STAGE_DONE;
        events.Reset();
        ClearDrawPower();
        summons.DespawnAll();

        me->RemoveAllAuras();
        me->SetFaction(FACTION_FRIENDLY);
        me->SetReactState(REACT_PASSIVE);
        me->AttackStop();
        me->CombatStop(true);
        me->SetNpcFlag(UNIT_NPC_FLAG_GOSSIP); // he offers the way down to Helheim

        RemoveEncounterAuras();
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        instance->SetBossState(DATA_ODYN, DONE);

        for (uint32 data : { DATA_HYMDALL, DATA_HYRJA })
            if (Creature* lieutenant = instance->GetCreature(data))
                lieutenant->AI()->DoAction(ACTION_ENCOUNTER_DONE);

        Talk(SAY_ODYN_DEFEATED);

        // his reward for the raid stands in front of the throne
        me->SummonGameObject(GO_ODYN_SPOILS, SpoilsPosition, QuaternionData::fromEulerAnglesZYX(0.0f, 0.0f, 0.0f), 7_days);
    }

    void ResetEncounter()
    {
        if (_stage == STAGE_NOT_STARTED || _stage == STAGE_DONE)
            return;

        _stage = STAGE_NOT_STARTED;
        events.Reset();
        ClearDrawPower();
        summons.DespawnAll();

        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        RemoveEncounterAuras();

        for (uint32 data : { DATA_HYMDALL, DATA_HYRJA })
            if (Creature* lieutenant = instance->GetCreature(data))
                lieutenant->AI()->DoAction(ACTION_ENCOUNTER_RESET);

        _DespawnAtEvade();
    }

    void RemoveEncounterAuras()
    {
        me->RemoveAllAreaTriggers();
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_STORMFORGED_SPEAR_DEBUFF);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_STORM_OF_JUSTICE);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_CLEANSING_FLAME_PERIODIC);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_CLEANSING_FLAME_DEBUFF);
    }

    bool OnGossipSelect(Player* player, uint32 /*menuId*/, uint32 /*gossipListId*/) override
    {
        if (_stage != STAGE_DONE)
            return false;

        CloseGossipMenuFor(player);
        player->CastSpell(player, SPELL_SKY_JUMP, true);
        return true;
    }

    void EnterEvadeMode(EvadeReason /*why*/) override
    {
        if (_stage == STAGE_DONE)
            return;

        if (_stage == STAGE_ODYN || _stage == STAGE_STORM)
            ResetEncounter();
    }

    void MovementInform(uint32 type, uint32 pointId) override
    {
        if (type != EFFECT_MOTION_TYPE || pointId != POINT_LEAP_INTO_BATTLE || _stage != STAGE_ODYN)
            return;

        me->SetReactState(REACT_AGGRESSIVE);
        DoCastSelf(SPELL_SPEAR_TRANSITION_HOLY, true);
        DoZoneInCombat();

        events.ScheduleEvent(EVENT_DRAW_POWER, IsMythic() ? 37500ms : 43s);
        // every 10 seconds, about every 15 on Mythic (encounter guides; not timed by the boss mod)
        events.ScheduleEvent(EVENT_SPEAR_OF_LIGHT, IsMythic() ? 15s : 10s);

        // Test of the Ages: Hyrja is the first to come back
        if (!IsEasyRaid(GetDifficulty()))
        {
            _nextLieutenant = DATA_HYRJA;
            events.ScheduleEvent(EVENT_TEST_OF_THE_AGES, 16s);
        }
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo = nullptr*/) override
    {
        if (_stage == STAGE_ODYN && me->HealthBelowPctDamaged(OdynStormPct, damage))
            StartStageThree();

        if (_stage == STAGE_DONE || _defeated)
            damage = 0;
        else if (_stage == STAGE_STORM && me->HealthBelowPctDamaged(OdynDefeatedPct, damage))
        {
            uint64 floor = me->CountPctFromMaxHealth(OdynDefeatedPct);
            damage = me->GetHealth() > floor ? uint32(me->GetHealth() - floor) : 0;
            _defeated = true; // the encounter is closed on the next update, not from inside the damage calculation
        }
    }

    // Odyn's Test: every consecutive melee attack against the same target speeds Odyn up
    void DamageDealt(Unit* victim, uint32& /*damage*/, DamageEffectType damageType) override
    {
        if (damageType != DIRECT_DAMAGE || (_stage != STAGE_ODYN && _stage != STAGE_STORM))
            return;

        if (victim->GetGUID() == _lastMeleeTarget)
            DoCastSelf(SPELL_ODYNS_TEST, true);
        else
        {
            me->RemoveAurasDueToSpell(SPELL_ODYNS_TEST);
            _lastMeleeTarget = victim->GetGUID();
        }
    }

    void JustSummoned(Creature* summon) override
    {
        summons.Summon(summon);

        // each spear throws out Glowing Fragments as it lands (227712 effect 3: five, three in Looking For Raid),
        // in a ring 3 yards around it (ring size from LegionCore)
        if (summon->GetEntry() == NPC_SPEAR_OF_LIGHT)
        {
            uint32 fragments = IsLFR() ? 3 : 5;
            for (uint32 i = 0; i < fragments; ++i)
            {
                Position pos = summon->GetPosition();
                summon->MovePosition(pos, 3.0f, float(2.0 * M_PI) * i / fragments);
                me->CastSpell(pos, SPELL_GLOWING_FRAGMENT_AT, true);
            }
        }
    }

    void SummonedCreatureDies(Creature* summon, Unit* /*killer*/) override
    {
        if (summon->GetEntry() != NPC_VALARJAR_RUNEBEARER)
            return;

        uint32 runeIndex = summon->AI()->GetData(DATA_RUNE_INDEX);
        if (runeIndex >= RuneCount)
            return;

        if (!IsMythic())
        {
            SetRuneActive(runeIndex, false);
            return;
        }

        // Mythic: the rune no longer feeds Unerring Blast but stays empowered. Up to four players without a brand are
        // attuned to it and are Protected from the blast while they stand in it.
        _runeActive[runeIndex] = false;
        _runeEmpowered[runeIndex] = true;

        std::vector<Player*> players;
        GetAlivePlayers(me, players);
        players.erase(std::remove_if(players.begin(), players.end(), [](Player const* player)
        {
            for (RuneData const& rune : Runes)
                if (player->HasAura(rune.PlayerBrandSpell))
                    return true;
            return false;
        }), players.end());

        Trinity::Containers::RandomResize(players, 4);
        for (Player* player : players)
            me->AddAura(Runes[runeIndex].PlayerBrandSpell, player);

        events.RescheduleEvent(EVENT_PROTECTED_CHECK, 500ms);
    }

    void UpdateProtected()
    {
        me->GetMap()->DoOnPlayers([this](Player* player)
        {
            bool isProtected = false;
            for (uint32 i = 0; i < RuneCount && !isProtected; ++i)
            {
                if (!_runeEmpowered[i] || !player->HasAura(Runes[i].PlayerBrandSpell))
                    continue;

                GameObject* rune = instance->GetGameObject(Runes[i].GameObjectData);
                isProtected = rune && player->IsWithinDist2d(rune, RuneRadius);
            }

            if (isProtected && !player->HasAura(SPELL_PROTECTED))
                me->AddAura(SPELL_PROTECTED, player);
            else if (!isProtected)
                player->RemoveAurasDueToSpell(SPELL_PROTECTED);
        });
    }

    void SetRuneActive(uint32 runeIndex, bool active)
    {
        _runeActive[runeIndex] = active;
        if (GameObject* rune = instance->GetGameObject(Runes[runeIndex].GameObjectData))
            rune->SetGoState(active ? GO_STATE_ACTIVE : GO_STATE_READY);
    }

    void ClearDrawPower()
    {
        for (uint32 i = 0; i < RuneCount; ++i)
        {
            SetRuneActive(i, false);
            _runeEmpowered[i] = false;
            me->RemoveAurasDueToSpell(Runes[i].DrawPowerSpell);
            instance->DoRemoveAurasDueToSpellOnPlayers(Runes[i].PlayerBrandSpell);
        }

        events.CancelEvent(EVENT_PROTECTED_CHECK);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_PROTECTED);
        summons.DespawnEntry(NPC_VALARJAR_RUNEBEARER);
        me->SetPower(POWER_ENERGY, 0);
    }

    void DrawPower()
    {
        std::vector<Player*> players;
        GetAlivePlayers(me, players);
        if (players.empty())
            return;

        Trinity::Containers::RandomShuffle(players);

        // three runes in stage 1 on the easy difficulties, all five otherwise
        std::vector<uint32> runes = { 0, 1, 2, 3, 4 };
        if (_stage == STAGE_VALARJAR && IsEasyRaid(GetDifficulty()))
            Trinity::Containers::RandomResize(runes, 3);

        for (uint32 i : runes)
        {
            SetRuneActive(i, true);

            TempSummon* runebearer = me->SummonCreature(NPC_VALARJAR_RUNEBEARER, RunebearerPositions[i], TEMPSUMMON_CORPSE_TIMED_DESPAWN, 3s);
            if (!runebearer)
                continue;

            runebearer->AI()->SetData(DATA_RUNE_INDEX, i);
            runebearer->AI()->SetGUID(players[i % players.size()]->GetGUID(), DATA_RUNE_INDEX);
        }

        DoCastSelf(SPELL_DRAW_POWER);
    }

    void UpdateAI(uint32 diff) override
    {
        if (_stage == STAGE_NOT_STARTED)
        {
            if (!_introDone)
                UpdateIntro(diff);
            return;
        }

        if (_stage == STAGE_DONE)
            return;

        if (_defeated)
        {
            FinishEncounter();
            return;
        }

        // Odyn is not in combat himself while Hymdall and Hyrja are fighting
        if (_stage != STAGE_VALARJAR && me->HasReactState(REACT_AGGRESSIVE) && !UpdateVictim())
            return;

        events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        switch (events.ExecuteEvent())
        {
            case EVENT_DRAW_POWER:
                DrawPower(); // the next one is scheduled when Unerring Blast has been cast
                break;
            case EVENT_LEAP_INTO_BATTLE:
                me->SetFaction(FACTION_MONSTER_2);
                me->RemoveUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
                me->GetMotionMaster()->MoveJump(OdynLeapPosition, 25.0f, 10.0f, POINT_LEAP_INTO_BATTLE);
                break;
            case EVENT_TEST_OF_THE_AGES:
                if (Creature* lieutenant = instance->GetCreature(_nextLieutenant))
                    lieutenant->AI()->DoAction(ACTION_TEST_OF_THE_AGES);
                _nextLieutenant = _nextLieutenant == DATA_HYRJA ? DATA_HYMDALL : DATA_HYRJA;
                events.ScheduleEvent(EVENT_TEST_OF_THE_AGES, IsMythic() ? 66s : 69500ms);
                break;
            case EVENT_CLEAR_DRAW_POWER:
                ClearDrawPower();
                break;
            case EVENT_SPEAR_OF_LIGHT:
            {
                // "several players": three on Mythic according to the encounter guides, used for every difficulty
                std::vector<Player*> players;
                GetAlivePlayers(me, players);
                Trinity::Containers::RandomResize(players, 3);
                for (Player* player : players)
                    me->CastSpell(player->GetPosition(), SPELL_SPEAR_OF_LIGHT, true);

                events.ScheduleEvent(EVENT_SPEAR_OF_LIGHT, IsMythic() ? 15s : 10s);
                break;
            }
            case EVENT_PROTECTED_CHECK:
                UpdateProtected();
                events.ScheduleEvent(EVENT_PROTECTED_CHECK, 500ms);
                break;
            case EVENT_RUNIC_BRAND:
            {
                // Mythic: every player gets a rune at random; six seconds later Radiant Smite makes each of them hurt
                // everyone nearby who carries a different one
                DoCastAOE(SPELL_RUNIC_BRAND, true);
                DoCastSelf(SPELL_RUNIC_BRAND_ENERGY, true);

                std::vector<Player*> players;
                GetAlivePlayers(me, players);
                for (Player* player : players)
                    DoCast(player, Runes[urand(0, RuneCount - 1)].RunicBrandSpell, true);

                events.ScheduleEvent(EVENT_RADIANT_SMITE, 6s);
                break;
            }
            case EVENT_RADIANT_SMITE:
                DoCastAOE(SPELL_RADIANT_SMITE);
                events.ScheduleEvent(EVENT_RUNIC_BRAND, 29500ms); // 28 seconds after the 1.5 second cast
                break;
            case EVENT_CLEANSING_FLAME:
            {
                // The three casts follow each other every 35 seconds and each flame burns for 35 seconds. Their client
                // target is a nearby creature that cannot be resolved here, so the areatrigger is placed directly.
                static constexpr std::array<std::pair<uint32, uint32>, 3> Flames =
                {{
                    { SPELL_CLEANSING_FLAME_1, 8767 },
                    { SPELL_CLEANSING_FLAME_2, 8769 },
                    { SPELL_CLEANSING_FLAME_3, 8771 }
                }};

                auto const& [spellId, createPropertiesId] = Flames[_cleansingFlameCount++ % Flames.size()];
                if (SpellInfo const* flame = sSpellMgr->GetSpellInfo(spellId, GetDifficulty()))
                    AreaTrigger::CreateAreaTrigger({ createPropertiesId, false }, RoomCenter, flame->GetDuration(), me, nullptr,
                        { flame->GetSpellXSpellVisualId(me), 0 }, flame);

                events.ScheduleEvent(EVENT_CLEANSING_FLAME, 35s);
                break;
            }
            case EVENT_STORM_OF_JUSTICE:
                Talk(SAY_ODYN_STORM_OF_JUSTICE);
                DoCastAOE(SPELL_STORM_OF_JUSTICE, true);
                events.ScheduleEvent(EVENT_STORM_OF_JUSTICE, (++_stormOfJusticeCount % 3) ? 11s : 13500ms);
                break;
            case EVENT_STORMFORGED_SPEAR:
                if (Unit* victim = me->GetVictim())
                {
                    Talk(SAY_ODYN_STORMFORGED_SPEAR, victim);
                    DoCast(victim, SPELL_STORMFORGED_SPEAR);
                }
                events.ScheduleEvent(EVENT_STORMFORGED_SPEAR, (++_stormforgedSpearCount % 3) ? 11s : 13500ms);
                break;
            default:
                break;
        }
    }

private:
    uint8 _stage;
    bool _defeated;
    bool _introDone = false; // kept over a respawn
    uint8 _stormOfJusticeCount = 0;
    uint8 _stormforgedSpearCount = 0;
    uint8 _cleansingFlameCount = 0;
    uint32 _nextLieutenant = DATA_HYRJA;
    std::array<bool, RuneCount> _runeActive;
    std::array<bool, RuneCount> _runeEmpowered = { };
    ObjectGuid _lastMeleeTarget;
};

// 114361 - Hymdall
// 114360 - Hyrja
struct npc_valarjar_lieutenant_tov : public ScriptedAI
{
    npc_valarjar_lieutenant_tov(Creature* creature, uint32 partnerData, Position const& withdrawPosition, Position const& rejoinPosition) :
        ScriptedAI(creature), _instance(creature->GetInstanceScript()), _stageTwo(false), _partnerData(partnerData),
        _withdrawPosition(withdrawPosition), _rejoinPosition(rejoinPosition),
        _subdued(false), _pendingSubdue(false), _pendingLeave(false), _withdrawn(false) { }

    void JustAppeared() override
    {
        _events.Reset();
        _stageTwo = false;
        _subdued = false;
        _pendingSubdue = false;
        _pendingLeave = false;

        // the template faction is the friendly one they have before and after the encounter
        if (_instance->GetBossState(DATA_ODYN) == DONE)
        {
            me->SetReactState(REACT_PASSIVE);
            _withdrawn = true;
        }
        else
        {
            _withdrawn = false;

            // Odyn has to finish his greeting before they can be fought
            Creature* odyn = _instance->GetCreature(DATA_ODYN);
            if (odyn && odyn->IsAIEnabled() && odyn->AI()->GetData(DATA_INTRO_DONE))
                BecomeHostile();
            else
            {
                me->SetFaction(FACTION_FRIENDLY);
                me->SetReactState(REACT_PASSIVE);
                me->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
            }
        }
    }

    void BecomeHostile()
    {
        me->SetFaction(FACTION_MONSTER_2);
        me->SetReactState(REACT_AGGRESSIVE);
        me->RemoveUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        if (_stageTwo)
            return;

        _instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me, 2);
        me->setActive(true);
        DoZoneInCombat();

        if (Creature* partner = _instance->GetCreature(_partnerData))
            if (!partner->IsEngaged())
                DoZoneInCombat(partner);

        if (Creature* odyn = _instance->GetCreature(DATA_ODYN))
            odyn->AI()->DoAction(ACTION_LIEUTENANT_ENGAGED);

        _events.ScheduleEvent(EVENT_CHECK_BOND, 1s);
        ScheduleAbilities();
    }

    virtual void ScheduleAbilities() = 0;
    virtual void ExecuteAbility(uint32 eventId) = 0;

    void EnterEvadeMode(EvadeReason /*why*/) override
    {
        // in stage 2 it is Odyn who decides that the raid has wiped
        if (_withdrawn || _stageTwo)
            return;

        if (Creature* odyn = _instance->GetCreature(DATA_ODYN))
            odyn->AI()->DoAction(ACTION_LIEUTENANT_EVADED);
    }

    void Withdraw()
    {
        if (_withdrawn)
            return;

        _withdrawn = true;
        _pendingLeave = false;
        _events.Reset();
        _instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        me->InterruptNonMeleeSpells(true);
        me->RemoveAurasDueToSpell(SPELL_VALARJARS_BOND);
        me->RemoveAurasDueToSpell(SPELL_VALARJARS_BOND_ODYN);
        me->SetReactState(REACT_PASSIVE);
        me->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
        me->AttackStop();
        me->CombatStop(true);
        EngagementOver();
        me->GetMotionMaster()->MoveJump(_withdrawPosition, 25.0f, 10.0f, POINT_WITHDRAW);
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_ENCOUNTER_DONE:
                Withdraw();
                me->SetFaction(FACTION_FRIENDLY);
                break;
            case ACTION_WITHDRAW:
                if (_withdrawn)
                    _stageTwo = false; // also stops a return to the arena that is still in the air
                Withdraw();
                break;
            case ACTION_TEST_OF_THE_AGES:
                if (!_withdrawn)
                    break;

                // they come back healed: Revivify restores them completely on these difficulties
                _stageTwo = true;
                _subdued = false;
                _pendingSubdue = false;
                me->SetFullHealth();
                me->GetMotionMaster()->MoveJump(_rejoinPosition, 25.0f, 10.0f, POINT_REJOIN);
                break;
            case ACTION_INTRO_DONE:
                if (!_withdrawn && !_stageTwo && !me->IsInCombat())
                    BecomeHostile();
                break;
            case ACTION_ENCOUNTER_RESET:
                _events.Reset();
                _instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
                me->DespawnOrUnsummon(0s, 30s);
                break;
            default:
                break;
        }
    }

    void MovementInform(uint32 type, uint32 pointId) override
    {
        if (type != EFFECT_MOTION_TYPE || pointId != POINT_REJOIN || !_stageTwo)
            return;

        _withdrawn = false;
        _instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me, 2);
        me->RemoveUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
        me->SetReactState(REACT_AGGRESSIVE);
        DoZoneInCombat();

        _events.Reset();
        _events.ScheduleEvent(EVENT_CHECK_BOND, 1s);
        ScheduleAbilities();
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo = nullptr*/) override
    {
        if (_withdrawn || _subdued || _pendingLeave)
        {
            damage = 0;
            return;
        }

        // Stage 2: they leave the arena again at 85% health
        if (_stageTwo)
        {
            if (me->HealthBelowPctDamaged(LieutenantLeavePct, damage))
            {
                uint64 floor = me->CountPctFromMaxHealth(LieutenantLeavePct);
                damage = me->GetHealth() > floor ? uint32(me->GetHealth() - floor) : 0;
                _pendingLeave = true; // handled on the next update, not from inside the damage calculation
            }
            return;
        }

        // Stage 1: at 25% health they stop taking damage and heal themselves with Revivify
        if (!me->HealthBelowPctDamaged(LieutenantSubduedPct, damage))
            return;

        uint64 floor = me->CountPctFromMaxHealth(LieutenantSubduedPct);
        damage = me->GetHealth() > floor ? uint32(me->GetHealth() - floor) : 0;

        _subdued = true;
        _pendingSubdue = true; // handled on the next update, not from inside the damage calculation
    }

    uint32 GetData(uint32 type) const override
    {
        return type == DATA_SUBDUED ? uint32(_subdued) : 0;
    }

    void OnSpellCast(SpellInfo const* spellInfo) override
    {
        // Revivify went through: the other one was not brought down in time
        if (spellInfo->Id == SPELL_REVIVIFY)
            _subdued = false;
    }

    void CheckBond()
    {
        if (_stageTwo)
        {
            // Heroic and Mythic: the bond also ties them to Odyn
            Creature* odyn = _instance->GetCreature(DATA_ODYN);
            if (odyn && me->IsWithinDist2d(odyn, ValarjarsBondRange))
            {
                DoCastSelf(SPELL_VALARJARS_BOND_ODYN, true);
                odyn->CastSpell(odyn, SPELL_VALARJARS_BOND_ODYN, true);
            }
            return;
        }

        Creature* partner = _instance->GetCreature(_partnerData);
        if (partner && partner->IsAlive() && me->IsWithinDist2d(partner, ValarjarsBondRange))
        {
            if (!me->HasAura(SPELL_VALARJARS_BOND))
                DoCastSelf(SPELL_VALARJARS_BOND, true);
        }
        else
            me->RemoveAurasDueToSpell(SPELL_VALARJARS_BOND);
    }

    void UpdateAI(uint32 diff) override
    {
        if (_withdrawn)
            return;

        if (_pendingLeave)
        {
            Withdraw();
            return;
        }

        if (!UpdateVictim())
            return;

        if (_pendingSubdue)
        {
            _pendingSubdue = false;
            me->InterruptNonMeleeSpells(true);
            DoCastSelf(SPELL_REVIVIFY);

            if (Creature* odyn = _instance->GetCreature(DATA_ODYN))
                odyn->AI()->DoAction(ACTION_LIEUTENANT_SUBDUED);

            return;
        }

        _events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        // Revivify was stopped before it finished: they stay at 25% health and keep trying
        if (_subdued)
        {
            DoCastSelf(SPELL_REVIVIFY);
            return;
        }

        switch (uint32 eventId = _events.ExecuteEvent())
        {
            case 0:
                break;
            case EVENT_CHECK_BOND:
                CheckBond();
                _events.ScheduleEvent(EVENT_CHECK_BOND, 1s);
                break;
            default:
                ExecuteAbility(eventId);
                break;
        }
    }

protected:
    bool IsEasy() const { return IsEasyRaid(GetDifficulty()); }

    // BigWigs keeps a fixed list for the first Mythic casts and falls back to 20 seconds after it
    template<std::size_t N>
    static Milliseconds MythicTimer(std::array<uint32, N> const& timers, uint32 castCount)
    {
        return castCount < N ? Seconds(timers[castCount]) : 20s;
    }

    InstanceScript* _instance;
    EventMap _events;
    bool _stageTwo;

private:
    uint32 _partnerData;
    Position _withdrawPosition;
    Position _rejoinPosition;
    bool _subdued;
    bool _pendingSubdue;
    bool _pendingLeave;
    bool _withdrawn;
};

// 114361 - Hymdall
struct npc_hymdall_tov : public npc_valarjar_lieutenant_tov
{
    npc_hymdall_tov(Creature* creature) : npc_valarjar_lieutenant_tov(creature, DATA_HYRJA, HymdallWithdrawPos, HymdallRejoinPos), _hornCount(0) { }

    void ScheduleAbilities() override
    {
        _hornCount = 0;
        // Dancing Blade is not timed by the boss mod; 20 seconds is the reference core's value
        _events.ScheduleEvent(EVENT_DANCING_BLADE, 20s);
        if (_stageTwo)
            _events.ScheduleEvent(EVENT_HORN_OF_VALOR, 10s);
        else
            _events.ScheduleEvent(EVENT_HORN_OF_VALOR, IsEasy() ? 10s : 8s);
    }

    void ExecuteAbility(uint32 eventId) override
    {
        switch (eventId)
        {
            case EVENT_DANCING_BLADE:
                if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true))
                    DoCast(target, SPELL_DANCING_BLADE);
                _events.ScheduleEvent(EVENT_DANCING_BLADE, 20s);
                break;
            case EVENT_HORN_OF_VALOR:
                Talk(SAY_HYMDALL_HORN_ANNOUNCE);
                Talk(SAY_HYMDALL_HORN);
                DoCastAOE(SPELL_HORN_OF_VALOR);
                ++_hornCount;
                if (IsEasy())
                    _events.ScheduleEvent(EVENT_HORN_OF_VALOR, 75s);
                else if (IsMythic() && !_stageTwo)
                    _events.ScheduleEvent(EVENT_HORN_OF_VALOR, MythicTimer(HornOfValorMythic, _hornCount));
                else
                    _events.ScheduleEvent(EVENT_HORN_OF_VALOR, (_hornCount % 2) ? 27s : 43s);
                break;
            default:
                break;
        }
    }

private:
    static constexpr std::array<uint32, 5> HornOfValorMythic = { 8, 22, 20, 35, 53 };

    uint32 _hornCount;
};

// 114360 - Hyrja
struct npc_hyrja_tov : public npc_valarjar_lieutenant_tov
{
    npc_hyrja_tov(Creature* creature) : npc_valarjar_lieutenant_tov(creature, DATA_HYMDALL, HyrjaWithdrawPos, HyrjaRejoinPos),
        _expelLightCount(0), _shieldCount(0) { }

    void ScheduleAbilities() override
    {
        _expelLightCount = 0;
        _shieldCount = 0;

        if (_stageTwo)
        {
            _events.ScheduleEvent(EVENT_EXPEL_LIGHT, 5s);
            _events.ScheduleEvent(EVENT_SHIELD_OF_LIGHT, 9500ms);
            return;
        }

        Talk(SAY_HYRJA_AGGRO);
        if (IsEasy())
        {
            _events.ScheduleEvent(EVENT_SHIELD_OF_LIGHT, 30s);
            _events.ScheduleEvent(EVENT_EXPEL_LIGHT, 40s);
        }
        else
        {
            _events.ScheduleEvent(EVENT_SHIELD_OF_LIGHT, IsMythic() ? 20s : 24s);
            _events.ScheduleEvent(EVENT_EXPEL_LIGHT, IsMythic() ? 25s : 32s);
        }
    }

    void ExecuteAbility(uint32 eventId) override
    {
        switch (eventId)
        {
            case EVENT_EXPEL_LIGHT:
                if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true))
                    DoCast(target, SPELL_EXPEL_LIGHT);
                ++_expelLightCount;
                if (IsEasy())
                    _events.ScheduleEvent(EVENT_EXPEL_LIGHT, (_expelLightCount % 2) ? 20s : 55s);
                else if (_stageTwo)
                    _events.ScheduleEvent(EVENT_EXPEL_LIGHT, 18s);
                else if (IsMythic())
                    _events.ScheduleEvent(EVENT_EXPEL_LIGHT, MythicTimer(ExpelLightMythic, _expelLightCount));
                else
                    _events.ScheduleEvent(EVENT_EXPEL_LIGHT, (_expelLightCount % 2) ? 32s : 38s);
                break;
            case EVENT_SHIELD_OF_LIGHT:
                if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true))
                {
                    Talk(SAY_HYRJA_SHIELD_ANNOUNCE, target);
                    me->SetFacingToObject(target);
                    DoCast(target, SPELL_SHIELD_OF_LIGHT);
                }
                ++_shieldCount;
                if (IsEasy())
                    _events.ScheduleEvent(EVENT_SHIELD_OF_LIGHT, 75s);
                else if (_stageTwo)
                    _events.ScheduleEvent(EVENT_SHIELD_OF_LIGHT, 25500ms);
                else if (IsMythic())
                    _events.ScheduleEvent(EVENT_SHIELD_OF_LIGHT, MythicTimer(ShieldOfLightMythic, _shieldCount));
                else
                    _events.ScheduleEvent(EVENT_SHIELD_OF_LIGHT, (_shieldCount % 2) ? 32s : 38s);
                break;
            default:
                break;
        }
    }

private:
    static constexpr std::array<uint32, 6> ExpelLightMythic = { 25, 20, 15, 30, 20, 15 };
    static constexpr std::array<uint32, 6> ShieldOfLightMythic = { 20, 20, 33, 22, 20, 35 };

    uint32 _expelLightCount;
    uint32 _shieldCount;
};

// 114996 - Valarjar Runebearer
struct npc_valarjar_runebearer_tov : public ScriptedAI
{
    npc_valarjar_runebearer_tov(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript()), _runeIndex(RuneCount) { }

    void JustAppeared() override
    {
        me->SetFaction(FACTION_MONSTER_2);
        DoCastSelf(SPELL_RUNEBEARER_SPAWN, true);
    }

    void SetData(uint32 type, uint32 value) override
    {
        if (type != DATA_RUNE_INDEX || value >= RuneCount)
            return;

        _runeIndex = value;
        DoCastSelf(Runes[_runeIndex].RunicShieldSpell, true);
        _events.ScheduleEvent(EVENT_CHECK_RUNE, 500ms);
    }

    uint32 GetData(uint32 type) const override
    {
        return type == DATA_RUNE_INDEX ? _runeIndex : 0;
    }

    void SetGUID(ObjectGuid const& guid, int32 type) override
    {
        if (type != DATA_RUNE_INDEX || _runeIndex >= RuneCount)
            return;

        Player* target = ObjectAccessor::GetPlayer(*me, guid);
        if (!target)
            return;

        _targetGuid = guid;
        AttackStart(target);
        // Branded: the Runebearer fixates the player it is cast on
        DoCast(target, Runes[_runeIndex].BrandedSpell, true);
    }

    void JustDied(Unit* /*killer*/) override
    {
        RemoveBrand();
    }

    void OnDespawn() override
    {
        RemoveBrand();
    }

    void RemoveBrand()
    {
        if (_runeIndex >= RuneCount)
            return;

        if (Player* target = ObjectAccessor::GetPlayer(*me, _targetGuid))
            target->RemoveAurasDueToSpell(Runes[_runeIndex].BrandedSpell, me->GetGUID());
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        if (_events.ExecuteEvent() == EVENT_CHECK_RUNE)
        {
            // the Runic Shield only drops while the Runebearer stands in the rune of its own colour
            GameObject* rune = _instance->GetGameObject(Runes[_runeIndex].GameObjectData);
            if (rune && me->IsWithinDist2d(rune, RuneRadius))
                me->RemoveAurasDueToSpell(Runes[_runeIndex].RunicShieldSpell);
            else if (!me->HasAura(Runes[_runeIndex].RunicShieldSpell))
                DoCastSelf(Runes[_runeIndex].RunicShieldSpell, true);

            _events.ScheduleEvent(EVENT_CHECK_RUNE, 500ms);
        }

        UpdateVictim();
    }

private:
    InstanceScript* _instance;
    EventMap _events;
    uint32 _runeIndex;
    ObjectGuid _targetGuid;
};

// 114560 - Dancing Blade
// 114485 - Raging Tempest
template<uint32 AreaTriggerSpellId>
struct npc_tov_areatrigger_holder : public NullCreatureAI
{
    npc_tov_areatrigger_holder(Creature* creature) : NullCreatureAI(creature) { }

    void JustAppeared() override
    {
        me->SetReactState(REACT_PASSIVE);
        me->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
        me->SetUnitFlag(UNIT_FLAG_UNINTERACTIBLE);
        me->CastSpell(me, AreaTriggerSpellId, true);

        // summoned by Hymdall or by a player's aura; Odyn removes them when the encounter stops
        if (InstanceScript* instance = me->GetInstanceScript())
            if (Creature* odyn = instance->GetCreature(DATA_ODYN))
                if (odyn->IsAIEnabled())
                    odyn->AI()->JustSummoned(me);
    }
};

// 114467 - Spear of Light
struct npc_spear_of_light_tov : public NullCreatureAI
{
    npc_spear_of_light_tov(Creature* creature) : NullCreatureAI(creature) { }

    void JustAppeared() override
    {
        me->SetReactState(REACT_PASSIVE);
        me->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
        me->SetUnitFlag(UNIT_FLAG_UNINTERACTIBLE);
    }
};

// 227503 - Draw Power
class spell_odyn_draw_power : public AuraScript
{
    void HandlePeriodic(AuraEffect const* aurEff)
    {
        // Odyn reaches 100 energy when the aura ends
        int32 totalTicks = std::max<int32>(1, aurEff->GetTotalTicks());
        GetTarget()->SetPower(POWER_ENERGY, std::min<int32>(100, int32(aurEff->GetTickNumber()) * 100 / totalTicks));
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (GetTargetApplication()->GetRemoveMode() != AURA_REMOVE_BY_EXPIRE)
            return;

        if (Creature* odyn = GetTarget()->ToCreature())
            if (odyn->IsAIEnabled())
                odyn->AI()->DoAction(ACTION_DRAW_POWER_ENDED);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_odyn_draw_power::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
        AfterEffectRemove += AuraEffectRemoveFn(spell_odyn_draw_power::HandleRemove, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 227629 - Unerring Blast
class spell_odyn_unerring_blast : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_UNERRING_BLAST_MISSILE });
    }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        targets.remove_if([](WorldObject const* target) { return !target->IsPlayer(); });
    }

    void HandleHitTarget(SpellEffIndex /*effIndex*/)
    {
        // with all five runes still active the blast is the one nobody survives
        Unit* caster = GetCaster();
        bool allRunesActive = true;
        for (RuneData const& rune : Runes)
            allRunesActive = allRunesActive && caster->HasAura(rune.DrawPowerSpell);

        caster->CastSpell(GetHitUnit(), allRunesActive ? SPELL_UNERRING_BLAST_WIPE_MISSILE : SPELL_UNERRING_BLAST_MISSILE, true);
    }

    void HandleAfterCast()
    {
        if (Creature* odyn = GetCaster()->ToCreature())
            if (odyn->IsAIEnabled())
                odyn->AI()->DoAction(ACTION_UNERRING_BLAST_CAST);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_odyn_unerring_blast::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENTRY);
        OnEffectHitTarget += SpellEffectFn(spell_odyn_unerring_blast::HandleHitTarget, EFFECT_0, SPELL_EFFECT_DUMMY);
        AfterCast += SpellCastFn(spell_odyn_unerring_blast::HandleAfterCast);
    }
};

// 231384 - Runic Brand
class spell_odyn_runic_brand_energy : public AuraScript
{
    void HandlePeriodic(AuraEffect const* aurEff)
    {
        // Odyn reaches 100 energy when the aura ends
        int32 totalTicks = std::max<int32>(1, aurEff->GetTotalTicks());
        GetTarget()->SetPower(POWER_ENERGY, std::min<int32>(100, int32(aurEff->GetTickNumber()) * 100 / totalTicks));
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_odyn_runic_brand_energy::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 231350 - Radiant Smite
class spell_odyn_radiant_smite : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_RADIANT_SMITE_DAMAGE, SPELL_ECHO_OF_RADIANCE });
    }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        targets.remove_if([](WorldObject const* target) { return !target->IsPlayer(); });
    }

    void HandleHitTarget(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        caster->CastSpell(target, SPELL_RADIANT_SMITE_DAMAGE, true);
        // each player then triggers an Echo of Radiance around himself
        target->CastSpell(target, SPELL_ECHO_OF_RADIANCE, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetOriginalCaster(caster->GetGUID()));
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_odyn_radiant_smite::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_odyn_radiant_smite::HandleHitTarget, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 231357 - Echo of Radiance
class spell_odyn_echo_of_radiance : public SpellScript
{
    // players who carry the same rune as the one the echo comes from are immune to it
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        Unit* caster = GetCaster();
        uint32 casterBrand = 0;
        for (RuneData const& rune : Runes)
            if (caster->HasAura(rune.RunicBrandSpell))
                casterBrand = rune.RunicBrandSpell;

        targets.remove_if([caster, casterBrand](WorldObject const* target)
        {
            Unit const* unit = target->ToUnit();
            return !target->IsPlayer() || target == caster || (casterBrand && unit->HasAura(casterBrand));
        });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_odyn_echo_of_radiance::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENTRY);
    }
};

// 229254 - Arcing Storm
class spell_odyn_arcing_storm : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_ARCING_STORM_DAMAGE, SPELL_ARCING_STORM_STACK });
    }

    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        Creature* odyn = GetTarget()->ToCreature();
        if (!odyn || !odyn->IsAIEnabled())
            return;

        if (Unit* target = odyn->AI()->SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true))
            odyn->CastSpell(target, SPELL_ARCING_STORM_DAMAGE, true);

        // the bolts hit harder the longer the stage lasts
        odyn->CastSpell(odyn, SPELL_ARCING_STORM_STACK, true);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_odyn_arcing_storm::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 227808 - Storm of Justice
// 228030 - Expel Light
// These hit "every unit" by client data and rely on server-side conditions to mean "every player"
template<Targets Target, bool ExcludeCaster>
class spell_tov_players_only : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        Unit* caster = GetCaster();
        targets.remove_if([caster](WorldObject const* target) { return !target->IsPlayer() || (ExcludeCaster && target == caster); });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_tov_players_only::FilterTargets, EFFECT_0, Target);
    }
};

// 228012 - Horn of Valor
class spell_hymdall_horn_of_valor : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_HORN_OF_VALOR_RESONANCE });
    }

    // every player resonates and damages the players standing next to them
    void HandleAfterCast()
    {
        Unit* caster = GetCaster();
        caster->GetMap()->DoOnPlayers([caster](Player* player)
        {
            if (player->IsAlive() && !player->IsGameMaster() && caster->IsWithinDist(player, 300.0f))
                player->CastSpell(player->GetPosition(), SPELL_HORN_OF_VALOR_RESONANCE,
                    CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetOriginalCaster(caster->GetGUID()));
        });
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_hymdall_horn_of_valor::HandleAfterCast);
    }
};

// 228029 - Expel Light
class spell_hyrja_expel_light : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_EXPEL_LIGHT_DAMAGE });
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (GetTargetApplication()->GetRemoveMode() != AURA_REMOVE_BY_EXPIRE)
            return;

        if (Unit* caster = GetCaster())
            caster->CastSpell(GetTarget()->GetPosition(), SPELL_EXPEL_LIGHT_DAMAGE, true);
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_hyrja_expel_light::HandleRemove, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 227782 - Glowing Fragment
struct at_odyn_glowing_fragment : AreaTriggerAI
{
    at_odyn_glowing_fragment(AreaTrigger* areatrigger) : AreaTriggerAI(areatrigger) { }

    void OnUnitEnter(Unit* unit) override
    {
        if (!unit->IsPlayer())
            return;

        // 227781 targets its caster
        unit->CastSpell(unit, SPELL_GLOWING_FRAGMENT, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetOriginalCaster(at->GetCasterGuid()));
        at->Remove();
    }
};

// 228006 - Dancing Blade
struct at_hymdall_dancing_blade : AreaTriggerAI
{
    at_hymdall_dancing_blade(AreaTrigger* areatrigger) : AreaTriggerAI(areatrigger) { }

    void OnUnitEnter(Unit* unit) override
    {
        if (unit->IsPlayer())
            unit->CastSpell(unit, SPELL_DANCING_BLADE_PERIODIC, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetOriginalCaster(at->GetCasterGuid()));
    }

    void OnUnitExit(Unit* unit) override
    {
        unit->RemoveAurasDueToSpell(SPELL_DANCING_BLADE_PERIODIC);
    }
};

// 227448 - Cleansing Flame
// 227455 - Cleansing Flame
// 227456 - Cleansing Flame
struct at_odyn_cleansing_flame : AreaTriggerAI
{
    at_odyn_cleansing_flame(AreaTrigger* areatrigger) : AreaTriggerAI(areatrigger) { }

    void OnUnitEnter(Unit* unit) override
    {
        // 227475 targets its caster
        if (unit->IsPlayer())
            unit->CastSpell(unit, SPELL_CLEANSING_FLAME_PERIODIC, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetOriginalCaster(at->GetCasterGuid()));
    }

    void OnUnitExit(Unit* unit) override
    {
        unit->RemoveAurasDueToSpell(SPELL_CLEANSING_FLAME_PERIODIC);
    }
};

// 227804 - Raging Tempest
struct at_odyn_raging_tempest : AreaTriggerAI
{
    at_odyn_raging_tempest(AreaTrigger* areatrigger) : AreaTriggerAI(areatrigger) { }

    void OnUnitEnter(Unit* unit) override
    {
        if (unit->IsPlayer())
            unit->CastSpell(unit, SPELL_RAGING_TEMPEST, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetOriginalCaster(at->GetCasterGuid()));
    }
};

void AddSC_boss_odyn_tov()
{
    RegisterTrialOfValorCreatureAI(boss_odyn_tov);
    RegisterTrialOfValorCreatureAI(npc_hymdall_tov);
    RegisterTrialOfValorCreatureAI(npc_hyrja_tov);
    RegisterTrialOfValorCreatureAI(npc_valarjar_runebearer_tov);
    RegisterTrialOfValorCreatureAI(npc_spear_of_light_tov);
    new GenericCreatureScript<npc_tov_areatrigger_holder<SPELL_DANCING_BLADE_AT>>("npc_dancing_blade_tov");
    new GenericCreatureScript<npc_tov_areatrigger_holder<SPELL_RAGING_TEMPEST_AT>>("npc_raging_tempest_tov");
    RegisterSpellScript(spell_odyn_draw_power);
    RegisterSpellScript(spell_odyn_unerring_blast);
    RegisterSpellScript(spell_odyn_arcing_storm);
    RegisterSpellScript(spell_odyn_runic_brand_energy);
    RegisterSpellScript(spell_odyn_radiant_smite);
    RegisterSpellScript(spell_odyn_echo_of_radiance);
    RegisterSpellScriptWithArgs((spell_tov_players_only<TARGET_UNIT_DEST_AREA_ENTRY, false>), "spell_tov_players_only");
    RegisterSpellScriptWithArgs((spell_tov_players_only<TARGET_UNIT_DEST_AREA_ENTRY, true>), "spell_tov_other_players_only");
    RegisterSpellScript(spell_hymdall_horn_of_valor);
    RegisterSpellScript(spell_hyrja_expel_light);
    RegisterAreaTriggerAI(at_odyn_glowing_fragment);
    RegisterAreaTriggerAI(at_hymdall_dancing_blade);
    RegisterAreaTriggerAI(at_odyn_cleansing_flame);
    RegisterAreaTriggerAI(at_odyn_raging_tempest);
}
