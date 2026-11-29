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
 * Mr. Smite only appears in the Vision of the Past scene (phase 231) of the Deadmines.
 */

#include "ScriptMgr.h"
#include "deadmines.h"
#include "MotionMaster.h"
#include "ScriptedCreature.h"

enum MrSmiteSpells
{
    SPELL_THRASH                = 3391,
    SPELL_SMITE_STOMP           = 6432,
    SPELL_SMITE_SLAM            = 6435,
    SPELL_NIMBLE_REFLEXES       = 6264
};

enum MrSmiteEvents
{
    EVENT_THRASH                = 1,
    EVENT_SMITE_SLAM,
    EVENT_NIMBLE_REFLEXES,
    EVENT_KNEEL,
    EVENT_SWAP_WEAPONS,
    EVENT_RESUME_ATTACK
};

enum MrSmiteMisc
{
    SAY_AGGRO                   = 0,
    EQUIP_CRUEL_BARB            = 5191,
    EQUIP_SMITES_MIGHTY_HAMMER  = 7230
};

// 646 - Mr. Smite
struct boss_mr_smite : public ScriptedAI
{
    boss_mr_smite(Creature* creature) : ScriptedAI(creature), _stompCount(0) { }

    void Reset() override
    {
        _events.Reset();
        _stompCount = 0;
        SetCombatMovement(true);
        SetEquipmentSlots(false, EQUIP_CRUEL_BARB, EQUIP_UNEQUIP, EQUIP_NO_CHANGE);
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        Talk(SAY_AGGRO);
        _events.ScheduleEvent(EVENT_THRASH, 5s, 9s);
        _events.ScheduleEvent(EVENT_SMITE_SLAM, 9s);
        _events.ScheduleEvent(EVENT_NIMBLE_REFLEXES, 15500ms, 31600ms);
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        if ((_stompCount == 0 && me->HealthBelowPctDamaged(66, damage)) || (_stompCount == 1 && me->HealthBelowPctDamaged(33, damage)))
        {
            ++_stompCount;
            DoCastAOE(SPELL_SMITE_STOMP);
            SetCombatMovement(false);
            me->GetMotionMaster()->Clear();
            me->StopMoving();
            _events.ScheduleEvent(EVENT_KNEEL, 1500ms);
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
            switch (eventId)
            {
                // The abilities only go off most of the time (85%)
                case EVENT_THRASH:
                    if (roll_chance_i(85))
                        DoCastSelf(SPELL_THRASH);
                    _events.Repeat(6s, 15500ms);
                    break;
                case EVENT_SMITE_SLAM:
                    if (roll_chance_i(85))
                        DoCastVictim(SPELL_SMITE_SLAM);
                    _events.Repeat(11s);
                    break;
                case EVENT_NIMBLE_REFLEXES:
                    if (roll_chance_i(85))
                        DoCastSelf(SPELL_NIMBLE_REFLEXES);
                    _events.Repeat(27300ms, 60100ms);
                    break;
                case EVENT_KNEEL:
                    me->HandleEmoteCommand(EMOTE_ONESHOT_KNEEL);
                    _events.ScheduleEvent(EVENT_SWAP_WEAPONS, 1s);
                    break;
                case EVENT_SWAP_WEAPONS:
                    // First stomp: a second sword; second stomp: his two-handed hammer
                    if (_stompCount == 1)
                        SetEquipmentSlots(false, EQUIP_CRUEL_BARB, EQUIP_CRUEL_BARB, EQUIP_NO_CHANGE);
                    else
                        SetEquipmentSlots(false, EQUIP_SMITES_MIGHTY_HAMMER, EQUIP_UNEQUIP, EQUIP_NO_CHANGE);
                    _events.ScheduleEvent(EVENT_RESUME_ATTACK, 500ms);
                    break;
                case EVENT_RESUME_ATTACK:
                    SetCombatMovement(true);
                    if (Unit* victim = me->GetVictim())
                        me->GetMotionMaster()->MoveChase(victim);
                    break;
                default:
                    break;
            }
        }
    }

private:
    EventMap _events;
    uint8 _stompCount;
};

void AddSC_boss_mr_smite()
{
    RegisterCreatureAI(boss_mr_smite);
}
