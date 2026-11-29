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
#include "lost_city_of_the_tolvir.h"
#include "ObjectAccessor.h"
#include "ScriptedCreature.h"
#include "UnitDefines.h"

namespace LostCityOfTheTolvir::Trash
{
enum Texts
{
    SAY_AGGRO       = 0,
    SAY_SMOKE_BOMB  = 1
};

enum Events
{
    EVENT_SMOKE_BOMB = 1,
    EVENT_EJECT_ALL_PASSENGERS
};

enum Spells
{
    SPELL_SMOKE_BOMB                    = 84768,
    SPELL_GENERIC_EJECT_ALL_PASSENGERS  = 79737,
    SPELL_SLIPSTREAM                    = 85016
};

// 45377 - Augh: fights until half health, then vanishes in a smoke bomb
struct npc_lct_augh : public ScriptedAI
{
    npc_lct_augh(Creature* creature) : ScriptedAI(creature), _finishedPreFight(false) { }

    void JustEngagedWith(Unit* /*who*/) override
    {
        Talk(SAY_AGGRO);
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo = nullptr*/) override
    {
        if (!_finishedPreFight && me->HealthBelowPctDamaged(50, damage))
        {
            _finishedPreFight = true;
            me->AttackStop();
            me->SetReactState(REACT_PASSIVE);
            me->RemoveAllAuras();
            DoCastSelf(SPELL_SMOKE_BOMB, true);
            Talk(SAY_SMOKE_BOMB);
            _events.ScheduleEvent(EVENT_SMOKE_BOMB, 800ms);
        }

        // Augh does not die here, he returns with Lockmaw
        if (damage >= me->GetHealth())
            damage = me->GetHealth() - 1;
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim() && !_finishedPreFight)
            return;

        _events.Update(diff);

        if (_events.ExecuteEvent() == EVENT_SMOKE_BOMB)
        {
            DoCastSelf(SPELL_SMOKE_BOMB);
            me->SetUninteractible(true);
            me->SetImmuneToAll(true);
            me->DespawnOrUnsummon(1200ms);
        }
    }

private:
    EventMap _events;
    bool _finishedPreFight;
};

// 48097 - Wind Tunnel Landing Zone: drops the passenger next to Siamat
struct npc_lct_wind_tunnel_landing_zone : public ScriptedAI
{
    npc_lct_wind_tunnel_landing_zone(Creature* creature) : ScriptedAI(creature) { }

    void InitializeAI() override
    {
        me->SetDisableGravity(true);
        me->SetExtraUnitMovementFlags(MOVEMENTFLAG2_NO_STRAFE | MOVEMENTFLAG2_NO_JUMPING);
    }

    void PassengerBoarded(Unit* who, int8 /*seatId*/, bool apply) override
    {
        if (!who)
            return;

        who->SetDisableGravity(apply);
        if (apply)
            _events.ScheduleEvent(EVENT_EJECT_ALL_PASSENGERS, 1500ms);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        if (_events.ExecuteEvent() == EVENT_EJECT_ALL_PASSENGERS)
            DoCastSelf(SPELL_GENERIC_EJECT_ALL_PASSENGERS);
    }

private:
    EventMap _events;
};

// 48092 - Wind Tunnel: carries the passenger up to Siamat's platform
struct npc_lct_wind_tunnel : public ScriptedAI
{
    npc_lct_wind_tunnel(Creature* creature) : ScriptedAI(creature) { }

    void PassengerBoarded(Unit* who, int8 /*seatId*/, bool apply) override
    {
        if (!who || !apply)
            return;

        who->SetDisableGravity(true);

        ObjectGuid tunnelGuid = me->GetGUID();
        who->m_Events.AddEventAtOffset([who, tunnelGuid]()
        {
            if (Creature* tunnel = ObjectAccessor::GetCreature(*who, tunnelGuid))
                tunnel->CastSpell(who, SPELL_SLIPSTREAM);
        }, 500ms);
    }

    void UpdateAI(uint32 /*diff*/) override { }
};
}

void AddSC_lost_city_of_the_tolvir()
{
    using namespace LostCityOfTheTolvir::Trash;
    RegisterLostCityOfTheTolvirAI(npc_lct_augh);
    RegisterLostCityOfTheTolvirAI(npc_lct_wind_tunnel_landing_zone);
    RegisterLostCityOfTheTolvirAI(npc_lct_wind_tunnel);
}
