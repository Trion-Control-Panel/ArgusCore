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

#include "ScriptMgr.h"
#include "dragon_soul.h"
#include "Containers.h"
#include "GameObject.h"
#include "InstanceScript.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "SpellInfo.h"
#include "SpellScript.h"
#include "TemporarySummon.h"

enum SpineTexts
{
    // Deathwing (Spine)
    EMOTE_ROLL_LEFT_WARNING     = 0,
    EMOTE_ROLL_RIGHT_WARNING    = 1,
    EMOTE_ROLL_LEFT             = 2,
    EMOTE_ROLL_RIGHT            = 3,
    SAY_TAUNT                   = 4,

    // Sky Captain Swayze
    SAY_SWAYZE_PLATE            = 6
};

enum SpineSpells
{
    // Deathwing
    SPELL_ROLL_CONTROL              = 105036,
    SPELL_ROLL_CONTROL_JUMP         = 105777,

    // Corruption
    SPELL_FIERY_GRIP                = 105490,
    SPELL_SEARING_PLASMA_AOE        = 109379,
    SPELL_SEARING_PLASMA            = 105479,

    // Hideous Amalgamation
    SPELL_ZERO_REGEN                = 109121,
    SPELL_ABSORB_BLOOD_BAR          = 109329,
    SPELL_DEGRADATION               = 106005,
    SPELL_NUCLEAR_BLAST             = 105845,
    SPELL_NUCLEAR_BLAST_SCRIPT      = 105846,
    SPELL_SUPERHEATED_NUCLEUS       = 105834,
    SPELL_ABSORB_BLOOD              = 105244,
    SPELL_ABSORBED_BLOOD            = 105248,

    // Spawner
    SPELL_GRASPING_TENDRILS         = 105510,
    SPELL_GRASPING_TENDRILS_DMG     = 105563,

    // Corrupted Blood
    SPELL_RESIDUE                   = 105223,
    SPELL_BURST                     = 105219,

    // Burning Tendons
    SPELL_SEAL_ARMOR_BREACH_LEFT    = 105847,
    SPELL_SEAL_ARMOR_BREACH_RIGHT   = 105848,
    SPELL_BREACH_ARMOR_LEFT         = 105363,
    SPELL_BREACH_ARMOR_RIGHT        = 105385,
    SPELL_PLATE_FLY_OFF_LEFT        = 105366,
    SPELL_PLATE_FLY_OFF_RIGHT       = 105384,

    // Heroic
    SPELL_BLOOD_CORRUPTION_DEATH    = 106199,
    SPELL_BLOOD_CORRUPTION_EARTH    = 106200,
    SPELL_BLOOD_OF_DEATHWING        = 106201,
    SPELL_BLOOD_OF_NELTHARION       = 106213,

    // plays the outro movie, also the encounter and achievement credit
    SPELL_PLAY_MOVIE_SPINE          = 104574
};

enum SpineEvents
{
    EVENT_CHECK_PLAYERS = 1,
    EVENT_CHECK_ROLL,
    EVENT_SUMMON_CORRUPTED_BLOOD,
    EVENT_TAUNT,
    EVENT_END_ENCOUNTER,
    EVENT_DESPAWN,
    EVENT_FIERY_GRIP,
    EVENT_SEARING_PLASMA,
    EVENT_BLOOD_CORRUPTION,
    EVENT_CHECK_NUCLEUS,
    EVENT_MOVE_TO_SPAWNER,
    EVENT_CHECK_CASTING
};

enum SpineActions
{
    ACTION_ROLL_LEFT    = 10,
    ACTION_ROLL_RIGHT   = 11,
    ACTION_ROLL_NONE    = 12,
    ACTION_ABSORB_BLOOD = 13,
    ACTION_PLATE_DOWN   = 14
};

enum SpineMisc
{
    DATA_POS                = 1,
    DATA_PLATES             = 2,
    DATA_BLAST_POS          = 3,

    POINT_SPAWNER           = 1,

    WORLD_STATE_DIZZY       = 6234,     // eligibility of criteria 18502 (Maybe He'll Get Dizzy...)

    MAX_ABSORBED_BLOOD      = 9
};

enum class RollStage : uint8
{
    None,
    WarnLeft,
    WarnRight,
    PreLeft,
    PreRight,
    RollingLeft,
    RollingRight
};

Position const CorruptionPos[8] =
{
    { -13868.6f, -13667.3f, 262.836f, 0.0698132f },     // left 1
    { -13841.1f, -13666.9f, 262.795f, 3.01942f   },     // right 1
    { -13868.5f, -13654.1f, 262.946f, 0.0174533f },     // left 2
    { -13842.8f, -13654.1f, 263.965f, 5.84685f   },     // right 2
    { -13867.1f, -13638.5f, 264.783f, 2.33874f   },     // left 3
    { -13841.2f, -13635.2f, 265.261f, 0.785398f  },     // right 3
    { -13870.5f, -13614.4f, 266.88f,  1.95477f   },     // left 4
    { -13839.3f, -13614.8f, 266.32f,  6.23082f   }      // right 4
};

Position const TendonsPos[6] =
{
    { -13862.8f, -13645.0f, 265.752f, 1.5708f },        // left 1
    { -13846.8f, -13644.7f, 265.789f, 1.5708f },        // right 1
    { -13862.6f, -13626.3f, 266.59f,  1.5708f },        // left 2
    { -13846.6f, -13626.0f, 266.638f, 1.5708f },        // right 2
    { -13862.6f, -13604.9f, 269.227f, 1.5708f },        // left 3
    { -13846.6f, -13604.7f, 269.174f, 1.5708f }         // right 3
};

namespace
{
Creature* GetSpine(WorldObject* source)
{
    InstanceScript* instance = source->GetInstanceScript();
    return instance ? instance->GetCreature(BOSS_SPINE_OF_DEATHWING) : nullptr;
}

uint32 GetDestroyedPlates(WorldObject* source)
{
    if (Creature* spine = GetSpine(source))
        if (spine->IsAIEnabled())
            return spine->AI()->GetData(DATA_PLATES);
    return 0;
}

void SetPlateOpen(InstanceScript* instance, uint32 plate, bool open)
{
    static constexpr uint32 PlateData[3] = { DATA_BACK_PLATE_1, DATA_BACK_PLATE_2, DATA_BACK_PLATE_3 };
    if (plate < 3)
        if (GameObject* go = instance->GetGameObject(PlateData[plate]))
            go->SetGoState(open ? GO_STATE_ACTIVE : GO_STATE_READY);
}
}

// 53879 - Deathwing (Spine of Deathwing)
struct npc_spine_of_deathwing_deathwing : public ScriptedAI
{
    npc_spine_of_deathwing_deathwing(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript()), _summons(creature),
        _rollStage(RollStage::None), _destroyedPlates(0), _rollSequence(0), _started(false)
    {
        SetCombatMovement(false);
    }

    void Reset() override
    {
        me->SetReactState(REACT_PASSIVE);
    }

    void EnterEvadeMode(EvadeReason /*why*/) override { }

    void JustSummoned(Creature* summon) override
    {
        _summons.Summon(summon);
        if (_started)
            DoZoneInCombat(summon);
    }

    void SummonedCreatureDespawn(Creature* summon) override
    {
        _summons.Despawn(summon);
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        if (damage >= me->GetHealth())
            damage = me->GetHealth() - 1;
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_START_SPINE:
                StartBattle();
                break;
            case ACTION_ROLL_LEFT:
                if (_rollStage == RollStage::None)
                    _rollStage = RollStage::WarnLeft;
                break;
            case ACTION_ROLL_RIGHT:
                if (_rollStage == RollStage::None)
                    _rollStage = RollStage::WarnRight;
                break;
            case ACTION_ROLL_NONE:
                // players evened out before the roll: Deathwing levels out
                if (_rollStage == RollStage::PreLeft || _rollStage == RollStage::PreRight)
                    _rollStage = RollStage::None;
                break;
            case ACTION_PLATE_DOWN:
                PlateDestroyed();
                break;
            default:
                break;
        }
    }

    uint32 GetData(uint32 type) const override
    {
        if (type == DATA_PLATES)
            return _destroyedPlates;
        return 0;
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_CHECK_PLAYERS:
                    if (_instance->GetBossState(BOSS_SPINE_OF_DEATHWING) != IN_PROGRESS || !HasPlayersOnBack())
                    {
                        ResetBattle();
                        return;
                    }
                    _events.Repeat(1s);
                    break;
                case EVENT_CHECK_ROLL:
                    UpdateRoll();
                    break;
                case EVENT_SUMMON_CORRUPTED_BLOOD:
                {
                    std::list<Creature*> spawners;
                    me->GetCreatureListWithEntryInGrid(spawners, NPC_SPINE_SPAWNER, 200.0f);
                    if (!spawners.empty())
                        me->SummonCreature(NPC_SPINE_CORRUPTED_BLOOD, *Trinity::Containers::SelectRandomContainerElement(spawners));
                    _events.Repeat(12s);
                    break;
                }
                case EVENT_TAUNT:
                    Talk(SAY_TAUNT);
                    _events.Repeat(35s, 45s);
                    break;
                case EVENT_END_ENCOUNTER:
                    EndBattle();
                    break;
                case EVENT_DESPAWN:
                    me->DespawnOrUnsummon();
                    return;
                default:
                    break;
            }
        }
    }

private:
    bool HasPlayersOnBack() const
    {
        for (MapReference const& ref : me->GetMap()->GetPlayers())
            if (Player* player = ref.GetSource())
                if (player->IsAlive() && !player->IsGameMaster() && me->IsWithinDist(player, 200.0f))
                    return true;
        return false;
    }

    void SummonCorruption(uint8 pos)
    {
        if (Creature* corruption = me->SummonCreature(NPC_SPINE_CORRUPTION, CorruptionPos[pos]))
            corruption->AI()->SetData(DATA_POS, pos);
    }

    void StartBattle()
    {
        if (_started)
            return;

        _started = true;
        _instance->SetBossState(BOSS_SPINE_OF_DEATHWING, IN_PROGRESS);
        _instance->DoUpdateWorldState(WORLD_STATE_DIZZY, 0);
        for (uint8 i = 0; i < 3; ++i)
            SetPlateOpen(_instance, i, false);

        for (uint8 i = 0; i < 4; ++i)
            SummonCorruption(i);

        for (uint8 i = 0; i < 6; ++i)
            if (Creature* tendons = me->SummonCreature(i % 2 ? NPC_SPINE_BURNING_TENDONS_RIGHT : NPC_SPINE_BURNING_TENDONS_LEFT, TendonsPos[i]))
                tendons->AI()->SetData(DATA_POS, i);

        DoCastSelf(SPELL_ROLL_CONTROL, true);
        _rollStage = RollStage::None;
        _events.ScheduleEvent(EVENT_CHECK_PLAYERS, 10s);
        _events.ScheduleEvent(EVENT_CHECK_ROLL, 3s);
        _events.ScheduleEvent(EVENT_TAUNT, 3s, 5s);
        _events.ScheduleEvent(EVENT_SUMMON_CORRUPTED_BLOOD, 10s);
    }

    void UpdateRoll()
    {
        switch (_rollStage)
        {
            case RollStage::WarnLeft:
                Talk(EMOTE_ROLL_LEFT_WARNING);
                _rollStage = RollStage::PreLeft;
                _events.ScheduleEvent(EVENT_CHECK_ROLL, 5s);
                break;
            case RollStage::WarnRight:
                Talk(EMOTE_ROLL_RIGHT_WARNING);
                _rollStage = RollStage::PreRight;
                _events.ScheduleEvent(EVENT_CHECK_ROLL, 5s);
                break;
            case RollStage::PreLeft:
                Talk(EMOTE_ROLL_LEFT);
                _rollStage = RollStage::RollingLeft;
                _events.ScheduleEvent(EVENT_CHECK_ROLL, 1s);
                break;
            case RollStage::PreRight:
                Talk(EMOTE_ROLL_RIGHT);
                _rollStage = RollStage::RollingRight;
                _events.ScheduleEvent(EVENT_CHECK_ROLL, 1s);
                break;
            case RollStage::RollingLeft:
            case RollStage::RollingRight:
                DoRoll(_rollStage == RollStage::RollingRight);
                _rollStage = RollStage::None;
                _events.ScheduleEvent(EVENT_CHECK_ROLL, 10s);
                break;
            default:
                _events.ScheduleEvent(EVENT_CHECK_ROLL, 2s);
                break;
        }
    }

    // everyone not held by a Grasping Tendrils or a Fiery Grip slides off Deathwing's back
    void DoRoll(bool right)
    {
        for (MapReference const& ref : me->GetMap()->GetPlayers())
        {
            Player* player = ref.GetSource();
            if (!player || !player->IsAlive() || player->IsGameMaster() || !me->IsWithinDist(player, 200.0f))
                continue;

            if (player->HasAura(SPELL_GRASPING_TENDRILS_DMG) || player->HasAura(SPELL_FIERY_GRIP))
                continue;

            Position dest(player->GetPositionX() + (right ? 50.0f : -50.0f), player->GetPositionY() - 100.0f, player->GetPositionZ() + 30.0f);
            player->AddAura(SPELL_ROLL_CONTROL_JUMP, player);
            player->GetMotionMaster()->MoveJump(dest, 30.0f, 15.0f);
        }

        _summons.DespawnEntry(NPC_SPINE_HIDEOUS_AMALGAMATION);

        // Maybe He'll Get Dizzy...: left, right, left, right
        if (_rollSequence >= 0 && _rollSequence < 4)
        {
            if ((_rollSequence % 2) == (right ? 1 : 0))
            {
                if (++_rollSequence == 4)
                    _instance->DoUpdateWorldState(WORLD_STATE_DIZZY, 1);
            }
            else
                _rollSequence = -1;
        }
    }

    void PlateDestroyed()
    {
        if (_destroyedPlates >= 3)
            return;

        SetPlateOpen(_instance, _destroyedPlates, true);
        ++_destroyedPlates;

        if (Creature* swayze = ObjectAccessor::GetCreature(*me, me->ToTempSummon() ? me->ToTempSummon()->GetSummonerGUID() : ObjectGuid::Empty))
            swayze->AI()->Talk(SAY_SWAYZE_PLATE);

        if (_destroyedPlates < 3)
        {
            // the next pair of Corruptions grows from the opened section
            uint8 first = 2 + _destroyedPlates * 2;
            for (uint8 i = first; i < first + 2; ++i)
                SummonCorruption(i);
        }
        else
            _events.ScheduleEvent(EVENT_END_ENCOUNTER, 1s);
    }

    void DespawnAdds()
    {
        _summons.DespawnAll();
        std::list<Creature*> spawners;
        me->GetCreatureListWithEntryInGrid(spawners, NPC_SPINE_SPAWNER, 200.0f);
        for (Creature* spawner : spawners)
            spawner->DespawnOrUnsummon();
    }

    void ResetBattle()
    {
        _events.Reset();
        DespawnAdds();
        me->RemoveAurasDueToSpell(SPELL_ROLL_CONTROL);
        for (uint8 i = 0; i < 3; ++i)
            SetPlateOpen(_instance, i, false);
        _instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_SEARING_PLASMA);
        _instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_ROLL_CONTROL_JUMP);
        _instance->SetBossState(BOSS_SPINE_OF_DEATHWING, FAIL);
        me->DespawnOrUnsummon();
    }

    void EndBattle()
    {
        _events.Reset();
        DespawnAdds();
        me->RemoveAurasDueToSpell(SPELL_ROLL_CONTROL);
        _instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_SEARING_PLASMA);
        _instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_ROLL_CONTROL_JUMP);
        _instance->SetBossState(BOSS_SPINE_OF_DEATHWING, DONE);
        _instance->DoCastSpellOnPlayers(SPELL_PLAY_MOVIE_SPINE);
        DSTeleportAllPlayers(me->GetMap(), DSMadnessDeathwingPos);
        _events.ScheduleEvent(EVENT_DESPAWN, 5s);
    }

    InstanceScript* _instance;
    EventMap _events;
    SummonList _summons;
    RollStage _rollStage;
    uint8 _destroyedPlates;
    int8 _rollSequence;
    bool _started;
};

// 53891 - Corruption
struct npc_spine_of_deathwing_corruption : public ScriptedAI
{
    npc_spine_of_deathwing_corruption(Creature* creature) : ScriptedAI(creature), _gripDamageLeft(0), _pos(0)
    {
        SetCombatMovement(false);
    }

    void Reset() override
    {
        me->SetReactState(REACT_PASSIVE);
    }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        // grows out of the hole a previous Corruption left behind
        if (Creature* spawner = me->FindNearestCreature(NPC_SPINE_SPAWNER, 5.0f, true))
            spawner->DespawnOrUnsummon();

        DoZoneInCombat();
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_SEARING_PLASMA, 1s, 8s);
        _events.ScheduleEvent(EVENT_FIERY_GRIP, 31s, 33s);
    }

    void SetData(uint32 type, uint32 data) override
    {
        if (type == DATA_POS)
            _pos = uint8(data);
    }

    // Fiery Grip breaks once the Corruption took 20% of its health in damage
    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        if (!_gripDamageLeft)
            return;

        if (_gripDamageLeft <= damage)
        {
            _gripDamageLeft = 0;
            me->InterruptSpell(CURRENT_CHANNELED_SPELL);
        }
        else
            _gripDamageLeft -= damage;
    }

    void JustDied(Unit* /*killer*/) override
    {
        _events.Reset();
        if (Creature* spine = GetSpine(me))
        {
            // the last Corruption alive is replaced on the other side of the spine
            if (!me->FindNearestCreature(NPC_SPINE_CORRUPTION, 200.0f, true))
            {
                uint8 pos = (_pos % 2) ? _pos - 1 : _pos + 1;
                if (Creature* corruption = spine->SummonCreature(NPC_SPINE_CORRUPTION, CorruptionPos[pos]))
                    corruption->AI()->SetData(DATA_POS, pos);
            }

            spine->SummonCreature(NPC_SPINE_HIDEOUS_AMALGAMATION, me->GetPosition());
            spine->SummonCreature(NPC_SPINE_SPAWNER, me->GetPosition());
        }
        me->DespawnOrUnsummon(2s);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_FIERY_GRIP:
                {
                    Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 200.0f, true, true, -SPELL_FIERY_GRIP);
                    if (!target)
                        target = SelectTarget(SelectTargetMethod::Random, 0, 200.0f, true);
                    if (target)
                    {
                        _gripDamageLeft = me->CountPctFromMaxHealth(20);
                        me->CastSpell(target, SPELL_FIERY_GRIP, CastSpellExtraArgs().AddSpellMod(SPELLVALUE_MAX_TARGETS, RAID_MODE(1, 3)));
                    }
                    _events.Repeat(31s, 33s);
                    break;
                }
                case EVENT_SEARING_PLASMA:
                    DoCastAOE(SPELL_SEARING_PLASMA_AOE);
                    _events.Repeat(15s, 20s);
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    EventMap _events;
    uint32 _gripDamageLeft;
    uint8 _pos;
};

// 53890 - Hideous Amalgamation
struct npc_spine_of_deathwing_hideous_amalgamation : public ScriptedAI
{
    npc_spine_of_deathwing_hideous_amalgamation(Creature* creature) : ScriptedAI(creature), _absorbed(0), _exploding(false) { }

    void Reset() override
    {
        _events.Reset();
        _absorbed = 0;
        me->SetMaxPower(POWER_ALTERNATE_POWER, MAX_ABSORBED_BLOOD);
        me->SetPower(POWER_ALTERNATE_POWER, 0);
    }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        DoCastSelf(SPELL_ZERO_REGEN, true);
        DoCastSelf(SPELL_ABSORB_BLOOD_BAR, true);
        DoCastSelf(SPELL_ABSORB_BLOOD, true);
        me->SetReactState(REACT_AGGRESSIVE);
        DoZoneInCombat();
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        if (IsHeroic())
            _events.ScheduleEvent(EVENT_BLOOD_CORRUPTION, 6s, 11s);
        _events.ScheduleEvent(EVENT_CHECK_NUCLEUS, 500ms);
    }

    void DoAction(int32 action) override
    {
        if (action != ACTION_ABSORB_BLOOD || _absorbed >= MAX_ABSORBED_BLOOD)
            return;

        DoCastSelf(SPELL_ABSORBED_BLOOD, true);
        me->SetPower(POWER_ALTERNATE_POWER, ++_absorbed);
    }

    uint32 GetData(uint32 type) const override
    {
        if (type == DATA_ABSORBED_BLOOD_COUNT)
            return _absorbed;

        if (type != DATA_BLAST_POS)
            return 0;

        // which tendon (1-6) the amalgamation stands next to; odd = left, even = right
        float x = me->GetPositionX();
        float y = me->GetPositionY();
        if (x <= -13870.0f || x > -13830.0f || y <= -13660.0f || y >= -13600.0f)
            return 0;

        uint32 row = y < -13640.0f ? 0 : (y < -13620.0f ? 1 : 2);
        return row * 2 + (x <= -13854.787109f ? 1 : 2);
    }

    // with a full charge of blood it does not die but detonates instead
    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        if (damage < me->GetHealth() || _absorbed < MAX_ABSORBED_BLOOD)
            return;

        damage = me->GetHealth() - 1;
        if (!_exploding)
        {
            _exploding = true;
            _events.Reset();
            DoCastAOE(SPELL_NUCLEAR_BLAST);
        }
    }

    void JustDied(Unit* /*killer*/) override
    {
        // heroic: every amalgamation that dies gives the raid Degradation
        if (!IsHeroic())
            return;

        for (MapReference const& ref : me->GetMap()->GetPlayers())
            if (Player* player = ref.GetSource())
                if (player->IsAlive() && me->IsWithinDist(player, 200.0f))
                    player->AddAura(SPELL_DEGRADATION, player);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_BLOOD_CORRUPTION:
                    DoCastAOE(SPELL_BLOOD_CORRUPTION_DEATH);
                    break;
                case EVENT_CHECK_NUCLEUS:
                    if (_absorbed >= MAX_ABSORBED_BLOOD && !me->HasAura(SPELL_SUPERHEATED_NUCLEUS))
                        DoCastSelf(SPELL_SUPERHEATED_NUCLEUS, true);
                    _events.Repeat(500ms);
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

    static constexpr uint32 DATA_ABSORBED_BLOOD_COUNT = 10;

private:
    EventMap _events;
    uint8 _absorbed;
    bool _exploding;
};

// 53888 - Spawner
struct npc_spine_of_deathwing_spawner : public ScriptedAI
{
    npc_spine_of_deathwing_spawner(Creature* creature) : ScriptedAI(creature)
    {
        SetCombatMovement(false);
    }

    void Reset() override
    {
        me->SetReactState(REACT_PASSIVE);
        DoCastSelf(SPELL_GRASPING_TENDRILS, true);
    }

    void UpdateAI(uint32 /*diff*/) override { }
};

// 53889 - Corrupted Blood
struct npc_spine_of_deathwing_corrupted_blood : public ScriptedAI
{
    npc_spine_of_deathwing_corrupted_blood(Creature* creature) : ScriptedAI(creature), _residue(false) { }

    void Reset() override
    {
        _events.Reset();
        me->SetReactState(REACT_AGGRESSIVE);
    }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        DoZoneInCombat();
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        if (!_residue)
            ScriptedAI::EnterEvadeMode(why);
    }

    // instead of dying it bursts and crawls back to a hole as a residue
    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        if (damage < me->GetHealth())
            return;

        damage = me->GetHealth() - 1;
        if (_residue)
            return;

        _residue = true;
        ResetThreatList();
        me->SetReactState(REACT_PASSIVE);
        me->AttackStop();
        me->SetUninteractible(true);
        DoCastAOE(SPELL_BURST, true);
        DoCastSelf(SPELL_RESIDUE, true);
        me->SetSpeedRate(MOVE_RUN, 0.05f);
        me->SetSpeedRate(MOVE_WALK, 0.05f);
        _events.ScheduleEvent(EVENT_MOVE_TO_SPAWNER, 5s);
    }

    void MovementInform(uint32 type, uint32 pointId) override
    {
        if (type != POINT_MOTION_TYPE || pointId != POINT_SPAWNER)
            return;

        _residue = false;
        me->SetSpeedRate(MOVE_RUN, 1.0f);
        me->SetSpeedRate(MOVE_WALK, 1.0f);
        me->SetFullHealth();
        me->RemoveAurasDueToSpell(SPELL_RESIDUE);
        me->SetUninteractible(false);
        me->SetReactState(REACT_AGGRESSIVE);
        DoZoneInCombat();
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            if (eventId == EVENT_MOVE_TO_SPAWNER)
                if (Creature* spawner = me->FindNearestCreature(NPC_SPINE_SPAWNER, 200.0f, true))
                    me->GetMotionMaster()->MovePoint(POINT_SPAWNER, spawner->GetPosition());
        }

        if (!_residue)
            UpdateVictim();
    }

private:
    EventMap _events;
    bool _residue;
};

// 56341, 56575 - Burning Tendons
struct npc_spine_of_deathwing_burning_tendons : public ScriptedAI
{
    npc_spine_of_deathwing_burning_tendons(Creature* creature) : ScriptedAI(creature), _pos(0), _opened(false)
    {
        SetCombatMovement(false);
    }

    void Reset() override
    {
        me->SetReactState(REACT_PASSIVE);
        me->SetUninteractible(true);
    }

    void EnterEvadeMode(EvadeReason /*why*/) override { }

    bool IsRight() const
    {
        return (_pos % 2) == 1;
    }

    void SetData(uint32 type, uint32 data) override
    {
        if (type == DATA_POS)
            _pos = uint8(data);
    }

    uint32 GetData(uint32 type) const override
    {
        if (type == DATA_POS)
            return _pos;
        return 0;
    }

    // a Nuclear Blast next to the current plate pries it open; the tendons try to seal it again
    void SpellHit(WorldObject* /*caster*/, SpellInfo const* spellInfo) override
    {
        if (spellInfo->Id != SPELL_NUCLEAR_BLAST_SCRIPT || _opened || GetDestroyedPlates(me) != uint32(_pos / 2))
            return;

        _opened = true;
        me->SetUninteractible(false);
        DoCastSelf(IsRight() ? SPELL_BREACH_ARMOR_RIGHT : SPELL_BREACH_ARMOR_LEFT, true);
        DoCastSelf(IsRight() ? SPELL_SEAL_ARMOR_BREACH_RIGHT : SPELL_SEAL_ARMOR_BREACH_LEFT);
        _events.ScheduleEvent(EVENT_CHECK_CASTING, 1s);
    }

    void OnSpellCast(SpellInfo const* spellInfo) override
    {
        if (spellInfo->Id == SPELL_SEAL_ARMOR_BREACH_LEFT || spellInfo->Id == SPELL_SEAL_ARMOR_BREACH_RIGHT)
            Close();
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        if (!_opened)
            damage = 0;
    }

    void JustDied(Unit* /*killer*/) override
    {
        DoCastSelf(IsRight() ? SPELL_PLATE_FLY_OFF_RIGHT : SPELL_PLATE_FLY_OFF_LEFT, true);
        if (Creature* spine = GetSpine(me))
            spine->AI()->DoAction(ACTION_PLATE_DOWN);
        me->DespawnOrUnsummon(1s);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            if (eventId != EVENT_CHECK_CASTING || !_opened)
                continue;

            if (!me->HasUnitState(UNIT_STATE_CASTING))
                Close();
            else
                _events.Repeat(1s);
        }
    }

private:
    void Close()
    {
        _opened = false;
        _events.Reset();
        me->SetUninteractible(true);
    }

    EventMap _events;
    uint8 _pos;
    bool _opened;
};

// 104621 - Roll Control
class spell_spine_of_deathwing_roll_control_check : public SpellScript
{
    // counts the players on each side of the spine
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        Creature* deathwing = GetCaster()->ToCreature();
        if (!deathwing || !deathwing->IsAIEnabled() || targets.empty())
            return;

        uint32 minDiff = targets.size() > 3 ? 2 : 1;
        uint32 left = 0;
        uint32 right = 0;
        for (WorldObject* target : targets)
        {
            if (target->GetPositionX() >= -13850.3f)
                ++right;
            else if (target->GetPositionX() <= -13860.0f)
                ++left;
        }

        if (left >= right && left >= minDiff)
            deathwing->AI()->DoAction(ACTION_ROLL_LEFT);
        else if (right >= left && right >= minDiff)
            deathwing->AI()->DoAction(ACTION_ROLL_RIGHT);
        else
            deathwing->AI()->DoAction(ACTION_ROLL_NONE);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_spine_of_deathwing_roll_control_check::FilterTargets,
            EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

// 105777 - Roll Control
class spell_spine_of_deathwing_roll_control : public AuraScript
{
    // whoever slid off the back does not come back
    void AfterRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (GetTargetApplication()->GetRemoveMode() == AURA_REMOVE_BY_EXPIRE)
            GetTarget()->KillSelf();
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_spine_of_deathwing_roll_control::AfterRemove, EFFECT_1, SPELL_AURA_MOD_STUN, AURA_EFFECT_HANDLE_REAL);
    }
};

// 109379 - Searing Plasma
class spell_spine_of_deathwing_searing_plasma_aoe : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SEARING_PLASMA });
    }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        if (targets.size() > 1)
            Trinity::Containers::RandomResize(targets, 1);
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        if (Aura* aura = GetHitUnit()->GetAura(SPELL_SEARING_PLASMA))
            aura->ModStackAmount(1);
        else
            GetCaster()->CastSpell(GetHitUnit(), SPELL_SEARING_PLASMA, true);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_spine_of_deathwing_searing_plasma_aoe::FilterTargets,
            EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_spine_of_deathwing_searing_plasma_aoe::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 105845 - Nuclear Blast
class spell_spine_of_deathwing_nuclear_blast : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_NUCLEAR_BLAST_SCRIPT });
    }

    void HandleAfterCast()
    {
        Unit* caster = GetCaster();
        caster->CastSpell(caster, SPELL_NUCLEAR_BLAST_SCRIPT, true);
        caster->KillSelf();
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_spine_of_deathwing_nuclear_blast::HandleAfterCast);
    }
};

// 105846 - Nuclear Blast
class spell_spine_of_deathwing_nuclear_blast_script : public SpellScript
{
    // only the tendon of the current plate, on the side the amalgamation exploded on
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        targets.clear();

        Creature* caster = GetCaster()->ToCreature();
        if (!caster || !caster->IsAIEnabled())
            return;

        uint32 plates = GetDestroyedPlates(caster);
        uint32 pos = caster->AI()->GetData(DATA_BLAST_POS);
        if (!pos || plates >= 3 || (pos - 1) / 2 != plates)
            return;

        Creature* tendons = caster->FindNearestCreature(pos % 2 ? NPC_SPINE_BURNING_TENDONS_LEFT : NPC_SPINE_BURNING_TENDONS_RIGHT, 20.0f, true);
        if (tendons && tendons->IsAIEnabled() && tendons->AI()->GetData(DATA_POS) == pos - 1)
            targets.push_back(tendons);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_spine_of_deathwing_nuclear_blast_script::FilterTargets,
            EFFECT_0, TARGET_UNIT_SRC_AREA_ENTRY);
    }
};

// 105241 - Absorb Blood
class spell_spine_of_deathwing_absorb_blood : public SpellScript
{
    // only the residue of a Corrupted Blood can be absorbed
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        targets.remove_if([](WorldObject* target)
        {
            Unit* unit = target->ToUnit();
            return !unit || unit->GetEntry() != NPC_SPINE_CORRUPTED_BLOOD || !unit->HasAura(SPELL_RESIDUE);
        });
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Creature* amalgamation = GetCaster()->ToCreature();
        Creature* blood = GetHitCreature();
        if (!amalgamation || !blood || !amalgamation->IsAIEnabled())
            return;

        if (amalgamation->AI()->GetData(npc_spine_of_deathwing_hideous_amalgamation::DATA_ABSORBED_BLOOD_COUNT) >= MAX_ABSORBED_BLOOD)
            return;

        blood->RemoveAurasDueToSpell(SPELL_RESIDUE);
        blood->DespawnOrUnsummon(1s);
        amalgamation->AI()->DoAction(ACTION_ABSORB_BLOOD);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_spine_of_deathwing_absorb_blood::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENTRY);
        OnEffectHitTarget += SpellEffectFn(spell_spine_of_deathwing_absorb_blood::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 106199 - Blood Corruption: Death
class spell_spine_of_deathwing_blood_corruption_death : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        if (targets.size() > 1)
            Trinity::Containers::RandomResize(targets, 1);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_spine_of_deathwing_blood_corruption_death::FilterTargets,
            EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

// 106199 - Blood Corruption: Death
// 106200 - Blood Corruption: Earth
class spell_spine_of_deathwing_blood_corruption : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_BLOOD_CORRUPTION_DEATH, SPELL_BLOOD_CORRUPTION_EARTH, SPELL_BLOOD_OF_DEATHWING, SPELL_BLOOD_OF_NELTHARION });
    }

    // a dispel jumps the corruption to another player; Death may turn into Earth
    void HandleDispel(DispelInfo* /*dispelInfo*/)
    {
        Unit* owner = GetUnitOwner();
        int32 duration = GetDuration();

        std::vector<Player*> candidates;
        for (MapReference const& ref : owner->GetMap()->GetPlayers())
            if (Player* player = ref.GetSource())
                if (player != owner && player->IsAlive() && !player->IsGameMaster() && owner->IsWithinDist(player, 200.0f)
                    && !player->HasAura(SPELL_BLOOD_CORRUPTION_DEATH) && !player->HasAura(SPELL_BLOOD_CORRUPTION_EARTH))
                    candidates.push_back(player);

        Unit* target = candidates.empty() ? owner : Trinity::Containers::SelectRandomContainerElement(candidates);
        uint32 spellId = GetId() == SPELL_BLOOD_CORRUPTION_DEATH && !roll_chance_i(40) ? SPELL_BLOOD_CORRUPTION_DEATH : SPELL_BLOOD_CORRUPTION_EARTH;
        if (Aura* aura = owner->AddAura(spellId, target))
            aura->SetDuration(duration);
    }

    void AfterRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        AuraRemoveMode removeMode = GetTargetApplication()->GetRemoveMode();
        if (removeMode == AURA_REMOVE_BY_EXPIRE || removeMode == AURA_REMOVE_BY_DEATH)
            GetTarget()->CastSpell(GetTarget(), GetId() == SPELL_BLOOD_CORRUPTION_EARTH ? SPELL_BLOOD_OF_NELTHARION : SPELL_BLOOD_OF_DEATHWING, true);
    }

    void Register() override
    {
        AfterDispel += AuraDispelFn(spell_spine_of_deathwing_blood_corruption::HandleDispel);
        AfterEffectRemove += AuraEffectRemoveFn(spell_spine_of_deathwing_blood_corruption::AfterRemove, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

void AddSC_boss_spine_of_deathwing()
{
    RegisterDragonSoulCreatureAI(npc_spine_of_deathwing_deathwing);
    RegisterDragonSoulCreatureAI(npc_spine_of_deathwing_corruption);
    RegisterDragonSoulCreatureAI(npc_spine_of_deathwing_hideous_amalgamation);
    RegisterDragonSoulCreatureAI(npc_spine_of_deathwing_spawner);
    RegisterDragonSoulCreatureAI(npc_spine_of_deathwing_corrupted_blood);
    RegisterDragonSoulCreatureAI(npc_spine_of_deathwing_burning_tendons);
    RegisterSpellScript(spell_spine_of_deathwing_roll_control_check);
    RegisterSpellScript(spell_spine_of_deathwing_roll_control);
    RegisterSpellScript(spell_spine_of_deathwing_searing_plasma_aoe);
    RegisterSpellScript(spell_spine_of_deathwing_nuclear_blast);
    RegisterSpellScript(spell_spine_of_deathwing_nuclear_blast_script);
    RegisterSpellScript(spell_spine_of_deathwing_absorb_blood);
    RegisterSpellScript(spell_spine_of_deathwing_blood_corruption_death);
    RegisterSpellScript(spell_spine_of_deathwing_blood_corruption);
}
