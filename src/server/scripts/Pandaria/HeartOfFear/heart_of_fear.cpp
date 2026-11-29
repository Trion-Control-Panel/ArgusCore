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
 * Heart of Fear: raid trash.
 *
 * Most trash mobs only cast a few spells on timers. They share hof_trash_ai, which runs a const per-mob table of
 * timed casts; mobs with extra behaviour (patrols, protection links, boss notifications) add it on top.
 */

#include "ScriptMgr.h"
#include "heart_of_fear.h"
#include "Containers.h"
#include "InstanceScript.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "SpellScript.h"
#include <array>
#include <cmath>
#include <span>

enum HoFTrashLocalEvents
{
    // Continue after the shared HoFTrashEvents so the ids never collide
    EVENT_MALTIK_UNSEEN_STRIKE_RETURN   = EVENT_ZEPHYR_MOVE + 1,
    EVENT_SHEKZEER_TRASH_BAND_OF_VALOR
};

enum HoFTrashLocalData
{
    DATA_AMBERCALLER_PROTECTED          = 1
};

enum HoFTrashLocalMisc
{
    DISPLAYID_ZEPHYR                    = 38493     // creature_template 63599, first model
};

enum class HoFTrashTarget : uint8
{
    Self,
    Victim,
    Random,
    Farthest
};

struct HoFTrashSpell
{
    uint32 EventId;
    uint32 SpellId;
    HoFTrashTarget Target;
    Milliseconds FirstMin;      // 0ms: not scheduled on engage (scheduled by the mob script itself)
    Milliseconds FirstMax;
    Milliseconds RepeatMin;
    Milliseconds RepeatMax;
    bool Triggered;
    bool HeroicOnly;
};

// Shared base: a table of timed casts, scheduled on engage and repeated
struct hof_trash_ai : public ScriptedAI
{
    hof_trash_ai(Creature* creature, std::span<HoFTrashSpell const> spells, uint32 mainHand = 0) : ScriptedAI(creature),
        _instance(creature->GetInstanceScript()), _spells(spells), _mainHand(mainHand) { }

    void Reset() override
    {
        _events.Reset();

        // The map's spawns have equipment_id 0, so the weapon comes from the script
        if (_mainHand)
            me->SetVirtualItem(0, _mainHand);
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        for (HoFTrashSpell const& spell : _spells)
        {
            if (spell.FirstMin == 0ms || (spell.HeroicOnly && !IsHeroic()))
                continue;

            ScheduleTimed(spell.EventId, spell.FirstMin, spell.FirstMax);
        }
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
            if (!ExecuteCustomEvent(eventId))
                ExecuteSpellEvent(eventId);

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

protected:
    // Mob specific events; return true when handled
    virtual bool ExecuteCustomEvent(uint32 /*eventId*/) { return false; }

    void ScheduleTimed(uint32 eventId, Milliseconds min, Milliseconds max)
    {
        if (min == max)
            _events.ScheduleEvent(eventId, min);
        else
            _events.ScheduleEvent(eventId, min, max);
    }

    Unit* SelectSpellTarget(HoFTrashTarget target)
    {
        switch (target)
        {
            case HoFTrashTarget::Self:
                return me;
            case HoFTrashTarget::Victim:
                return me->GetVictim();
            case HoFTrashTarget::Random:
                return SelectTarget(SelectTargetMethod::Random, 0);
            case HoFTrashTarget::Farthest:
                return SelectTarget(SelectTargetMethod::MaxDistance, 0);
            default:
                break;
        }
        return nullptr;
    }

    void ExecuteSpellEvent(uint32 eventId)
    {
        for (HoFTrashSpell const& spell : _spells)
        {
            if (spell.EventId != eventId)
                continue;

            if (Unit* target = SelectSpellTarget(spell.Target))
                me->CastSpell(target, spell.SpellId, spell.Triggered);

            ScheduleTimed(spell.EventId, spell.RepeatMin, spell.RepeatMax);
            return;
        }
    }

    EventMap _events;
    InstanceScript* _instance;

private:
    std::span<HoFTrashSpell const> _spells;
    uint32 _mainHand;
};

// Ta'yak comments when the trash of his Training Quarters dies
static void NotifyTayakTrashDied(InstanceScript* instance)
{
    if (!instance)
        return;

    if (Creature* tayak = instance->GetCreature(DATA_TAYAK))
        if (tayak->IsAlive() && tayak->IsAIEnabled())
            tayak->AI()->DoAction(ACTION_TAYAK_TALK_TRASH);
}

// Garalon shows up once the last Set'thik Zephyrian / Gustwing around him is dead
static void NotifyGaralonIfWindTrashDone(Creature* me, InstanceScript* instance)
{
    if (!instance)
        return;

    if (GetClosestCreatureWithEntry(me, NPC_SETTHIK_ZEPHYRIAN, 200.0f) || GetClosestCreatureWithEntry(me, NPC_SETTHIK_GUSTWING, 200.0f))
        return;

    if (Creature* garalon = instance->GetCreature(DATA_GARALON))
        if (garalon->IsAlive() && garalon->IsAIEnabled())
            garalon->AI()->DoAction(ACTION_GARALON_VISIBLE);
}

std::array<uint32, 3> const ShekzeerTrashEntries = { NPC_SETTHIK_WINDBLADE_TRASH, NPC_KORTHIK_WARSINGER, NPC_ZARTHIK_AUGURER };

// Band of Valor: one stack per other living Shek'zeer trash mob within 8 yards
static void UpdateShekzeerTrashBandOfValor(Creature* me)
{
    uint8 stacks = 0;
    for (uint32 entry : ShekzeerTrashEntries)
    {
        std::list<Creature*> adds;
        GetCreatureListWithEntryInGrid(adds, me, entry, 8.0f);
        for (Creature* add : adds)
            if (add != me && add->IsAlive())
                ++stacks;
    }

    if (!stacks)
    {
        me->RemoveAurasDueToSpell(SPELL_BAND_OF_VALOR);
        return;
    }

    Aura* aura = me->GetAura(SPELL_BAND_OF_VALOR);
    if (!aura)
        aura = me->AddAura(SPELL_BAND_OF_VALOR, me);

    if (aura && aura->GetStackAmount() != stacks)
        aura->SetStackAmount(stacks);
}

// Shek'zeer starts her intro once no trash of her antechamber is left
static void NotifyShekzeerIfTrashDone(Creature* me, InstanceScript* instance)
{
    if (!instance)
        return;

    for (uint32 entry : ShekzeerTrashEntries)
        if (GetClosestCreatureWithEntry(me, entry, 200.0f))
            return;

    if (Creature* shekzeer = instance->GetCreature(DATA_SHEKZEER))
        if (shekzeer->IsAlive() && shekzeer->IsAIEnabled())
            shekzeer->AI()->DoAction(ACTION_SHEKZEER_COMBAT);
}

// 63048 - Kor'thik Slicer
std::array<HoFTrashSpell, 4> const KorthikSlicerSpells =
{{
    { EVENT_SLOW,               SPELL_SLOW,             HoFTrashTarget::Farthest,   3s,     3s,     40s,    40s,    true,   true    },
    { EVENT_ARTERIAL_SPIRIT,    SPELL_ARTERIAL_SPIRIT,  HoFTrashTarget::Farthest,   10s,    10s,    20s,    20s,    true,   false   },
    { EVENT_VITAL_STRIKES,      SPELL_VITAL_STRIKES,    HoFTrashTarget::Self,       5s,     5s,     20s,    20s,    true,   false   },
    { EVENT_GOUGE_THROAT,       SPELL_GOUGE_THROAT,     HoFTrashTarget::Farthest,   0ms,    0ms,    32s,    32s,    true,   false   }
}};

struct mob_kor_thik_slicer : public hof_trash_ai
{
    mob_kor_thik_slicer(Creature* creature) : hof_trash_ai(creature, KorthikSlicerSpells, EQUIP_TRASH_4), _gougeScheduled(false) { }

    void Reset() override
    {
        hof_trash_ai::Reset();
        _gougeScheduled = false;
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        if (!_gougeScheduled && me->HealthBelowPctDamaged(25, damage))
        {
            _gougeScheduled = true;
            _events.ScheduleEvent(EVENT_GOUGE_THROAT, 12s);
        }
    }

private:
    bool _gougeScheduled;
};

// 63036 - Kor'thik Extremist
std::array<HoFTrashSpell, 2> const KorthikExtremistSpells =
{{
    { EVENT_SLOW,               SPELL_SLOW,             HoFTrashTarget::Farthest,   3s,     3s,     40s,    40s,    true,   true    },
    { EVENT_UNDYING_DEVOTION,   SPELL_UNDYING_DEVOTION, HoFTrashTarget::Self,       5s,     5s,     20s,    20s,    true,   false   }
}};

struct mob_kor_thik_extremist : public hof_trash_ai
{
    mob_kor_thik_extremist(Creature* creature) : hof_trash_ai(creature, KorthikExtremistSpells, EQUIP_TRASH_5) { }
};

// 63032 - Sra'thik Shield Master
std::array<HoFTrashSpell, 5> const SrathikShieldMasterSpells =
{{
    { EVENT_SLOW,                   SPELL_SLOW,                 HoFTrashTarget::Victim, 3s,     3s,     40s,    40s,    true,   true    },
    { EVENT_DISMANTLED_ARMOR,       SPELL_DISMANTLED_ARMOR,     HoFTrashTarget::Victim, 12s,    12s,    40s,    40s,    true,   false   },
    { EVENT_MASS_SPELL_REFLEXION,   SPELL_MASS_SPELL_REFLEXION, HoFTrashTarget::Self,   19s,    19s,    40s,    40s,    true,   false   },
    { EVENT_SHIELD_SLAM,            SPELL_SHIELD_SLAM,          HoFTrashTarget::Victim, 26s,    26s,    40s,    40s,    true,   false   },
    { EVENT_STUNNING_STRIKE,        SPELL_STUNNING_STRIKE,      HoFTrashTarget::Victim, 35s,    35s,    40s,    40s,    true,   false   }
}};

struct mob_sra_thik_shield_master : public hof_trash_ai
{
    mob_sra_thik_shield_master(Creature* creature) : hof_trash_ai(creature, SrathikShieldMasterSpells, EQUIP_TRASH_6) { }
};

// 63049 - Set'thik Swiftblade
std::array<HoFTrashSpell, 3> const SetthikSwiftbladeSpells =
{{
    { EVENT_SLOW,               SPELL_SLOW,             HoFTrashTarget::Victim,     3s,     3s,     40s,    40s,    true,   true    },
    { EVENT_BLURRING_SLASH,     SPELL_BLURRING_SLASH,   HoFTrashTarget::Victim,     7s,     7s,     22s,    22s,    true,   false   },
    { EVENT_RIPOSTE,            SPELL_RIPOSTE,          HoFTrashTarget::Victim,     12s,    12s,    22s,    22s,    true,   false   }
}};

struct mob_set_thik_swiftblade : public hof_trash_ai
{
    mob_set_thik_swiftblade(Creature* creature) : hof_trash_ai(creature, SetthikSwiftbladeSpells, EQUIP_TRASH_7) { }
};

// 63853 - Zar'thik Supplicant (Slow on heroic)
std::array<HoFTrashSpell, 2> const ZarthikSupplicantSpells =
{{
    { EVENT_SLOW,               SPELL_SLOW,             HoFTrashTarget::Victim,     3s,     3s,     40s,    40s,    true,   true    },
    { EVENT_MASH_AND_GNASH,     SPELL_MASH_AND_GNASH,   HoFTrashTarget::Self,       12s,    12s,    22s,    22s,    true,   false   }
}};

// 66181 / 67177 - Zar'thik Supplicant
std::array<HoFTrashSpell, 1> const ZarthikSupplicantOtherSpells =
{{
    { EVENT_MASH_AND_GNASH,     SPELL_MASH_AND_GNASH,   HoFTrashTarget::Self,       12s,    12s,    22s,    22s,    true,   false   }
}};

static std::span<HoFTrashSpell const> SelectZarthikSupplicantSpells(Creature const* creature)
{
    if (creature->GetEntry() == NPC_ZARTHIK_SUPPLICANT)
        return ZarthikSupplicantSpells;
    return ZarthikSupplicantOtherSpells;
}

// 63853 / 66181 / 67177 - Zar'thik Supplicant
struct mob_zar_thik_supplicant : public hof_trash_ai
{
    mob_zar_thik_supplicant(Creature* creature) : hof_trash_ai(creature, SelectZarthikSupplicantSpells(creature)) { }
};

// 63030 - Enslaved Bonesmasher
std::array<HoFTrashSpell, 2> const EnslavedBonesmasherSpells =
{{
    { EVENT_SLOW,               SPELL_SLOW,             HoFTrashTarget::Victim,     3s,     3s,     40s,    40s,    true,   true    },
    { EVENT_JAWBONE_SLAM,       SPELL_JAWBONE_SLAM,     HoFTrashTarget::Victim,     7s,     7s,     22s,    22s,    true,   false   }
}};

struct mob_enslaved_bonesmasher : public hof_trash_ai
{
    mob_enslaved_bonesmasher(Creature* creature) : hof_trash_ai(creature, EnslavedBonesmasherSpells, EQUIP_TRASH_8) { }
};

// 64358 - Set'thik Tempest
std::array<HoFTrashSpell, 1> const SetthikTempestSpells =
{{
    { EVENT_WIND_SLASH,         SPELL_WIND_SLASH,       HoFTrashTarget::Victim,     7s,     7s,     40s,    40s,    true,   false   }
}};

struct mob_set_thik_tempest : public hof_trash_ai
{
    mob_set_thik_tempest(Creature* creature) : hof_trash_ai(creature, SetthikTempestSpells, EQUIP_TRASH_4) { }

    void JustDied(Unit* /*killer*/) override
    {
        NotifyTayakTrashDied(_instance);
    }
};

// 63031 - Set'thik Fanatic
std::array<HoFTrashSpell, 3> const SetthikFanaticSpells =
{{
    { EVENT_SLOW,               SPELL_SLOW,             HoFTrashTarget::Victim,     3s,     3s,     40s,    40s,    true,   true    },
    { EVENT_GALE_FORCE_WINDS,   SPELL_GALE_FORCE_WINDS, HoFTrashTarget::Victim,     7s,     7s,     22s,    22s,    true,   false   },
    { EVENT_WINDBURST,          SPELL_WINDBURST,        HoFTrashTarget::Victim,     15s,    15s,    22s,    22s,    true,   false   }
}};

struct mob_set_thik_fanatic : public hof_trash_ai
{
    mob_set_thik_fanatic(Creature* creature) : hof_trash_ai(creature, SetthikFanaticSpells) { }
};

// 63593 - Set'thik Zephyrian
std::array<HoFTrashSpell, 1> const SetthikZephyrianSpells =
{{
    { EVENT_SUMMON_ZEPHYR,      SPELL_SUMMON_ZEPHYR,    HoFTrashTarget::Self,       4s,     4s,     22s,    22s,    true,   false   }
}};

struct mob_set_thik_zephyrian : public hof_trash_ai
{
    mob_set_thik_zephyrian(Creature* creature) : hof_trash_ai(creature, SetthikZephyrianSpells, EQUIP_TRASH_2) { }

    void JustDied(Unit* /*killer*/) override
    {
        NotifyGaralonIfWindTrashDone(me, _instance);
    }
};

// 64353 - Set'thik Gale-Slicer
std::array<HoFTrashSpell, 1> const SetthikGaleSlicerSpells =
{{
    { EVENT_SWIFT_STEP,         SPELL_SWIFT_STEP,       HoFTrashTarget::Victim,     4s,     4s,     22s,    22s,    true,   false   }
}};

struct mob_set_thik_gale_slicer : public hof_trash_ai
{
    mob_set_thik_gale_slicer(Creature* creature) : hof_trash_ai(creature, SetthikGaleSlicerSpells, EQUIP_TRASH_7) { }

    void JustDied(Unit* /*killer*/) override
    {
        NotifyTayakTrashDied(_instance);
    }
};

// 64338 - Instructor Kli'thak <Keeper of Wind Step>
std::array<HoFTrashSpell, 1> const InstructorKlithakSpells =
{{
    { EVENT_WIND_STEP,          SPELL_WIND_STEP_TP,     HoFTrashTarget::Victim,     15s,    15s,    22s,    22s,    true,   false   }
}};

struct mob_instructor_kli_thak : public hof_trash_ai
{
    mob_instructor_kli_thak(Creature* creature) : hof_trash_ai(creature, InstructorKlithakSpells, EQUIP_TRASH_7) { }

    void JustDied(Unit* /*killer*/) override
    {
        NotifyTayakTrashDied(_instance);
    }
};

// 64339 - Instructor Tak'thok <Keeper of Overwhelming Assault>
std::array<HoFTrashSpell, 1> const InstructorTakthokSpells =
{{
    { EVENT_OVERWHELMING_ASSAULT, SPELL_OVERWHELMING_ASS, HoFTrashTarget::Victim,   4s,     4s,     22s,    22s,    true,   false   }
}};

struct mob_instructor_tak_thok : public hof_trash_ai
{
    mob_instructor_tak_thok(Creature* creature) : hof_trash_ai(creature, InstructorTakthokSpells, EQUIP_TRASH_6) { }

    void JustDied(Unit* /*killer*/) override
    {
        NotifyTayakTrashDied(_instance);
    }
};

// 64340 - Instructor Maltik <Keeper of Unseen Strike>
std::array<HoFTrashSpell, 0> const InstructorMaltikSpells = { };

struct mob_instructor_maltik : public hof_trash_ai
{
    mob_instructor_maltik(Creature* creature) : hof_trash_ai(creature, InstructorMaltikSpells, EQUIP_TRASH_1) { }

    void Reset() override
    {
        hof_trash_ai::Reset();
        _tankGuid.Clear();
        me->SetReactState(REACT_AGGRESSIVE);
    }

    void JustEngagedWith(Unit* who) override
    {
        hof_trash_ai::JustEngagedWith(who);
        _events.ScheduleEvent(EVENT_TRASH_UNSEEN_STRIKE, 15s);
    }

    void JustDied(Unit* /*killer*/) override
    {
        NotifyTayakTrashDied(_instance);
    }

protected:
    bool ExecuteCustomEvent(uint32 eventId) override
    {
        switch (eventId)
        {
            case EVENT_TRASH_UNSEEN_STRIKE:
                // Same sequence as Ta'yak: the strike aura makes him unattackable, marks the target (triggered) and
                // hits it after 5 seconds; he runs to the target meanwhile and goes back to the tank afterwards
                if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0))
                {
                    _tankGuid = me->GetVictim() ? me->GetVictim()->GetGUID() : ObjectGuid::Empty;
                    me->CastSpell(target, SPELL_UNSEEN_STRIKE_TR, true);
                    me->SetReactState(REACT_PASSIVE);
                    me->GetMotionMaster()->MoveChase(target);
                    _events.ScheduleEvent(EVENT_MALTIK_UNSEEN_STRIKE_RETURN, 5500ms);
                }
                _events.ScheduleEvent(EVENT_TRASH_UNSEEN_STRIKE, 22s);
                return true;
            case EVENT_MALTIK_UNSEEN_STRIKE_RETURN:
                me->SetReactState(REACT_AGGRESSIVE);
                if (Unit* tank = ObjectAccessor::GetUnit(*me, _tankGuid))
                    if (tank->IsAlive() && me->IsValidAttackTarget(tank))
                        AttackStart(tank);
                _tankGuid.Clear();
                return true;
            default:
                break;
        }
        return false;
    }

private:
    ObjectGuid _tankGuid;
};

// 64341 - Instructor Zarik <Keeper of Tempest Slash>
std::array<HoFTrashSpell, 1> const InstructorZarikSpells =
{{
    { EVENT_TRASH_TEMPEST_SLASH, SPELL_TEMPEST_SLASH,   HoFTrashTarget::Self,       15s,    15s,    22s,    22s,    false,  false   }
}};

struct mob_instructor_zarik : public hof_trash_ai
{
    mob_instructor_zarik(Creature* creature) : hof_trash_ai(creature, InstructorZarikSpells, EQUIP_TRASH_4) { }

    void JustDied(Unit* /*killer*/) override
    {
        NotifyTayakTrashDied(_instance);
    }
};

// 63035 - Zar'thik Zealot
std::array<HoFTrashSpell, 2> const ZarthikZealotSpells =
{{
    { EVENT_SLOW,               SPELL_SLOW,             HoFTrashTarget::Farthest,   3s,     3s,     40s,    40s,    true,   true    },
    { EVENT_ZEALOUS_RUSH,       SPELL_ZEALOUS_RUSH,     HoFTrashTarget::Random,     7s,     7s,     22s,    22s,    true,   false   }
}};

struct mob_zar_thik_zealot : public hof_trash_ai
{
    mob_zar_thik_zealot(Creature* creature) : hof_trash_ai(creature, ZarthikZealotSpells, EQUIP_TRASH_9) { }
};

// 64357 - Kor'thik Swarmer
std::array<HoFTrashSpell, 1> const KorthikSwarmerSpells =
{{
    { EVENT_UNDERWHELMING_ASSAULT, SPELL_UNDERWHELMING_ASSAULT, HoFTrashTarget::Victim, 4s,  4s,     22s,    22s,    true,   false   }
}};

struct mob_kor_thik_swarmer : public hof_trash_ai
{
    mob_kor_thik_swarmer(Creature* creature) : hof_trash_ai(creature, KorthikSwarmerSpells, EQUIP_TRASH_6) { }

    void JustDied(Unit* /*killer*/) override
    {
        NotifyTayakTrashDied(_instance);
    }
};

// 63592 - Set'thik Gustwing
std::array<HoFTrashSpell, 1> const SetthikGustwingSpells =
{{
    { EVENT_GUST,               SPELL_GUST,             HoFTrashTarget::Random,     3s,     3s,     22s,    22s,    true,   false   }
}};

struct mob_set_thik_gustwing : public hof_trash_ai
{
    mob_set_thik_gustwing(Creature* creature) : hof_trash_ai(creature, SetthikGustwingSpells, EQUIP_TRASH_3) { }

    void JustDied(Unit* /*killer*/) override
    {
        NotifyGaralonIfWindTrashDone(me, _instance);
    }
};

// 64355 - Kor'thik Silentwing
std::array<HoFTrashSpell, 1> const KorthikSilentwingSpells =
{{
    { EVENT_ALMOST_UNSEEN_STRIKE, SPELL_ALMOST_UNSEEN_STRIKE, HoFTrashTarget::Victim, 15s,  15s,    22s,    22s,    true,   false   }
}};

struct mob_kor_thik_silentwing : public hof_trash_ai
{
    mob_kor_thik_silentwing(Creature* creature) : hof_trash_ai(creature, KorthikSilentwingSpells, EQUIP_TRASH_1) { }

    void JustDied(Unit* /*killer*/) override
    {
        NotifyTayakTrashDied(_instance);
    }
};

// Un'sok's room: corners walked around by the low Coagulated Amber, and the two ends of the diagonal walked by the high one
Position const UnsokRoomCorners[4] =
{
    { -2440.82f, 662.18f, 581.55f, 0.0f },  // NE - starting point for 63597
    { -2513.15f, 662.18f, 581.55f, 0.0f },  // SE - starting point for 63594
    { -2513.15f, 734.44f, 581.55f, 0.0f },  // SW
    { -2440.82f, 734.44f, 581.55f, 0.0f }   // NW
};

Position const UnsokRoomDiagonal[2] =
{
    { -2409.33f, 630.0f, 582.92f, 0.0f },
    { -2549.87f, 770.0f, 582.92f, 0.0f }
};

uint32 constexpr POINT_AMBER_CORNER_BASE   = 1;    // 1..4
uint32 constexpr POINT_AMBER_DIAGONAL_BASE = 10;   // 10..11

// 63594 / 63597 - Coagulated Amber
struct mob_coagulated_amber : public ScriptedAI
{
    mob_coagulated_amber(Creature* creature) : ScriptedAI(creature), _point(0), _clockwise(false), _turning(false), _walkTimer(0ms) { }

    void Reset() override
    {
        // After an evade the patrol restarts from JustReachedHome
        _walkTimer = me->HasUnitState(UNIT_STATE_EVADE) ? 0ms : 1ms;
        InitPatrol();
    }

    void JustReachedHome() override
    {
        InitPatrol();
        _walkTimer = 1ms;
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type != POINT_MOTION_TYPE)
            return;

        if (id >= POINT_AMBER_CORNER_BASE && id < POINT_AMBER_CORNER_BASE + 4)
            _point = (_point + (_clockwise ? 1 : 3)) % 4;
        else if (id >= POINT_AMBER_DIAGONAL_BASE && id < POINT_AMBER_DIAGONAL_BASE + 2)
            _point = 1 - _point;
        else
            return;

        _walkTimer = 1ms;
    }

    void JustDied(Unit* /*killer*/) override
    {
        // Explodes on death
        DoCastSelf(SPELL_BURST, true);
    }

    void UpdateAI(uint32 diff) override
    {
        if (_walkTimer > 0ms && !IsEngaged())
        {
            if (_walkTimer > Milliseconds(diff))
                _walkTimer -= Milliseconds(diff);
            else
            {
                _walkTimer = 0ms;
                MoveToNextPoint();
            }
        }

        UpdateVictim();
    }

private:
    void InitPatrol()
    {
        Position const& home = me->GetHomePosition();
        _turning = home.GetPositionZ() < 582.0f;
        _clockwise = me->GetEntry() == NPC_COAGULATED_AMBER;

        if (_turning)
            _point = _clockwise ? 1 : 2;
        else
            _point = home.GetPositionY() > 700.0f ? 0 : 1;
    }

    void MoveToNextPoint()
    {
        if (_turning)
            me->GetMotionMaster()->MovePoint(POINT_AMBER_CORNER_BASE + _point, UnsokRoomCorners[_point]);
        else
            me->GetMotionMaster()->MovePoint(POINT_AMBER_DIAGONAL_BASE + _point, UnsokRoomDiagonal[_point]);
    }

    uint8 _point;
    bool _clockwise;
    bool _turning;
    Milliseconds _walkTimer;
};

// 63599 - Zephyr (summoned by Set'thik Zephyrian 63593 through Summon Zephyr 124085)
struct mob_hof_zephyr : public ScriptedAI
{
    mob_hof_zephyr(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        _events.Reset();
        me->SetDisplayId(DISPLAYID_ZEPHYR);
        me->SetSpeedRate(MOVE_RUN, 5.0f);
        me->SetReactState(REACT_PASSIVE);
        DoCastSelf(SPELL_ZEPHYR);
        me->DespawnOrUnsummon(30s);
        _events.ScheduleEvent(EVENT_ZEPHYR_MOVE, 500ms);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        if (_events.ExecuteEvent() == EVENT_ZEPHYR_MOVE)
        {
            // Travels 100 yards straight ahead
            float orientation = me->GetOrientation();
            Position dest(me->GetPositionX() + 100.0f * std::cos(orientation), me->GetPositionY() + 100.0f * std::sin(orientation),
                me->GetPositionZ(), orientation);
            me->GetMotionMaster()->MovePoint(0, dest);
        }
    }

private:
    EventMap _events;
};

// 64916 - Kor'thik Swarmguard
struct mob_korthik_swarmguard : public ScriptedAI
{
    mob_korthik_swarmguard(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        _events.Reset();
        _protectedAmbercallerGuid.Clear();
        me->SetReactState(REACT_AGGRESSIVE);
        me->SetVirtualItem(0, EQUIP_TRASH_7);
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_CARAPACE, 2s);

        // Protect the closest Sra'thik Ambercaller that nobody protects yet
        std::list<Creature*> ambercallers;
        GetCreatureListWithEntryInGrid(ambercallers, me, NPC_SRATHIK_AMBERCALLER, 50.0f);
        ambercallers.sort(Trinity::ObjectDistanceOrderPred(me));

        for (Creature* ambercaller : ambercallers)
        {
            if (!ambercaller->IsAlive() || !ambercaller->IsAIEnabled() || ambercaller->AI()->GetData(DATA_AMBERCALLER_PROTECTED))
                continue;

            _protectedAmbercallerGuid = ambercaller->GetGUID();
            DoCast(ambercaller, SPELL_SWARMGUARDS_AEGIS);
            ambercaller->AI()->DoAction(ACTION_AMBER_VOLLEY);
            break;
        }
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _events.Update(diff);

        // Separation Anxiety while the protected Ambercaller is dead, missing or farther than 30 yards
        Creature* ambercaller = ObjectAccessor::GetCreature(*me, _protectedAmbercallerGuid);
        if (!ambercaller || !ambercaller->IsAlive() || me->GetDistance(ambercaller) > 30.0f)
        {
            if (!me->HasAura(SPELL_SEPARATION_ANXIETY))
                DoCastSelf(SPELL_SEPARATION_ANXIETY, true);
        }
        else if (me->HasAura(SPELL_SEPARATION_ANXIETY))
            me->RemoveAurasDueToSpell(SPELL_SEPARATION_ANXIETY);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = _events.ExecuteEvent())
        {
            if (eventId == EVENT_CARAPACE)
            {
                DoCastSelf(SPELL_CARAPACE);
                _events.ScheduleEvent(EVENT_CARAPACE, 10s, 20s);
            }
        }
    }

private:
    EventMap _events;
    ObjectGuid _protectedAmbercallerGuid;
};

// 64917 - Sra'thik Ambercaller
struct mob_srathik_ambercaller : public ScriptedAI
{
    mob_srathik_ambercaller(Creature* creature) : ScriptedAI(creature), _protected(false) { }

    void Reset() override
    {
        _events.Reset();
        _protected = false;
        me->SetReactState(REACT_PASSIVE);
        me->SetVirtualItem(0, EQUIP_TRASH_9);
    }

    void DoAction(int32 action) override
    {
        if (action != ACTION_AMBER_VOLLEY || _protected)
            return;

        _protected = true;
        DoCastSelf(SPELL_AMBER_VOLLEY);
        _events.ScheduleEvent(EVENT_AMBER_VOLLEY, 2s);
    }

    uint32 GetData(uint32 type) const override
    {
        if (type == DATA_AMBERCALLER_PROTECTED)
            return _protected ? 1 : 0;
        return 0;
    }

    void UpdateAI(uint32 diff) override
    {
        // Passive: never melees. Evades (and resets) through UpdateVictim once out of combat.
        if (IsEngaged() && !UpdateVictim())
            return;

        if (!_protected)
            return;

        _events.Update(diff);

        if (_events.ExecuteEvent() == EVENT_AMBER_VOLLEY)
        {
            std::list<Player*> players;
            GetPlayerListInGrid(players, me, 100.0f);
            players.remove_if([](Player const* player) { return player->IsGameMaster(); });

            if (players.empty())
            {
                // Everybody is gone or dead: stop volleying
                _events.Reset();
                _protected = false;
                me->RemoveAurasDueToSpell(SPELL_AMBER_VOLLEY);
                return;
            }

            me->CastSpell(Trinity::Containers::SelectRandomContainerElement(players), SPELL_AMBER_VOLLEY_MISSILE, true);
            _events.ScheduleEvent(EVENT_AMBER_VOLLEY, IsLFR() ? 3s : Is25ManRaid() ? 2s : 5s);
        }
    }

private:
    EventMap _events;
    bool _protected;
};

// Atrium patrol of the Kor'thik Fleshrender
Position const AtriumPath[9] =
{
    { -2429.16f, 431.90f, 554.52f, 0.0f },
    { -2417.22f, 456.37f, 554.52f, 0.0f },
    { -2417.60f, 498.18f, 554.52f, 0.0f },
    { -2436.80f, 524.51f, 554.52f, 0.0f },
    { -2451.77f, 531.64f, 554.52f, 0.0f },
    { -2504.65f, 534.39f, 554.52f, 0.0f },
    { -2538.70f, 508.50f, 554.52f, 0.0f },
    { -2543.00f, 454.06f, 554.52f, 0.0f },
    { -2528.75f, 432.90f, 554.52f, 0.0f }
};

int8 constexpr ATRIUM_PATH_LAST = 8;

std::array<HoFTrashSpell, 2> const KorthikFleshrenderSpells =
{{
    { EVENT_GREVIOUS_WHIRL,     SPELL_GREVIOUS_WHIRL,   HoFTrashTarget::Victim,     5s,     5s,     20s,    20s,    true,   false   },
    { EVENT_MORTAL_REND,        SPELL_MORTAL_REND,      HoFTrashTarget::Victim,     12s,    12s,    20s,    20s,    true,   false   }
}};

// 64902 - Kor'thik Fleshrender
struct mob_korthik_fleshrender : public hof_trash_ai
{
    mob_korthik_fleshrender(Creature* creature) : hof_trash_ai(creature, KorthikFleshrenderSpells, EQUIP_TAYAK_MELJARAK),
        _point(0), _direction(-1), _walkTimer(0ms) { }

    void Reset() override
    {
        hof_trash_ai::Reset();
        me->SetWalk(true);
        // After an evade the patrol restarts from JustReachedHome
        _walkTimer = me->HasUnitState(UNIT_STATE_EVADE) ? 0ms : 1ms;
        InitPatrol();
    }

    void JustReachedHome() override
    {
        me->SetWalk(true);
        InitPatrol();
        _walkTimer = 1ms;
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type != POINT_MOTION_TYPE || !id || id > uint32(ATRIUM_PATH_LAST) + 1)
            return;

        _point += _direction;
        // Walk the path back and forth
        if (_point < 0 || _point > ATRIUM_PATH_LAST)
        {
            _direction = -_direction;
            _point += 2 * _direction;
        }

        _walkTimer = 1ms;
    }

    void UpdateAI(uint32 diff) override
    {
        if (_walkTimer > 0ms && !IsEngaged())
        {
            if (_walkTimer > Milliseconds(diff))
                _walkTimer -= Milliseconds(diff);
            else
            {
                _walkTimer = 0ms;
                me->GetMotionMaster()->MovePoint(uint32(_point) + 1, AtriumPath[_point]);
            }
        }

        hof_trash_ai::UpdateAI(diff);
    }

private:
    void InitPatrol()
    {
        _point = me->GetHomePosition().GetPositionY() < 460.0f ? 0 : 1;
        _direction = -1;
    }

    int8 _point;
    int8 _direction;
    Milliseconds _walkTimer;
};

// 63569 - Amber Searsting
std::array<HoFTrashSpell, 2> const AmberSearstingSpells =
{{
    { EVENT_BURNING_STING,      SPELL_BURNING_STING,    HoFTrashTarget::Victim,     8s,     8s,     15s,    15s,    true,   false   },
    { EVENT_SEARING_SLASH,      SPELL_SEARING_SLASH,    HoFTrashTarget::Self,       4s,     4s,     12s,    12s,    false,  false   }
}};

struct mob_amber_searsting : public hof_trash_ai
{
    mob_amber_searsting(Creature* creature) : hof_trash_ai(creature, AmberSearstingSpells) { }
};

// 63568 - Amber-Ridden Mushan
std::array<HoFTrashSpell, 2> const AmberriddenMushanSpells =
{{
    { EVENT_AMBER_SPEW,         SPELL_AMBER_SPEW,       HoFTrashTarget::Self,       9s,     9s,     10s,    10s,    false,  false   },
    { EVENT_SLAM,               SPELL_SLAM,             HoFTrashTarget::Self,       4s,     4s,     22s,    22s,    false,  false   }
}};

struct mob_amberridden_mushan : public hof_trash_ai
{
    mob_amberridden_mushan(Creature* creature) : hof_trash_ai(creature, AmberriddenMushanSpells) { }
};

// 63570 - Sra'thik Pool-Tender
std::array<HoFTrashSpell, 0> const SrathikPooltenderSpells = { };

struct mob_srathik_pooltender : public hof_trash_ai
{
    mob_srathik_pooltender(Creature* creature) : hof_trash_ai(creature, SrathikPooltenderSpells) { }

    void Reset() override
    {
        hof_trash_ai::Reset();
        if (!me->HasAura(SPELL_AMBER_EMANATION))
            DoCastSelf(SPELL_AMBER_EMANATION);
    }

    void JustEngagedWith(Unit* who) override
    {
        hof_trash_ai::JustEngagedWith(who);
        _events.ScheduleEvent(EVENT_AMBER_INFUSION, 20s);
    }

protected:
    bool ExecuteCustomEvent(uint32 eventId) override
    {
        if (eventId != EVENT_AMBER_INFUSION)
            return false;

        // Amber Infusion heals a friendly target: the most hurt ally around, else itself
        Unit* target = DoSelectLowestHpFriendly(40.0f);
        DoCast(target ? target : me, SPELL_AMBER_INFUSION);
        _events.ScheduleEvent(EVENT_AMBER_INFUSION, 25s, 30s);
        return true;
    }
};

// Shared by the three mobs guarding Shek'zeer's antechamber
struct hof_shekzeer_trash_ai : public hof_trash_ai
{
    hof_shekzeer_trash_ai(Creature* creature, std::span<HoFTrashSpell const> spells, uint32 mainHand) : hof_trash_ai(creature, spells, mainHand) { }

    void JustEngagedWith(Unit* who) override
    {
        hof_trash_ai::JustEngagedWith(who);
        UpdateShekzeerTrashBandOfValor(me);
        _events.ScheduleEvent(EVENT_SHEKZEER_TRASH_BAND_OF_VALOR, 1s);
    }

    void JustDied(Unit* /*killer*/) override
    {
        NotifyShekzeerIfTrashDone(me, _instance);
    }

protected:
    bool ExecuteCustomEvent(uint32 eventId) override
    {
        if (eventId != EVENT_SHEKZEER_TRASH_BAND_OF_VALOR)
            return false;

        UpdateShekzeerTrashBandOfValor(me);
        _events.ScheduleEvent(EVENT_SHEKZEER_TRASH_BAND_OF_VALOR, 1s);
        return true;
    }
};

// 64454 - Zar'thik Augurer
std::array<HoFTrashSpell, 2> const ZarthikAugurerSpells =
{{
    { EVENT_TOXIC_HIVEBOMB,     SPELL_TOXIC_HIVEBOMB,   HoFTrashTarget::Random,     2s,     4s,     2s,     4s,     true,   false   },
    { EVENT_TOXIC_SPEW,         SPELL_TOXIC_SPEW,       HoFTrashTarget::Self,       15s,    20s,    15s,    20s,    false,  false   }
}};

struct mob_zarthik_augurer : public hof_shekzeer_trash_ai
{
    mob_zarthik_augurer(Creature* creature) : hof_shekzeer_trash_ai(creature, ZarthikAugurerSpells, EQUIP_ZORLOK) { }
};

// 64453 - Set'thik Windblade
std::array<HoFTrashSpell, 2> const SetthikWindbladeSpells =
{{
    { EVENT_DISPATCH,           SPELL_DISPATCH,         HoFTrashTarget::Self,       7s,     7s,     30s,    30s,    true,   false   },
    { EVENT_SONIC_BLADE,        SPELL_SONIC_BLADE,      HoFTrashTarget::Victim,     15s,    15s,    30s,    30s,    true,   false   }
}};

struct mob_setthik_windblade : public hof_shekzeer_trash_ai
{
    mob_setthik_windblade(Creature* creature) : hof_shekzeer_trash_ai(creature, SetthikWindbladeSpells, EQUIP_TRASH_5) { }

    void Reset() override
    {
        hof_shekzeer_trash_ai::Reset();
        me->SetVirtualItem(1, EQUIP_TRASH_5);   // dual wields
    }
};

// 64458 - Kor'thik Warsinger
std::array<HoFTrashSpell, 2> const KorthikWarsingerSpells =
{{
    { EVENT_CRY_HAVOC,          SPELL_CRY_HAVOC,        HoFTrashTarget::Random,     6s,     6s,     15s,    20s,    true,   false   },
    { EVENT_FRENZIED_ASSAULT,   SPELL_FRENZIED_ASSAULT, HoFTrashTarget::Victim,     12s,    12s,    30s,    30s,    true,   false   }
}};

struct mob_korthik_warsinger : public hof_shekzeer_trash_ai
{
    mob_korthik_warsinger(Creature* creature) : hof_shekzeer_trash_ai(creature, KorthikWarsingerSpells, EQUIP_TRASH_5) { }
};

// 123421 - Vital Strikes
// Melee hits make the target bleed for 50% (effect amount) of the hit over the Arterial Bleeding duration
class spell_hof_vital_strikes : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_ARTERIAL_SPIRIT });
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        DamageInfo* damageInfo = eventInfo.GetDamageInfo();
        return damageInfo && damageInfo->GetDamage() && eventInfo.GetProcTarget();
    }

    void HandleProc(AuraEffect* aurEff, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();

        Unit* victim = eventInfo.GetProcTarget();
        if (victim->HasAura(SPELL_ARTERIAL_SPIRIT))
            return;

        SpellInfo const* bleed = sSpellMgr->AssertSpellInfo(SPELL_ARTERIAL_SPIRIT, GetCastDifficulty());
        uint32 ticks = std::max<uint32>(bleed->GetMaxTicks(), 1);
        int32 tickDamage = int32(CalculatePct(eventInfo.GetDamageInfo()->GetDamage(), aurEff->GetAmount()) / ticks);
        if (tickDamage <= 0)
            return;

        GetTarget()->CastSpell(victim, SPELL_ARTERIAL_SPIRIT, CastSpellExtraArgs(aurEff).AddSpellBP0(tickDamage));
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_hof_vital_strikes::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_hof_vital_strikes::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

void AddSC_heart_of_fear()
{
    RegisterHeartOfFearCreatureAI(mob_kor_thik_slicer);         // 63048
    RegisterHeartOfFearCreatureAI(mob_kor_thik_extremist);      // 63036
    RegisterHeartOfFearCreatureAI(mob_sra_thik_shield_master);  // 63032
    RegisterHeartOfFearCreatureAI(mob_set_thik_swiftblade);     // 63049
    RegisterHeartOfFearCreatureAI(mob_zar_thik_supplicant);     // 63853 / 66181 / 67177
    RegisterHeartOfFearCreatureAI(mob_enslaved_bonesmasher);    // 63030
    RegisterHeartOfFearCreatureAI(mob_set_thik_tempest);        // 64358
    RegisterHeartOfFearCreatureAI(mob_set_thik_fanatic);        // 63031
    RegisterHeartOfFearCreatureAI(mob_set_thik_zephyrian);      // 63593
    RegisterHeartOfFearCreatureAI(mob_set_thik_gale_slicer);    // 64353
    RegisterHeartOfFearCreatureAI(mob_instructor_kli_thak);     // 64338
    RegisterHeartOfFearCreatureAI(mob_instructor_tak_thok);     // 64339
    RegisterHeartOfFearCreatureAI(mob_instructor_maltik);       // 64340
    RegisterHeartOfFearCreatureAI(mob_instructor_zarik);        // 64341
    RegisterHeartOfFearCreatureAI(mob_zar_thik_zealot);         // 63035
    RegisterHeartOfFearCreatureAI(mob_kor_thik_swarmer);        // 64357
    RegisterHeartOfFearCreatureAI(mob_set_thik_gustwing);       // 63592
    RegisterHeartOfFearCreatureAI(mob_coagulated_amber);        // 63594 / 63597
    RegisterHeartOfFearCreatureAI(mob_kor_thik_silentwing);     // 64355
    RegisterHeartOfFearCreatureAI(mob_hof_zephyr);              // 63599
    RegisterHeartOfFearCreatureAI(mob_korthik_swarmguard);      // 64916
    RegisterHeartOfFearCreatureAI(mob_srathik_ambercaller);     // 64917
    RegisterHeartOfFearCreatureAI(mob_korthik_fleshrender);     // 64902
    RegisterHeartOfFearCreatureAI(mob_amber_searsting);         // 63569
    RegisterHeartOfFearCreatureAI(mob_amberridden_mushan);      // 63568
    RegisterHeartOfFearCreatureAI(mob_srathik_pooltender);      // 63570
    RegisterHeartOfFearCreatureAI(mob_zarthik_augurer);         // 64454
    RegisterHeartOfFearCreatureAI(mob_setthik_windblade);       // 64453
    RegisterHeartOfFearCreatureAI(mob_korthik_warsinger);       // 64458
    RegisterSpellScript(spell_hof_vital_strikes);               // 123421
}
