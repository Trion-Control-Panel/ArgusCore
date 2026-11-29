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
#include "throne_of_the_four_winds.h"
#include "InstanceScript.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "SpellInfo.h"
#include "SpellScript.h"

namespace ThroneOfTheFourWinds
{
enum TotFWTrashSpells
{
    SPELL_JET_STREAM                = 84576,
    SPELL_JET_STREAM_TRIGGERED      = 84610,
    SPELL_CATCH_FALL                = 85268,
    SPELL_EJECT_ALL_PASSENGERS      = 68576,
    SPELL_CATCH_FALL_REMOVAL        = 85274,
    SPELL_SLIPSTREAM_SAFE_FALL      = 87740
};

enum TotFWTrashEvents
{
    EVENT_EJECT_ALL_PASSENGERS      = 1,
    EVENT_THROW_PASSENGER           = 2
};

// Tells the Conclave that a player has left one of the platforms
void NotifyCouncillorsPlayerLeftPlatform(InstanceScript* instance)
{
    for (uint32 data : { DATA_ANSHAL, DATA_NEZIR, DATA_ROHASH })
        if (Creature* councillor = instance->GetCreature(data))
            if (councillor->IsAIEnabled())
                councillor->AI()->DoAction(ACTION_PLAYER_LEFT_PLATFORM);
}

// 6274-6280, 6290 - the jet streams that carry players from one platform to the next
class at_totfw_jet_stream : public AreaTriggerScript
{
public:
    at_totfw_jet_stream() : AreaTriggerScript("at_totfw_jet_stream") { }

    bool OnTrigger(Player* player, AreaTriggerEntry const* /*areaTrigger*/) override
    {
        if (player->HasAura(SPELL_JET_STREAM_TRIGGERED) || player->GetVehicle())
            return true;

        if (Creature* trigger = player->FindNearestCreature(NPC_WORLD_TRIGGER, 500.0f, true))
            trigger->CastSpell(player, SPELL_JET_STREAM, true);

        // Only the councillor whose platform the player just left
        for (uint32 entry : { NPC_ANSHAL, NPC_NEZIR, NPC_ROHASH })
        {
            if (Creature* councillor = player->FindNearestCreature(entry, 90.0f, true))
            {
                if (councillor->IsAIEnabled())
                    councillor->AI()->DoAction(ACTION_PLAYER_LEFT_PLATFORM);
                break;
            }
        }
        return true;
    }
};

// 6281 - below the platforms
class at_totfw_catch_fall : public AreaTriggerScript
{
public:
    at_totfw_catch_fall() : AreaTriggerScript("at_totfw_catch_fall") { }

    bool OnTrigger(Player* player, AreaTriggerEntry const* /*areaTrigger*/) override
    {
        InstanceScript* instance = player->GetInstanceScript();
        if (!instance)
            return true;

        // The reference only ever notified Anshal here; every councillor checks its own platform
        NotifyCouncillorsPlayerLeftPlatform(instance);

        // Outside of an encounter a Fall Catcher brings the player back up, during one the fall is fatal
        if (!instance->IsEncounterInProgress())
        {
            if (Creature* trigger = player->FindNearestCreature(NPC_WORLD_TRIGGER, 500.0f, true))
                trigger->CastSpell(player, SPELL_CATCH_FALL, true);
        }
        else
            player->KillSelf();

        return true;
    }
};

struct npc_totfw_fall_catcher : public ScriptedAI
{
    npc_totfw_fall_catcher(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        _events.ScheduleEvent(EVENT_EJECT_ALL_PASSENGERS, 10s + 400ms);
    }

    void PassengerBoarded(Unit* passenger, int8 /*seatId*/, bool apply) override
    {
        if (!passenger)
            return;

        passenger->SetDisableGravity(apply, true);

        if (!apply)
        {
            _passengerGUID = passenger->GetGUID();
            _events.ScheduleEvent(EVENT_THROW_PASSENGER, 100ms);
        }
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_EJECT_ALL_PASSENGERS:
                    DoCastSelf(SPELL_EJECT_ALL_PASSENGERS, true);
                    break;
                case EVENT_THROW_PASSENGER:
                    if (Unit* target = ObjectAccessor::GetUnit(*me, _passengerGUID))
                        DoCast(target, SPELL_CATCH_FALL_REMOVAL);
                    break;
                default:
                    break;
            }
        }
    }

private:
    EventMap _events;
    ObjectGuid _passengerGUID;
};

// 84576 - Jet Stream
class spell_totfw_jet_stream : public SpellScript
{
    void HandleForceCast(SpellEffIndex effIndex)
    {
        PreventHitDefaultEffect(effIndex);
        GetHitUnit()->CastSpell(GetHitUnit(), GetEffectInfo(effIndex).TriggerSpell, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_totfw_jet_stream::HandleForceCast, EFFECT_0, SPELL_EFFECT_FORCE_CAST);
    }
};

// 85269 - Catch Fall
class spell_totfw_catch_fall_summon : public SpellScript
{
    void SetDest(SpellDestination& dest)
    {
        // The Fall Catcher appears 30 yards above the trigger
        dest.RelocateOffset({ 0.0f, 0.0f, 30.0f, 0.0f });
    }

    void Register() override
    {
        OnDestinationTargetSelect += SpellDestinationTargetSelectFn(spell_totfw_catch_fall_summon::SetDest, EFFECT_0, TARGET_DEST_NEARBY_ENTRY);
    }
};

// 47066 - Slipstream: carries the raid up to Al'Akir's platform
struct npc_totfw_slipstream : public ScriptedAI
{
    npc_totfw_slipstream(Creature* creature) : ScriptedAI(creature) { }

    void PassengerBoarded(Unit* passenger, int8 /*seatId*/, bool apply) override
    {
        if (!passenger)
            return;

        passenger->SetDisableGravity(apply, true);

        if (apply)
        {
            DoCast(passenger, SPELL_SLIPSTREAM_SAFE_FALL);
            return;
        }

        Creature* slipstream = me;
        ObjectGuid passengerGUID = passenger->GetGUID();
        me->m_Events.AddEventAtOffset([slipstream, passengerGUID]()
        {
            ThrowPassenger(slipstream, passengerGUID);
        }, 100ms);
    }

private:
    static void ThrowPassenger(Creature* me, ObjectGuid passengerGUID)
    {
        Unit* target = ObjectAccessor::GetUnit(*me, passengerGUID);
        if (!target)
            return;

        // Released high above the slipstream, then carried down next to Al'Akir
        target->NearTeleportTo(me->GetPositionX(), me->GetPositionY(), me->GetPositionZ() + 130.0f, me->GetOrientation());

        InstanceScript* instance = me->GetInstanceScript();
        if (!instance)
            return;

        if (Creature* alakir = instance->GetCreature(BOSS_ALAKIR))
        {
            float angle = alakir->GetAbsoluteAngle(target);
            float x = alakir->GetPositionX() + std::cos(angle) * (alakir->GetCombatReach() + 10.0f);
            float y = alakir->GetPositionY() + std::sin(angle) * (alakir->GetCombatReach() + 10.0f);
            target->GetMotionMaster()->MoveJump(x, y, alakir->GetPositionZ(), 40.0f, 50.0f);
        }
    }
};
}

void AddSC_throne_of_the_four_winds()
{
    using namespace ThroneOfTheFourWinds;
    new at_totfw_jet_stream();
    new at_totfw_catch_fall();
    RegisterThroneOfTheFourWindsCreatureAI(npc_totfw_fall_catcher);
    RegisterSpellScript(spell_totfw_jet_stream);
    RegisterSpellScript(spell_totfw_catch_fall_summon);
    RegisterThroneOfTheFourWindsCreatureAI(npc_totfw_slipstream);
}
