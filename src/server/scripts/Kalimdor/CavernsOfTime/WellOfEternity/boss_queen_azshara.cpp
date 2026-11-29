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
#include "well_of_eternity.h"
#include "InstanceScript.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "SpellScript.h"
#include "TemporarySummon.h"
#include <array>

enum AzsharaTexts
{
    SAY_AZSHARA_AGGRO           = 0,
    SAY_AZSHARA_ADDS_1          = 1,
    SAY_AZSHARA_ADDS_2          = 2,
    SAY_AZSHARA_ADDS_3          = 3,
    SAY_AZSHARA_KILL            = 4,
    SAY_AZSHARA_WIPE            = 5,
    SAY_AZSHARA_END_1           = 6,
    SAY_AZSHARA_END_2           = 7,
    SAY_AZSHARA_END_3           = 8
};

enum AzsharaSpells
{
    // Enchanted Magus (fire)
    SPELL_FIREBALL              = 102265,
    SPELL_FIREBOMB              = 102482,
    SPELL_BLAST_WAVE            = 102483,
    SPELL_FIRE_CHANNELLING      = 110494,

    // Enchanted Magus (frost)
    SPELL_BLADES_OF_ICE         = 102467,
    SPELL_ICE_FLING             = 102478,
    SPELL_COLDFLAME             = 102465,
    SPELL_COLDFLAME_DAMAGE      = 102466,
    SPELL_FROST_CHANNELLING     = 110492,

    // Enchanted Magus (arcane)
    SPELL_ARCANE_SHOCK          = 102463,
    SPELL_HAMMER_OF_RECKONING   = 102454,
    SPELL_ARCANE_BOMB           = 102455,
    SPELL_ARCANE_CHANNELLING    = 110495
};

enum AzsharaNpcs
{
    NPC_ENCHANTED_MAGUS_FIRE    = 54882,
    NPC_ENCHANTED_MAGUS_FROST   = 54883,
    NPC_ENCHANTED_MAGUS_ARCANE  = 54884,
    NPC_HAMMER_OF_DIVINITY      = 54864,    // falls from the sky
    NPC_HAMMER_OF_DIVINITY_MARK = 54865     // summoned by Hammer of Reckoning where it lands
};

enum AzsharaEvents
{
    EVENT_CALL_MAGI             = 1,
    EVENT_ACTIVATE_MAGI,
    EVENT_END_2,
    EVENT_END_3,
    EVENT_DESPAWN,

    // Enchanted Magi
    EVENT_FIREBALL,
    EVENT_FIREBOMB,
    EVENT_BLAST_WAVE,
    EVENT_BLADES_OF_ICE,
    EVENT_ICE_FLING,
    EVENT_COLDFLAME,
    EVENT_ARCANE_SHOCK,
    EVENT_HAMMER_OF_RECKONING
};

enum AzsharaMisc
{
    ACTION_MAGUS_ATTACK         = 1,
    POINT_HAMMER_LANDED         = 1
};

constexpr uint8 MagusCount = 6;
constexpr uint8 MagiPerWave = 2;

struct MagusSpawn
{
    uint32 Entry;
    Position Pos;
};

// Called into the fight two at a time, in this order
MagusSpawn const MagusSpawns[MagusCount] =
{
    { NPC_ENCHANTED_MAGUS_FIRE,     { 3453.030f, -5282.740f, 230.04f, 4.45f } },
    { NPC_ENCHANTED_MAGUS_FROST,    { 3443.540f, -5280.370f, 230.04f, 4.66f } },
    { NPC_ENCHANTED_MAGUS_ARCANE,   { 3461.140f, -5283.170f, 230.04f, 4.31f } },
    { NPC_ENCHANTED_MAGUS_FIRE,     { 3435.590f, -5278.350f, 230.04f, 4.50f } },
    { NPC_ENCHANTED_MAGUS_FROST,    { 3469.730f, -5282.430f, 230.04f, 4.53f } },
    { NPC_ENCHANTED_MAGUS_ARCANE,   { 3428.430f, -5274.590f, 230.04f, 4.20f } }
};

// 54853 - Queen Azshara
struct boss_queen_azshara : public BossAI
{
    boss_queen_azshara(Creature* creature) : BossAI(creature, BOSS_QUEEN_AZSHARA), _wave(0), _magiKilled(0), _outro(false) { }

    void Reset() override
    {
        _Reset();
        _wave = 0;
        _magiKilled = 0;
        _outro = false;
        _magiGUIDs.fill(ObjectGuid::Empty);

        // She never fights herself: her Enchanted Magi do
        me->SetReactState(REACT_PASSIVE);
        me->SetUninteractible(true);
        SetCombatMovement(false);

        // On creation the magi are summoned once she is in the world
        if (me->IsInWorld())
            SummonMagi();
    }

    void JustAppeared() override
    {
        BossAI::JustAppeared();
        if (_magiGUIDs[0].IsEmpty())
            SummonMagi();
    }

    void MoveInLineOfSight(Unit* who) override
    {
        if (me->IsEngaged() || _outro || !who->IsPlayer() || who->ToPlayer()->IsGameMaster() || !who->IsAlive())
            return;

        if (me->IsWithinDistInMap(who, 35.0f) && me->IsWithinLOSInMap(who))
            me->EngageWithTarget(who);
    }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);
        Talk(SAY_AZSHARA_AGGRO);
        DoZoneInCombat();
        events.ScheduleEvent(EVENT_CALL_MAGI, 11s);
    }

    void KilledUnit(Unit* victim) override
    {
        if (victim->IsPlayer())
            Talk(SAY_AZSHARA_KILL);
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        // The encounter is already won, she only finishes her speech
        if (_outro)
            return;

        BossAI::EnterEvadeMode(why);
    }

    void JustReachedHome() override
    {
        _JustReachedHome();
        Talk(SAY_AZSHARA_WIPE);
    }

    void SummonedCreatureDies(Creature* summon, Unit* /*killer*/) override
    {
        switch (summon->GetEntry())
        {
            case NPC_ENCHANTED_MAGUS_FIRE:
            case NPC_ENCHANTED_MAGUS_FROST:
            case NPC_ENCHANTED_MAGUS_ARCANE:
                break;
            default:
                return;
        }

        if (!me->IsEngaged() || _outro)
            return;

        ++_magiKilled;
        if (_magiKilled >= MagusCount)
            StartOutro();
        else if (!(_magiKilled % MagiPerWave))
            events.ScheduleEvent(EVENT_CALL_MAGI, 6s);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!_outro && !UpdateVictim())
            return;

        events.Update(diff);

        while (uint32 eventId = events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_CALL_MAGI:
                    Talk(SAY_AZSHARA_ADDS_1 + _wave);
                    events.ScheduleEvent(EVENT_ACTIVATE_MAGI, 13s);
                    break;
                case EVENT_ACTIVATE_MAGI:
                    for (uint8 i = _wave * MagiPerWave; i < (_wave + 1) * MagiPerWave && i < MagusCount; ++i)
                        if (Creature* magus = ObjectAccessor::GetCreature(*me, _magiGUIDs[i]))
                            if (magus->IsAlive())
                                magus->AI()->DoAction(ACTION_MAGUS_ATTACK);
                    ++_wave;
                    break;
                case EVENT_END_2:
                    Talk(SAY_AZSHARA_END_2);
                    events.ScheduleEvent(EVENT_END_3, 4s);
                    break;
                case EVENT_END_3:
                    Talk(SAY_AZSHARA_END_3);
                    events.ScheduleEvent(EVENT_DESPAWN, 4s);
                    break;
                case EVENT_DESPAWN:
                    me->DespawnOrUnsummon();
                    break;
                default:
                    break;
            }
        }
    }

private:
    void SummonMagi()
    {
        for (uint8 i = 0; i < MagusCount; ++i)
            if (Creature* magus = me->SummonCreature(MagusSpawns[i].Entry, MagusSpawns[i].Pos, TEMPSUMMON_CORPSE_TIMED_DESPAWN, 5s))
                _magiGUIDs[i] = magus->GetGUID();
    }

    void StartOutro()
    {
        _outro = true;
        events.Reset();
        me->InterruptNonMeleeSpells(false);
        summons.DespawnAll();

        // Credit and the Royal Cache are granted right away, the speech follows
        instance->SetBossState(BOSS_QUEEN_AZSHARA, DONE);
        me->CombatStop(true);

        Talk(SAY_AZSHARA_END_1);
        events.ScheduleEvent(EVENT_END_2, 6s);
    }

    std::array<ObjectGuid, MagusCount> _magiGUIDs;
    uint8 _wave;
    uint8 _magiKilled;
    bool _outro;
};

// 54882, 54883, 54884 - Enchanted Magus
struct npc_queen_azshara_enchanted_magus : public ScriptedAI
{
    npc_queen_azshara_enchanted_magus(Creature* creature) : ScriptedAI(creature), _active(false) { }

    void Reset() override
    {
        _events.Reset();

        // Wait at Azshara's side until she sends them in
        if (!_active)
        {
            me->SetReactState(REACT_PASSIVE);
            me->SetImmuneToPC(true);
        }
    }

    void DoAction(int32 action) override
    {
        if (action != ACTION_MAGUS_ATTACK || _active)
            return;

        _active = true;
        me->RemoveAurasDueToSpell(SPELL_FIRE_CHANNELLING);
        me->RemoveAurasDueToSpell(SPELL_FROST_CHANNELLING);
        me->RemoveAurasDueToSpell(SPELL_ARCANE_CHANNELLING);
        me->SetImmuneToPC(false);
        me->SetReactState(REACT_AGGRESSIVE);
        DoZoneInCombat();
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        switch (me->GetEntry())
        {
            case NPC_ENCHANTED_MAGUS_FIRE:
                _events.ScheduleEvent(EVENT_FIREBALL, 1s);
                _events.ScheduleEvent(EVENT_FIREBOMB, 10s, 15s);
                _events.ScheduleEvent(EVENT_BLAST_WAVE, 10s, 20s);
                break;
            case NPC_ENCHANTED_MAGUS_FROST:
                _events.ScheduleEvent(EVENT_BLADES_OF_ICE, 5s, 10s);
                _events.ScheduleEvent(EVENT_COLDFLAME, 12s, 20s);
                _events.ScheduleEvent(EVENT_ICE_FLING, 2s, 15s);
                break;
            case NPC_ENCHANTED_MAGUS_ARCANE:
                _events.ScheduleEvent(EVENT_ARCANE_SHOCK, 10s, 15s);
                _events.ScheduleEvent(EVENT_HAMMER_OF_RECKONING, 5s, 10s);
                break;
            default:
                break;
        }
    }

    void JustSummoned(Creature* summon) override
    {
        if (summon->GetEntry() != NPC_HAMMER_OF_DIVINITY_MARK)
            return;

        summon->SetReactState(REACT_PASSIVE);
        summon->SetUninteractible(true);

        // The hammer falls from above onto its mark
        Position pos = summon->GetPosition();
        pos.m_positionZ += 30.0f;
        if (Creature* hammer = me->SummonCreature(NPC_HAMMER_OF_DIVINITY, pos, TEMPSUMMON_TIMED_DESPAWN, 20s))
            hammer->AI()->SetGUID(summon->GetGUID(), 0);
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
                case EVENT_FIREBALL:
                    DoCastVictim(SPELL_FIREBALL);
                    _events.Repeat(3s);
                    break;
                case EVENT_FIREBOMB:
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true))
                        DoCast(target, SPELL_FIREBOMB);
                    _events.Repeat(15s, 20s);
                    break;
                case EVENT_BLAST_WAVE:
                    DoCastAOE(SPELL_BLAST_WAVE);
                    _events.Repeat(15s, 20s);
                    break;
                case EVENT_BLADES_OF_ICE:
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true))
                        DoCast(target, SPELL_BLADES_OF_ICE);
                    _events.Repeat(12s, 20s);
                    break;
                case EVENT_ICE_FLING:
                    DoCastAOE(SPELL_ICE_FLING);
                    _events.Repeat(10s, 20s);
                    break;
                case EVENT_COLDFLAME:
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true))
                        DoCast(target, SPELL_COLDFLAME);
                    _events.Repeat(16s, 25s);
                    break;
                case EVENT_ARCANE_SHOCK:
                    me->StopMoving();
                    DoCastSelf(SPELL_ARCANE_SHOCK);
                    _events.Repeat(12s, 20s);
                    break;
                case EVENT_HAMMER_OF_RECKONING:
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true))
                        DoCast(target, SPELL_HAMMER_OF_RECKONING);
                    _events.Repeat(18s, 25s);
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
    bool _active;
};

// 54864 - Hammer of Divinity (falling)
struct npc_queen_azshara_hammer_of_divinity : public ScriptedAI
{
    npc_queen_azshara_hammer_of_divinity(Creature* creature) : ScriptedAI(creature), _landed(false) { }

    void InitializeAI() override
    {
        me->SetReactState(REACT_PASSIVE);
        me->SetUninteractible(true);
        me->SetCanFly(true);
        me->SetDisableGravity(true);
    }

    void SetGUID(ObjectGuid const& guid, int32 /*id*/) override
    {
        _markGUID = guid;
        if (Creature* mark = ObjectAccessor::GetCreature(*me, _markGUID))
            me->GetMotionMaster()->MovePoint(POINT_HAMMER_LANDED, mark->GetPosition(), false, {}, 5.0f);
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type != POINT_MOTION_TYPE || id != POINT_HAMMER_LANDED || _landed)
            return;

        _landed = true;
        DoCastAOE(SPELL_ARCANE_BOMB, true);
        if (Creature* mark = ObjectAccessor::GetCreature(*me, _markGUID))
            mark->DespawnOrUnsummon(500ms);
        me->DespawnOrUnsummon(500ms);
    }

    void UpdateAI(uint32 /*diff*/) override { }

private:
    ObjectGuid _markGUID;
    bool _landed;
};

// 102465 - Coldflame
class spell_queen_azshara_coldflame : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_COLDFLAME_DAMAGE });
    }

    void HandlePeriodic(AuraEffect const* aurEff)
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;

        // A trail of cold fire grows in front of the magus
        Position pos = caster->GetNearPosition(3.0f * float(aurEff->GetTickNumber() / 2), 0.0f);
        caster->CastSpell(pos, SPELL_COLDFLAME_DAMAGE, true);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_queen_azshara_coldflame::HandlePeriodic, EFFECT_1, SPELL_AURA_PERIODIC_DUMMY);
    }
};

void AddSC_boss_queen_azshara()
{
    RegisterWellOfEternityCreatureAI(boss_queen_azshara);
    RegisterWellOfEternityCreatureAI(npc_queen_azshara_enchanted_magus);
    RegisterWellOfEternityCreatureAI(npc_queen_azshara_hammer_of_divinity);
    RegisterSpellScript(spell_queen_azshara_coldflame);
}
