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
 * Helya, last encounter of the Trial of Valor.
 *
 * Stage 1: Bilewater Breath and its slimes, Taint of the Sea, Orb of Corruption, Tentacle Strike.
 * Stage 2, at 65% health: Helya withdraws from the platform and cannot be damaged. Nine Gripping Tentacles hold
 *          the platform, each one killed costs her a share of 25% of her health. Torrent, Fury of the Maw and
 *          the Kvaldir longboat crews (Grimelord, Night Watch Mariner, Decaying Minions).
 * Stage 3, with the last tentacle dead: Corrupted Breath, Orb of Corrosion, Taint of the Sea, Fury of the Maw.
 *
 * Sources:
 *  - spell ids, effects, durations, radii, target counts: 7.3.5 client data
 *  - timers, target counts per difficulty, the health share of a tentacle: the BigWigs module for this encounter
 *  - positions, summon groups, the order of the stage changes: the LegionCore (uWoW) script and world database
 *
 * Not implemented, see ARGUSCORE_FIXES.md:
 *  - on Mythic one of the nine tentacle points is left out; which one retail leaves out is not known
 */

#include "AreaTrigger.h"
#include "AreaTriggerAI.h"
#include "Containers.h"
#include "CreatureAI.h"
#include "CreatureAIImpl.h"
#include "InstanceScript.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "ScriptMgr.h"
#include "SharedDefines.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "SpellScript.h"
#include "TemporarySummon.h"
#include "trial_of_valor.h"
#include <G3D/Vector3.h>

enum HelyaSpells
{
    // Helya
    SPELL_HELYA_ENERGY_BLUE             = 232229,
    SPELL_HELYA_ENERGY_PURPLE           = 232230,
    SPELL_BERSERK_HELYA                 = 64238,
    SPELL_BILEWATER_BREATH              = 227967, // triggers the cone 230229
    SPELL_BILEWATER_BREATH_DAMAGE       = 230229,
    SPELL_BILEWATER_BREATH_MISSILE      = 230216, // triggers 227972, which summons a Bilewater Slime
    SPELL_BILEWATER_REDOX               = 227982,
    SPELL_BILEWATER_LIQUEFACTION_BURST  = 227992, // damage and the pool (areatrigger 8823)
    SPELL_BILEWATER_CORROSION           = 227998,
    SPELL_TAINT_OF_THE_SEA              = 228054,
    SPELL_TAINTED_EXPLOSION             = 228053,
    SPELL_ORB_OF_CORRUPTION             = 227903,
    SPELL_ORB_OF_CORRUPTION_VISUAL      = 227939,
    SPELL_ORB_OF_CORRUPTION_SPAWN       = 227906,
    SPELL_ORB_OF_CORRUPTION_DAMAGE      = 227930,
    SPELL_ORB_OF_CORRUPTION_MARK        = 229119,
    SPELL_CORROSIVE_NOVA                = 228872,
    SPELL_CLEAR_ALL_DEBUFFS             = 34098,
    SPELL_HELYA_IMMUNITY                = 228847,
    SPELL_MISTS_OF_HELHEIM              = 228372,
    SPELL_TORRENT                       = 228514,
    SPELL_BUILDING_STORM                = 228803,
    SPELL_FURY_OF_THE_MAW               = 228032, // stage 3
    SPELL_FURY_OF_THE_MAW_LONG          = 228300, // stage 2
    SPELL_FURY_OF_THE_MAW_WAVE          = 228027, // areatrigger 8829
    SPELL_FURY_OF_THE_MAW_DAMAGE        = 228055,
    SPELL_CORRUPTED_BREATH              = 228565, // triggers the cone 228566
    SPELL_CORRUPTED_BREATH_DAMAGE       = 228566,
    SPELL_CORRUPTED_BREATH_MISSILE      = 232418, // triggers 232449
    SPELL_CORRUPTED_AXION_RAID          = 232452,
    SPELL_CORRUPTED_AXION               = 232450,
    SPELL_CORRUPTED                     = 232350, // Mythic
    SPELL_DARK_HATRED                   = 232488,
    SPELL_ORB_OF_CORROSION              = 228056,
    SPELL_ORB_OF_CORROSION_VISUAL       = 228060,
    SPELL_ORB_OF_CORROSION_SPAWN        = 228057,
    SPELL_ORB_OF_CORROSION_DAMAGE       = 228063, // also leaves a Decay pool
    SPELL_ORB_OF_CORROSION_MARK         = 230267,
    SPELL_DECAY                         = 228121, // areatrigger 8835
    SPELL_DECAY_PERIODIC                = 228127,

    // Bilewater Slime
    SPELL_BILEWATER_LIQUEFACTION        = 227990,
    SPELL_BILEWATER_LIQUEFACTION_SCALE  = 228984,

    // Striking Tentacle
    SPELL_TENTACLE_STRIKE               = 228730,
    SPELL_TENTACLE_SLAM                 = 228731,

    // Grimelord
    SPELL_FETID_ROT                     = 228838,
    SPELL_ANCHOR_SLAM                   = 228519,
    SPELL_SLUDGE_NOVA                   = 228390,

    // Night Watch Mariner
    SPELL_GIVE_NO_QUARTER               = 228633,
    SPELL_GHOSTLY_RAGE                  = 228611,
    SPELL_LANTERN_OF_DARKNESS           = 228619,

    // Decaying Minion
    SPELL_VIGOR                         = 203816,

    // Helarjar Mistwatcher (Mythic)
    SPELL_BLEAK_ERUPTION                = 231862,
    SPELL_MIST_INFUSION                 = 228854,

    SPELL_RALLY_OF_THE_KVALDIR          = 232346
};

enum HelyaEvents
{
    EVENT_ENERGY = 1,
    EVENT_CHECK_MELEE,
    EVENT_TAINT_OF_THE_SEA,
    EVENT_ORB_OF_CORRUPTION,
    EVENT_TENTACLE_STRIKE,
    EVENT_BERSERK_HELYA,
    EVENT_STAGE_TWO_START,
    EVENT_TORRENT,
    EVENT_FURY_OF_THE_MAW,
    EVENT_FURY_OF_THE_MAW_WASH,
    EVENT_FURY_OF_THE_MAW_END,
    EVENT_DECAYING_MINIONS,
    EVENT_LONGBOAT,
    EVENT_LONGBOAT_CREW,
    EVENT_STAGE_THREE_START,
    EVENT_ORB_OF_CORROSION,

    // adds
    EVENT_ADD_1,
    EVENT_ADD_2,
    EVENT_ADD_3
};

enum HelyaTexts
{
    SAY_HELYA_INTRO_1           = 0,  // Oh no... Odyn's mighty champions have come to end my reign. ...
    SAY_HELYA_INTRO_2           = 1,  // So kind of you to deliver your souls to me...
    SAY_HELYA_RELEASED          = 2,  // Come, mortals. You have earned an eternity of torment!
    SAY_HELYA_AGGRO             = 3,  // Your souls belong to me!
    SAY_HELYA_BILEWATER_BREATH  = 4,  // Relish the cold kiss of the sea!
    SAY_HELYA_STAGE_2           = 6,  // Soon you will join the ranks of my Kvaldir!
    SAY_HELYA_STAGE_3           = 8,  // Your efforts are for naught, mortals! Odyn will NEVER be free!
    SAY_HELYA_ORB_OF_CORROSION  = 9,  // You'll catch your death of cold!
    SAY_HELYA_CORRUPTED_BREATH  = 10, // Breathe deep... and despair!
    SAY_HELYA_DEATH             = 11, // He... must not... win...

    // Striking Tentacle
    SAY_TENTACLE_NEAR           = 0,  // A %s emerges near Helya!
    SAY_TENTACLE_FAR            = 1   // A %s emerges far from Helya!
};

enum HelyaMisc
{
    HELYA_STAGE_1               = 1,
    HELYA_STAGE_2               = 2,
    HELYA_STAGE_3               = 3,

    SUMMON_GROUP_TENTACLES      = 3,
    GRIPPING_TENTACLE_COUNT     = 9,

    DATA_ORB_TARGET             = 1
};

int32 const HelyaStageTwoPct        = 65;
// the wind of the wave, as the client gets it: direction (its length is the speed) and magnitude
Position const FuryOfTheMawWind     = { -3.0f, -5.19615f, 0.0f };
float const FuryOfTheMawWindSpeed   = 6.0f;

Position const HelyaOutsidePosition = { 553.95f, 733.01f, 5.1663f, 4.03013f };
Position const HelyaHomePosition    = { 524.031f, 699.055f, 5.17631f, 4.29875f };
Position const MistwatcherPositions[2] =
{
    { 564.366f,  653.4237f, 17.9559f,  2.401197f },
    { 469.7802f, 703.5213f, 17.96658f, 6.12398f  }
};

// the Kvaldir and their beasts around the platform; Helya only joins the fight once they are dead
uint32 const HelyaGuardEntries[] = { 114547, 114922, 114813, 114539, 114932, 114548, 114811 };

Position const GrimelordPosition    = { 458.674f, 639.483f, 7.53757f, 4.433769f };
Position const MarinerPosition      = { 516.007f, 614.179f, 5.5823f, 3.943812f };
// where a longboat appears and the first point it sails to; the left one carries the Mariner, the right one the Grimelord
Position const LongboatLeftStart    = { 638.672f, 817.6201f, 0.00213f, 3.943812f };
Position const LongboatLeftPoint    = { 606.645f, 773.61f,   2.18505f, 0.0f };
Position const LongboatRightStart   = { 569.39f,  857.6201f, 0.00213f, 4.433769f };
Position const LongboatRightPoint   = { 559.634f, 835.07f,   0.00213f, 0.0f };
// the wave of Fury of the Maw: a wall 45 yards deep and 200 wide that crosses the platform in 15 seconds
Position const FuryOfTheMawStart    = { 567.181f, 773.794f, 5.09298f, 4.15354f };
float const FuryOfTheMawDistance    = 500.0f;
float const FuryOfTheMawSpeed       = 33.3333f;
uint32 const FuryOfTheMawAreaTrigger = 8829;

Position const StrikingTentaclePositions[3] =
{
    { 525.5886f, 678.2604f, 2.877361f, 4.050999f },
    { 505.826f,  693.526f,  2.877363f, 4.66783f  },
    { 475.3333f, 606.6406f, 2.891779f, 0.9923878f }
};

Position const DecayingMinionPositions[10] =
{
    { 529.276f, 702.028f, -2.0632f,   4.31416f },
    { 539.448f, 699.825f, -2.43245f,  4.31416f },
    { 522.04f,  709.505f, -2.51397f,  4.31416f },
    { 503.182f, 583.628f, -0.529175f, 1.36772f },
    { 491.255f, 586.115f, -0.529175f, 1.4199f  },
    { 515.188f, 580.21f,  -0.529175f, 1.33011f },
    { 482.042f, 590.741f, -0.529178f, 1.5545f  },
    { 528.059f, 583.365f, -0.529168f, 1.75563f },
    { 517.481f, 719.132f, -3.38609f,  4.31416f },
    { 549.359f, 698.911f, -3.12035f,  4.31416f }
};

namespace
{
bool IsEasyRaidDifficulty(Difficulty difficulty)
{
    return difficulty == DIFFICULTY_LFR_NEW || difficulty == DIFFICULTY_NORMAL_RAID;
}

Creature* GetHelya(WorldObject const* object)
{
    if (InstanceScript* instance = object->GetInstanceScript())
        return instance->GetCreature(DATA_HELYA);
    return nullptr;
}
}

// 114537 - Helya
struct boss_helya_tov : public BossAI
{
    boss_helya_tov(Creature* creature) : BossAI(creature, DATA_HELYA), _stage(0), _energy(0.0f), _tentaclesDead(0), _tentacleCount(0),
        _pendingStageTwo(false), _furyActive(false), _introDone(false) { }

    // nine tentacles take her from 65% to 40%, the eight of Mythic from 65% to 45%
    float TentacleHealthSharePct() const { return IsMythic() ? 2.5f : 25.0f / float(GRIPPING_TENTACLE_COUNT); }

    void MoveInLineOfSight(Unit* who) override
    {
        if (!_introDone && who->IsPlayer() && !who->ToPlayer()->IsGameMaster() && me->IsWithinDist(who, 120.0f)
            && instance->GetBossState(DATA_HELYA) != DONE)
        {
            _introDone = true;
            Talk(SAY_HELYA_INTRO_1);
            me->m_Events.AddEventAtOffset([this]()
            {
                if (me->IsAlive() && !me->IsInCombat())
                    Talk(SAY_HELYA_INTRO_2);
            }, 13s);
        }

        BossAI::MoveInLineOfSight(who);
    }

    void JustAppeared() override
    {
        me->SetControlled(true, UNIT_STATE_ROOT);
        me->SetMaxPower(POWER_ENERGY, 100); // power is set to 0 in Creature::UpdateMaxPower
        me->SetReactState(REACT_AGGRESSIVE);
        DoCastSelf(SPELL_HELYA_ENERGY_BLUE, true);

        // her guards may not be loaded yet when she appears, so the first look at them waits a moment
        _guarded = instance->GetBossState(DATA_HELYA) != DONE;
        _guardCheckTimer = 5000;
        if (_guarded)
            me->SetImmuneToPC(true);
    }

    bool HasGuardsAlive() const
    {
        for (uint32 entry : HelyaGuardEntries)
        {
            std::list<Creature*> guards;
            me->GetCreatureListWithEntryInGrid(guards, entry, 150.0f);
            for (Creature const* guard : guards)
                if (guard->IsAlive())
                    return true;
        }

        return false;
    }

    void SpellHit(WorldObject* /*caster*/, SpellInfo const* spellInfo) override
    {
        // Mythic: a Mist Infusion that goes through brings the next Fury of the Maw 30% closer
        if (spellInfo->Id != SPELL_MIST_INFUSION || _stage != HELYA_STAGE_2 || _furyActive)
            return;

        Milliseconds remaining = events.GetTimeUntilEvent(EVENT_FURY_OF_THE_MAW);
        if (remaining != Milliseconds::max())
            events.RescheduleEvent(EVENT_FURY_OF_THE_MAW, remaining > 14350ms ? remaining - 13350ms : 1s);
    }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me, 1);
        Talk(SAY_HELYA_AGGRO);

        _stage = HELYA_STAGE_1;
        _tentaclesDead = 0;
        _pendingStageTwo = false;
        _furyActive = false;
        _energy = 79.0f;
        me->SetPower(POWER_ENERGY, 79);

        events.ScheduleEvent(EVENT_ENERGY, 1s);
        events.ScheduleEvent(EVENT_CHECK_MELEE, 3s);

        if (IsMythic())
        {
            events.ScheduleEvent(EVENT_TAINT_OF_THE_SEA, 15500ms);
            events.ScheduleEvent(EVENT_ORB_OF_CORRUPTION, 14s);
            events.ScheduleEvent(EVENT_TENTACLE_STRIKE, 35300ms);
            events.ScheduleEvent(EVENT_BERSERK_HELYA, 11min);
        }
        else if (IsHeroic())
        {
            events.ScheduleEvent(EVENT_TAINT_OF_THE_SEA, 19500ms);
            events.ScheduleEvent(EVENT_ORB_OF_CORRUPTION, 31s);
            events.ScheduleEvent(EVENT_TENTACLE_STRIKE, 36700ms);
        }
        else if (IsLFR())
        {
            events.ScheduleEvent(EVENT_TAINT_OF_THE_SEA, 21800ms);
            events.ScheduleEvent(EVENT_ORB_OF_CORRUPTION, 34s);
            // no Tentacle Strike in Looking For Raid
        }
        else
        {
            events.ScheduleEvent(EVENT_TAINT_OF_THE_SEA, 12s);
            events.ScheduleEvent(EVENT_ORB_OF_CORRUPTION, 18s);
            events.ScheduleEvent(EVENT_TENTACLE_STRIKE, 53300ms);
        }
    }

    void CleanUp()
    {
        summons.DespawnAll();
        me->RemoveAllAreaTriggers();
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_TAINT_OF_THE_SEA);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_BILEWATER_REDOX);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_BILEWATER_CORROSION);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_DECAY_PERIODIC);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_DARK_HATRED);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_CORRUPTED_AXION);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_CORRUPTED);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_FURY_OF_THE_MAW_DAMAGE);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_ORB_OF_CORRUPTION_MARK);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_ORB_OF_CORROSION_MARK);
    }

    void JustDied(Unit* /*killer*/) override
    {
        Talk(SAY_HELYA_DEATH);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        CleanUp();
        _JustDied();
    }

    void EnterEvadeMode(EvadeReason /*why*/) override
    {
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        CleanUp();
        _EnterEvadeMode();
        _DespawnAtEvade();
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo = nullptr*/) override
    {
        if (_stage == HELYA_STAGE_2 || _pendingStageTwo)
        {
            damage = 0; // only the death of a Gripping Tentacle hurts her in stage 2
            return;
        }

        if (_stage == HELYA_STAGE_1 && me->HealthBelowPctDamaged(HelyaStageTwoPct, damage))
        {
            uint64 floor = me->CountPctFromMaxHealth(HelyaStageTwoPct);
            damage = me->GetHealth() > floor ? uint32(me->GetHealth() - floor) : 0;
            _pendingStageTwo = true; // the stage changes on the next update, not from inside the damage calculation
        }
    }

    void StartStageTwo()
    {
        _pendingStageTwo = false;
        _stage = HELYA_STAGE_2;
        _energy = 0.0f;
        events.Reset();

        me->InterruptNonMeleeSpells(true);
        DoCastSelf(SPELL_CLEAR_ALL_DEBUFFS, true);
        DoCastSelf(SPELL_HELYA_IMMUNITY, true);
        DoCastSelf(SPELL_MISTS_OF_HELHEIM, true);
        me->RemoveAurasDueToSpell(SPELL_HELYA_ENERGY_BLUE);
        me->RemoveAurasDueToSpell(SPELL_CORROSIVE_NOVA);
        me->SetPower(POWER_ENERGY, 0);
        me->SetReactState(REACT_PASSIVE);
        me->AttackStop();
        me->NearTeleportTo(HelyaOutsidePosition);

        std::list<TempSummon*> tentacles;
        me->SummonCreatureGroup(SUMMON_GROUP_TENTACLES, &tentacles);
        _tentacleCount = GRIPPING_TENTACLE_COUNT;
        if (IsMythic())
        {
            // eight tentacles on Mythic
            for (TempSummon* tentacle : tentacles)
            {
                if (tentacle->GetEntry() == NPC_GRIPPING_TENTACLE)
                {
                    tentacle->DespawnOrUnsummon();
                    --_tentacleCount;
                    break;
                }
            }
        }

        events.ScheduleEvent(EVENT_STAGE_TWO_START, 5s);
    }

    void StartStageThree()
    {
        _stage = HELYA_STAGE_3;
        _furyActive = false;
        events.Reset();

        me->InterruptNonMeleeSpells(true);
        me->RemoveAurasDueToSpell(SPELL_FURY_OF_THE_MAW_LONG);
        me->RemoveAurasDueToSpell(SPELL_HELYA_IMMUNITY);
        me->RemoveAurasDueToSpell(SPELL_BUILDING_STORM);
        summons.DespawnEntry(NPC_GRIPPING_TENTACLE_BASE_1);
        summons.DespawnEntry(NPC_GRIPPING_TENTACLE_BASE_2);
        me->NearTeleportTo(HelyaHomePosition);

        events.ScheduleEvent(EVENT_STAGE_THREE_START, 5s);
    }

    void SummonedCreatureDies(Creature* summon, Unit* /*killer*/) override
    {
        if (summon->GetEntry() != NPC_GRIPPING_TENTACLE || _stage != HELYA_STAGE_2)
            return;

        ++_tentaclesDead;

        uint64 loss = uint64(me->GetMaxHealth() * TentacleHealthSharePct() / 100.0f);
        me->SetHealth(me->GetHealth() > loss ? me->GetHealth() - loss : 1);

        if (_tentaclesDead >= _tentacleCount)
            StartStageThree();
    }

    void JustSummoned(Creature* summon) override
    {
        summons.Summon(summon);

        switch (summon->GetEntry())
        {
            case NPC_NIGHT_WATCH_MARINER:
                if (_stage == HELYA_STAGE_3)
                    summon->CastSpell(summon, SPELL_RALLY_OF_THE_KVALDIR, true);
                DoZoneInCombat(summon);
                break;
            case NPC_GRIMELORD:
            case NPC_DECAYING_MINION:
            case NPC_GRIPPING_TENTACLE:
                DoZoneInCombat(summon);
                break;
            default:
                break;
        }
    }

    void OnSpellCast(SpellInfo const* spellInfo) override
    {
        switch (spellInfo->Id)
        {
            case SPELL_BILEWATER_BREATH:
            {
                // one Bilewater Slime for every five players, between two and six
                uint32 slimes = std::clamp<uint32>((me->GetMap()->GetPlayersCountExceptGMs() + 4) / 5, 2, 6);
                for (uint32 i = 0; i < slimes; ++i)
                {
                    Position pos = me->GetPosition();
                    me->MovePosition(pos, 51.0f + 11.0f * i, 0.0f);
                    me->CastSpell(pos, SPELL_BILEWATER_BREATH_MISSILE, true);
                }
                break;
            }
            case SPELL_CORRUPTED_BREATH:
            {
                if (IsEasyRaidDifficulty(GetDifficulty()))
                    break;

                uint32 orbs = IsMythic() ? 5 : 3;
                for (uint32 i = 0; i < orbs; ++i)
                {
                    Position pos = me->GetPosition();
                    me->MovePosition(pos, 43.0f + 13.0f * i, 0.0f);
                    me->CastSpell(pos, SPELL_CORRUPTED_BREATH_MISSILE, true);
                }
                break;
            }
            case SPELL_ORB_OF_CORRUPTION:
                SummonOrbs(NPC_ORB_OF_CORRUPTION, SPELL_ORB_OF_CORRUPTION_VISUAL);
                break;
            case SPELL_ORB_OF_CORROSION:
                SummonOrbs(NPC_ORB_OF_CORROSION, SPELL_ORB_OF_CORROSION_VISUAL);
                break;
            default:
                break;
        }
    }

    void SpellHitTarget(WorldObject* target, SpellInfo const* spellInfo) override
    {
        Unit* unit = target->ToUnit();
        if (!unit)
            return;

        if (spellInfo->Id == SPELL_BILEWATER_BREATH_DAMAGE)
            DoCast(unit, SPELL_BILEWATER_REDOX, true);
        else if (spellInfo->Id == SPELL_CORRUPTED_BREATH_DAMAGE)
            DoCast(unit, SPELL_DARK_HATRED, true);
    }

    void SummonOrbs(uint32 entry, uint32 visualSpell)
    {
        std::vector<Player*> players;
        me->GetMap()->DoOnPlayers([&](Player* player)
        {
            if (player->IsAlive() && !player->IsGameMaster() && me->IsWithinDist(player, 200.0f))
                players.push_back(player);
        });

        Trinity::Containers::RandomResize(players, IsEasyRaidDifficulty(GetDifficulty()) ? 2 : 3);
        for (Player* player : players)
        {
            DoCast(player, visualSpell, true);

            Position pos = player->GetPosition();
            pos.m_positionX -= 6.0f;
            pos.m_positionY -= 6.0f;
            if (TempSummon* orb = me->SummonCreature(entry, pos, TEMPSUMMON_TIMED_DESPAWN, 11s))
                orb->AI()->SetGUID(player->GetGUID(), DATA_ORB_TARGET);
        }
    }

    void FuryOfTheMawWave()
    {
        // the wave washes the pools off the platform
        me->RemoveAreaTrigger(SPELL_BILEWATER_LIQUEFACTION_BURST);
        me->RemoveAreaTrigger(SPELL_DECAY);

        SpellInfo const* wave = sSpellMgr->GetSpellInfo(SPELL_FURY_OF_THE_MAW_WAVE, GetDifficulty());
        if (!wave)
            return;

        AreaTrigger* at = AreaTrigger::CreateAreaTrigger({ FuryOfTheMawAreaTrigger, false }, FuryOfTheMawStart, wave->GetDuration(), me, nullptr,
            { wave->GetSpellXSpellVisualId(me), 0 }, wave);
        if (!at)
            return;

        Position end = FuryOfTheMawStart;
        end.m_positionX += FuryOfTheMawDistance * std::cos(end.GetOrientation());
        end.m_positionY += FuryOfTheMawDistance * std::sin(end.GetOrientation());
        at->InitSplines({ G3D::Vector3(FuryOfTheMawStart.GetPositionX(), FuryOfTheMawStart.GetPositionY(), FuryOfTheMawStart.GetPositionZ()),
            G3D::Vector3(end.GetPositionX(), end.GetPositionY(), end.GetPositionZ()) }, FuryOfTheMawSpeed);
    }

    void TaintOfTheSea()
    {
        std::vector<Player*> players;
        me->GetMap()->DoOnPlayers([&](Player* player)
        {
            if (player->IsAlive() && !player->IsGameMaster() && !player->HasAura(SPELL_TAINT_OF_THE_SEA) && me->IsWithinDist(player, 200.0f))
                players.push_back(player);
        });

        Trinity::Containers::RandomResize(players, IsMythic() ? 5 : 3);
        for (Player* player : players)
            DoCast(player, SPELL_TAINT_OF_THE_SEA, true);
    }

    Milliseconds BreathInterval() const
    {
        if (_stage == HELYA_STAGE_3)
            return IsMythic() ? 43s : (IsHeroic() ? 47s : 51s);

        if (IsMythic())
            return 42500ms;
        if (IsHeroic())
            return 52s;
        return IsLFR() ? 60800ms : 55900ms;
    }

    void UpdateAI(uint32 diff) override
    {
        if (_guarded)
        {
            if (_guardCheckTimer > diff)
            {
                _guardCheckTimer -= diff;
                return;
            }

            _guardCheckTimer = 2000;
            if (HasGuardsAlive())
                return;

            _guarded = false;
            me->SetImmuneToPC(false);
            Talk(SAY_HELYA_RELEASED);
        }

        if (!UpdateVictim())
            return;

        if (_pendingStageTwo)
        {
            StartStageTwo();
            return;
        }

        events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        switch (events.ExecuteEvent())
        {
            case EVENT_ENERGY:
                // the bar fills over one breath interval; the breath comes at 100
                events.ScheduleEvent(EVENT_ENERGY, 1s);
                _energy += 100000.0f / float(BreathInterval().count());
                if (_energy >= 100.0f)
                {
                    _energy = 0.0f;
                    if (_stage == HELYA_STAGE_1)
                    {
                        Talk(SAY_HELYA_BILEWATER_BREATH);
                        DoCastVictim(SPELL_BILEWATER_BREATH);
                    }
                    else
                    {
                        Talk(SAY_HELYA_CORRUPTED_BREATH);
                        DoCastVictim(SPELL_CORRUPTED_BREATH);
                    }
                }
                me->SetPower(POWER_ENERGY, int32(_energy));
                break;
            case EVENT_CHECK_MELEE:
                // Corrosive Nova while nobody stands in melee range
                if (Unit* victim = me->GetVictim())
                    if (!me->IsWithinMeleeRange(victim))
                        DoCastAOE(SPELL_CORROSIVE_NOVA);
                events.ScheduleEvent(EVENT_CHECK_MELEE, 3s);
                break;
            case EVENT_TAINT_OF_THE_SEA:
                TaintOfTheSea();
                if (_stage == HELYA_STAGE_1)
                    events.ScheduleEvent(EVENT_TAINT_OF_THE_SEA, IsLFR() ? 17s : 12100ms);
                else
                    events.ScheduleEvent(EVENT_TAINT_OF_THE_SEA, IsMythic() ? 20s : 28s);
                break;
            case EVENT_ORB_OF_CORRUPTION:
                DoCastSelf(SPELL_ORB_OF_CORRUPTION);
                if (IsMythic())
                    events.ScheduleEvent(EVENT_ORB_OF_CORRUPTION, 24300ms);
                else if (IsHeroic())
                    events.ScheduleEvent(EVENT_ORB_OF_CORRUPTION, 28s);
                else
                    events.ScheduleEvent(EVENT_ORB_OF_CORRUPTION, IsLFR() ? 32800ms : 31500ms);
                break;
            case EVENT_TENTACLE_STRIKE:
                me->SummonCreature(NPC_STRIKING_TENTACLE, StrikingTentaclePositions[urand(0, 2)], TEMPSUMMON_TIMED_DESPAWN, 9s);
                events.ScheduleEvent(EVENT_TENTACLE_STRIKE, 40s);
                break;
            case EVENT_BERSERK_HELYA:
                DoCastSelf(SPELL_BERSERK_HELYA, true);
                break;
            case EVENT_STAGE_TWO_START:
                Talk(SAY_HELYA_STAGE_2);
                events.ScheduleEvent(EVENT_TORRENT, 9s);
                events.ScheduleEvent(EVENT_LONGBOAT, 5s);                        // the crews land 14 seconds into the stage
                events.ScheduleEvent(EVENT_FURY_OF_THE_MAW, IsMythic() ? 6s : 45s); // 11 / 50 seconds into the stage
                break;
            case EVENT_TORRENT:
                if (!_furyActive)
                    DoCastAOE(SPELL_TORRENT);
                events.ScheduleEvent(EVENT_TORRENT, 10s);
                break;
            case EVENT_FURY_OF_THE_MAW:
                if (_stage == HELYA_STAGE_2)
                {
                    _furyActive = true;
                    DoCastSelf(SPELL_FURY_OF_THE_MAW_LONG, true);
                    Milliseconds length = IsMythic() ? 24s : 32s;
                    events.ScheduleEvent(EVENT_FURY_OF_THE_MAW_WASH, 4s);
                    events.ScheduleEvent(EVENT_FURY_OF_THE_MAW_END, length);
                    events.ScheduleEvent(EVENT_DECAYING_MINIONS, length - 1s);
                    events.ScheduleEvent(EVENT_DECAYING_MINIONS, length + 9s);
                }
                else
                {
                    DoCastSelf(SPELL_FURY_OF_THE_MAW);
                    events.ScheduleEvent(EVENT_FURY_OF_THE_MAW_WASH, 2s);
                    events.ScheduleEvent(EVENT_DECAYING_MINIONS, 3s);
                    events.ScheduleEvent(EVENT_FURY_OF_THE_MAW, 50s);
                }
                break;
            case EVENT_FURY_OF_THE_MAW_WASH:
                FuryOfTheMawWave();
                if (_furyActive)
                    events.ScheduleEvent(EVENT_FURY_OF_THE_MAW_WASH, 4s);
                break;
            case EVENT_FURY_OF_THE_MAW_END:
                _furyActive = false;
                me->RemoveAurasDueToSpell(SPELL_FURY_OF_THE_MAW_LONG);
                events.ScheduleEvent(EVENT_FURY_OF_THE_MAW, 44500ms);
                break;
            case EVENT_DECAYING_MINIONS:
                for (Position const& pos : DecayingMinionPositions)
                    me->SummonCreature(NPC_DECAYING_MINION, pos, TEMPSUMMON_CORPSE_TIMED_DESPAWN, 5s);
                break;
            case EVENT_LONGBOAT:
                // the boats sail in and their crews jump onto the platform four seconds later
                if (TempSummon* boat = me->SummonCreature(NPC_KVALDIR_LONGBOAT, LongboatLeftStart, TEMPSUMMON_TIMED_DESPAWN, 5s))
                    boat->GetMotionMaster()->MovePoint(1, LongboatLeftPoint);
                if (_stage == HELYA_STAGE_2)
                    if (TempSummon* boat = me->SummonCreature(NPC_KVALDIR_LONGBOAT, LongboatRightStart, TEMPSUMMON_TIMED_DESPAWN, 5s))
                        boat->GetMotionMaster()->MovePoint(1, LongboatRightPoint);

                events.ScheduleEvent(EVENT_LONGBOAT_CREW, 4s);
                events.ScheduleEvent(EVENT_LONGBOAT, _stage == HELYA_STAGE_2 ? 75s : 71500ms);
                break;
            case EVENT_LONGBOAT_CREW:
                me->SummonCreature(NPC_NIGHT_WATCH_MARINER, MarinerPosition, TEMPSUMMON_CORPSE_TIMED_DESPAWN, 5s);
                if (_stage == HELYA_STAGE_2)
                {
                    me->SummonCreature(NPC_GRIMELORD, GrimelordPosition, TEMPSUMMON_CORPSE_TIMED_DESPAWN, 5s);
                    if (IsMythic())
                        for (Position const& pos : MistwatcherPositions)
                            me->SummonCreature(NPC_HELARJAR_MISTWATCHER, pos, TEMPSUMMON_CORPSE_TIMED_DESPAWN, 5s);
                }
                break;
            case EVENT_STAGE_THREE_START:
                Talk(SAY_HELYA_STAGE_3);
                me->RemoveAurasDueToSpell(SPELL_MISTS_OF_HELHEIM);
                DoCastSelf(SPELL_HELYA_ENERGY_PURPLE, true);
                me->SetReactState(REACT_AGGRESSIVE);
                _energy = 61.0f;
                me->SetPower(POWER_ENERGY, 61);

                events.ScheduleEvent(EVENT_ENERGY, 1s);
                events.ScheduleEvent(EVENT_CHECK_MELEE, 3s);
                events.ScheduleEvent(EVENT_ORB_OF_CORROSION, IsMythic() ? 6s : 15500ms);
                events.ScheduleEvent(EVENT_TAINT_OF_THE_SEA, IsMythic() ? 1s : 24500ms);
                events.ScheduleEvent(EVENT_LONGBOAT, IsMythic() ? 40s : 34s); // the crew lands 4 seconds later
                events.ScheduleEvent(EVENT_FURY_OF_THE_MAW, 29s);
                break;
            case EVENT_ORB_OF_CORROSION:
                Talk(SAY_HELYA_ORB_OF_CORROSION);
                DoCastSelf(SPELL_ORB_OF_CORROSION);
                events.ScheduleEvent(EVENT_ORB_OF_CORROSION, IsMythic() ? 13s : 18s);
                break;
            default:
                break;
        }
    }

private:
    uint8 _stage;
    float _energy;
    uint8 _tentaclesDead;
    uint8 _tentacleCount;
    bool _pendingStageTwo;
    bool _furyActive;
    bool _introDone;
    bool _guarded = false;
    uint32 _guardCheckTimer = 2000;
};

// 114523 - Orb of Corruption
// 114566 - Orb of Corrosion
template<uint32 SpawnSpellId, uint32 MarkSpellId, uint32 DamageSpellId, uint32 Pulses>
struct npc_helya_orb : public ScriptedAI
{
    npc_helya_orb(Creature* creature) : ScriptedAI(creature), _pulses(0) { }

    void JustAppeared() override
    {
        me->SetReactState(REACT_PASSIVE);
        me->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
        me->SetUnitFlag(UNIT_FLAG_UNINTERACTIBLE);
        DoCastSelf(SpawnSpellId, true);
    }

    void SetGUID(ObjectGuid const& guid, int32 type) override
    {
        if (type != DATA_ORB_TARGET)
            return;

        _target = guid;
        if (Player* target = ObjectAccessor::GetPlayer(*me, guid))
            me->CastSpell(target, MarkSpellId, true);

        // it starts moving and pulsing once the two second warning is over
        _events.ScheduleEvent(EVENT_ADD_1, 2s);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        if (_events.ExecuteEvent() != EVENT_ADD_1)
            return;

        if (Player* target = ObjectAccessor::GetPlayer(*me, _target))
            me->GetMotionMaster()->MovePoint(1, target->GetPosition());

        // the pulse is cast by Helya so that what it leaves behind stays when the orb is gone
        if (Creature* helya = GetHelya(me))
            helya->CastSpell(me->GetPosition(), DamageSpellId, true);

        if (++_pulses < Pulses)
            _events.ScheduleEvent(EVENT_ADD_1, 1s);
        else
            me->DespawnOrUnsummon(500ms);
    }

private:
    EventMap _events;
    ObjectGuid _target;
    uint32 _pulses;
};

using npc_orb_of_corruption = npc_helya_orb<SPELL_ORB_OF_CORRUPTION_SPAWN, SPELL_ORB_OF_CORRUPTION_MARK, SPELL_ORB_OF_CORRUPTION_DAMAGE, 8>;
using npc_orb_of_corrosion = npc_helya_orb<SPELL_ORB_OF_CORROSION_SPAWN, SPELL_ORB_OF_CORROSION_MARK, SPELL_ORB_OF_CORROSION_DAMAGE, 5>;

// 114553 - Bilewater Slime
struct npc_bilewater_slime : public ScriptedAI
{
    npc_bilewater_slime(Creature* creature) : ScriptedAI(creature), _burst(false) { }

    void JustAppeared() override
    {
        me->SetFaction(FACTION_MONSTER_2);
        me->SetReactState(REACT_PASSIVE);
        DoCastSelf(SPELL_BILEWATER_LIQUEFACTION_SCALE, true);
        DoCastSelf(SPELL_BILEWATER_LIQUEFACTION);
    }

    // the less health the slime has left, the weaker the burst: down to 5% of the damage
    void Burst(float healthPct)
    {
        if (_burst)
            return;

        _burst = true;
        Creature* helya = GetHelya(me);
        SpellInfo const* burst = sSpellMgr->GetSpellInfo(SPELL_BILEWATER_LIQUEFACTION_BURST, me->GetMap()->GetDifficultyID());
        if (!helya || !burst)
            return;

        int32 damage = int32(burst->GetEffect(EFFECT_0).CalcValue(helya) * std::max(healthPct, 5.0f) / 100.0f);
        helya->CastSpell(me->GetPosition(), SPELL_BILEWATER_LIQUEFACTION_BURST, CastSpellExtraArgs(TRIGGERED_FULL_MASK).AddSpellBP0(damage));
    }

    void OnSpellCast(SpellInfo const* spellInfo) override
    {
        if (spellInfo->Id != SPELL_BILEWATER_LIQUEFACTION)
            return;

        Burst(me->GetHealthPct());
        me->DespawnOrUnsummon(500ms);
    }

    void JustDied(Unit* /*killer*/) override
    {
        Burst(0.0f);
    }

    void UpdateAI(uint32 /*diff*/) override { }

private:
    bool _burst;
};

// 114881 - Striking Tentacle
struct npc_striking_tentacle : public ScriptedAI
{
    npc_striking_tentacle(Creature* creature) : ScriptedAI(creature) { }

    void JustAppeared() override
    {
        me->SetFaction(FACTION_MONSTER_2);
        me->SetReactState(REACT_PASSIVE);
        me->SetControlled(true, UNIT_STATE_ROOT);
        _events.ScheduleEvent(EVENT_ADD_1, 1s);

        Creature* helya = GetHelya(me);
        Talk(helya && me->IsWithinDist(helya, 30.0f) ? SAY_TENTACLE_NEAR : SAY_TENTACLE_FAR);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        if (_events.ExecuteEvent() != EVENT_ADD_1)
            return;

        if (Player* target = me->SelectNearestPlayer(60.0f))
        {
            me->SetFacingToObject(target);
            me->CastSpell(target->GetPosition(), SPELL_TENTACLE_STRIKE);
        }
    }

private:
    EventMap _events;
};

// 114900 - Gripping Tentacle
struct npc_gripping_tentacle : public ScriptedAI
{
    npc_gripping_tentacle(Creature* creature) : ScriptedAI(creature) { }

    void JustAppeared() override
    {
        me->SetFaction(FACTION_MONSTER_2);
        me->SetControlled(true, UNIT_STATE_ROOT);
        if (InstanceScript* instance = me->GetInstanceScript())
            instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me, 2);
    }

    void JustDied(Unit* /*killer*/) override
    {
        if (InstanceScript* instance = me->GetInstanceScript())
            instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
    }
};

// 114709 - Grimelord
struct npc_grimelord : public ScriptedAI
{
    npc_grimelord(Creature* creature) : ScriptedAI(creature) { }

    void JustAppeared() override
    {
        me->SetFaction(FACTION_MONSTER_2);
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        bool easy = IsEasyRaidDifficulty(GetDifficulty());
        _events.ScheduleEvent(EVENT_ADD_1, 7s);                 // Fetid Rot
        if (!IsLFR())
            _events.ScheduleEvent(EVENT_ADD_2, 12s);            // Anchor Slam
        _events.ScheduleEvent(EVENT_ADD_3, easy ? 17s : 14s);   // Sludge Nova
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        switch (_events.ExecuteEvent())
        {
            case EVENT_ADD_1:
                DoCastAOE(SPELL_FETID_ROT);
                _events.ScheduleEvent(EVENT_ADD_1, IsEasyRaidDifficulty(GetDifficulty()) ? 15800ms : 12200ms);
                break;
            case EVENT_ADD_2:
                DoCastVictim(SPELL_ANCHOR_SLAM);
                _events.ScheduleEvent(EVENT_ADD_2, GetDifficulty() == DIFFICULTY_NORMAL_RAID ? 14600ms : 12s);
                break;
            case EVENT_ADD_3:
                DoCastAOE(SPELL_SLUDGE_NOVA);
                _events.ScheduleEvent(EVENT_ADD_3, 24300ms);
                break;
            default:
                break;
        }
    }

private:
    EventMap _events;
};

// 114809 - Night Watch Mariner
struct npc_night_watch_mariner : public ScriptedAI
{
    npc_night_watch_mariner(Creature* creature) : ScriptedAI(creature) { }

    void JustAppeared() override
    {
        me->SetFaction(FACTION_MONSTER_2);
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_ADD_1, 7s);  // Give No Quarter
        _events.ScheduleEvent(EVENT_ADD_2, 10s); // Ghostly Rage

        // Lantern of Darkness: 30 seconds after he lands in stage 2, 35 in stage 3; not on the easy difficulties
        if (!IsEasyRaidDifficulty(GetDifficulty()))
        {
            Creature* helya = GetHelya(me);
            bool stageTwo = helya && helya->HasAura(SPELL_HELYA_IMMUNITY);
            _events.ScheduleEvent(EVENT_ADD_3, stageTwo ? 30s : 35s);
        }
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        switch (_events.ExecuteEvent())
        {
            case EVENT_ADD_1:
                DoCastAOE(SPELL_GIVE_NO_QUARTER);
                _events.ScheduleEvent(EVENT_ADD_1, IsEasyRaidDifficulty(GetDifficulty()) ? 9300ms : 6100ms);
                break;
            case EVENT_ADD_2:
                DoCastSelf(SPELL_GHOSTLY_RAGE);
                _events.ScheduleEvent(EVENT_ADD_2, 9700ms);
                break;
            case EVENT_ADD_3:
                DoCastSelf(SPELL_LANTERN_OF_DARKNESS);
                break;
            default:
                break;
        }
    }

private:
    EventMap _events;
};

// 114568 - Decaying Minion
struct npc_decaying_minion : public ScriptedAI
{
    npc_decaying_minion(Creature* creature) : ScriptedAI(creature) { }

    void JustAppeared() override
    {
        me->SetFaction(FACTION_MONSTER_2);
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_ADD_1, 8s);
    }

    void JustDied(Unit* /*killer*/) override
    {
        // the Decay pool belongs to Helya so that Fury of the Maw can wash it away
        if (Creature* helya = GetHelya(me))
            helya->CastSpell(me->GetPosition(), SPELL_DECAY, true);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _events.Update(diff);

        if (_events.ExecuteEvent() == EVENT_ADD_1)
        {
            DoCastSelf(SPELL_VIGOR, true);
            _events.ScheduleEvent(EVENT_ADD_1, 9s);
        }
    }

private:
    EventMap _events;
};

// 116335 - Helarjar Mistwatcher
struct npc_helarjar_mistwatcher : public ScriptedAI
{
    npc_helarjar_mistwatcher(Creature* creature) : ScriptedAI(creature) { }

    void JustAppeared() override
    {
        me->SetFaction(FACTION_MONSTER_2);
        me->SetReactState(REACT_PASSIVE);
        DoCastSelf(SPELL_BLEAK_ERUPTION, true);
        _events.ScheduleEvent(EVENT_ADD_1, 3s);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        if (_events.ExecuteEvent() == EVENT_ADD_1)
        {
            if (Creature* helya = GetHelya(me))
                DoCast(helya, SPELL_MIST_INFUSION);
            _events.ScheduleEvent(EVENT_ADD_1, 7s);
        }
    }

private:
    EventMap _events;
};

// 228054 - Taint of the Sea
class spell_helya_taint_of_the_sea : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_TAINTED_EXPLOSION });
    }

    // the taint explodes over the whole raid when it is removed
    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        Unit* target = GetTarget();
        if (!target->IsAlive() || !target->IsInCombat())
            return;

        if (Unit* caster = GetCaster())
            caster->CastSpell(target, SPELL_TAINTED_EXPLOSION, true);
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_helya_taint_of_the_sea::HandleRemove, EFFECT_0, SPELL_AURA_PERIODIC_DAMAGE, AURA_EFFECT_HANDLE_REAL);
    }
};

// 228730 - Tentacle Strike
class spell_helya_tentacle_strike : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_TENTACLE_SLAM });
    }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        targets.remove_if([](WorldObject const* target) { return !target->IsPlayer(); });
        _targetCount = targets.size();

        // nobody under it: the impact shakes the whole platform instead
        if (targets.empty())
            GetCaster()->CastSpell(GetCaster()->GetPosition(), SPELL_TENTACLE_SLAM, true);
    }

    // the damage is shared by everyone who stands under the tentacle
    void HandleDamage(SpellEffIndex /*effIndex*/)
    {
        if (_targetCount)
            SetHitDamage(GetHitDamage() / int32(_targetCount));
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_helya_tentacle_strike::FilterTargets, EFFECT_0, TARGET_UNIT_LINE_CASTER_TO_DEST_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_helya_tentacle_strike::HandleDamage, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }

    std::size_t _targetCount = 0;
};

// 232449 - Corrupted Axion
class spell_helya_corrupted_axion : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_CORRUPTED_AXION_RAID });
    }

    // an orb that nobody soaks hits the whole raid
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        if (targets.empty())
            if (WorldLocation const* dest = GetExplTargetDest())
                GetCaster()->CastSpell(*dest, SPELL_CORRUPTED_AXION_RAID, true);
    }

    void HandleHitTarget(SpellEffIndex /*effIndex*/)
    {
        GetCaster()->CastSpell(GetHitUnit(), uint32(GetEffectValue()), true);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_helya_corrupted_axion::FilterTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_helya_corrupted_axion::HandleHitTarget, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 232450 - Corrupted Axion
class spell_helya_corrupted_axion_aura : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_CORRUPTED });
    }

    // Mythic: a healing absorb that runs out instead of being healed off hands the player over to Helya
    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (GetTargetApplication()->GetRemoveMode() != AURA_REMOVE_BY_EXPIRE)
            return;

        Unit* caster = GetCaster();
        Unit* target = GetTarget();
        if (!caster || !target->IsAlive() || target->GetMap()->GetDifficultyID() != DIFFICULTY_MYTHIC_RAID)
            return;

        caster->CastSpell(target, SPELL_CORRUPTED, true);
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_helya_corrupted_axion_aura::HandleRemove, EFFECT_1, SPELL_AURA_SCHOOL_HEAL_ABSORB,
            AURA_EFFECT_HANDLE_REAL);
    }
};

// 232350 - Corrupted
class spell_helya_corrupted : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MIST_INFUSION });
    }

    // the charmed player feeds Helya with Mist Infusion; the charm breaks when his health is brought low
    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        Unit* target = GetTarget();
        if (target->HealthBelowPct(11))
        {
            Remove();
            return;
        }

        Unit* caster = GetCaster();
        if (caster && !target->HasUnitState(UNIT_STATE_CASTING))
            target->CastSpell(caster, SPELL_MIST_INFUSION);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_helya_corrupted::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 232452 - Corrupted Axion
class spell_helya_corrupted_axion_raid : public SpellScript
{
    void HandleHitTarget(SpellEffIndex /*effIndex*/)
    {
        GetCaster()->CastSpell(GetHitUnit(), uint32(GetEffectValue()), true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_helya_corrupted_axion_raid::HandleHitTarget, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 228838 - Fetid Rot
// 228633 - Give No Quarter
// Selectors whose value is the spell cast on (or at the position of) each chosen player
template<bool AtPosition>
class spell_helya_cast_effect_value : public SpellScript
{
    void HandleHitTarget(SpellEffIndex /*effIndex*/)
    {
        if (AtPosition)
            GetCaster()->CastSpell(GetHitUnit()->GetPosition(), uint32(GetEffectValue()), true);
        else
            GetCaster()->CastSpell(GetHitUnit(), uint32(GetEffectValue()), true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_helya_cast_effect_value::HandleHitTarget, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 227992 - Bilewater Liquefaction (pool)
// 228121 - Decay (pool)
template<uint32 PeriodicSpellId>
struct at_helya_pool : AreaTriggerAI
{
    at_helya_pool(AreaTrigger* areatrigger) : AreaTriggerAI(areatrigger) { }

    void OnUnitEnter(Unit* unit) override
    {
        if (!unit->IsPlayer())
            return;

        if (Unit* caster = at->GetCaster())
            caster->CastSpell(unit, PeriodicSpellId, true);
    }

    void OnUnitExit(Unit* unit) override
    {
        unit->RemoveAurasDueToSpell(PeriodicSpellId, at->GetCasterGuid());
    }
};

// 228027 - Fury of the Maw
struct at_helya_fury_of_the_maw : AreaTriggerAI
{
    at_helya_fury_of_the_maw(AreaTrigger* areatrigger) : AreaTriggerAI(areatrigger) { }

    void OnUnitEnter(Unit* unit) override
    {
        // the wave only sweeps the platform, not the ledges above it
        if (!unit->IsPlayer() || unit->GetPositionZ() > 17.8f)
            return;

        if (Unit* caster = at->GetCaster())
            caster->CastSpell(unit, SPELL_FURY_OF_THE_MAW_DAMAGE, true);

        // the wave carries players along with it
        unit->ApplyMovementForce(at->GetGUID(), at->GetPosition(), FuryOfTheMawWindSpeed, MovementForceType::SingleDirectional, FuryOfTheMawWind);
    }

    void OnUnitExit(Unit* unit) override
    {
        unit->RemoveAurasDueToSpell(SPELL_FURY_OF_THE_MAW_DAMAGE, at->GetCasterGuid());
        unit->RemoveMovementForce(at->GetGUID());
    }
};

void AddSC_boss_helya_tov()
{
    RegisterTrialOfValorCreatureAI(boss_helya_tov);
    new GenericCreatureScript<npc_orb_of_corruption>("npc_orb_of_corruption");
    new GenericCreatureScript<npc_orb_of_corrosion>("npc_orb_of_corrosion");
    RegisterTrialOfValorCreatureAI(npc_bilewater_slime);
    RegisterTrialOfValorCreatureAI(npc_striking_tentacle);
    RegisterTrialOfValorCreatureAI(npc_gripping_tentacle);
    RegisterTrialOfValorCreatureAI(npc_grimelord);
    RegisterTrialOfValorCreatureAI(npc_night_watch_mariner);
    RegisterTrialOfValorCreatureAI(npc_decaying_minion);
    RegisterTrialOfValorCreatureAI(npc_helarjar_mistwatcher);
    RegisterSpellScript(spell_helya_taint_of_the_sea);
    RegisterSpellScript(spell_helya_tentacle_strike);
    RegisterSpellScript(spell_helya_corrupted_axion);
    RegisterSpellScript(spell_helya_corrupted_axion_raid);
    RegisterSpellScript(spell_helya_corrupted_axion_aura);
    RegisterSpellScript(spell_helya_corrupted);
    RegisterSpellScriptWithArgs(spell_helya_cast_effect_value<false>, "spell_helya_fetid_rot_selector");
    RegisterSpellScriptWithArgs(spell_helya_cast_effect_value<true>, "spell_helya_give_no_quarter_selector");
    RegisterAreaTriggerAI(at_helya_fury_of_the_maw);
    new GenericAreaTriggerEntityScript<at_helya_pool<SPELL_BILEWATER_CORROSION>>("at_helya_bilewater_pool");
    new GenericAreaTriggerEntityScript<at_helya_pool<SPELL_DECAY_PERIODIC>>("at_helya_decay_pool");
}
