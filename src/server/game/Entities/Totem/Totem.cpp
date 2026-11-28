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

#include "Totem.h"
#include "Group.h"
#include "Log.h"
#include "Map.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "SmartEnum.h"
#include "SpellHistory.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "TotemPackets.h"

Totem::Totem(SummonPropertiesEntry const* properties, Unit* owner) : Minion(properties, owner, false), m_type(TOTEM_PASSIVE), m_duration(0ms)
{
    m_unitTypeMask |= UNIT_MASK_TOTEM;
}

void Totem::Update(uint32 diff)
{
    if (!GetOwner()->IsAlive() || !IsAlive())
    {
        UnSummon();                                         // remove self
        return;
    }

    if (m_duration <= Milliseconds(diff))
    {
        UnSummon();                                         // remove self
        return;
    }

    m_duration -= Milliseconds(diff);

    Creature::Update(diff);
}

void Totem::InitStats(WorldObject* summoner, Milliseconds duration)
{
    // client requires SMSG_TOTEM_CREATED to be sent before adding to world and before removing old totem
    if (Player* owner = GetOwner()->ToPlayer())
    {
        int32 slot = m_Properties->Slot;
        if (slot == SUMMON_SLOT_ANY_TOTEM)
            slot = FindUsableTotemSlot(owner);

        if (slot >= SUMMON_SLOT_TOTEM && slot < MAX_TOTEM_SLOT)
        {
            WorldPackets::Totem::TotemCreated data;
            data.Totem = GetGUID();
            data.Slot = slot - SUMMON_SLOT_TOTEM;
            data.Duration = duration;
            data.SpellID = GetUInt32Value(UNIT_CREATED_BY_SPELL);
            owner->SendDirectMessage(data.Write());
        }

        // set display id depending on caster's race
        if (uint32 totemDisplayId = sSpellMgr->GetModelForTotem(GetUInt32Value(UNIT_CREATED_BY_SPELL), owner->GetRace()))
            SetDisplayId(totemDisplayId);
        else
            TC_LOG_DEBUG("misc", "Totem with entry {}, owned by player {}, does not have a specialized model for spell {} and race {}. Set to default.",
                         GetEntry(), owner->GetGUID().ToString(), GetUInt32Value(UNIT_CREATED_BY_SPELL), EnumUtils::ToTitle(Races(owner->GetRace())));
    }

    Minion::InitStats(summoner, duration);

    // Get spell cast by totem
    if (SpellInfo const* totemSpell = sSpellMgr->GetSpellInfo(GetSpell(), GetMap()->GetDifficultyID()))
        if (totemSpell->CalcCastTime(GetLevel()))   // If spell has cast time -> its an active totem
            m_type = TOTEM_ACTIVE;

    m_duration = duration;
}

void Totem::InitSummon(WorldObject* /*summoner*/)
{
    if (m_type == TOTEM_PASSIVE && GetSpell())
        CastSpell(this, GetSpell(), true);

    // Some totems can have both instant effect and passive spell
    if (GetSpell(1))
        CastSpell(this, GetSpell(1), true);
}

void Totem::UnSummon(uint32 msTime)
{
    // MP-017: the timed branch inserts into this totem's own EventProcessor. When another worker owns this totem, redo
    // the whole call (with the same delay) at the serial barrier; no fan-out is active there, so it cannot defer again.
    if (msTime && IsInWorld())
    {
        if (Map* map = FindMap(); map && map->IsUnsafeForCurrentThreadToTouch(this))
        {
            map->AddFarSpellCallback([guid = GetGUID(), msTime](Map* map)
            {
                Creature* totem = map->GetCreature(guid);
                if (totem && totem->IsInWorld() && totem->IsTotem())
                    totem->ToTotem()->UnSummon(msTime);
            });
            return;
        }
    }

    if (msTime)
    {
        m_Events.AddEventAtOffset(new ForcedDespawnDelayEvent(*this, 0s), Milliseconds(msTime));
        return;
    }

    // MP-044: everything below writes into the owner and into same-subgroup members (aura removal, slot, cooldown).
    // If any of them belongs to another shard, redo the whole unsummon at the serial barrier (no fan-out there,
    // so this check cannot defer again).
    if (IsUnSummonUnsafeForCurrentThread())
    {
        GetMap()->AddFarSpellCallback([guid = GetGUID()](Map* map)
        {
            Creature* totem = map->GetCreature(guid);
            if (totem && totem->IsInWorld() && totem->IsTotem())
                totem->ToTotem()->UnSummon();
        });
        return;
    }

    CombatStop();
    RemoveAurasDueToSpell(GetSpell(), GetGUID());

    // clear owner's totem slot
    // Cross-partition guard (Stage 5a, ARGUSCORE_FIXES.md) - GetOwner()->m_SummonSlot[i] is the
    // OWNER's own state, written here from the TOTEM's own thread - real cross-unit mutation if
    // totem and owner land on different shards. Narrowly scoped to just this container write (no
    // ResolveCrossPartitionPair needed - the totem is being unsummoned regardless, nothing to pin
    // for future interactions, only its GUID value is needed for the replay's comparison); the
    // GetOwner()->RemoveAurasDueToSpell/group-member aura removal calls immediately below remain
    // unguarded, tracked under Stage 5c's planned shared aura-removal defer helper, not fixed here.
    if (Unit* owner = GetOwner())
    {
        ObjectGuid totemGuid = GetGUID();
        auto clearSlot = [totemGuid](Unit* owner)
        {
            for (uint8 i = SUMMON_SLOT_TOTEM; i < MAX_TOTEM_SLOT; ++i)
            {
                if (owner->m_SummonSlot[i] == totemGuid)
                {
                    owner->m_SummonSlot[i].Clear();
                    break;
                }
            }
        };

        // CurrentFanOutShardForThisMap() gate (Stage 5a fix, ARGUSCORE_FIXES.md review finding) -
        // see Unit::SetMinion's own comment (Unit.cpp) for why bare IsCrossPartition is
        // insufficient: a defer taken outside a live fan-out worker thread can never be drained
        // in time and becomes a silent permanent no-op instead of a one-tick delay.
        if (Map* map = GetMap(); map->IsUnsafeForCurrentThreadToTouch(this) || map->IsUnsafeForCurrentThreadToTouch(owner))
        {
            ObjectGuid ownerGuid = owner->GetGUID();
            map->AddFarSpellCallback([ownerGuid, clearSlot](Map* map)
            {
                Unit* owner = ObjectAccessor::GetUnit(map, ownerGuid);
                if (owner && owner->IsInWorld())
                    clearSlot(owner);
            });
        }
        else
            clearSlot(owner);
    }

    GetOwner()->RemoveAurasDueToSpell(GetSpell(), GetGUID());

    // remove aura all party members too
    if (Player* owner = GetOwner()->ToPlayer())
    {
        owner->SendAutoRepeatCancel(this);

        if (SpellInfo const* spell = sSpellMgr->GetSpellInfo(GetUInt32Value(UNIT_CREATED_BY_SPELL), GetMap()->GetDifficultyID()))
            GetSpellHistory()->SendCooldownEvent(spell, 0, nullptr, false);

        if (Group* group = owner->GetGroup())
        {
            for (GroupReference const& itr : group->GetMembers())
            {
                Player* target = itr.GetSource();
                if (target->IsInMap(owner) && group->SameSubGroup(owner, target))
                    target->RemoveAurasDueToSpell(GetSpell(), GetGUID());
            }
        }
    }

    AddObjectToRemoveList();
}

bool Totem::IsUnSummonUnsafeForCurrentThread() const
{
    Map* map = GetMap();
    if (!map->CurrentFanOutShardForThisMap())
        return false;

    Unit* owner = GetOwner();
    if (map->IsUnsafeForCurrentThreadToTouch(this) || map->IsUnsafeForCurrentThreadToTouch(owner))
        return true;

    // same member filter as the aura removal loop in UnSummon
    if (Player const* player = owner->ToPlayer())
    {
        if (Group const* group = player->GetGroup())
        {
            for (GroupReference const& itr : group->GetMembers())
            {
                Player const* target = itr.GetSource();
                if (target->IsInMap(player) && group->SameSubGroup(player, target) && map->IsUnsafeForCurrentThreadToTouch(target))
                    return true;
            }
        }
    }

    return false;
}

bool Totem::IsImmunedToSpellEffect(SpellInfo const* spellInfo, SpellEffectInfo const& spellEffectInfo, WorldObject const* caster,
    bool requireImmunityPurgesEffectAttribute /*= false*/) const
{
    // immune to all positive spells, except of stoneclaw totem absorb and sentry totem bind sight
    // totems positive spells have unit_caster target
    if (spellEffectInfo.Effect != SPELL_EFFECT_DUMMY &&
        spellEffectInfo.Effect != SPELL_EFFECT_SCRIPT_EFFECT &&
        spellInfo->IsPositive() && spellEffectInfo.TargetA.GetTarget() != TARGET_UNIT_CASTER &&
        spellEffectInfo.TargetA.GetCheckType() != TARGET_CHECK_ENTRY)
        return true;

    switch (spellEffectInfo.ApplyAuraName)
    {
        case SPELL_AURA_PERIODIC_DAMAGE:
        case SPELL_AURA_PERIODIC_LEECH:
        case SPELL_AURA_MOD_FEAR:
        case SPELL_AURA_TRANSFORM:
            return true;
        default:
            break;
    }

    return Creature::IsImmunedToSpellEffect(spellInfo, spellEffectInfo, caster, requireImmunityPurgesEffectAttribute);
}
