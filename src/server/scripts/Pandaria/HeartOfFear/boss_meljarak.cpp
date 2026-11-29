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
 * Wind Lord Mel'jarak fights together with three groups of three adds (Kor'thik Elite Blademasters, Sra'thik Amber-Trappers,
 * Zar'thik Battle-Menders). The three adds of a group share one health pool and die together. When a whole group dies,
 * Mel'jarak gains Recklessness; on Heroic the group comes back 45 seconds later. Players can take an Impaling Spear from the
 * Kri'thik Weapon Racks to crowd-control adds, but Watchful Eye limits how many may be controlled at once: above the limit
 * Mel'jarak casts Cowards! and dispels every crowd control from his warriors.
 */

#include "ScriptMgr.h"
#include "GameObject.h"
#include "GameObjectAI.h"
#include "InstanceScript.h"
#include "Map.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "SpellInfo.h"
#include "SpellScript.h"
#include "TemporarySummon.h"
#include "heart_of_fear.h"

enum MeljarakTexts
{
    SAY_INTRO                   = 0,
    SAY_AGGRO                   = 1,
    SAY_SLAY                    = 2,
    SAY_DEATH                   = 3,
    SAY_WHIRLING_BLADES         = 4,
    SAY_RAIN_OF_BLADES          = 5,
    SAY_COWARDS                 = 6,
    SAY_ADD_GROUP_DIES          = 7
};

enum MeljarakSpells
{
    // Boss
    SPELL_WHIRLING_BLADE        = 121896,   // Periodic 121898, disarm, triggers 121897 / 122083 at the thrown blade
    SPELL_WB_SWORD              = 121897,   // Flying sword (missile, dummy on arrival)
    SPELL_WB_LIGHT              = 122083,   // Light around the flying sword
    SPELL_RAIN_OF_BLADES        = 122406,
    SPELL_WIND_BOMB             = 131813,   // Force cast 131814 (summon Wind Bomb 67053) on one random enemy
    SPELL_WATCHFUL_EYE_1        = 125933,   // 9 adds alive: amount = adds that may be controlled (4, 3 on Heroic)
    SPELL_WATCHFUL_EYE_2        = 125935,   // 6 adds alive: 2 may be controlled
    SPELL_WATCHFUL_EYE_3        = 125936,   // 3 adds alive: none may be controlled
    SPELL_COWARDS               = 122399,   // Dispels crowd control from the adds
    SPELL_RECKLESSNESS_N        = 122354,   // Normal: stacks, permanent
    SPELL_RECKLESSNESS_H        = 125873,   // Heroic: 30 sec
    SPELL_BERSERK_MELJARAK      = 120207,
    SPELL_MELJARAK_BONUS        = 132197,

    // Weapon rack / wings
    SPELL_IMPALING_SPEAR        = 122220,
    SPELL_BROWN_MANTID_WINGS    = 140633,
    SPELL_RED_MANTID_WINGS      = 138392,
    SPELL_BLUE_MANTID_WINGS     = 138393,

    // Wind Bomb
    SPELL_WIND_BOMB_THR_DMG     = 131830,   // Damage around the landing point
    SPELL_WIND_BOMB_ARM         = 131835,   // Armed visual
    SPELL_WIND_BOMB_EXPLODE     = 131842,

    // Kor'thik Elite Blademaster
    SPELL_KORTHIK_STRIKE        = 123962,

    // Sra'thik Amber-Trapper
    SPELL_AMBER_PRISON          = 121876,   // Force cast 121881 on one enemy
    SPELL_AMBER_PRISON_AURA     = 121885,   // Stun + root
    SPELL_AMBER_PRISON_WARN     = 121881,   // Triggers 121874 after 3 sec, which force casts 121885
    SPELL_AMBER_PRISON_SUMM     = 129078,   // Summons Amber Prison 62531
    SPELL_RESIDUE               = 122055,
    SPELL_CORROSIVE_RESIN       = 122064,
    SPELL_CORR_RESIN_POOL_S     = 122123,   // Summons Corrosive Resin Pool 67046
    SPELL_CORR_RESIN_POOL_A     = 129005,   // Pool damage aura (122125 every second)

    // Zar'thik Battle-Mender
    SPELL_MENDING               = 122193,   // Triggers 122147
    SPELL_QUICKENING            = 122149
};

enum MeljarakEvents
{
    // Boss
    EVENT_WHIRLING_BLADE        = 1,
    EVENT_RAIN_OF_BLADES,
    EVENT_WIND_BOMB,
    EVENT_KORTHIK_STRIKE,
    EVENT_BERSERK_MELJARAK,
    EVENT_SUMMON_KORTHIK,
    EVENT_SUMMON_SRATHIK,
    EVENT_SUMMON_ZARTHIK,

    // Adds
    EVENT_AMBER_PRISON,
    EVENT_CORROSIVE_RESIN,
    EVENT_MENDING,
    EVENT_QUICKENING,

    // Wind Bomb / Amber Prison
    EVENT_WIND_BOMB_ARM,
    EVENT_CHECK_PRISONER
};

enum MeljarakCreatures
{
    NPC_KORTHIK_ELITE_BLADEMASTER   = 62402,
    NPC_SRATHIK_AMBER_TRAPPER       = 62405,
    NPC_ZARTHIK_BATTLE_MENDER       = 62408,
    NPC_WIND_BOMB                   = 67053,
    NPC_AMBER_PRISON                = 62531,
    NPC_WHIRLING_BLADE              = 63930,
    NPC_CORROSIVE_RESIN_POOL        = 67046
};

enum MeljarakMisc
{
    ACTION_CHECK_CONTROLLED_ADDS    = 1,
    ACTION_WHIRLING_BLADE_RETURN    = 2,

    GUID_WHIRLING_BLADE             = 1,

    DISPLAYID_WIND_BOMB             = 45684
};

// Mechanics removed by Cowards! (122399): disoriented, fear, sleep, freeze, knockout, polymorph, sapped
constexpr uint32 MELJARAK_CROWD_CONTROL_MASK = (1 << MECHANIC_DISORIENTED) | (1 << MECHANIC_FEAR) | (1 << MECHANIC_SLEEP) |
    (1 << MECHANIC_FREEZE) | (1 << MECHANIC_KNOCKOUT) | (1 << MECHANIC_POLYMORPH) | (1 << MECHANIC_SAPPED);

constexpr uint32 SwarmEntries[3] = { NPC_KORTHIK_ELITE_BLADEMASTER, NPC_SRATHIK_AMBER_TRAPPER, NPC_ZARTHIK_BATTLE_MENDER };

// Encounter leftovers that are summoned by players (wind bombs, prisons, resin pools) and so are not in the boss summon list
constexpr uint32 LeftoverEntries[4] = { NPC_AMBER_PRISON, NPC_WIND_BOMB, NPC_WHIRLING_BLADE, NPC_CORROSIVE_RESIN_POOL };

Position const PosKorthikEliteMaster[3] =
{
    { -2084.55f, 483.10f, 503.57f, 3.141593f },
    { -2089.31f, 475.97f, 503.57f, 3.141593f },
    { -2084.55f, 467.61f, 503.57f, 3.141593f }
};

Position const PosSrathikAmberTrapper[3] =
{
    { -2077.00f, 490.33f, 503.57f, 3.141593f },
    { -2083.78f, 495.89f, 503.57f, 3.141593f },
    { -2079.33f, 502.90f, 503.57f, 3.141593f }
};

Position const PosZarthikBattleMender[3] =
{
    { -2077.00f, 461.88f, 503.57f, 3.141593f },
    { -2083.78f, 456.09f, 503.57f, 3.141593f },
    { -2079.33f, 449.28f, 503.57f, 3.141593f }
};

static bool IsSwarmEntry(uint32 entry)
{
    return entry == NPC_KORTHIK_ELITE_BLADEMASTER || entry == NPC_SRATHIK_AMBER_TRAPPER || entry == NPC_ZARTHIK_BATTLE_MENDER;
}

// 62397 - Wind Lord Mel'jarak
struct boss_wind_lord_meljarak : public BossAI
{
    boss_wind_lord_meljarak(Creature* creature) : BossAI(creature, DATA_MELJARAK), _introDone(false), _windBombScheduled(false) { }

    void Reset() override
    {
        _Reset();
        _windBombScheduled = false;
        _whirlingBladeGUID.Clear();
    }

    void JustAppeared() override
    {
        BossAI::JustAppeared();
        PrepareEncounter();
    }

    void JustReachedHome() override
    {
        _JustReachedHome();
        PrepareEncounter();
    }

    void MoveInLineOfSight(Unit* who) override
    {
        if (!_introDone && who->IsPlayer() && me->IsWithinDistInMap(who, 40.0f))
        {
            _introDone = true;
            Talk(SAY_INTRO);
        }

        BossAI::MoveInLineOfSight(who);
    }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);

        // Sequence break: _JustEngagedWith already made us evade
        if (!me->IsEngaged())
            return;

        Talk(SAY_AGGRO);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);

        // The whole swarm joins the fight with the boss
        summons.DoZoneInCombat();

        events.ScheduleEvent(EVENT_WHIRLING_BLADE, 36s);
        events.ScheduleEvent(EVENT_RAIN_OF_BLADES, 60s);
        events.ScheduleEvent(EVENT_KORTHIK_STRIKE, 19s);
        events.ScheduleEvent(EVENT_BERSERK_MELJARAK, 8min);
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        CleanupEncounter();

        // Weapon racks become usable again
        std::list<GameObject*> racks;
        me->GetGameObjectListWithEntryInGrid(racks, GOB_WEAPON_RACK, 150.0f);
        for (GameObject* rack : racks)
            rack->RemoveFlag(GO_FLAG_NOT_SELECTABLE);

        BossAI::EnterEvadeMode(why);
    }

    void JustDied(Unit* /*killer*/) override
    {
        _JustDied();
        Talk(SAY_DEATH);
        CleanupEncounter();

        me->GetMap()->DoOnPlayers([this](Player* player)
        {
            me->CastSpell(player, SPELL_MELJARAK_BONUS, true);
        });
    }

    void KilledUnit(Unit* victim) override
    {
        if (victim->IsPlayer())
            Talk(SAY_SLAY);
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        if (_windBombScheduled || !me->IsEngaged() || !me->HealthBelowPctDamaged(76, damage))
            return;

        _windBombScheduled = true;
        events.ScheduleEvent(EVENT_WIND_BOMB, 6s);
    }

    void JustSummoned(Creature* summon) override
    {
        BossAI::JustSummoned(summon);
        summon->setActive(true);

        if (summon->GetEntry() == NPC_WHIRLING_BLADE)
            _whirlingBladeGUID = summon->GetGUID();
    }

    void SummonedCreatureDies(Creature* summon, Unit* /*killer*/) override
    {
        uint32 const entry = summon->GetEntry();
        if (!IsSwarmEntry(entry) || !me->IsEngaged())
            return;

        // The three adds of a group die together: act once, on the last one
        if (CountLivingAdds(entry, summon))
            return;

        Talk(SAY_ADD_GROUP_DIES);

        if (IsHeroic())
        {
            me->AddAura(SPELL_RECKLESSNESS_H, me);

            switch (entry)
            {
                case NPC_KORTHIK_ELITE_BLADEMASTER:
                    events.ScheduleEvent(EVENT_SUMMON_KORTHIK, 45s);
                    break;
                case NPC_SRATHIK_AMBER_TRAPPER:
                    events.ScheduleEvent(EVENT_SUMMON_SRATHIK, 45s);
                    break;
                case NPC_ZARTHIK_BATTLE_MENDER:
                    events.ScheduleEvent(EVENT_SUMMON_ZARTHIK, 45s);
                    break;
                default:
                    break;
            }
            return;
        }

        // Normal: Recklessness stacks and Watchful Eye tightens with the number of adds left
        me->AddAura(SPELL_RECKLESSNESS_N, me);
        uint32 const livingAdds = CountLivingAdds(0, summon);
        if (livingAdds > 6)
            SetWatchfulEye(SPELL_WATCHFUL_EYE_1);
        else if (livingAdds > 3)
            SetWatchfulEye(SPELL_WATCHFUL_EYE_2);
        else if (livingAdds > 0)
            SetWatchfulEye(SPELL_WATCHFUL_EYE_3);
        else
            SetWatchfulEye(0);

        DoAction(ACTION_CHECK_CONTROLLED_ADDS);
    }

    ObjectGuid GetGUID(int32 type) const override
    {
        if (type == GUID_WHIRLING_BLADE)
            return _whirlingBladeGUID;
        return ObjectGuid::Empty;
    }

    void DoAction(int32 action) override
    {
        if (action != ACTION_CHECK_CONTROLLED_ADDS || !me->IsEngaged())
            return;

        uint32 limit = 0;
        if (AuraEffect const* eye = me->GetAuraEffect(SPELL_WATCHFUL_EYE_1, EFFECT_0))
            limit = uint32(std::max(eye->GetAmount(), 0));
        else if (me->HasAura(SPELL_WATCHFUL_EYE_2))
            limit = 2;
        else if (!me->HasAura(SPELL_WATCHFUL_EYE_3))
            return; // no add left to protect

        if (CountControlledAdds() <= limit)
            return;

        Talk(SAY_COWARDS);
        DoCastSelf(SPELL_COWARDS, true);
    }

    void ExecuteEvent(uint32 eventId) override
    {
        switch (eventId)
        {
            case EVENT_WHIRLING_BLADE:
                if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 50.0f, true))
                {
                    Talk(SAY_WHIRLING_BLADES);
                    // The blade marks the throw destination; Whirling Blade sends the sword there (see spell_meljarak_whirling_blade)
                    me->SummonCreature(NPC_WHIRLING_BLADE, target->GetPosition(), TEMPSUMMON_TIMED_DESPAWN, 20s);
                    DoCastSelf(SPELL_WHIRLING_BLADE);
                }
                events.Repeat(48s, 64s);
                break;
            case EVENT_RAIN_OF_BLADES:
                Talk(SAY_RAIN_OF_BLADES);
                DoCastSelf(SPELL_RAIN_OF_BLADES);
                events.Repeat(48s, 64s);
                break;
            case EVENT_WIND_BOMB:
                DoCastAOE(SPELL_WIND_BOMB);
                events.Repeat(18s, 24s);
                break;
            case EVENT_KORTHIK_STRIKE:
                // All Blademasters strike the same player at once
                if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 150.0f, true))
                    for (ObjectGuid const& guid : summons)
                        if (Creature* add = ObjectAccessor::GetCreature(*me, guid))
                            if (add->GetEntry() == NPC_KORTHIK_ELITE_BLADEMASTER && add->IsAlive())
                                add->CastSpell(target, SPELL_KORTHIK_STRIKE, false);
                events.Repeat(34s, 50s);
                break;
            case EVENT_BERSERK_MELJARAK:
                me->AddAura(SPELL_BERSERK_MELJARAK, me);
                break;
            case EVENT_SUMMON_KORTHIK:
                SummonSwarmGroup(NPC_KORTHIK_ELITE_BLADEMASTER);
                break;
            case EVENT_SUMMON_SRATHIK:
                SummonSwarmGroup(NPC_SRATHIK_AMBER_TRAPPER);
                break;
            case EVENT_SUMMON_ZARTHIK:
                SummonSwarmGroup(NPC_ZARTHIK_BATTLE_MENDER);
                break;
            default:
                break;
        }
    }

private:
    // Out-of-combat state: wings, the starting Watchful Eye and the three add groups
    void PrepareEncounter()
    {
        if (!me->HasAura(SPELL_BROWN_MANTID_WINGS))
            DoCastSelf(SPELL_BROWN_MANTID_WINGS, true);

        SetWatchfulEye(SPELL_WATCHFUL_EYE_1);

        for (uint32 entry : SwarmEntries)
            SummonSwarmGroup(entry);
    }

    void CleanupEncounter()
    {
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_IMPALING_SPEAR);

        for (uint32 entry : LeftoverEntries)
        {
            std::list<Creature*> leftovers;
            me->GetCreatureListWithEntryInGrid(leftovers, entry, 200.0f);
            for (Creature* leftover : leftovers)
                leftover->DespawnOrUnsummon();
        }
    }

    void SetWatchfulEye(uint32 spellId)
    {
        for (uint32 eye : { SPELL_WATCHFUL_EYE_1, SPELL_WATCHFUL_EYE_2, SPELL_WATCHFUL_EYE_3 })
            if (eye != spellId)
                me->RemoveAurasDueToSpell(eye);

        if (spellId && !me->HasAura(spellId))
            me->AddAura(spellId, me);
    }

    // Summons one group unless a living group of that kind is still there
    void SummonSwarmGroup(uint32 entry)
    {
        if (CountLivingAdds(entry))
            return;

        Position const* positions = nullptr;
        switch (entry)
        {
            case NPC_KORTHIK_ELITE_BLADEMASTER:
                positions = PosKorthikEliteMaster;
                break;
            case NPC_SRATHIK_AMBER_TRAPPER:
                positions = PosSrathikAmberTrapper;
                break;
            case NPC_ZARTHIK_BATTLE_MENDER:
                positions = PosZarthikBattleMender;
                break;
            default:
                return;
        }

        for (uint8 i = 0; i < 3; ++i)
            me->SummonCreature(entry, positions[i], TEMPSUMMON_CORPSE_TIMED_DESPAWN, 15s);
    }

    // entry 0 counts all three kinds; 'ignore' is the summon that is dying right now
    uint32 CountLivingAdds(uint32 entry, Creature const* ignore = nullptr) const
    {
        uint32 count = 0;
        for (ObjectGuid const& guid : summons)
        {
            Creature* add = ObjectAccessor::GetCreature(*me, guid);
            if (!add || add == ignore || !add->IsAlive() || !IsSwarmEntry(add->GetEntry()))
                continue;
            if (!entry || add->GetEntry() == entry)
                ++count;
        }
        return count;
    }

    uint32 CountControlledAdds() const
    {
        uint32 count = 0;
        for (ObjectGuid const& guid : summons)
            if (Creature* add = ObjectAccessor::GetCreature(*me, guid))
                if (add->IsAlive() && IsSwarmEntry(add->GetEntry()) && add->HasAuraWithMechanic(MELJARAK_CROWD_CONTROL_MASK))
                    ++count;
        return count;
    }

    ObjectGuid _whirlingBladeGUID;
    bool _introDone;
    bool _windBombScheduled;
};

// Shared part of the three swarm adds: one health pool per group, joint engage with the boss, crowd control report
struct npc_meljarak_swarm_add : public ScriptedAI
{
    npc_meljarak_swarm_add(Creature* creature, uint32 wingsSpellId) : ScriptedAI(creature), _instance(creature->GetInstanceScript()),
        _wingsSpellId(wingsSpellId) { }

    void Reset() override
    {
        _events.Reset();
    }

    void JustAppeared() override
    {
        ScriptedAI::JustAppeared();
        ApplyWings();
    }

    void JustReachedHome() override
    {
        ApplyWings();
    }

    void JustEngagedWith(Unit* who) override
    {
        if (!_instance)
            return;

        if (!_instance->CheckRequiredBosses(DATA_MELJARAK, who->ToPlayer()))
        {
            EnterEvadeMode(EvadeReason::SequenceBreak);
            return;
        }

        // Pulling any add pulls Mel'jarak, who pulls the rest of the swarm
        if (Creature* meljarak = _instance->GetCreature(DATA_MELJARAK))
            if (meljarak->IsAlive() && meljarak->IsAIEnabled() && !meljarak->IsEngaged())
                DoZoneInCombat(meljarak);

        ScheduleAddEvents();
    }

    void SpellHit(WorldObject* /*caster*/, SpellInfo const* spellInfo) override
    {
        if (!_instance || spellInfo->Id == SPELL_COWARDS || !me->HasAuraWithMechanic(MELJARAK_CROWD_CONTROL_MASK))
            return;

        if (Creature* meljarak = _instance->GetCreature(DATA_MELJARAK))
            if (meljarak->IsAIEnabled())
                meljarak->AI()->DoAction(ACTION_CHECK_CONTROLLED_ADDS);
    }

    // Damage taken by one add is taken by the whole group; the group dies together
    void DamageTaken(Unit* attacker, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        if (!damage)
            return;

        for (Creature* sibling : GetLivingSiblings())
        {
            if (damage >= sibling->GetHealth())
                Unit::Kill(attacker, sibling);
            else
                sibling->ModifyHealth(-int64(damage));
        }
    }

    // Heals are shared the same way, so the pool stays in sync (Mending heals one add)
    void HealReceived(Unit* /*healer*/, uint32& heal) override
    {
        if (!heal)
            return;

        for (Creature* sibling : GetLivingSiblings())
            sibling->ModifyHealth(int64(heal));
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
            ExecuteAddEvent(eventId);
            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

protected:
    virtual void ScheduleAddEvents() { }
    virtual void ExecuteAddEvent(uint32 /*eventId*/) { }

    EventMap _events;

private:
    void ApplyWings()
    {
        if (!me->HasAura(_wingsSpellId))
            DoCastSelf(_wingsSpellId, true);
    }

    std::vector<Creature*> GetLivingSiblings() const
    {
        std::vector<Creature*> siblings;
        me->GetCreatureListWithEntryInGrid(siblings, me->GetEntry(), 200.0f);
        siblings.erase(std::remove_if(siblings.begin(), siblings.end(), [this](Creature const* sibling)
        {
            return sibling == me || !sibling->IsAlive();
        }), siblings.end());
        return siblings;
    }

    InstanceScript* _instance;
    uint32 _wingsSpellId;
};

// 62402 - Kor'thik Elite Blademaster (Kor'thik Strike is ordered by the boss)
struct npc_korthik_elite_blademaster : public npc_meljarak_swarm_add
{
    npc_korthik_elite_blademaster(Creature* creature) : npc_meljarak_swarm_add(creature, SPELL_BROWN_MANTID_WINGS) { }
};

// 62405 - Sra'thik Amber-Trapper
struct npc_srathik_amber_trapper : public npc_meljarak_swarm_add
{
    npc_srathik_amber_trapper(Creature* creature) : npc_meljarak_swarm_add(creature, SPELL_RED_MANTID_WINGS) { }

protected:
    void ScheduleAddEvents() override
    {
        _events.ScheduleEvent(EVENT_AMBER_PRISON, 13s, 47s);
        _events.ScheduleEvent(EVENT_CORROSIVE_RESIN, 8s, 40s);
    }

    void ExecuteAddEvent(uint32 eventId) override
    {
        switch (eventId)
        {
            case EVENT_AMBER_PRISON:
                DoCastAOE(SPELL_AMBER_PRISON);
                _events.Repeat(35s, 70s);
                break;
            case EVENT_CORROSIVE_RESIN:
                DoCastAOE(SPELL_CORROSIVE_RESIN);
                _events.Repeat(25s, 32s);
                break;
            default:
                break;
        }
    }
};

// 62408 - Zar'thik Battle-Mender
struct npc_zarthik_battle_mender : public npc_meljarak_swarm_add
{
    npc_zarthik_battle_mender(Creature* creature) : npc_meljarak_swarm_add(creature, SPELL_BLUE_MANTID_WINGS) { }

protected:
    void ScheduleAddEvents() override
    {
        _events.ScheduleEvent(EVENT_MENDING, 30s, 49s);
        _events.ScheduleEvent(EVENT_QUICKENING, 12s, 28s);
    }

    void ExecuteAddEvent(uint32 eventId) override
    {
        switch (eventId)
        {
            case EVENT_MENDING:
                DoCastSelf(SPELL_MENDING);
                _events.Repeat(30s, 40s);
                break;
            case EVENT_QUICKENING:
                DoCastSelf(SPELL_QUICKENING);
                _events.Repeat(33s, 54s);
                break;
            default:
                break;
        }
    }
};

// 67053 - Wind Bomb
struct npc_wind_bomb_meljarak : public ScriptedAI
{
    npc_wind_bomb_meljarak(Creature* creature) : ScriptedAI(creature), _armed(false) { }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        // The template also lists invisible models
        me->SetDisplayId(DISPLAYID_WIND_BOMB);
        me->SetReactState(REACT_PASSIVE);
        me->SetCanMelee(false);
        DoCastSelf(SPELL_WIND_BOMB_THR_DMG, true);
        _events.ScheduleEvent(EVENT_WIND_BOMB_ARM, 3s);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        if (_events.ExecuteEvent() == EVENT_WIND_BOMB_ARM)
        {
            DoCastSelf(SPELL_WIND_BOMB_ARM, true);
            _armed = true;
        }

        // Armed bomb explodes when a player comes within 6 yards (radius of the 131836 proximity check)
        if (_armed && me->SelectNearestPlayer(6.0f))
        {
            _armed = false;
            DoCastSelf(SPELL_WIND_BOMB_EXPLODE, true);
            me->DespawnOrUnsummon(500ms);
        }
    }

private:
    EventMap _events;
    bool _armed;
};

// 67046 - Corrosive Resin Pool
struct npc_meljarak_corrosive_resin_pool : public ScriptedAI
{
    npc_meljarak_corrosive_resin_pool(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        me->SetReactState(REACT_PASSIVE);
        me->SetCanMelee(false);
        DoCastSelf(SPELL_CORR_RESIN_POOL_A, true);
    }

    void UpdateAI(uint32 /*diff*/) override { }
};

// 62531 - Amber Prison
struct npc_amber_prison_meljarak : public ScriptedAI
{
    npc_amber_prison_meljarak(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(WorldObject* summoner) override
    {
        _prisonerGUID = summoner->GetGUID();
        me->SetReactState(REACT_PASSIVE);
        me->SetCanMelee(false);
        SetCombatMovement(false);
        _events.ScheduleEvent(EVENT_CHECK_PRISONER, 500ms);
    }

    // Players marked with Residue cannot break another prison
    void DamageTaken(Unit* attacker, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        if (!attacker)
            return;

        if (Player* player = attacker->GetCharmerOrOwnerPlayerOrPlayerItself())
            if (player->HasAura(SPELL_RESIDUE))
                damage = 0;
    }

    void JustDied(Unit* killer) override
    {
        if (Unit* prisoner = ObjectAccessor::GetUnit(*me, _prisonerGUID))
            prisoner->RemoveAurasDueToSpell(SPELL_AMBER_PRISON_AURA);

        if (killer)
            if (Player* player = killer->GetCharmerOrOwnerPlayerOrPlayerItself())
                player->CastSpell(player, SPELL_RESIDUE, true);

        me->DespawnOrUnsummon(1s);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        if (_events.ExecuteEvent() != EVENT_CHECK_PRISONER)
            return;

        // Prison expired or was dispelled: remove the shell
        Unit* prisoner = ObjectAccessor::GetUnit(*me, _prisonerGUID);
        if (!prisoner || !prisoner->HasAura(SPELL_AMBER_PRISON_AURA))
        {
            me->DespawnOrUnsummon(100ms);
            return;
        }

        _events.Repeat(500ms);
    }

private:
    EventMap _events;
    ObjectGuid _prisonerGUID;
};

// 63930 - Whirling Blade (destination of the thrown sword)
struct npc_meljarak_whirling_blade : public ScriptedAI
{
    npc_meljarak_whirling_blade(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        me->SetReactState(REACT_PASSIVE);
        me->SetCanMelee(false);
    }

    void DoAction(int32 action) override
    {
        if (action != ACTION_WHIRLING_BLADE_RETURN)
            return;

        TempSummon* summon = me->ToTempSummon();
        Unit* meljarak = summon ? summon->GetSummonerUnit() : nullptr;
        if (!meljarak)
        {
            me->DespawnOrUnsummon();
            return;
        }

        // Send the sword back to its owner
        me->CastSpell(meljarak->GetPosition(), SPELL_WB_SWORD, true);
        me->CastSpell(meljarak->GetPosition(), SPELL_WB_LIGHT, true);
    }

    void UpdateAI(uint32 /*diff*/) override { }
};

// 121896 - Whirling Blade
class spell_meljarak_whirling_blade : public SpellScript
{
    // The flying sword and its light are sent to the blade Mel'jarak summoned at his target, not to his own position
    void SetDest(SpellDestination& dest)
    {
        Creature* caster = GetCaster()->ToCreature();
        if (!caster || !caster->IsAIEnabled())
            return;

        if (Creature* blade = ObjectAccessor::GetCreature(*caster, caster->AI()->GetGUID(GUID_WHIRLING_BLADE)))
            dest.Relocate(blade->GetPosition());
    }

    void Register() override
    {
        OnDestinationTargetSelect += SpellDestinationTargetSelectFn(spell_meljarak_whirling_blade::SetDest, EFFECT_2, TARGET_DEST_CASTER);
        OnDestinationTargetSelect += SpellDestinationTargetSelectFn(spell_meljarak_whirling_blade::SetDest, EFFECT_3, TARGET_DEST_CASTER);
    }
};

// 121897 - Whirling Blade (flying sword)
class spell_meljarak_whirling_blade_sword : public SpellScript
{
    void HandleArrival(SpellEffIndex /*effIndex*/)
    {
        Creature* caster = GetCaster() ? GetCaster()->ToCreature() : nullptr;
        if (!caster)
            return;

        if (caster->GetEntry() == NPC_MELJARAK)
        {
            // Outgoing sword reached the blade: it flies back
            Creature* blade = caster->IsAIEnabled() ? ObjectAccessor::GetCreature(*caster, caster->AI()->GetGUID(GUID_WHIRLING_BLADE)) : nullptr;
            if (blade && blade->IsAIEnabled())
                blade->AI()->DoAction(ACTION_WHIRLING_BLADE_RETURN);
            else
                caster->RemoveAurasDueToSpell(SPELL_WHIRLING_BLADE);
        }
        else if (caster->GetEntry() == NPC_WHIRLING_BLADE)
        {
            // Returning sword reached Mel'jarak: he gets his weapon back and the damage stops
            if (TempSummon* summon = caster->ToTempSummon())
                if (Unit* meljarak = summon->GetSummonerUnit())
                    meljarak->RemoveAurasDueToSpell(SPELL_WHIRLING_BLADE);
            caster->DespawnOrUnsummon();
        }
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_meljarak_whirling_blade_sword::HandleArrival, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 121898 - Whirling Blade (damage)
class spell_meljarak_whirling_blade_damage : public SpellScript
{
    // Only players on the line between Mel'jarak and his thrown blade are hit
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        Creature* caster = GetCaster()->ToCreature();
        Creature* blade = (caster && caster->IsAIEnabled()) ? ObjectAccessor::GetCreature(*caster, caster->AI()->GetGUID(GUID_WHIRLING_BLADE)) : nullptr;
        if (!blade)
        {
            targets.clear();
            if (caster)
                caster->RemoveAurasDueToSpell(SPELL_WHIRLING_BLADE);
            return;
        }

        targets.remove_if([caster, blade](WorldObject* target)
        {
            return !target->IsPlayer() || !target->IsInBetween(caster, blade, 3.0f);
        });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_meljarak_whirling_blade_damage::FilterTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ENEMY);
    }
};

// 122064 - Corrosive Resin
class spell_meljarak_corrosive_resin : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_CORR_RESIN_POOL_S });
    }

    // Moving drops a stack and leaves a Corrosive Resin Pool behind
    void HandlePeriodic(AuraEffect const* aurEff)
    {
        Unit* target = GetTarget();
        if (!target->isMoving())
            return;

        target->CastSpell(target, SPELL_CORR_RESIN_POOL_S, aurEff);
        ModStackAmount(-1);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_meljarak_corrosive_resin::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DAMAGE);
    }
};

// 121876 - Amber Prison
class spell_meljarak_amber_prison : public SpellScript
{
    // Do not pick a player who is already being imprisoned
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        targets.remove_if([](WorldObject* target)
        {
            Unit* unit = target->ToUnit();
            return !unit || !unit->IsPlayer() || unit->HasAura(SPELL_AMBER_PRISON_AURA) || unit->HasAura(SPELL_AMBER_PRISON_WARN);
        });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_meljarak_amber_prison::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

// 121885 - Amber Prison (stun)
class spell_meljarak_amber_prison_aura : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_AMBER_PRISON_SUMM });
    }

    // The breakable prison creature appears around the encased player
    void HandleApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        GetTarget()->CastSpell(GetTarget(), SPELL_AMBER_PRISON_SUMM, true);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_meljarak_amber_prison_aura::HandleApply, EFFECT_0, SPELL_AURA_MOD_STUN, AURA_EFFECT_HANDLE_REAL);
    }
};

// 122147 - Mending
class spell_meljarak_mending : public SpellScript
{
    // Heals the most injured add of the swarm (the heal is then shared by its group)
    void SelectTarget(std::list<WorldObject*>& targets)
    {
        targets.clear();

        std::list<Creature*> adds;
        for (uint32 entry : SwarmEntries)
            GetCaster()->GetCreatureListWithEntryInGrid(adds, entry, 150.0f);

        Creature* mostInjured = nullptr;
        for (Creature* add : adds)
            if (add->IsAlive() && (!mostInjured || add->GetHealthPct() < mostInjured->GetHealthPct()))
                mostInjured = add;

        if (mostInjured)
            targets.push_back(mostInjured);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_meljarak_mending::SelectTarget, EFFECT_0, TARGET_UNIT_SRC_AREA_ENTRY);
    }
};

// 211675 - Kri'thik Weapon Rack
struct go_krithik_weapon_rack : public GameObjectAI
{
    go_krithik_weapon_rack(GameObject* go) : GameObjectAI(go) { }

    // One spear per rack; the boss makes the racks usable again when he resets
    bool OnGossipHello(Player* player) override
    {
        if (me->HasFlag(GO_FLAG_NOT_SELECTABLE) || player->HasAura(SPELL_IMPALING_SPEAR))
            return true;

        player->CastSpell(player, SPELL_IMPALING_SPEAR, true);
        me->SetFlag(GO_FLAG_NOT_SELECTABLE);
        return true;
    }
};

void AddSC_boss_meljarak()
{
    RegisterHeartOfFearCreatureAI(boss_wind_lord_meljarak);
    RegisterHeartOfFearCreatureAI(npc_korthik_elite_blademaster);
    RegisterHeartOfFearCreatureAI(npc_srathik_amber_trapper);
    RegisterHeartOfFearCreatureAI(npc_zarthik_battle_mender);
    RegisterHeartOfFearCreatureAI(npc_wind_bomb_meljarak);
    RegisterHeartOfFearCreatureAI(npc_meljarak_corrosive_resin_pool);
    RegisterHeartOfFearCreatureAI(npc_amber_prison_meljarak);
    RegisterHeartOfFearCreatureAI(npc_meljarak_whirling_blade);
    RegisterSpellScript(spell_meljarak_whirling_blade);
    RegisterSpellScript(spell_meljarak_whirling_blade_sword);
    RegisterSpellScript(spell_meljarak_whirling_blade_damage);
    RegisterSpellScript(spell_meljarak_corrosive_resin);
    RegisterSpellScript(spell_meljarak_amber_prison);
    RegisterSpellScript(spell_meljarak_amber_prison_aura);
    RegisterSpellScript(spell_meljarak_mending);
    RegisterHeartOfFearGameObjectAI(go_krithik_weapon_rack);
}
