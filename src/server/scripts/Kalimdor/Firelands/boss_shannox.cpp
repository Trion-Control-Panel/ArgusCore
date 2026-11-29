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
#include "firelands.h"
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

enum ShannoxSpells
{
    // Shannox
    SPELL_BERSERK                   = 26662,
    SPELL_ARCING_SLASH              = 99931,
    SPELL_HURL_SPEAR_SUMMON         = 99978,
    SPELL_HURL_SPEAR_DAMAGE         = 100002,
    SPELL_SPEAR_TARGET              = 99988,
    SPELL_SPEAR_VISUAL              = 100005,
    SPELL_FETCH_SPEAR               = 100026,
    SPELL_MAGMA_RUPTURE             = 99840,
    SPELL_MAGMA_RUPTURE_MISSILE     = 99841,
    SPELL_MAGMA_FLARE               = 100495,
    SPELL_FRENZY                    = 100522,
    SPELL_THROW_IMMOLATION_TRAP     = 99839,
    SPELL_IMMOLATION_TRAP           = 99838,
    SPELL_THROW_CRYSTAL_PRISON_TRAP = 99836,
    SPELL_CRYSTAL_PRISON_TRAP       = 99837,

    // Riplimb
    SPELL_LIMB_RIP                  = 99832,
    SPELL_DOGGED_DETERMINATION      = 101111,

    // Rageface
    SPELL_FACE_RAGE                 = 99945,
    SPELL_FACE_RAGE_JUMP_EFFECT     = 99947,
    SPELL_FACE_RAGE_SELF            = 100129,
    SPELL_RAGE                      = 100415,

    // Both dogs
    SPELL_SEPARATION_ANXIETY        = 99835,
    SPELL_FEEDING_FRENZY            = 100655,
    SPELL_FRENZIED_DEVOTION         = 100064,
    SPELL_WARY                      = 100167
};

enum ShannoxEvents
{
    EVENT_BERSERK               = 1,
    EVENT_ARCING_SLASH,
    EVENT_IMMOLATION_TRAP,
    EVENT_CRYSTAL_PRISON_TRAP,
    EVENT_HURL_SPEAR,
    EVENT_MAGMA_RUPTURE,
    EVENT_MAGMA_RUPTURE_SPIRAL,
    EVENT_LIMB_RIP,
    EVENT_FETCH_SPEAR,
    EVENT_SEPARATION_ANXIETY,
    EVENT_CHANGE_TARGET,
    EVENT_FACE_RAGE,
    EVENT_RESURRECT,
    EVENT_CHECK_COMBAT,
    EVENT_TRAP_ARM,
    EVENT_PRISON_CHECK,
    EVENT_PRISON_RELEASE_DOG
};

enum ShannoxCreatures
{
    NPC_SPEAR_OF_SHANNOX        = 53752,
    NPC_CRYSTAL_PRISON          = 53819
};

enum ShannoxMisc
{
    ACTION_HURL_SPEAR           = 1,
    ACTION_RESURRECT            = 2,
    POINT_SPEAR_OF_SHANNOX      = 3,
    DATA_TRAPPED_PLAYER         = 4,
    DATA_TRAPPED_DOG            = 5,
    DATA_BUCKET_LIST            = 6,

    // Bucket List: Shannox has to walk through these five areas before he dies
    AREA_BETHTILACS_LAIR        = 5764,
    AREA_PATH_OF_CORRUPTION     = 5821,
    AREA_SHATTERSTONE           = 5766,
    AREA_RIDGE_OF_ANCIENT_FLAME = 5791,
    AREA_FLAMEBREACH            = 5765
};

Position const ShannoxDogPos[2] =
{
    { -153.604f, 198.994f, 46.174f, 3.68f }, // Riplimb
    { -145.179f, 184.976f, 46.168f, 3.34f }  // Rageface
};

uint32 const BucketListAreas[5] = { AREA_BETHTILACS_LAIR, AREA_PATH_OF_CORRUPTION, AREA_SHATTERSTONE, AREA_RIDGE_OF_ANCIENT_FLAME, AREA_FLAMEBREACH };

// Shannox, Riplimb and Rageface pull each other into combat
static void ShannoxPullPack(Creature* self, InstanceScript* instance)
{
    if (!instance)
        return;

    for (uint32 data : { DATA_SHANNOX, DATA_RIPLIMB, DATA_RAGEFACE })
        if (Creature* member = instance->GetCreature(data))
            if (member != self && member->IsAlive() && !member->IsInCombat() && !member->IsInEvadeMode() && member->IsAIEnabled())
                member->AI()->DoZoneInCombat();
}

// The spear lands: a spiral of magma ruptures around it, 3 turns of 20 points
static void CastMagmaRuptureSpiral(Unit* caster, WorldObject* center)
{
    for (uint8 i = 0; i < 60; ++i)
    {
        Position pos = center->GetNearPosition(15.0f + i * 0.75f, float(M_PI) * i / 10.0f);
        pos.m_positionZ = caster->GetMap()->GetHeight(caster->GetPhaseShift(), pos.GetPositionX(), pos.GetPositionY(), pos.GetPositionZ(), true, MAX_HEIGHT);
        caster->CastSpell(pos, SPELL_MAGMA_RUPTURE_MISSILE, true);
    }
}

// 53691 - Shannox
struct boss_shannox : public firelands_bossAI
{
    boss_shannox(Creature* creature) : firelands_bossAI(creature, DATA_SHANNOX)
    {
        me->ApplySpellImmune(0, IMMUNITY_EFFECT, SPELL_EFFECT_KNOCK_BACK, true);
        me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_GRIP, true);
        me->setActive(true);
    }

    void Reset() override
    {
        _Reset();
        _visitedAreas = 0;
        _frenzy = false;
        _riplimbDead = false;

        // The dogs are not spawned by the world database, Shannox brings them along. A respawn after an evade must not double them.
        for (uint32 data : { DATA_RIPLIMB, DATA_RAGEFACE })
            if (Creature* dog = instance->GetCreature(data))
                dog->DespawnOrUnsummon();
        me->SummonCreature(NPC_RIPLIMB, ShannoxDogPos[0]);
        me->SummonCreature(NPC_RAGEFACE, ShannoxDogPos[1]);
    }

    void JustEngagedWith(Unit* who) override
    {
        firelands_bossAI::JustEngagedWith(who);
        ShannoxPullPack(me, instance);

        _visitedAreas = 0;
        _frenzy = false;
        _riplimbDead = false;

        events.ScheduleEvent(EVENT_BERSERK, 10min);
        events.ScheduleEvent(EVENT_HURL_SPEAR, 15s);
        events.ScheduleEvent(EVENT_SEPARATION_ANXIETY, 2s);
        events.ScheduleEvent(EVENT_IMMOLATION_TRAP, 10s, 20s);
        events.ScheduleEvent(EVENT_CRYSTAL_PRISON_TRAP, 10s, 25500ms);
        events.ScheduleEvent(EVENT_ARCING_SLASH, 10s, 12s);
        events.ScheduleEvent(EVENT_CHECK_COMBAT, 5s);
    }

    void DamageTaken(Unit* attacker, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        // His own magma ruptures must not hurt him
        if (attacker == me)
            damage = 0;
    }

    uint32 GetData(uint32 type) const override
    {
        if (type == DATA_BUCKET_LIST)
            return _visitedAreas == (1 << 5) - 1 ? 1 : 0;
        return 0;
    }

    void DoAction(int32 action) override
    {
        if (action != ACTION_RESURRECT)
            return;

        // Heroic: Riplimb got back up, the spear goes back to him
        _riplimbDead = false;
        events.CancelEvent(EVENT_MAGMA_RUPTURE);
        events.ScheduleEvent(EVENT_HURL_SPEAR, 5s, 10s);
    }

    void SummonedCreatureDies(Creature* summon, Unit* /*killer*/) override
    {
        switch (summon->GetEntry())
        {
            case NPC_RIPLIMB:
                _riplimbDead = true;
                if (!IsHeroic())
                    DoCastSelf(SPELL_FRENZY, true);
                // Nobody left to fetch the spear: he uses it himself
                events.CancelEvent(EVENT_HURL_SPEAR);
                events.ScheduleEvent(EVENT_MAGMA_RUPTURE, 5s, 15s);
                break;
            case NPC_RAGEFACE:
                if (!IsHeroic())
                    DoCastSelf(SPELL_FRENZY, true);
                break;
            default:
                break;
        }
    }

    void JustSummoned(Creature* summon) override
    {
        firelands_bossAI::JustSummoned(summon);
        if (summon->GetEntry() == NPC_SPEAR_OF_SHANNOX)
            DoCast(summon, SPELL_HURL_SPEAR_DAMAGE);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        uint32 areaId = me->GetAreaId();
        for (uint8 i = 0; i < 5; ++i)
            if (areaId == BucketListAreas[i])
                _visitedAreas |= 1 << i;

        events.Update(diff);

        if (!IsHeroic() && !_frenzy && me->HealthBelowPct(30))
        {
            _frenzy = true;
            for (uint32 data : { DATA_RIPLIMB, DATA_RAGEFACE })
                if (Creature* dog = instance->GetCreature(data))
                    if (dog->IsAlive())
                        dog->CastSpell(dog, SPELL_FRENZIED_DEVOTION, true);
        }

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_CHECK_COMBAT:
                    // The reference fell through into the anxiety check here and scheduled it twice
                    ShannoxPullPack(me, instance);
                    events.Repeat(5s);
                    break;
                case EVENT_SEPARATION_ANXIETY:
                    if (!me->HasAura(SPELL_SEPARATION_ANXIETY))
                    {
                        for (uint32 data : { DATA_RIPLIMB, DATA_RAGEFACE })
                        {
                            Creature* dog = instance->GetCreature(data);
                            if (dog && dog->IsAlive() && !me->IsWithinDist(dog, 80.0f))
                            {
                                DoCastSelf(SPELL_SEPARATION_ANXIETY, true);
                                break;
                            }
                        }
                    }
                    events.Repeat(2s);
                    break;
                case EVENT_BERSERK:
                    DoCastSelf(SPELL_BERSERK);
                    break;
                case EVENT_ARCING_SLASH:
                    DoCastVictim(SPELL_ARCING_SLASH);
                    events.Repeat(18s, 22s);
                    break;
                case EVENT_HURL_SPEAR:
                    if (!_riplimbDead)
                        if (Creature* riplimb = instance->GetCreature(DATA_RIPLIMB))
                            DoCast(riplimb, SPELL_HURL_SPEAR_SUMMON, true);
                    events.Repeat(42s);
                    break;
                case EVENT_IMMOLATION_TRAP:
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true))
                        DoCast(target, SPELL_THROW_IMMOLATION_TRAP);
                    events.Repeat(23s, 30s);
                    break;
                case EVENT_CRYSTAL_PRISON_TRAP:
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 1, 0.0f, true))
                        DoCast(target, SPELL_THROW_CRYSTAL_PRISON_TRAP);
                    events.Repeat(25500ms);
                    break;
                case EVENT_MAGMA_RUPTURE:
                    DoCastSelf(SPELL_MAGMA_RUPTURE);
                    events.ScheduleEvent(EVENT_MAGMA_RUPTURE_SPIRAL, 1500ms);
                    events.Repeat(20s);
                    break;
                case EVENT_MAGMA_RUPTURE_SPIRAL:
                    CastMagmaRuptureSpiral(me, me);
                    break;
                default:
                    break;
            }
        }
    }

private:
    uint8 _visitedAreas = 0;
    bool _frenzy = false;
    bool _riplimbDead = false;
};

struct npc_shannox_dogAI : public ScriptedAI
{
    npc_shannox_dogAI(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript())
    {
        me->ApplySpellImmune(0, IMMUNITY_EFFECT, SPELL_EFFECT_KNOCK_BACK, true);
        me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_GRIP, true);
        me->ApplySpellImmune(0, IMMUNITY_STATE, SPELL_AURA_MOD_TAUNT, true);
        me->ApplySpellImmune(0, IMMUNITY_EFFECT, SPELL_EFFECT_ATTACK_ME, true);
        me->setActive(true);
        me->SetSpeedRate(MOVE_RUN, 1.1f);
    }

    void Reset() override
    {
        _events.Reset();
        if (IsHeroic())
            DoCastSelf(SPELL_FEEDING_FRENZY, true);
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        ShannoxPullPack(me, _instance);
        _events.ScheduleEvent(EVENT_SEPARATION_ANXIETY, 3s);
        _events.ScheduleEvent(EVENT_CHECK_COMBAT, 5s);
    }

    // Shared dog events; returns false for events the dog handles itself
    bool ExecuteSharedEvent(uint32 eventId)
    {
        switch (eventId)
        {
            case EVENT_CHECK_COMBAT:
                ShannoxPullPack(me, _instance);
                _events.Repeat(5s);
                return true;
            case EVENT_SEPARATION_ANXIETY:
                if (!me->HasAura(SPELL_SEPARATION_ANXIETY))
                {
                    Creature* shannox = _instance ? _instance->GetCreature(DATA_SHANNOX) : nullptr;
                    if (!shannox || !me->IsWithinDist(shannox, 80.0f))
                        DoCastSelf(SPELL_SEPARATION_ANXIETY, true);
                }
                _events.Repeat(2s);
                return true;
            default:
                return false;
        }
    }

protected:
    InstanceScript* _instance;
    EventMap _events;
};

// 53694 - Riplimb
struct npc_shannox_riplimb : public npc_shannox_dogAI
{
    npc_shannox_riplimb(Creature* creature) : npc_shannox_dogAI(creature) { }

    void Reset() override
    {
        npc_shannox_dogAI::Reset();
        _fetching = false;
        _fakeDead = false;
    }

    void JustEngagedWith(Unit* who) override
    {
        npc_shannox_dogAI::JustEngagedWith(who);
        _events.ScheduleEvent(EVENT_LIMB_RIP, 6s);
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        // Heroic: Riplimb cannot die while Shannox lives, he gets back up after 30 seconds
        if (!IsHeroic() || damage < me->GetHealth())
            return;

        damage = 0;
        if (_fakeDead)
            return;

        _fakeDead = true;
        _fetching = false;
        _events.Reset();
        me->SetReactState(REACT_PASSIVE);
        me->AttackStop();
        me->GetMotionMaster()->Clear();
        me->RemoveAllAuras();
        me->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
        me->SetUninteractible(true);
        me->SetStandState(UNIT_STAND_STATE_DEAD);
        _events.ScheduleEvent(EVENT_RESURRECT, 30s);
    }

    void DoAction(int32 action) override
    {
        if (action != ACTION_HURL_SPEAR)
            return;

        // Runs to the spear, ignoring everything else
        _events.CancelEvent(EVENT_LIMB_RIP);
        me->SetReactState(REACT_PASSIVE);
        me->AttackStop();
        me->RemoveMovementImpairingAuras(true);
        DoCastSelf(SPELL_DOGGED_DETERMINATION, true);
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type != POINT_MOTION_TYPE || id != POINT_SPEAR_OF_SHANNOX)
            return;

        if (Creature* spear = me->FindNearestCreature(NPC_SPEAR_OF_SHANNOX, 300.0f))
            spear->DespawnOrUnsummon();
        DoCastSelf(SPELL_FETCH_SPEAR, true);
        _events.ScheduleEvent(EVENT_FETCH_SPEAR, 500ms);
    }

    bool IsFakeDead() const { return _fakeDead; }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        if (_fetching)
        {
            Creature* shannox = _instance ? _instance->GetCreature(DATA_SHANNOX) : nullptr;
            if (!shannox || me->IsWithinDist(shannox, 2.0f))
                ReturnToFight(false);
            return;
        }

        if (!_fakeDead && !UpdateVictim())
            return;

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = _events.ExecuteEvent())
        {
            if (ExecuteSharedEvent(eventId))
                continue;

            switch (eventId)
            {
                case EVENT_FETCH_SPEAR:
                    if (Creature* shannox = _instance ? _instance->GetCreature(DATA_SHANNOX) : nullptr)
                    {
                        _fetching = true;
                        me->GetMotionMaster()->Clear();
                        me->GetMotionMaster()->MoveFollow(shannox, 0.0f, 0.0f);
                    }
                    break;
                case EVENT_LIMB_RIP:
                    DoCastVictim(SPELL_LIMB_RIP);
                    _events.Repeat(20s, 22s);
                    break;
                case EVENT_RESURRECT:
                    _fakeDead = false;
                    me->RemoveUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
                    me->SetUninteractible(false);
                    me->SetStandState(UNIT_STAND_STATE_STAND);
                    me->SetFullHealth();
                    if (IsHeroic())
                        DoCastSelf(SPELL_FEEDING_FRENZY, true);
                    ReturnToFight(true);
                    if (Creature* shannox = _instance ? _instance->GetCreature(DATA_SHANNOX) : nullptr)
                        if (shannox->IsAIEnabled())
                            shannox->AI()->DoAction(ACTION_RESURRECT);
                    break;
                default:
                    break;
            }
        }
    }

private:
    // After a resurrection every event was reset; after a fetch the shared events are still pending
    void ReturnToFight(bool rescheduleShared)
    {
        _fetching = false;
        me->RemoveAurasDueToSpell(SPELL_DOGGED_DETERMINATION);
        me->RemoveAurasDueToSpell(SPELL_FETCH_SPEAR);
        me->GetMotionMaster()->Clear();
        me->SetReactState(REACT_AGGRESSIVE);
        _events.ScheduleEvent(EVENT_LIMB_RIP, 5s);
        if (rescheduleShared)
        {
            _events.ScheduleEvent(EVENT_SEPARATION_ANXIETY, 3s);
            _events.ScheduleEvent(EVENT_CHECK_COMBAT, 5s);
        }

        Unit* target = me->GetVictim();
        if (!target)
            target = SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true);
        if (target)
            AttackStart(target);
    }

    bool _fetching = false;
    bool _fakeDead = false;
};

// 53695 - Rageface
struct npc_shannox_rageface : public npc_shannox_dogAI
{
    npc_shannox_rageface(Creature* creature) : npc_shannox_dogAI(creature) { }

    void JustEngagedWith(Unit* who) override
    {
        npc_shannox_dogAI::JustEngagedWith(who);
        _events.ScheduleEvent(EVENT_FACE_RAGE, 7s);
        _events.ScheduleEvent(EVENT_CHANGE_TARGET, 5s);
    }

    void DamageTaken(Unit* attacker, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        if (!attacker || !attacker->IsPlayer())
            return;

        // A single hit above the threshold breaks Face Rage, Rageface then goes after that player
        AuraEffect const* aurEff = me->GetAuraEffect(SPELL_FACE_RAGE_SELF, EFFECT_1);
        if (!aurEff || int32(damage) < aurEff->GetAmount())
            return;

        me->InterruptSpell(CURRENT_CHANNELED_SPELL, false);
        me->RemoveAurasDueToSpell(SPELL_FACE_RAGE_SELF);
        ResetThreatList();
        DoCast(attacker, SPELL_RAGE, true);
        AddThreat(attacker, 10000000.0f);
        AttackStart(attacker);
        _events.RescheduleEvent(EVENT_FACE_RAGE, 27s);
    }

    void MovementInform(uint32 /*type*/, uint32 id) override
    {
        if (id == EVENT_JUMP)
            if (Unit* target = me->GetVictim())
                DoCast(target, SPELL_FACE_RAGE_JUMP_EFFECT, true);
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
            if (ExecuteSharedEvent(eventId))
                continue;

            switch (eventId)
            {
                case EVENT_FACE_RAGE:
                    DoCastVictim(SPELL_FACE_RAGE);
                    break;
                case EVENT_CHANGE_TARGET:
                {
                    // Rageface keeps jumping between raid members unless he is mauling someone
                    Unit* victim = me->GetVictim();
                    if (!(victim && victim->HasAura(SPELL_RAGE)) && !me->HasAura(SPELL_FACE_RAGE_SELF))
                    {
                        if (Unit* target = SelectTarget(SelectTargetMethod::Random, 1, 0.0f, true))
                        {
                            ResetThreatList();
                            AddThreat(target, 10000000.0f);
                            AttackStart(target);
                        }
                    }
                    _events.Repeat(7s);
                    break;
                }
                default:
                    break;
            }
        }
    }
};

// 53752 - Spear of Shannox
struct npc_shannox_spear_of_shannox : public ScriptedAI
{
    npc_shannox_spear_of_shannox(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript())
    {
        me->SetReactState(REACT_PASSIVE);
    }

    void Reset() override
    {
        DoCastSelf(SPELL_SPEAR_TARGET, true);
    }

    void SpellHit(WorldObject* /*caster*/, SpellInfo const* spellInfo) override
    {
        if (spellInfo->Id != SPELL_HURL_SPEAR_DAMAGE || !_instance)
            return;

        // Legendary staff questline: the spear charges a nearby Dull Emberstone Focus
        std::list<Creature*> foci;
        me->GetCreatureListWithEntryInGrid(foci, NPC_DULL_EMBERSTONE_FOCUS, 50.0f);
        for (Creature* focus : foci)
        {
            focus->RemoveUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
            focus->SetUninteractible(false);
            focus->SetNpcFlag(UNIT_NPC_FLAG_GOSSIP);
            focus->CastSpell(focus, SPELL_TRANSFORM_CHARGED_EMBERSTONE_FOCUS, true);
        }

        me->RemoveAurasDueToSpell(SPELL_SPEAR_TARGET);
        DoCastSelf(SPELL_MAGMA_FLARE, true);
        DoCastSelf(SPELL_SPEAR_VISUAL, true);

        if (Creature* shannox = _instance->GetCreature(DATA_SHANNOX))
            CastMagmaRuptureSpiral(shannox, me);

        if (Creature* riplimb = _instance->GetCreature(DATA_RIPLIMB))
        {
            npc_shannox_riplimb* riplimbAI = CAST_AI(npc_shannox_riplimb, riplimb->AI());
            if (!riplimb->IsAlive() || !riplimbAI || riplimbAI->IsFakeDead())
            {
                me->DespawnOrUnsummon(5s);
                return;
            }

            riplimbAI->DoAction(ACTION_HURL_SPEAR);
            riplimb->GetMotionMaster()->MovePoint(POINT_SPEAR_OF_SHANNOX, me->GetPosition());
        }
    }

    void UpdateAI(uint32 /*diff*/) override { }

private:
    InstanceScript* _instance;
};

// Immolation Trap and Crystal Prison Trap: armed after 3 seconds, go off on the first player or dog that is not wary
struct npc_shannox_trapAI : public ScriptedAI
{
    npc_shannox_trapAI(Creature* creature, uint32 effectSpellId, Milliseconds despawnDelay) : ScriptedAI(creature),
        _effectSpellId(effectSpellId), _despawnDelay(despawnDelay)
    {
        me->SetReactState(REACT_PASSIVE);
    }

    void Reset() override
    {
        _armed = false;
        _triggered = false;
        _events.Reset();
        _events.ScheduleEvent(EVENT_TRAP_ARM, 3s);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);
        if (_events.ExecuteEvent() == EVENT_TRAP_ARM)
            _armed = true;

        if (!_armed || _triggered)
            return;

        Unit* victim = me->SelectNearestPlayer(1.0f);
        if (!victim)
        {
            for (uint32 entry : { NPC_RIPLIMB, NPC_RAGEFACE })
            {
                Creature* dog = me->FindNearestCreature(entry, 1.0f);
                if (dog && !dog->HasAura(SPELL_WARY))
                {
                    victim = dog;
                    break;
                }
            }
        }

        if (!victim)
            return;

        _triggered = true;
        victim->CastSpell(victim, _effectSpellId, true);
        me->DespawnOrUnsummon(_despawnDelay);
    }

private:
    uint32 _effectSpellId;
    Milliseconds _despawnDelay;
    EventMap _events;
    bool _armed = false;
    bool _triggered = false;
};

// 53724 - Immolation Trap
struct npc_shannox_immolation_trap : public npc_shannox_trapAI
{
    npc_shannox_immolation_trap(Creature* creature) : npc_shannox_trapAI(creature, SPELL_IMMOLATION_TRAP, 1s) { }
};

// 53713 - Crystal Prison Trap
struct npc_shannox_crystal_prison_trap : public npc_shannox_trapAI
{
    npc_shannox_crystal_prison_trap(Creature* creature) : npc_shannox_trapAI(creature, SPELL_CRYSTAL_PRISON_TRAP, 500ms) { }
};

// 53819 - Crystal Prison
struct npc_shannox_crystal_prison : public ScriptedAI
{
    npc_shannox_crystal_prison(Creature* creature) : ScriptedAI(creature)
    {
        me->SetReactState(REACT_PASSIVE);
    }

    void SetGUID(ObjectGuid const& guid, int32 type) override
    {
        _trappedGUID = guid;
        _trappedDog = type == DATA_TRAPPED_DOG;
        _events.ScheduleEvent(EVENT_PRISON_CHECK, 1s);
        if (_trappedDog)
            _events.ScheduleEvent(EVENT_PRISON_RELEASE_DOG, 10s);
    }

    void JustDied(Unit* /*killer*/) override
    {
        // Legendary staff questline: a shattered prison that held a player leaves an Emberstone Fragment
        if (!_trappedDog)
            DoCastSelf(SPELL_CREATE_EMBERSTONE_FRAGMENT, true);
        Release();
    }

    void UpdateAI(uint32 diff) override
    {
        if (_trappedGUID.IsEmpty())
            return;

        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_PRISON_CHECK:
                {
                    Unit* unit = ObjectAccessor::GetUnit(*me, _trappedGUID);
                    if (!unit || !unit->IsAlive() || !unit->HasAura(SPELL_CRYSTAL_PRISON_TRAP))
                    {
                        Release();
                        return;
                    }
                    _events.Repeat(1s);
                    break;
                }
                case EVENT_PRISON_RELEASE_DOG:
                    Release();
                    return;
                default:
                    break;
            }
        }
    }

private:
    // The reference called JustDied(me) on itself, which also handed out a fragment for every expired prison
    void Release()
    {
        _events.Reset();
        if (Unit* unit = ObjectAccessor::GetUnit(*me, _trappedGUID))
            unit->RemoveAurasDueToSpell(SPELL_CRYSTAL_PRISON_TRAP);
        _trappedGUID.Clear();
        me->DespawnOrUnsummon(800ms);
    }

    ObjectGuid _trappedGUID;
    bool _trappedDog = false;
    EventMap _events;
};

// 101111 - Dogged Determination
class spell_shannox_riplimb_dogged_determination : public AuraScript
{
    void PeriodicTick(AuraEffect const* /*aurEff*/)
    {
        // Speeds up while he runs to the spear
        if (AuraEffect* speed = GetAura()->GetEffect(EFFECT_0))
            if (speed->GetAmount() < 100)
                speed->ChangeAmount(speed->GetAmount() + 5);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_shannox_riplimb_dogged_determination::PeriodicTick, EFFECT_1, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 99837 - Crystal Prison Trap Effect
class spell_shannox_crystal_prison_trap : public AuraScript
{
    void OnApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;

        Unit* target = GetTarget();
        if (Creature* prison = caster->SummonCreature(NPC_CRYSTAL_PRISON, target->GetPosition()))
            if (prison->IsAIEnabled())
                prison->AI()->SetGUID(target->GetGUID(), target->IsPlayer() ? DATA_TRAPPED_PLAYER : DATA_TRAPPED_DOG);
    }

    void OnRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        Unit* target = GetTarget();
        if (target->GetEntry() == NPC_RIPLIMB || target->GetEntry() == NPC_RAGEFACE)
            target->CastSpell(target, SPELL_WARY, true);
    }

    void Register() override
    {
        OnEffectApply += AuraEffectApplyFn(spell_shannox_crystal_prison_trap::OnApply, EFFECT_0, SPELL_AURA_MOD_STUN, AURA_EFFECT_HANDLE_REAL);
        OnEffectRemove += AuraEffectRemoveFn(spell_shannox_crystal_prison_trap::OnRemove, EFFECT_0, SPELL_AURA_MOD_STUN, AURA_EFFECT_HANDLE_REAL);
    }
};

// 99838 - Immolation Trap
class spell_shannox_immolation_trap : public SpellScript
{
    void HandleScript(SpellEffIndex /*effIndex*/)
    {
        Unit* target = GetHitUnit();
        if (target->GetEntry() == NPC_RIPLIMB || target->GetEntry() == NPC_RAGEFACE)
            target->CastSpell(target, SPELL_WARY, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_shannox_immolation_trap::HandleScript, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

class achievement_bucket_list : public AchievementCriteriaScript
{
    public:
        achievement_bucket_list() : AchievementCriteriaScript("achievement_bucket_list") { }

        bool OnCheck(Player* /*source*/, Unit* target) override
        {
            return target && target->GetEntry() == NPC_SHANNOX && target->IsAIEnabled() && target->GetAI()->GetData(DATA_BUCKET_LIST) == 1;
        }
};

void AddSC_boss_shannox()
{
    RegisterFirelandsAI(boss_shannox);
    RegisterFirelandsAI(npc_shannox_riplimb);
    RegisterFirelandsAI(npc_shannox_rageface);
    RegisterFirelandsAI(npc_shannox_spear_of_shannox);
    RegisterFirelandsAI(npc_shannox_immolation_trap);
    RegisterFirelandsAI(npc_shannox_crystal_prison_trap);
    RegisterFirelandsAI(npc_shannox_crystal_prison);
    RegisterSpellScript(spell_shannox_riplimb_dogged_determination);
    RegisterSpellScript(spell_shannox_crystal_prison_trap);
    RegisterSpellScript(spell_shannox_immolation_trap);
    new achievement_bucket_list();
}
