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
#include "stormstout_brewery.h"
#include "GameObject.h"
#include "InstanceScript.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "SpellScript.h"
#include <iterator>

enum HoptallusSpells
{
    // Intro
    SPELL_HOPTALLUS_INTRO_SOUND     = 106790,
    SPELL_COSMETIC_EARTHQUAKE       = 114928,
    SPELL_CARROT_DOOR               = 116005,

    // Hoptallus
    SPELL_FURLWIND                  = 112992,
    SPELL_CARROT_BREATH             = 112944,
    SPELL_SUMMON_CARROT_BREATH      = 112956,
    SPELL_HOPTALLUS_SCREECH         = 114367,

    // Bopper and Big Ol' Hammer
    SPELL_HAMMER_COSMETIC           = 114530,
    SPELL_SUMMON_HAMMER             = 114531,
    SPELL_HAMMER_VISUAL             = 114533,
    SPELL_SMASH_AURA                = 111662
};

enum HoptallusTexts
{
    SAY_AGGRO                       = 0,
    SAY_FURLWIND                    = 1,
    SAY_CARROT_BREATH               = 2,
    SAY_DEATH                       = 3,
    EMOTE_SCREECH                   = 4,
    SAY_SLAY                        = 5
};

enum HoptallusEvents
{
    EVENT_INTRO_ENGAGE              = 1,
    EVENT_FURLWIND,
    EVENT_CARROT_BREATH,
    EVENT_SCREECH,
    EVENT_SUMMON_HOPLINGS,
    EVENT_SUMMON_HOPPERS,

    // Nibbler
    EVENT_NIBBLER_MOVE
};

enum HoptallusMisc
{
    POINT_HOPTALLUS_JUMP            = 1,
    NIBBLER_POINT_EAT_CARROT        = 3,
    NIBBLER_POINT_JUMP              = 6
};

Position const HoptallusHopPos = { -698.62f, 1259.4f, 162.79f, 0.24f };

uint32 const HoplingEntries[] = { NPC_HOPLING_1, NPC_HOPLING_2, NPC_HOPLING_3, NPC_HOPLING_4, NPC_HOPLING_5 };
uint32 const HopperEntries[] = { NPC_EXPLOSIVE_HOPPER, NPC_BOPPER_SUMMONED };

Position const HoplingSpawnPos[] =
{
    { -719.31f, 1248.27f, 166.8f, 0.24f },
    { -719.95f, 1250.89f, 166.8f, 0.24f },
    { -720.66f, 1253.79f, 166.8f, 0.24f },
    { -721.25f, 1256.18f, 166.8f, 0.24f },
    { -721.94f, 1259.02f, 166.8f, 0.24f }
};

Position const HopperSpawnPos[] =
{
    { -726.7f, 1257.9f, 166.8f, 0.24f },
    { -720.86f, 1253.44f, 166.8f, 0.24f },
    { -726.86f, 1247.41f, 166.8f, 0.25f },
    { -719.38f, 1255.37f, 166.8f, 0.25f }
};

Position const NibblerPath[] =
{
    { -704.96f, 1292.42f, 162.7f, 4.95f },
    { -698.4f, 1267.73f, 162.7f, 4.97f },
    { -690.44f, 1254.47f, 162.8f, 5.32f },
    { -683.54f, 1252.15f, 162.82f, 6.0f },  // eats the carrot
    { -663.1f, 1256.7f, 154.8f, 5.86f },
    { -653.1f, 1242.9f, 154.8f, 4.91f },
    { -639.69f, 1192.53f, 139.15f, 0.28f }, // jumps down from here
    { -601.1f, 1201.59f, 138.5f, 4.85f },
    { -598.2f, 1188.0f, 138.65f, 4.7f },
    { -598.4f, 1151.8f, 138.3f, 4.86f },
    { -592.1f, 1127.8f, 138.5f, 4.98f },
    { -566.1f, 1102.2f, 142.1f, 5.44f }
};

// 56717 - Hoptallus
struct boss_hoptallus : public BossAI
{
    boss_hoptallus(Creature* creature) : BossAI(creature, BOSS_HOPTALLUS), _introStarted(false), _introDone(false) { }

    void JustAppeared() override
    {
        BossAI::JustAppeared();

        // A giant carrot blocks the way on to Yan-Zhu until Nibbler eats it after the fight
        if (Creature* bunny = GetClosestCreatureWithEntry(me, NPC_BARREL_TOSS_BUNNY, 45.0f))
            bunny->AddAura(SPELL_CARROT_DOOR, bunny);

        me->SetImmuneToPC(true);
        me->SetReactState(REACT_PASSIVE);
    }

    void Reset() override
    {
        _Reset();
        _carrotGuid.Clear();
    }

    void MoveInLineOfSight(Unit* who) override
    {
        // Only from the front of the keg, not from the corridor behind it
        if (!_introStarted && who->GetTypeId() == TYPEID_PLAYER && !who->ToPlayer()->IsGameMaster() && who->IsAlive()
            && me->IsWithinDist(who, 20.0f) && who->GetPositionX() > -705.0f)
            StartIntro();

        BossAI::MoveInLineOfSight(who);
    }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);
        Talk(SAY_AGGRO);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);
        events.ScheduleEvent(EVENT_SCREECH, 30s);
        events.ScheduleEvent(EVENT_FURLWIND, 10s, 16s);
        events.ScheduleEvent(EVENT_CARROT_BREATH, 15s, 30s);
    }

    void JustSummoned(Creature* summon) override
    {
        // The carrot only steers the breath, it must not be pulled into the fight
        if (summon->GetEntry() == NPC_TRACKING_CARROT)
        {
            summons.Summon(summon);
            _carrotGuid = summon->GetGUID();
            return;
        }

        BossAI::JustSummoned(summon);
    }

    void KilledUnit(Unit* victim) override
    {
        if (victim->GetTypeId() == TYPEID_PLAYER)
            Talk(SAY_SLAY);
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        BossAI::EnterEvadeMode(why);
    }

    void JustDied(Unit* killer) override
    {
        BossAI::JustDied(killer);
        Talk(SAY_DEATH);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);

        if (Creature* nibbler = instance->GetCreature(DATA_NIBBLER))
            if (nibbler->IsAIEnabled())
                nibbler->AI()->DoAction(ACTION_NIBBLER_RUN);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!_introDone)
        {
            _introEvents.Update(diff);
            if (_introEvents.ExecuteEvent() == EVENT_INTRO_ENGAGE)
            {
                _introDone = true;
                me->SetImmuneToPC(false);
                me->SetReactState(REACT_AGGRESSIVE);
                DoZoneInCombat();
            }
            return;
        }

        // Carrot Breath is channeled: keep the breath pointed at the carrot circling the room
        if (!_carrotGuid.IsEmpty())
        {
            Creature* carrot = ObjectAccessor::GetCreature(*me, _carrotGuid);
            if (carrot && me->HasAura(SPELL_CARROT_BREATH))
                me->SetFacingToObject(carrot, false);
            else if (!me->HasUnitState(UNIT_STATE_CASTING))
                _carrotGuid.Clear();
        }

        BossAI::UpdateAI(diff);
    }

    void ExecuteEvent(uint32 eventId) override
    {
        switch (eventId)
        {
            case EVENT_FURLWIND:
                if (IsBusy())
                {
                    events.Repeat(1s);
                    break;
                }
                DoCastSelf(SPELL_FURLWIND);
                Talk(SAY_FURLWIND);
                events.Repeat(40s, 50s);
                break;
            case EVENT_CARROT_BREATH:
                if (IsBusy())
                {
                    events.Repeat(1s);
                    break;
                }
                DoCastSelf(SPELL_SUMMON_CARROT_BREATH, true);
                DoCastSelf(SPELL_CARROT_BREATH);
                Talk(SAY_CARROT_BREATH);
                events.Repeat(25s, 27s);
                break;
            case EVENT_SCREECH:
                DoCastSelf(SPELL_HOPTALLUS_SCREECH, true);
                Talk(EMOTE_SCREECH);
                events.ScheduleEvent(EVENT_SUMMON_HOPLINGS, 2s);
                events.ScheduleEvent(EVENT_SUMMON_HOPPERS, 4s);
                events.Repeat(30s);
                break;
            case EVENT_SUMMON_HOPLINGS:
                for (uint8 i = 0; i < std::size(HoplingSpawnPos); ++i)
                    SummonVirmen(HoplingEntries[i], HoplingSpawnPos[i]);
                break;
            case EVENT_SUMMON_HOPPERS:
                for (Position const& pos : HopperSpawnPos)
                    SummonVirmen(HopperEntries[urand(0, uint32(std::size(HopperEntries)) - 1)], pos);
                break;
            default:
                break;
        }
    }

private:
    void StartIntro()
    {
        _introStarted = true;

        if (GameObject* keg = GetClosestGameObjectWithEntry(me, GO_SHAKING_KEG, 50.0f))
            keg->UseDoorOrButton();

        DoCastSelf(SPELL_HOPTALLUS_INTRO_SOUND, true);
        DoCastSelf(SPELL_COSMETIC_EARTHQUAKE, true);
        me->SetHomePosition(HoptallusHopPos);
        me->GetMotionMaster()->MoveJump(HoptallusHopPos, 10.0f, 10.0f, POINT_HOPTALLUS_JUMP);
        _introEvents.ScheduleEvent(EVENT_INTRO_ENGAGE, 8s);
    }

    bool IsBusy() const
    {
        return me->HasAura(SPELL_FURLWIND) || me->HasAura(SPELL_CARROT_BREATH);
    }

    // The virmen pour out of the keg: BossAI::JustSummoned sends them into the fight
    void SummonVirmen(uint32 entry, Position const& pos)
    {
        if (Creature* virmen = me->SummonCreature(entry, pos, TEMPSUMMON_CORPSE_TIMED_DESPAWN, 5s))
            virmen->AddAura(SPELL_HOPPER_ANIM_REPLACEMENT, virmen);
    }

    EventMap _introEvents;
    ObjectGuid _carrotGuid;
    bool _introStarted;
    bool _introDone;
};

// 59018 - Tracking Carrot
struct npc_sb_tracking_carrot : public ScriptedAI
{
    npc_sb_tracking_carrot(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(WorldObject* summoner) override
    {
        me->SetReactState(REACT_PASSIVE);

        // Sweeps around Hoptallus, who keeps breathing at it
        float const radius = std::max(me->GetExactDist2d(summoner), 5.0f);
        me->GetMotionMaster()->MoveCirclePath(summoner->GetPositionX(), summoner->GetPositionY(), summoner->GetPositionZ(), radius, urand(0, 1) != 0, 16);
        me->DespawnOrUnsummon(19s);
    }

    void UpdateAI(uint32 /*diff*/) override { }
};

// 59426, 59551 - Bopper
struct npc_sb_bopper : public ScriptedAI
{
    npc_sb_bopper(Creature* creature) : ScriptedAI(creature) { }

    void JustAppeared() override
    {
        DoCastSelf(SPELL_HAMMER_COSMETIC, true);
        DoCastSelf(SPELL_HOPPER_ANIM_REPLACEMENT, true);
    }

    // Drops its Big Ol' Hammer
    void JustDied(Unit* /*killer*/) override
    {
        me->RemoveAurasDueToSpell(SPELL_HAMMER_COSMETIC);
        DoCastSelf(SPELL_SUMMON_HAMMER, true);
    }
};

// 59539 - Big Ol' Hammer
struct npc_sb_big_ol_hammer : public ScriptedAI
{
    npc_sb_big_ol_hammer(Creature* creature) : ScriptedAI(creature), _taken(false) { }

    void JustAppeared() override
    {
        me->SetReactState(REACT_PASSIVE);
        DoCastSelf(SPELL_HAMMER_VISUAL, true);
    }

    // Picking the hammer up grants Smash!
    bool OnGossipHello(Player* player) override
    {
        CloseGossipMenuFor(player);
        if (_taken)
            return true;

        _taken = true;
        player->AddAura(SPELL_SMASH_AURA, player);
        me->DespawnOrUnsummon();
        return true;
    }

    void UpdateAI(uint32 /*diff*/) override { }

private:
    bool _taken;
};

// 65392 - Nibbler
struct npc_sb_nibbler : public ScriptedAI
{
    npc_sb_nibbler(Creature* creature) : ScriptedAI(creature), _nextPoint(0) { }

    void JustAppeared() override
    {
        me->SetReactState(REACT_PASSIVE);
        me->SetUninteractible(true);
        me->SetVisible(false);
    }

    void DoAction(int32 action) override
    {
        if (action != ACTION_NIBBLER_RUN || _nextPoint != 0)
            return;

        me->SetVisible(true);
        _events.ScheduleEvent(EVENT_NIBBLER_MOVE, 100ms);
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if ((type != POINT_MOTION_TYPE && type != EFFECT_MOTION_TYPE) || id != _nextPoint)
            return;

        if (id == NIBBLER_POINT_EAT_CARROT)
            if (Creature* bunny = GetClosestCreatureWithEntry(me, NPC_BARREL_TOSS_BUNNY, 10.0f))
                bunny->RemoveAurasDueToSpell(SPELL_CARROT_DOOR);

        ++_nextPoint;
        if (_nextPoint >= std::size(NibblerPath))
        {
            me->SetVisible(false);
            return;
        }

        _events.ScheduleEvent(EVENT_NIBBLER_MOVE, 100ms);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        if (_events.ExecuteEvent() != EVENT_NIBBLER_MOVE)
            return;

        if (_nextPoint == NIBBLER_POINT_JUMP + 1)
            me->GetMotionMaster()->MoveJump(NibblerPath[_nextPoint], 15.0f, 15.0f, _nextPoint);
        else
            me->GetMotionMaster()->MovePoint(_nextPoint, NibblerPath[_nextPoint]);
    }

private:
    EventMap _events;
    uint32 _nextPoint;
};

// 111666 - Smash!
class spell_hoptallus_smash : public SpellScript
{
    static bool IsVirmen(uint32 entry)
    {
        switch (entry)
        {
            case NPC_HOPLING_1:
            case NPC_HOPLING_2:
            case NPC_HOPLING_3:
            case NPC_HOPLING_4:
            case NPC_HOPLING_5:
            case NPC_HOPLING_STATIC:
            case NPC_EXPLOSIVE_HOPPER:
            case NPC_HOPPER:
            case NPC_BOPPER_SUMMONED:
            case NPC_BOPPER:
                return true;
            default:
                return false;
        }
    }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        // The hammer only smashes virmen
        targets.remove_if([](WorldObject* target) { return target->GetTypeId() != TYPEID_UNIT || !IsVirmen(target->GetEntry()); });
    }

    void HandleSmash(SpellEffIndex /*effIndex*/)
    {
        // Explosive Hoppers are only knocked away, every other virmen is squashed
        Unit* target = GetHitUnit();
        if (target->IsAlive() && target->GetEntry() != NPC_EXPLOSIVE_HOPPER)
            Unit::Kill(GetCaster(), target);
    }

    void HandleConsumeCharge(SpellEffIndex /*effIndex*/)
    {
        GetCaster()->RemoveAuraFromStack(SPELL_SMASH_AURA);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_hoptallus_smash::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_hoptallus_smash::FilterTargets, EFFECT_1, TARGET_UNIT_SRC_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_hoptallus_smash::HandleSmash, EFFECT_0, SPELL_EFFECT_KNOCK_BACK);
        OnEffectHit += SpellEffectFn(spell_hoptallus_smash::HandleConsumeCharge, EFFECT_2, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

void AddSC_boss_hoptallus()
{
    RegisterStormstoutBreweryCreatureAI(boss_hoptallus);
    RegisterStormstoutBreweryCreatureAI(npc_sb_tracking_carrot);
    RegisterStormstoutBreweryCreatureAI(npc_sb_bopper);
    RegisterStormstoutBreweryCreatureAI(npc_sb_big_ol_hammer);
    RegisterStormstoutBreweryCreatureAI(npc_sb_nibbler);
    RegisterSpellScript(spell_hoptallus_smash);
}
