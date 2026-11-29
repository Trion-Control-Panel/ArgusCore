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
 * Ordered alphabetically using scriptname.
 * Scriptnames of files in this file should be prefixed with "npc_pet_sha_".
 */

#include "ScriptMgr.h"
#include "CellImpl.h"
#include "GridNotifiersImpl.h"
#include "ObjectAccessor.h"
#include "PassiveAI.h"
#include "PetAI.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "SpellHistory.h"
#include "SpellInfo.h"
#include "SpellMgr.h"

enum ShamanSpells
{
    SPELL_SHAMAN_ANGEREDEARTH             = 36213,
    SPELL_SHAMAN_FIREBLAST                = 57984,
    SPELL_SHAMAN_FIRENOVA                 = 12470,
    SPELL_SHAMAN_FIRESHIELD               = 13376,
    SPELL_SHAMAN_EARTHEN_SHIELD_ABSORB    = 201633,

    // totems
    SPELL_SHAMAN_ANCESTRAL_PROTECTION_AREA  = 207495,
    SPELL_SHAMAN_ANCESTRAL_PROTECTION       = 207498,
    SPELL_SHAMAN_CLOUDBURST_TOTEM_AURA      = 157504,
    SPELL_SHAMAN_EARTHGRAB_PERIODIC         = 116943,
    SPELL_SHAMAN_EMBER_TOTEM_AURA           = 210658,
    SPELL_SHAMAN_HEALING_TIDE_TOTEM         = 108280,
    SPELL_SHAMAN_HEALING_TIDE_HEAL          = 114942,
    SPELL_SHAMAN_LIQUID_MAGMA_PERIODIC      = 192226,
    SPELL_SHAMAN_RESONANCE_TOTEM_AURA       = 202192,
    SPELL_SHAMAN_STATIC_CHARGE              = 118905,
    SPELL_SHAMAN_STORM_TOTEM_AURA           = 210652,
    SPELL_SHAMAN_TAILWIND_TOTEM_AURA        = 210659,
    SPELL_SHAMAN_TOTEMIC_REVIVAL_AVAILABLE  = 255234,
    SPELL_SHAMAN_VOODOO_TOTEM_AREATRIGGER   = 196935,

    // Storm Elemental
    SPELL_SHAMAN_CALL_LIGHTNING             = 157348,
    SPELL_SHAMAN_WIND_GUST                  = 157331
};

enum ShamanEvents
{
    // Earth Elemental
    EVENT_SHAMAN_ANGEREDEARTH        = 1,
    // Fire Elemental
    EVENT_SHAMAN_FIRENOVA             = 1,
    EVENT_SHAMAN_FIRESHIELD           = 2,
    EVENT_SHAMAN_FIREBLAST            = 3,
    // Earthen Shield Totem
    EVENT_SHAMAN_EARTHEN_SHIELD_SCAN  = 1
};

struct npc_pet_shaman_earth_elemental : public ScriptedAI
{
    npc_pet_shaman_earth_elemental(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        _events.Reset();
        _events.ScheduleEvent(EVENT_SHAMAN_ANGEREDEARTH, 0s);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _events.Update(diff);

        if (_events.ExecuteEvent() == EVENT_SHAMAN_ANGEREDEARTH)
        {
            DoCastVictim(SPELL_SHAMAN_ANGEREDEARTH);
            _events.ScheduleEvent(EVENT_SHAMAN_ANGEREDEARTH, 5s, 20s);
        }
    }

private:
    EventMap _events;
};

struct npc_pet_shaman_fire_elemental : public ScriptedAI
{
    npc_pet_shaman_fire_elemental(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        _events.Reset();
        _events.ScheduleEvent(EVENT_SHAMAN_FIRENOVA, 5s, 20s);
        _events.ScheduleEvent(EVENT_SHAMAN_FIREBLAST, 5s, 20s);
        _events.ScheduleEvent(EVENT_SHAMAN_FIRESHIELD, 0s);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_SHAMAN_FIRENOVA:
                    DoCastVictim(SPELL_SHAMAN_FIRENOVA);
                    _events.ScheduleEvent(EVENT_SHAMAN_FIRENOVA, 5s, 20s);
                    break;
                case EVENT_SHAMAN_FIRESHIELD:
                    DoCastVictim(SPELL_SHAMAN_FIRESHIELD);
                    _events.ScheduleEvent(EVENT_SHAMAN_FIRESHIELD, 2s);
                    break;
                case EVENT_SHAMAN_FIREBLAST:
                    DoCastVictim(SPELL_SHAMAN_FIREBLAST);
                    _events.ScheduleEvent(EVENT_SHAMAN_FIREBLAST, 5s, 20s);
                    break;
                default:
                    break;
            }
        }
    }

private:
    EventMap _events;
};

// 198838 - Earthen Shield Totem (creature entry 100943, confirmed via ArgusCore's own base
// world DB dump - a VerifiedBuild row explicitly labels entry 100943 "Earthen Shield Totem"
// under a genuine Legion build number, not the later "Earthen Wall Totem" identity a plain web
// lookup alone would have suggested). Periodically re-applies the redirect-absorb buff
// (spell_sha_earthen_shield_absorb, in spell_shaman.cpp) to nearby grouped allies, matching
// this project's own established periodic-scan idiom (Paladin's Aura of Sacrifice) rather than
// the reference cores' AreaTrigger OnUnitEnter/OnUnitExit tracking.
struct npc_pet_shaman_earthen_shield_totem : public ScriptedAI
{
    npc_pet_shaman_earthen_shield_totem(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        _events.Reset();
        _events.ScheduleEvent(EVENT_SHAMAN_EARTHEN_SHIELD_SCAN, 1s);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        if (_events.ExecuteEvent() != EVENT_SHAMAN_EARTHEN_SHIELD_SCAN)
            return;

        _events.ScheduleEvent(EVENT_SHAMAN_EARTHEN_SHIELD_SCAN, 1s);

        Unit* owner = me->GetOwner();
        if (!owner)
            return;

        std::list<Unit*> targets;
        Trinity::AnyGroupedUnitInObjectRangeCheck check(me, owner, 10.0f, true);
        Trinity::UnitListSearcher<Trinity::AnyGroupedUnitInObjectRangeCheck> searcher(me, targets, check);
        Cell::VisitAllObjects(me, searcher, 10.0f);

        for (Unit* target : targets)
            owner->CastSpell(target, SPELL_SHAMAN_EARTHEN_SHIELD_ABSORB, true);
    }

private:
    EventMap _events;
};

// Totems that only keep one aura of their own up: the aura (an area aura for the owner, a periodic trigger or an
// areatrigger) does all the work, the totem has to cast it once when it appears.
//   60561 Earthgrab Totem     - 116943, pulses Earthgrab (64695) every 2 sec
//   78001 Cloudburst Totem    - 157504, collects the owner's healing (spell_sha_cloudburst_effect)
//   97369 Liquid Magma Totem  - 192226, hurls Liquid Magma (192223 -> 192231) every second
//  100099 Voodoo Totem        - 196935, the Hex areatrigger (areatrigger_sha_voodoo_totem)
//  102392 Resonance Totem     - 202192, 1 Maelstrom per second for the owner
//  106317 Storm Totem         - 210652, Elemental Overload chance for the owner
//  106319 Ember Totem         - 210658, Flame Shock damage for the owner
//  106321 Tailwind Totem      - 210659, haste for the owner
struct npc_pet_shaman_aura_totem : public NullCreatureAI
{
    npc_pet_shaman_aura_totem(Creature* creature, uint32 auraSpellId) : NullCreatureAI(creature), _auraSpellId(auraSpellId) { }

    void JustAppeared() override
    {
        me->CastSpell(me, _auraSpellId, true);
    }

private:
    uint32 _auraSpellId;
};

struct npc_pet_shaman_cloudburst_totem : public npc_pet_shaman_aura_totem
{
    npc_pet_shaman_cloudburst_totem(Creature* creature) : npc_pet_shaman_aura_totem(creature, SPELL_SHAMAN_CLOUDBURST_TOTEM_AURA) { }
};

struct npc_pet_shaman_earthgrab_totem : public npc_pet_shaman_aura_totem
{
    npc_pet_shaman_earthgrab_totem(Creature* creature) : npc_pet_shaman_aura_totem(creature, SPELL_SHAMAN_EARTHGRAB_PERIODIC) { }
};

struct npc_pet_shaman_ember_totem : public npc_pet_shaman_aura_totem
{
    npc_pet_shaman_ember_totem(Creature* creature) : npc_pet_shaman_aura_totem(creature, SPELL_SHAMAN_EMBER_TOTEM_AURA) { }
};

struct npc_pet_shaman_liquid_magma_totem : public npc_pet_shaman_aura_totem
{
    npc_pet_shaman_liquid_magma_totem(Creature* creature) : npc_pet_shaman_aura_totem(creature, SPELL_SHAMAN_LIQUID_MAGMA_PERIODIC) { }
};

struct npc_pet_shaman_resonance_totem : public npc_pet_shaman_aura_totem
{
    npc_pet_shaman_resonance_totem(Creature* creature) : npc_pet_shaman_aura_totem(creature, SPELL_SHAMAN_RESONANCE_TOTEM_AURA) { }
};

struct npc_pet_shaman_storm_totem : public npc_pet_shaman_aura_totem
{
    npc_pet_shaman_storm_totem(Creature* creature) : npc_pet_shaman_aura_totem(creature, SPELL_SHAMAN_STORM_TOTEM_AURA) { }
};

struct npc_pet_shaman_tailwind_totem : public npc_pet_shaman_aura_totem
{
    npc_pet_shaman_tailwind_totem(Creature* creature) : npc_pet_shaman_aura_totem(creature, SPELL_SHAMAN_TAILWIND_TOTEM_AURA) { }
};

struct npc_pet_shaman_voodoo_totem : public npc_pet_shaman_aura_totem
{
    npc_pet_shaman_voodoo_totem(Creature* creature) : npc_pet_shaman_aura_totem(creature, SPELL_SHAMAN_VOODOO_TOTEM_AREATRIGGER) { }
};

// 61245 - Lightning Surge Totem (192058)
// "Gathers electrical energy from the surrounding air and then explodes after $s2 sec to stun all enemies within
// $118905A1 yards": 2 sec, which is also the cast time of Static Charge (118905).
struct npc_pet_shaman_lightning_surge_totem : public NullCreatureAI
{
    static constexpr uint32 EXPLOSION_DELAY = 2000;

    npc_pet_shaman_lightning_surge_totem(Creature* creature) : NullCreatureAI(creature) { }

    void UpdateAI(uint32 diff) override
    {
        if (_exploded)
            return;

        if (_timer > diff)
        {
            _timer -= diff;
            return;
        }

        _exploded = true;
        me->CastSpell(me, SPELL_SHAMAN_STATIC_CHARGE, true);
    }

private:
    uint32 _timer = EXPLOSION_DELAY;
    bool _exploded = false;
};

// 59764 - Healing Tide Totem (108280)
// "Pulses every $t2 sec, healing all party or raid members within $114942A1 yards". The period is that of the periodic
// dummy the summon spell leaves on the shaman (2 sec). The heal is centred on its caster, so the totem has to cast it; a
// totem heals with its owner's spell power. The first pulse comes slightly early so that the fifth one still happens
// before the totem expires together with the 10 sec summon.
struct npc_pet_shaman_healing_tide_totem : public NullCreatureAI
{
    static constexpr uint32 FIRST_PULSE_MARGIN = 200;

    npc_pet_shaman_healing_tide_totem(Creature* creature) : NullCreatureAI(creature)
    {
        if (SpellInfo const* summonSpell = sSpellMgr->GetSpellInfo(SPELL_SHAMAN_HEALING_TIDE_TOTEM, DIFFICULTY_NONE))
            if (summonSpell->GetEffects().size() > size_t(EFFECT_1) && summonSpell->GetEffect(EFFECT_1).ApplyAuraPeriod > 0)
                _period = summonSpell->GetEffect(EFFECT_1).ApplyAuraPeriod;

        _timer = _period > FIRST_PULSE_MARGIN ? _period - FIRST_PULSE_MARGIN : _period;
    }

    void UpdateAI(uint32 diff) override
    {
        if (_timer > diff)
        {
            _timer -= diff;
            return;
        }

        uint32 overdue = diff - _timer;
        _timer = _period > overdue ? _period - overdue : 0;
        me->CastSpell(me, SPELL_SHAMAN_HEALING_TIDE_HEAL, true);
    }

private:
    uint32 _period = 2000;
    uint32 _timer = 0;
};

// 104818 - Ancestral Protection Totem (207399)
// "All allies within $207495s1 yards of the totem gain $207498s1% increased health. If an ally dies, the totem will be
// consumed to allow them to Reincarnate with $207553s1% health and mana."
// The client areatrigger of 207495 (SpellMiscId 6336) has no data in the reference dumps, so the totem looks for its allies
// itself once per second and gives them a short Ancestral Protection (207498) that lapses on its own when they leave.
// A protected ally who died gets Totemic Revival (255234, castable on the dead), which offers the resurrection
// (spell_sha_totemic_revival_available), and the totem is gone.
// Not done: "Cannot reincarnate an ally who dies to massive damage" - no threshold in client data.
// The totem only casts and reads; it never calls into another unit.
struct npc_pet_shaman_ancestral_protection_totem : public NullCreatureAI
{
    static constexpr uint32 SCAN_INTERVAL = 1000;
    static constexpr int32 PROTECTION_DURATION = 2500;

    npc_pet_shaman_ancestral_protection_totem(Creature* creature) : NullCreatureAI(creature)
    {
        if (SpellInfo const* areaSpell = sSpellMgr->GetSpellInfo(SPELL_SHAMAN_ANCESTRAL_PROTECTION_AREA, DIFFICULTY_NONE))
            if (!areaSpell->GetEffects().empty() && areaSpell->GetEffect(EFFECT_0).CalcValue() > 0)
                _range = float(areaSpell->GetEffect(EFFECT_0).CalcValue());
    }

    void UpdateAI(uint32 diff) override
    {
        if (_consumed)
            return;

        if (_timer > diff)
        {
            _timer -= diff;
            return;
        }

        _timer = SCAN_INTERVAL;

        for (ObjectGuid const& guid : _protectedPlayers)
        {
            Player* player = ObjectAccessor::GetPlayer(*me, guid);
            if (!player || player->IsAlive())
                continue;

            _consumed = true;
            me->CastSpell(player, SPELL_SHAMAN_TOTEMIC_REVIVAL_AVAILABLE, true);
            me->DespawnOrUnsummon();
            return;
        }

        _protectedPlayers.clear();

        std::list<Unit*> allies;
        Trinity::AnyFriendlyUnitInObjectRangeCheck check(me, me, _range);
        Trinity::UnitListSearcher<Trinity::AnyFriendlyUnitInObjectRangeCheck> searcher(me, allies, check);
        Cell::VisitAllObjects(me, searcher, _range);

        for (Unit* ally : allies)
        {
            if (ally == me || ally->IsTotem() || !ally->IsAlive())
                continue;

            me->CastSpell(ally, SPELL_SHAMAN_ANCESTRAL_PROTECTION, CastSpellExtraArgs(TRIGGERED_FULL_MASK)
                .AddSpellMod(SPELLVALUE_DURATION, PROTECTION_DURATION));

            if (ally->GetTypeId() == TYPEID_PLAYER)
                _protectedPlayers.insert(ally->GetGUID());
        }
    }

private:
    GuidUnorderedSet _protectedPlayers;
    float _range = 20.0f;
    uint32 _timer = 0;
    bool _consumed = false;
};

// 77936 - Greater Storm Elemental (192249 -> 157299)
// "Calls forth a Greater Storm Elemental to hurl gusts of wind that damage the Shaman's enemies and generate Maelstrom for
// the Shaman": Wind Gust (157331, 2 sec cast, spell_sha_wind_gust gives the Maelstrom) at the owner's target, and Call
// Lightning (157348, 10 sec cooldown, "leaving the Storm Elemental charged with energy") whenever it is ready.
// The elemental is a guardian of a player and may live on a partitioned map: the AI only reads its owner's target and casts
// from itself. The primal elemental (77942) is a controlled pet and keeps the pet AI.
struct npc_pet_shaman_storm_elemental : public PetAI
{
    static constexpr uint32 RETRY_INTERVAL = 250;

    npc_pet_shaman_storm_elemental(Creature* creature) : PetAI(creature) { }

    void UpdateAI(uint32 diff) override
    {
        if (_retryTimer > diff)
        {
            _retryTimer -= diff;
            return;
        }

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        _retryTimer = RETRY_INTERVAL;

        Unit* owner = me->GetOwner();
        if (!owner)
            return;

        // keep the current target until the owner selects another valid one
        Unit* target = ObjectAccessor::GetUnit(*me, _targetGUID);
        ObjectGuid ownerTargetGUID = owner->GetTarget();
        if (!ownerTargetGUID.IsEmpty() && ownerTargetGUID != _targetGUID)
            if (Unit* ownerTarget = ObjectAccessor::GetUnit(*me, ownerTargetGUID))
                if (me->IsValidAttackTarget(ownerTarget))
                    target = ownerTarget;

        if (!target || !me->IsValidAttackTarget(target))
            return;

        _targetGUID = target->GetGUID();
        if (!me->GetSpellHistory()->HasCooldown(SPELL_SHAMAN_CALL_LIGHTNING) && me->CastSpell(target, SPELL_SHAMAN_CALL_LIGHTNING) == SPELL_CAST_OK)
            return;

        me->CastSpell(target, SPELL_SHAMAN_WIND_GUST);
    }

private:
    ObjectGuid _targetGUID;
    uint32 _retryTimer = 0;
};

void AddSC_shaman_pet_scripts()
{
    RegisterCreatureAI(npc_pet_shaman_earth_elemental);
    RegisterCreatureAI(npc_pet_shaman_fire_elemental);
    RegisterCreatureAI(npc_pet_shaman_earthen_shield_totem);
    RegisterCreatureAI(npc_pet_shaman_ancestral_protection_totem);
    RegisterCreatureAI(npc_pet_shaman_cloudburst_totem);
    RegisterCreatureAI(npc_pet_shaman_earthgrab_totem);
    RegisterCreatureAI(npc_pet_shaman_ember_totem);
    RegisterCreatureAI(npc_pet_shaman_healing_tide_totem);
    RegisterCreatureAI(npc_pet_shaman_lightning_surge_totem);
    RegisterCreatureAI(npc_pet_shaman_liquid_magma_totem);
    RegisterCreatureAI(npc_pet_shaman_resonance_totem);
    RegisterCreatureAI(npc_pet_shaman_storm_elemental);
    RegisterCreatureAI(npc_pet_shaman_storm_totem);
    RegisterCreatureAI(npc_pet_shaman_tailwind_totem);
    RegisterCreatureAI(npc_pet_shaman_voodoo_totem);
}
