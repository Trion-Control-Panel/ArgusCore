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
 * Dragons of Nightmare, the Emerald Nightmare.
 *
 * Ysondre is always there and stays on the ground. Two of Taerar, Lethon and Emeriss join her (all three on
 * Mythic): one fights next to her, the other waits in the air. At 70% and at 40% health the dragon on the ground
 * takes off and another one lands. The dragons on the ground share their health. Each dragon marks the players
 * around it (ten stacks of one mark put a player to sleep), breathes on its tank, and uses its own ability when
 * its energy is full; Taerar and Lethon also have an ability they use from the air on Heroic and Mythic.
 *
 * Sources: 7.3.5 client data (spells, texts), the BigWigs module (timers, the energy rates follow from its bars),
 * the LegionCore script and database (positions, which spell belongs to which step, areatriggers).
 *
 * Reconstructed, not from a sniff:
 *  - which two dragons take part. Retail changed the pair every week; here the week number picks it.
 *  - the dragon waiting in the air is hidden and idle until its first landing (LegionCore).
 *  - Nightmare Blast first cast, Seeping Fog timers, Shadow Burst interval, the Nightmare Bloom lifetime,
 *    Unrelenting interval (LegionCore), Corruption of an Essence (BigWigs bar of 15 seconds, first cast assumed).
 * Not implemented: Corruption of the Dream (Emeriss in the air, the Corrupted Mushrooms), the Lumbering
 * Mindgorgers of Mythic, the intro conversation (3608).
 */

#include "AreaTrigger.h"
#include "AreaTriggerAI.h"
#include "Containers.h"
#include "CreatureAI.h"
#include "CreatureAIImpl.h"
#include "GameTime.h"
#include "InstanceScript.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "SpellAuraEffects.h"
#include "SpellInfo.h"
#include "SpellScript.h"
#include "TemporarySummon.h"
#include "emerald_nightmare.h"
#include <algorithm>

namespace
{
enum DragonSpells
{
    // All dragons
    SPELL_EMPTY_ENERGY              = 205283,
    SPELL_ENERGIZE_UP               = 205284, // +56 energy when a dragon joins the fight
    SPELL_ENERGIZE_LONG             = 205281, // Taerar, Lethon, Emeriss
    SPELL_ENERGIZE_SHORT            = 205282, // Ysondre
    SPELL_GROUNDED                  = 204719,
    SPELL_AERIAL                    = 204720,
    SPELL_CORRUPTED_BREATH          = 203028,
    SPELL_TAIL_LASH                 = 204119, // Mythic
    SPELL_SLUMBERING_NIGHTMARE      = 203110,

    // Ysondre
    SPELL_MARK_OF_YSONDRE           = 203083,
    SPELL_NIGHTMARE_BLAST           = 203147,
    SPELL_NIGHTMARE_BLAST_MISSILE   = 203151,
    SPELL_CALL_DEFILED_SPIRIT       = 207573,
    SPELL_CALL_DEFILED_SPIRIT_SUMMON = 203766,

    // Taerar
    SPELL_MARK_OF_TAERAR            = 203085,
    SPELL_REMOVE_MARK_OF_TAERAR     = 224627,
    SPELL_SHADES_OF_TAERAR          = 204100,
    SPELL_SEEPING_FOG               = 205331,
    SPELL_SEEPING_FOG_MISSILE       = 205332,
    SPELL_BELLOWING_ROAR_PERIODIC   = 205172, // in the air, Heroic and Mythic
    SPELL_BELLOWING_ROAR            = 204078,

    // Lethon
    SPELL_MARK_OF_LETHON            = 203086,
    SPELL_REMOVE_MARK_OF_LETHON     = 224626,
    SPELL_SIPHON_SPIRIT             = 203888,
    SPELL_SIPHON_SPIRIT_SUMMON      = 203837,
    SPELL_SIPHON_SPIRIT_CLONE       = 203840,
    SPELL_SPIRIT_AURA               = 203950,
    SPELL_DARK_OFFERING_LETHON      = 203896,
    SPELL_DARK_OFFERING_YSONDRE     = 203897,
    SPELL_GLOOM                     = 206758,
    SPELL_GLOOM_MISSILE             = 205866,
    SPELL_SHADOW_BURST              = 204030, // in the air, Heroic and Mythic
    SPELL_SHADOW_BURST_MARK         = 204040,
    SPELL_SHADOW_BURST_DAMAGE       = 204044,

    // Emeriss
    SPELL_MARK_OF_EMERISS           = 203084,
    SPELL_REMOVE_MARK_OF_EMERISS    = 224625,
    SPELL_VOLATILE_INFECTION        = 203787,
    SPELL_ESSENCE_OF_CORRUPTION     = 205298,

    // Nightmare Bloom
    SPELL_NIGHTMARE_BLOOM_MARKER    = 205945,
    SPELL_NIGHTMARE_BLOOM_AREA      = 203687,
    SPELL_NIGHTMARE_BLOOM_PERIODIC  = 205278,
    SPELL_NIGHTMARE_BLOOM_SUMMON    = 203667, // Dread Horror
    SPELL_NIGHTMARE_BLOOM_DAMAGE    = 203690,

    // Defiled Druid Spirit
    SPELL_DEFILED_SPIRIT            = 203768,
    SPELL_DEFILED_ERUPTION          = 203771,

    // Shade of Taerar
    SPELL_NIGHTMARE_VISAGE          = 204084,
    SPELL_SHADE_CORRUPTED_BREATH    = 204767,
    SPELL_SHADE_TAIL_LASH           = 204768,

    // Dread Horror
    SPELL_WASTING_DREAD             = 204729,
    SPELL_WASTING_DREAD_DEBUFF      = 204731,
    SPELL_UNRELENTING               = 221419,

    // Essence of Corruption
    SPELL_CORRUPTION                = 205300,

    // Seeping Fog
    SPELL_SEEPING_FOG_AREA          = 205337,
    SPELL_SEEPING_FOG_SLEEP         = 205341
};

enum DragonCreatures
{
    NPC_NIGHTMARE_BLOOM             = 102804,
    NPC_DREAD_HORROR                = 103044,
    NPC_DEFILED_DRUID_SPIRIT        = 103080,
    NPC_SPIRIT_SHADE                = 103100,
    NPC_SHADE_OF_TAERAR             = 103145,
    NPC_ESSENCE_OF_CORRUPTION       = 103691,
    NPC_SEEPING_FOG                 = 103697
};

enum DragonTexts
{
    SAY_AGGRO                       = 0,
    SAY_SPECIAL                     = 1,
    SAY_LETHON_SIPHON_WARNING       = 2,
    SAY_YSONDRE_DEATH               = 3
};

enum DragonEvents
{
    EVENT_CORRUPTED_BREATH          = 1,
    EVENT_TAIL_LASH,
    EVENT_SPECIAL,
    EVENT_SWITCH_CHECK,
    EVENT_NIGHTMARE_BLAST,
    EVENT_SEEPING_FOG,
    EVENT_SHADOW_BURST,
    EVENT_ESSENCE_OF_CORRUPTION,

    // Adds
    EVENT_ADD_1,
    EVENT_ADD_2
};

enum DragonActions
{
    ACTION_ENERGIZE                 = 1, // a tick of the energize aura
    ACTION_ENGAGE_ON_GROUND,
    ACTION_TAKE_OFF,
    ACTION_LAND
};

enum DragonData
{
    DATA_ROLE                       = 1,
    DATA_GROUNDED,
    DATA_LETHAL_ATTACKER,

    ROLE_GROUND                     = 0,
    ROLE_AIR
};

enum DragonPoints
{
    POINT_AIR                       = 1,
    POINT_LAND
};

// Energy per second. BigWigs: Call Defiled Spirit 30 seconds after the pull and then every 33 (3 second cast);
// Siphon Spirit, Shades of Taerar and Volatile Infection every 45 seconds plus their cast time.
constexpr float ENERGY_PER_SECOND_SHORT = 100.0f / 30.0f;
constexpr float ENERGY_PER_SECOND_LONG = 100.0f / 45.0f;

// LegionCore
Position const GroundStartPosition = { 617.51f, -12807.0f, 4.84f, 3.39f };
Position const LandingPosition = { 623.48f, -12845.71f, 4.13f, 2.47f };
Position const AirPositions[2] =
{
    { 674.78f, -12875.5f, 42.21f, 2.91f },
    { 662.45f, -12893.78f, 43.62f, 2.31f }
};
Position const RoomCenter = { 576.33f, -12813.32f, 6.17f, 0.0f };
constexpr float ROOM_RADIUS = 100.0f;

uint32 const AddEntries[] =
{
    NPC_NIGHTMARE_BLOOM, NPC_DREAD_HORROR, NPC_DEFILED_DRUID_SPIRIT, NPC_SPIRIT_SHADE, NPC_SHADE_OF_TAERAR, NPC_ESSENCE_OF_CORRUPTION, NPC_SEEPING_FOG
};

void SetFlying(Creature* dragon, bool fly)
{
    dragon->SetCanFly(fly);
    dragon->SetDisableGravity(fly);
}
}

// 102679 - Ysondre
struct boss_ysondre_en : public BossAI
{
    boss_ysondre_en(Creature* creature) : BossAI(creature, DATA_DRAGONS_OF_NIGHTMARE) { }

    void JustAppeared() override
    {
        me->SetPowerType(POWER_ENERGY);
        me->SetMaxPower(POWER_ENERGY, 100);
        DoCastSelf(SPELL_EMPTY_ENERGY, true);
        me->SetPower(POWER_ENERGY, 0);
        SummonHelpers();
    }

    void SummonHelpers()
    {
        // the pair of the week, in the order "on the ground first, in the air first"
        static constexpr uint32 Rotation[3][3] =
        {
            { BOSS_TAERAR, BOSS_LETHON, BOSS_EMERISS },
            { BOSS_LETHON, BOSS_EMERISS, BOSS_TAERAR },
            { BOSS_EMERISS, BOSS_TAERAR, BOSS_LETHON }
        };

        uint32 const* helpers = Rotation[(GameTime::GetGameTime() / WEEK) % 3];
        uint8 const count = IsMythic() ? 3 : 2;
        for (uint8 i = 0; i < count; ++i)
        {
            Creature* helper = me->SummonCreature(helpers[i], i == 0 ? GroundStartPosition : AirPositions[i - 1], TEMPSUMMON_MANUAL_DESPAWN);
            if (!helper)
                continue;

            _helpers[i] = helper->GetGUID();
            helper->AI()->SetData(DATA_ROLE, i == 0 ? ROLE_GROUND : ROLE_AIR);
        }
    }

    Creature* GetHelper(uint8 index) const
    {
        return ObjectAccessor::GetCreature(*me, _helpers[index]);
    }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);
        Talk(SAY_AGGRO);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me, 1);

        _stage = 0;
        _energy = 0.0f;
        _specialPending = false;
        DoCastSelf(SPELL_ENERGIZE_SHORT, true);
        DoCastSelf(SPELL_MARK_OF_YSONDRE, true);

        events.ScheduleEvent(EVENT_CORRUPTED_BREATH, 17s);
        events.ScheduleEvent(EVENT_NIGHTMARE_BLAST, 40s);
        events.ScheduleEvent(EVENT_SWITCH_CHECK, 1s);
        if (IsMythic())
            events.ScheduleEvent(EVENT_TAIL_LASH, 5s);

        if (Creature* helper = GetHelper(0))
            helper->AI()->DoAction(ACTION_ENGAGE_ON_GROUND);
    }

    void DespawnAdds()
    {
        for (uint32 entry : AddEntries)
        {
            std::list<Creature*> adds;
            me->GetCreatureListWithEntryInGrid(adds, entry, 200.0f);
            for (Creature* add : adds)
                add->DespawnOrUnsummon();
        }
    }

    void EnterEvadeMode(EvadeReason /*why*/) override
    {
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        DespawnAdds();
        summons.DespawnAll();
        _EnterEvadeMode();
        _DespawnAtEvade();
    }

    void JustDied(Unit* killer) override
    {
        Talk(SAY_YSONDRE_DEATH);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        DespawnAdds();

        // the dragons share their health: those on the ground die with her, the others leave
        for (ObjectGuid const& guid : _helpers)
        {
            Creature* helper = ObjectAccessor::GetCreature(*me, guid);
            if (!helper || !helper->IsAlive())
                continue;

            instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, helper);
            if (helper->AI()->GetData(DATA_GROUNDED))
            {
                summons.Despawn(helper);
                Unit::Kill(killer ? killer : me, helper);
                helper->DespawnOrUnsummon(5min);
            }
        }

        _JustDied();
    }

    void SetGUID(ObjectGuid const& guid, int32 id) override
    {
        if (id == DATA_LETHAL_ATTACKER)
            _lethalAttacker = guid;
    }

    void DoAction(int32 action) override
    {
        if (action != ACTION_ENERGIZE || !me->IsInCombat() || _specialPending)
            return;

        _energy = std::min(_energy + ENERGY_PER_SECOND_SHORT, 100.0f);
        me->SetPower(POWER_ENERGY, int32(_energy));
        if (_energy >= 100.0f)
        {
            _specialPending = true;
            events.ScheduleEvent(EVENT_SPECIAL, 100ms);
        }
    }

    void OnSpellCast(SpellInfo const* spell) override
    {
        if (spell->Id != SPELL_CALL_DEFILED_SPIRIT)
            return;

        _energy = 0.0f;
        _specialPending = false;
        me->SetPower(POWER_ENERGY, 0);
    }

    void SwitchDragons()
    {
        // 70%: the first dragon takes off, the second lands.
        // 40%: the second takes off; the first lands again, on Mythic the third does.
        uint8 const leaving = _stage == 0 ? 0 : 1;
        uint8 const landing = _stage == 0 ? 1 : (IsMythic() ? 2 : 0);
        ++_stage;

        if (Creature* helper = GetHelper(leaving))
            helper->AI()->DoAction(ACTION_TAKE_OFF);
        if (Creature* helper = GetHelper(landing))
            helper->AI()->DoAction(ACTION_LAND);
    }

    // The dragons on the ground share their health
    void ShareHealth()
    {
        uint64 lowest = me->GetHealth();
        Creature* grounded[3] = { };
        for (uint8 i = 0; i < 3; ++i)
        {
            Creature* helper = GetHelper(i);
            if (!helper || !helper->IsAlive() || !helper->AI()->GetData(DATA_GROUNDED))
                continue;

            grounded[i] = helper;
            lowest = std::min(lowest, helper->GetHealth());
        }

        if (!lowest)
            return;

        me->SetHealth(lowest);
        for (Creature* helper : grounded)
            if (helper)
                helper->SetHealth(lowest);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        // a killing blow on another dragon kills Ysondre, and with her all of them
        if (!_lethalAttacker.IsEmpty())
        {
            Unit* attacker = ObjectAccessor::GetUnit(*me, _lethalAttacker);
            _lethalAttacker.Clear();
            Unit::Kill(attacker ? attacker : me, me);
            return;
        }

        ShareHealth();

        if (me->GetExactDist(&RoomCenter) > ROOM_RADIUS)
        {
            EnterEvadeMode(EvadeReason::Boundary);
            return;
        }

        events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        switch (events.ExecuteEvent())
        {
            case EVENT_CORRUPTED_BREATH:
                DoCastVictim(SPELL_CORRUPTED_BREATH);
                events.ScheduleEvent(EVENT_CORRUPTED_BREATH, 30s);
                break;
            case EVENT_TAIL_LASH:
                DoCastSelf(SPELL_TAIL_LASH);
                events.ScheduleEvent(EVENT_TAIL_LASH, 5s);
                break;
            case EVENT_NIGHTMARE_BLAST:
                DoCastSelf(SPELL_NIGHTMARE_BLAST);
                events.ScheduleEvent(EVENT_NIGHTMARE_BLAST, 16s);
                break;
            case EVENT_SPECIAL:
                Talk(SAY_SPECIAL);
                DoCastSelf(SPELL_CALL_DEFILED_SPIRIT);
                break;
            case EVENT_SWITCH_CHECK:
                if (_stage < 2 && me->HealthBelowPct(_stage == 0 ? 71 : 41))
                    SwitchDragons();
                if (_stage < 2)
                    events.ScheduleEvent(EVENT_SWITCH_CHECK, 1s);
                break;
            default:
                break;
        }
    }

private:
    ObjectGuid _helpers[3];
    ObjectGuid _lethalAttacker;
    float _energy = 0.0f;
    uint8 _stage = 0;
    bool _specialPending = false;
};

// Taerar, Lethon and Emeriss: on the ground next to Ysondre or waiting in the air
struct DragonOfNightmareAI : public ScriptedAI
{
    DragonOfNightmareAI(Creature* creature, uint32 markSpell, uint32 removeMarkSpell, uint32 specialSpell) : ScriptedAI(creature),
        _instance(creature->GetInstanceScript()), _markSpell(markSpell), _removeMarkSpell(removeMarkSpell), _specialSpell(specialSpell) { }

    virtual void OnGrounded() { }
    virtual void OnTakeOff() { }
    virtual void OnAirborne() { }
    virtual void OnLanding() { }
    virtual void CastSpecial() = 0;
    virtual void ExecuteEvent(uint32 /*eventId*/) { }

    Creature* GetYsondre() const
    {
        TempSummon* summon = me->ToTempSummon();
        return summon ? summon->GetSummonerCreatureBase() : nullptr;
    }

    void JustAppeared() override
    {
        me->SetPowerType(POWER_ENERGY);
        me->SetMaxPower(POWER_ENERGY, 100);
        DoCastSelf(SPELL_EMPTY_ENERGY, true);
        me->SetPower(POWER_ENERGY, 0);
    }

    void SetData(uint32 type, uint32 value) override
    {
        if (type != DATA_ROLE)
            return;

        if (value == ROLE_GROUND)
        {
            _grounded = true;
            return;
        }

        // waits in the air, hidden, until it is its turn
        _grounded = false;
        me->SetReactState(REACT_PASSIVE);
        me->SetImmuneToPC(true);
        me->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
        SetFlying(me, true);
        me->SetVisible(false);
    }

    uint32 GetData(uint32 type) const override
    {
        return type == DATA_GROUNDED && _grounded ? 1 : 0;
    }

    void JustEngagedWith(Unit* who) override
    {
        // pulling the dragon next to her pulls Ysondre
        if (Creature* ysondre = GetYsondre())
            if (!ysondre->IsInCombat())
                ysondre->AI()->AttackStart(who);
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        if (!_grounded)
            return;

        if (Creature* ysondre = GetYsondre())
            if (ysondre->IsInCombat())
                ysondre->AI()->EnterEvadeMode(why);
    }

    void StartOnGround()
    {
        _instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me, 2);
        DoCastSelf(SPELL_GROUNDED, true);
        DoCastSelf(_markSpell, true);
        DoCastSelf(SPELL_ENERGIZE_LONG, true);
        DoCastSelf(SPELL_ENERGIZE_UP, true);
        _energy = float(me->GetPower(POWER_ENERGY));
        _specialPending = false;

        events.Reset();
        events.ScheduleEvent(EVENT_CORRUPTED_BREATH, 17s);
        if (IsMythic())
            events.ScheduleEvent(EVENT_TAIL_LASH, 5s);
        OnGrounded();
    }

    void TakeOff()
    {
        _grounded = false;
        _specialPending = false;
        events.Reset();
        _instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);

        me->InterruptNonMeleeSpells(false);
        me->AttackStop();
        me->SetReactState(REACT_PASSIVE);
        me->SetImmuneToPC(true);
        me->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
        me->RemoveAurasDueToSpell(_markSpell);
        me->RemoveAurasDueToSpell(SPELL_ENERGIZE_LONG);
        me->RemoveAurasDueToSpell(SPELL_GROUNDED);
        DoCastSelf(_removeMarkSpell, true);
        DoCastSelf(SPELL_AERIAL, true);
        OnTakeOff();

        SetFlying(me, true);
        me->GetMotionMaster()->MovePoint(POINT_AIR, AirPositions[0], false);
    }

    void Land()
    {
        OnLanding();
        events.Reset();
        me->SetVisible(true);
        me->GetMotionMaster()->MovePoint(POINT_LAND, LandingPosition, false);
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_ENGAGE_ON_GROUND:
                Talk(SAY_AGGRO);
                DoZoneInCombat();
                StartOnGround();
                break;
            case ACTION_TAKE_OFF:
                TakeOff();
                break;
            case ACTION_LAND:
                Land();
                break;
            case ACTION_ENERGIZE:
                if (!_grounded || _specialPending || !me->IsInCombat())
                    break;

                _energy = std::min(_energy + ENERGY_PER_SECOND_LONG, 100.0f);
                me->SetPower(POWER_ENERGY, int32(_energy));
                if (_energy >= 100.0f)
                {
                    _specialPending = true;
                    events.ScheduleEvent(EVENT_SPECIAL, 100ms);
                }
                break;
            default:
                break;
        }
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type != POINT_MOTION_TYPE)
            return;

        if (id == POINT_AIR)
        {
            me->SetFacingTo(AirPositions[0].GetOrientation());
            OnAirborne();
        }
        else if (id == POINT_LAND)
        {
            SetFlying(me, false);
            me->RemoveAurasDueToSpell(SPELL_AERIAL);
            me->SetImmuneToPC(false);
            me->RemoveUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
            if (Creature* ysondre = GetYsondre())
                me->SetHealth(ysondre->GetHealth());

            _grounded = true;
            me->SetReactState(REACT_AGGRESSIVE);
            Talk(SAY_AGGRO);
            DoZoneInCombat();
            StartOnGround();
        }
    }

    void DamageTaken(Unit* attacker, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        if (damage < me->GetHealth())
            return;

        // shared health: the killing blow goes to Ysondre, who takes every dragon with her
        damage = me->GetHealth() > 1 ? uint32(me->GetHealth() - 1) : 0;
        if (Creature* ysondre = GetYsondre())
            ysondre->AI()->SetGUID(attacker ? attacker->GetGUID() : ObjectGuid::Empty, DATA_LETHAL_ATTACKER);
    }

    void OnSpellCast(SpellInfo const* spell) override
    {
        if (spell->Id != _specialSpell)
            return;

        _energy = 0.0f;
        _specialPending = false;
        me->SetPower(POWER_ENERGY, 0);
    }

    void UpdateAI(uint32 diff) override
    {
        if (_grounded)
        {
            if (!UpdateVictim())
                return;
        }
        else
        {
            Creature* ysondre = GetYsondre();
            if (!ysondre || !ysondre->IsInCombat())
                return;
        }

        events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        switch (uint32 eventId = events.ExecuteEvent())
        {
            case 0:
                break;
            case EVENT_CORRUPTED_BREATH:
                DoCastVictim(SPELL_CORRUPTED_BREATH);
                events.ScheduleEvent(EVENT_CORRUPTED_BREATH, 30s);
                break;
            case EVENT_TAIL_LASH:
                DoCastSelf(SPELL_TAIL_LASH);
                events.ScheduleEvent(EVENT_TAIL_LASH, 5s);
                break;
            case EVENT_SPECIAL:
                CastSpecial();
                break;
            default:
                ExecuteEvent(eventId);
                break;
        }
    }

protected:
    EventMap events;
    InstanceScript* _instance;

private:
    uint32 _markSpell;
    uint32 _removeMarkSpell;
    uint32 _specialSpell;
    float _energy = 0.0f;
    bool _grounded = false;
    bool _specialPending = false;
};

// 102681 - Taerar
struct boss_taerar_en : public DragonOfNightmareAI
{
    boss_taerar_en(Creature* creature) : DragonOfNightmareAI(creature, SPELL_MARK_OF_TAERAR, SPELL_REMOVE_MARK_OF_TAERAR, SPELL_SHADES_OF_TAERAR) { }

    void OnGrounded() override
    {
        events.ScheduleEvent(EVENT_SEEPING_FOG, 26s);
    }

    void OnAirborne() override
    {
        if (IsHeroic() || IsMythic())
            DoCastSelf(SPELL_BELLOWING_ROAR_PERIODIC, true);
    }

    void OnLanding() override
    {
        me->RemoveAurasDueToSpell(SPELL_BELLOWING_ROAR_PERIODIC);
    }

    void CastSpecial() override
    {
        Talk(SAY_SPECIAL);
        DoCastSelf(SPELL_SHADES_OF_TAERAR);
    }

    void ExecuteEvent(uint32 eventId) override
    {
        if (eventId != EVENT_SEEPING_FOG)
            return;

        DoCastSelf(SPELL_SEEPING_FOG, true);
        events.ScheduleEvent(EVENT_SEEPING_FOG, 16s);
    }
};

// 102682 - Lethon
struct boss_lethon_en : public DragonOfNightmareAI
{
    boss_lethon_en(Creature* creature) : DragonOfNightmareAI(creature, SPELL_MARK_OF_LETHON, SPELL_REMOVE_MARK_OF_LETHON, SPELL_SIPHON_SPIRIT) { }

    void OnGrounded() override
    {
        DoCastSelf(SPELL_GLOOM, true);
    }

    void OnTakeOff() override
    {
        me->RemoveAurasDueToSpell(SPELL_GLOOM);
    }

    void OnAirborne() override
    {
        if (IsHeroic() || IsMythic())
            events.ScheduleEvent(EVENT_SHADOW_BURST, 15s);
    }

    void CastSpecial() override
    {
        Talk(SAY_SPECIAL);
        Talk(SAY_LETHON_SIPHON_WARNING);
        DoCastSelf(SPELL_SIPHON_SPIRIT);
    }

    void ExecuteEvent(uint32 eventId) override
    {
        if (eventId != EVENT_SHADOW_BURST)
            return;

        DoCastSelf(SPELL_SHADOW_BURST, true);
        events.ScheduleEvent(EVENT_SHADOW_BURST, 15s);
    }
};

// 102683 - Emeriss
struct boss_emeriss_en : public DragonOfNightmareAI
{
    boss_emeriss_en(Creature* creature) : DragonOfNightmareAI(creature, SPELL_MARK_OF_EMERISS, SPELL_REMOVE_MARK_OF_EMERISS, SPELL_VOLATILE_INFECTION) { }

    void OnGrounded() override
    {
        events.ScheduleEvent(EVENT_ESSENCE_OF_CORRUPTION, 29s);
    }

    void CastSpecial() override
    {
        Talk(SAY_SPECIAL);
        DoCastSelf(SPELL_VOLATILE_INFECTION, true);
    }

    void ExecuteEvent(uint32 eventId) override
    {
        if (eventId != EVENT_ESSENCE_OF_CORRUPTION)
            return;

        DoCastSelf(SPELL_ESSENCE_OF_CORRUPTION, true);
        events.ScheduleEvent(EVENT_ESSENCE_OF_CORRUPTION, 30s);
    }
};

// 102804 - Nightmare Bloom
struct npc_nightmare_bloom : public ScriptedAI
{
    npc_nightmare_bloom(Creature* creature) : ScriptedAI(creature) { }

    void JustAppeared() override
    {
        me->SetReactState(REACT_PASSIVE);
        DoCastSelf(SPELL_NIGHTMARE_BLOOM_MARKER, true);
        DoCastSelf(SPELL_NIGHTMARE_BLOOM_AREA, true);
        DoCastSelf(SPELL_NIGHTMARE_BLOOM_PERIODIC, true);

        // LegionCore: 30 seconds on Mythic, else 20 below 20 players and 40 from there
        Milliseconds lifetime = 20s;
        if (IsMythic())
            lifetime = 30s;
        else if (me->GetMap()->GetPlayersCountExceptGMs() >= 20)
            lifetime = 40s;
        me->DespawnOrUnsummon(lifetime);
    }

    void UpdateAI(uint32 /*diff*/) override { }
};

// 103080 - Defiled Druid Spirit
struct npc_defiled_druid_spirit : public ScriptedAI
{
    npc_defiled_druid_spirit(Creature* creature) : ScriptedAI(creature) { }

    void JustAppeared() override
    {
        me->SetReactState(REACT_PASSIVE);
        DoCastSelf(SPELL_DEFILED_SPIRIT, true);
        _events.ScheduleEvent(EVENT_ADD_1, 500ms);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);
        if (_events.ExecuteEvent() == EVENT_ADD_1)
        {
            DoCastSelf(SPELL_DEFILED_ERUPTION);
            me->DespawnOrUnsummon(8s);
        }
    }

private:
    EventMap _events;
};

// 103145 - Shade of Taerar
struct npc_shade_of_taerar : public ScriptedAI
{
    npc_shade_of_taerar(Creature* creature) : ScriptedAI(creature) { }

    void JustAppeared() override
    {
        DoCastSelf(SPELL_NIGHTMARE_VISAGE, true);
        DoZoneInCombat();
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_ADD_1, 5s);
        if (IsMythic())
            _events.ScheduleEvent(EVENT_ADD_2, 5s);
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
                DoCastVictim(SPELL_SHADE_CORRUPTED_BREATH);
                _events.ScheduleEvent(EVENT_ADD_1, 17s);
                break;
            case EVENT_ADD_2:
                DoCastSelf(SPELL_SHADE_TAIL_LASH);
                _events.ScheduleEvent(EVENT_ADD_2, 5s);
                break;
            default:
                break;
        }
    }

private:
    EventMap _events;
};

// 103100 - Spirit Shade
struct npc_lethon_spirit_shade : public ScriptedAI
{
    npc_lethon_spirit_shade(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(WorldObject* summoner) override
    {
        me->SetReactState(REACT_PASSIVE);
        me->SetSpeedRate(MOVE_RUN, 0.5f);
        if (Unit* owner = summoner->ToUnit())
            owner->CastSpell(me, SPELL_SIPHON_SPIRIT_CLONE, true);
        DoCastSelf(SPELL_SPIRIT_AURA, true);
        _events.ScheduleEvent(EVENT_ADD_1, 500ms);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);
        if (_events.ExecuteEvent() != EVENT_ADD_1)
            return;

        Creature* lethon = me->FindNearestCreature(BOSS_LETHON, 300.0f);
        if (!lethon || !lethon->IsInCombat() || !lethon->AI()->GetData(DATA_GROUNDED))
        {
            me->DespawnOrUnsummon();
            return;
        }

        if (me->IsWithinDist(lethon, 5.0f))
        {
            // reached him: Lethon and Ysondre are healed
            DoCastSelf(SPELL_DARK_OFFERING_LETHON, true);
            DoCastSelf(SPELL_DARK_OFFERING_YSONDRE, true);
            me->DespawnOrUnsummon(1s);
            return;
        }

        if (!me->HasUnitState(UNIT_STATE_STUNNED | UNIT_STATE_ROOT))
            me->GetMotionMaster()->MovePoint(0, lethon->GetPosition());
        _events.ScheduleEvent(EVENT_ADD_1, 1s);
    }

private:
    EventMap _events;
};

// 103044 - Dread Horror
struct npc_dread_horror : public ScriptedAI
{
    npc_dread_horror(Creature* creature) : ScriptedAI(creature) { }

    void JustAppeared() override
    {
        if (IsHeroic() || IsMythic())
            DoCastSelf(SPELL_WASTING_DREAD, true);
        DoZoneInCombat();
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        if (IsMythic())
            _events.ScheduleEvent(EVENT_ADD_1, 10s);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _events.Update(diff);
        if (_events.ExecuteEvent() == EVENT_ADD_1)
        {
            DoCastSelf(SPELL_UNRELENTING, true);
            _events.ScheduleEvent(EVENT_ADD_1, 10s);
        }
    }

private:
    EventMap _events;
};

// 103691 - Essence of Corruption
struct npc_essence_of_corruption : public ScriptedAI
{
    npc_essence_of_corruption(Creature* creature) : ScriptedAI(creature) { }

    void JustAppeared() override
    {
        DoZoneInCombat();
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_ADD_1, 3s);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        if (_events.ExecuteEvent() == EVENT_ADD_1)
        {
            DoCastSelf(SPELL_CORRUPTION);
            _events.ScheduleEvent(EVENT_ADD_1, 15s);
        }
    }

private:
    EventMap _events;
};

// 103697 - Seeping Fog
struct npc_seeping_fog : public ScriptedAI
{
    npc_seeping_fog(Creature* creature) : ScriptedAI(creature) { }

    void JustAppeared() override
    {
        me->SetReactState(REACT_PASSIVE);
        me->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
        me->SetUnitFlag(UNIT_FLAG_UNINTERACTIBLE);
        me->SetSpeedRate(MOVE_WALK, 0.5f);
        DoCastSelf(SPELL_SEEPING_FOG_AREA, true);
        me->GetMotionMaster()->MoveRandom(15.0f);
    }

    void UpdateAI(uint32 /*diff*/) override { }
};

// 205281 - Energize (Long, DNT)
// 205282 - Energize (Short, DNT)
class spell_dragons_of_nightmare_energize : public AuraScript
{
    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        if (Creature* dragon = GetTarget()->ToCreature())
            if (dragon->IsAIEnabled())
                dragon->AI()->DoAction(ACTION_ENERGIZE);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_dragons_of_nightmare_energize::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 203102 - Mark of Ysondre
// 203121 - Mark of Taerar
// 203124 - Mark of Lethon
// 203125 - Mark of Emeriss
class spell_dragons_of_nightmare_mark : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SLUMBERING_NIGHTMARE });
    }

    void HandleApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (GetStackAmount() >= 10)
            GetTarget()->CastSpell(GetTarget(), SPELL_SLUMBERING_NIGHTMARE, true);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_dragons_of_nightmare_mark::HandleApply, EFFECT_0, SPELL_AURA_DUMMY,
            AURA_EFFECT_HANDLE_REAL_OR_REAPPLY_MASK);
    }
};

// 203147 - Nightmare Blast -> 203151
// 207573 - Call Defiled Spirit -> 203766
// 205331 - Seeping Fog -> 205332
// 204030 - Shadow Burst -> 204040
// 205329 - Gloom -> 205866
// The picked player is hit with the real spell
class spell_dragons_of_nightmare_pick_target : public SpellScript
{
public:
    spell_dragons_of_nightmare_pick_target(uint32 spellId, Targets areaTarget) : _spellId(spellId), _areaTarget(areaTarget) { }

private:
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ _spellId });
    }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        targets.remove_if([](WorldObject const* target) { return !target->IsPlayer(); });
    }

    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        GetCaster()->CastSpell(GetHitUnit(), _spellId, true);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_dragons_of_nightmare_pick_target::FilterTargets, EFFECT_0, _areaTarget);
        OnEffectHitTarget += SpellEffectFn(spell_dragons_of_nightmare_pick_target::HandleHit, EFFECT_0, SPELL_EFFECT_DUMMY);
    }

    uint32 _spellId;
    Targets _areaTarget;
};

// 204078 - Bellowing Roar
// "Every unit" by client data, meant for every player
class spell_dragons_of_nightmare_players_only : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        targets.remove_if([](WorldObject const* target) { return !target->IsPlayer(); });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_dragons_of_nightmare_players_only::FilterTargets, EFFECT_ALL,
            TARGET_UNIT_SRC_AREA_ENTRY);
    }
};

// 205172 - Bellowing Roar (Taerar in the air)
class spell_taerar_bellowing_roar_periodic : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_BELLOWING_ROAR });
    }

    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        GetTarget()->CastSpell(GetTarget(), SPELL_BELLOWING_ROAR);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_taerar_bellowing_roar_periodic::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 203888 - Siphon Spirit
class spell_lethon_siphon_spirit : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SIPHON_SPIRIT_SUMMON });
    }

    // a fragment of the player's soul appears next to him and walks to Lethon
    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        GetHitUnit()->CastSpell(GetHitUnit(), SPELL_SIPHON_SPIRIT_SUMMON, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_lethon_siphon_spirit::HandleHit, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 204040 - Shadow Burst
class spell_lethon_shadow_burst : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHADOW_BURST_DAMAGE });
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (GetTargetApplication()->GetRemoveMode() != AURA_REMOVE_BY_EXPIRE)
            return;

        GetTarget()->CastSpell(GetTarget(), SPELL_SHADOW_BURST_DAMAGE, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetOriginalCaster(GetCasterGUID()));
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_lethon_shadow_burst::HandleRemove, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 204044 - Shadow Burst
class spell_lethon_shadow_burst_damage : public SpellScript
{
    // the three players nearest to the marked one
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        Unit* caster = GetCaster();
        targets.remove_if([](WorldObject const* target) { return !target->IsPlayer(); });
        targets.sort([caster](WorldObject const* left, WorldObject const* right) { return caster->GetDistance(left) < caster->GetDistance(right); });
        if (targets.size() > 3)
            targets.resize(3);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_lethon_shadow_burst_damage::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENTRY);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_lethon_shadow_burst_damage::FilterTargets, EFFECT_1, TARGET_UNIT_SRC_AREA_ALLY);
    }
};

// 203686 - Nightmare Bloom
class spell_ysondre_nightmare_bloom : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_NIGHTMARE_BLOOM_SUMMON, SPELL_NIGHTMARE_BLOOM_DAMAGE });
    }

    // nobody stands in the bloom: a Dread Horror grows out of it
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        targets.remove_if([](WorldObject const* target) { return !target->IsPlayer(); });
        if (targets.empty())
            GetCaster()->CastSpell(GetCaster(), SPELL_NIGHTMARE_BLOOM_SUMMON, true);
    }

    void HandleHit()
    {
        GetCaster()->CastSpell(GetHitUnit(), SPELL_NIGHTMARE_BLOOM_DAMAGE, true);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_ysondre_nightmare_bloom::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
        OnHit += SpellHitFn(spell_ysondre_nightmare_bloom::HandleHit);
    }
};

// 205337 - Seeping Fog (areatrigger 6108): whoever touches the fog falls asleep
struct at_taerar_seeping_fog : AreaTriggerAI
{
    using AreaTriggerAI::AreaTriggerAI;

    void OnUnitEnter(Unit* unit) override
    {
        if (!unit->IsPlayer() || unit->HasAura(SPELL_SEEPING_FOG_SLEEP))
            return;

        if (Unit* caster = at->GetCaster())
            caster->CastSpell(unit, SPELL_SEEPING_FOG_SLEEP, true);
    }
};

// 204729 - Wasting Dread (areatrigger 6052): players within 5 yards of a Dread Horror deal less damage
struct at_dread_horror_wasting_dread : AreaTriggerAI
{
    using AreaTriggerAI::AreaTriggerAI;

    void OnUnitEnter(Unit* unit) override
    {
        if (!unit->IsPlayer())
            return;

        if (Unit* caster = at->GetCaster())
            caster->CastSpell(unit, SPELL_WASTING_DREAD_DEBUFF, true);
    }

    void OnUnitExit(Unit* unit) override
    {
        unit->RemoveAurasDueToSpell(SPELL_WASTING_DREAD_DEBUFF, at->GetCasterGuid());
    }
};

void AddSC_boss_dragons_of_nightmare()
{
    RegisterEmeraldNightmareCreatureAI(boss_ysondre_en);
    RegisterEmeraldNightmareCreatureAI(boss_taerar_en);
    RegisterEmeraldNightmareCreatureAI(boss_lethon_en);
    RegisterEmeraldNightmareCreatureAI(boss_emeriss_en);
    RegisterEmeraldNightmareCreatureAI(npc_nightmare_bloom);
    RegisterEmeraldNightmareCreatureAI(npc_defiled_druid_spirit);
    RegisterEmeraldNightmareCreatureAI(npc_shade_of_taerar);
    RegisterEmeraldNightmareCreatureAI(npc_lethon_spirit_shade);
    RegisterEmeraldNightmareCreatureAI(npc_dread_horror);
    RegisterEmeraldNightmareCreatureAI(npc_essence_of_corruption);
    RegisterEmeraldNightmareCreatureAI(npc_seeping_fog);
    RegisterSpellScript(spell_dragons_of_nightmare_energize);
    RegisterSpellScript(spell_dragons_of_nightmare_mark);
    RegisterSpellScriptWithArgs(spell_dragons_of_nightmare_pick_target, "spell_ysondre_nightmare_blast", SPELL_NIGHTMARE_BLAST_MISSILE,
        TARGET_UNIT_SRC_AREA_ENEMY);
    RegisterSpellScriptWithArgs(spell_dragons_of_nightmare_pick_target, "spell_ysondre_call_defiled_spirit", SPELL_CALL_DEFILED_SPIRIT_SUMMON,
        TARGET_UNIT_SRC_AREA_ENEMY);
    RegisterSpellScriptWithArgs(spell_dragons_of_nightmare_pick_target, "spell_taerar_seeping_fog", SPELL_SEEPING_FOG_MISSILE,
        TARGET_UNIT_SRC_AREA_ENEMY);
    RegisterSpellScriptWithArgs(spell_dragons_of_nightmare_pick_target, "spell_lethon_shadow_burst_selector", SPELL_SHADOW_BURST_MARK,
        TARGET_UNIT_SRC_AREA_ENTRY);
    RegisterSpellScriptWithArgs(spell_dragons_of_nightmare_pick_target, "spell_lethon_gloom", SPELL_GLOOM_MISSILE,
        TARGET_UNIT_SRC_AREA_ENEMY);
    RegisterSpellScript(spell_dragons_of_nightmare_players_only);
    RegisterSpellScript(spell_taerar_bellowing_roar_periodic);
    RegisterSpellScript(spell_lethon_siphon_spirit);
    RegisterSpellScript(spell_lethon_shadow_burst);
    RegisterSpellScript(spell_lethon_shadow_burst_damage);
    RegisterSpellScript(spell_ysondre_nightmare_bloom);
    RegisterAreaTriggerAI(at_taerar_seeping_fog);
    RegisterAreaTriggerAI(at_dread_horror_wasting_dread);
}
