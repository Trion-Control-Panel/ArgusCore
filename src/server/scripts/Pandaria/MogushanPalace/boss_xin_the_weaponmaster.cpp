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
#include "mogu_shan_palace.h"
#include "Containers.h"
#include "InstanceScript.h"
#include "Map.h"
#include "MotionMaster.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "SpellScript.h"
#include "TemporarySummon.h"

enum XinSpells
{
    SPELL_GROUND_SLAM               = 119684,
    SPELL_INCITING_ROAR             = 122959,

    // Animated Staff / Ring of Fire
    SPELL_RING_OF_FIRE_AURA         = 119544,
    SPELL_RING_OF_FIRE_DAMAGE       = 119590
};

enum XinEvents
{
    EVENT_RING_OF_FIRE              = 1,
    EVENT_GROUND_SLAM,
    EVENT_INCITING_ROAR,
    EVENT_BLADES_START,
    EVENT_BLADES_STOP,
    EVENT_AXES_START,
    EVENT_AXES_STOP,

    // Animated Staff
    EVENT_STAFF_PICK_TARGET,
    EVENT_STAFF_RING_SEGMENT,
    EVENT_STAFF_RETURN
};

enum XinMisc
{
    DISPLAY_ANIMATED_STAFF          = 42195,
    RING_OF_FIRE_SEGMENTS           = 11
};

// 61398 - Xin the Weaponmaster
struct boss_xin_the_weaponmaster : public BossAI
{
    boss_xin_the_weaponmaster(Creature* creature) : BossAI(creature, BOSS_XIN_THE_WEAPONMASTER) { }

    void Reset() override
    {
        BossAI::Reset();
        StopHallWeapons();
    }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);
        events.ScheduleEvent(EVENT_RING_OF_FIRE, 3s);
        events.ScheduleEvent(EVENT_GROUND_SLAM, 10s, 15s);
        events.ScheduleEvent(EVENT_INCITING_ROAR, 15s, 25s);
        events.ScheduleEvent(EVENT_BLADES_START, 30s);
        events.ScheduleEvent(EVENT_AXES_START, 15s);
    }

    void JustDied(Unit* killer) override
    {
        BossAI::JustDied(killer);
        StopHallWeapons();
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        StopHallWeapons();
        BossAI::EnterEvadeMode(why);
    }

    void ExecuteEvent(uint32 eventId) override
    {
        switch (eventId)
        {
            case EVENT_RING_OF_FIRE:
                instance->SetData(DATA_XIN_ANIMATED_STAFF, 0);
                events.ScheduleEvent(EVENT_RING_OF_FIRE, 20s);
                break;
            case EVENT_GROUND_SLAM:
                DoCastVictim(SPELL_GROUND_SLAM);
                events.ScheduleEvent(EVENT_GROUND_SLAM, 10s, 15s);
                break;
            case EVENT_INCITING_ROAR:
                DoCastSelf(SPELL_INCITING_ROAR);
                events.ScheduleEvent(EVENT_INCITING_ROAR, 30s);
                break;
            case EVENT_BLADES_START:
                instance->SetData(DATA_XIN_BLADE_LAUNCHERS, 1);
                events.ScheduleEvent(EVENT_BLADES_STOP, 10s);
                break;
            case EVENT_BLADES_STOP:
                instance->SetData(DATA_XIN_BLADE_LAUNCHERS, 0);
                events.ScheduleEvent(EVENT_BLADES_START, 20s);
                break;
            case EVENT_AXES_START:
                instance->SetData(DATA_XIN_ANIMATED_AXES, 1);
                events.ScheduleEvent(EVENT_AXES_STOP, 10s);
                break;
            case EVENT_AXES_STOP:
                instance->SetData(DATA_XIN_ANIMATED_AXES, 0);
                events.ScheduleEvent(EVENT_AXES_START, 15s);
                break;
            default:
                break;
        }
    }

private:
    void StopHallWeapons()
    {
        instance->SetData(DATA_XIN_BLADE_LAUNCHERS, 0);
        instance->SetData(DATA_XIN_ANIMATED_AXES, 0);
    }
};

// 61433 - Animated Staff: flies to a player and draws a Ring of Fire around them
struct npc_animated_staff : public ScriptedAI
{
    npc_animated_staff(Creature* creature) : ScriptedAI(creature), _segment(0)
    {
        // The template's second model is the invisible trigger model
        me->SetDisplayId(DISPLAY_ANIMATED_STAFF);
    }

    void Reset() override
    {
        _events.Reset();
        _segment = 0;
        me->SetReactState(REACT_PASSIVE);
        me->AddAura(SPELL_PERMANENT_FEIGN_DEATH, me);
    }

    void DoAction(int32 action) override
    {
        if (action != ACTION_STAFF_ACTIVATE || !_events.Empty())
            return;

        me->RemoveAurasDueToSpell(SPELL_PERMANENT_FEIGN_DEATH);
        _events.ScheduleEvent(EVENT_STAFF_PICK_TARGET, 500ms);
    }

    void JustSummoned(Creature* summon) override
    {
        if (summon->GetEntry() != NPC_RING_OF_FIRE)
            return;

        summon->SetFaction(me->GetFaction());
        summon->SetReactState(REACT_PASSIVE);
        summon->AddAura(SPELL_RING_OF_FIRE_AURA, summon);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_STAFF_PICK_TARGET:
                {
                    std::vector<Player*> players;
                    me->GetMap()->DoOnPlayers([&players](Player* player)
                    {
                        if (player->IsAlive() && !player->IsGameMaster())
                            players.push_back(player);
                    });

                    if (players.empty())
                    {
                        Reset();
                        return;
                    }

                    Player* target = Trinity::Containers::SelectRandomContainerElement(players);
                    _ringCenter = target->GetPosition();
                    _segment = 0;
                    me->GetMotionMaster()->MovePoint(0, _ringCenter);
                    _events.ScheduleEvent(EVENT_STAFF_RING_SEGMENT, 100ms);
                    _events.ScheduleEvent(EVENT_STAFF_RETURN, 9s);
                    break;
                }
                case EVENT_STAFF_RING_SEGMENT:
                {
                    if (_segment >= RING_OF_FIRE_SEGMENTS)
                    {
                        // The ring is closed: the center erupts
                        float z = me->GetMap()->GetHeight(me->GetPhaseShift(), _ringCenter.GetPositionX(), _ringCenter.GetPositionY(),
                            _ringCenter.GetPositionZ());
                        if (TempSummon* center = me->SummonCreature(NPC_RING_OF_FIRE, _ringCenter.GetPositionX(), _ringCenter.GetPositionY(), z, 0.0f,
                            TEMPSUMMON_TIMED_OR_DEAD_DESPAWN, 10s))
                        {
                            center->RemoveAurasDueToSpell(SPELL_RING_OF_FIRE_AURA);
                            center->CastSpell(center, SPELL_RING_OF_FIRE_DAMAGE, false);
                        }
                        break;
                    }

                    float angle = float(_segment) * float(M_PI) / 5.0f;
                    float x = _ringCenter.GetPositionX() + 5.0f * std::cos(angle);
                    float y = _ringCenter.GetPositionY() + 5.0f * std::sin(angle);
                    float z = me->GetMap()->GetHeight(me->GetPhaseShift(), x, y, _ringCenter.GetPositionZ());
                    me->SummonCreature(NPC_RING_OF_FIRE, x, y, z, 0.0f, TEMPSUMMON_TIMED_OR_DEAD_DESPAWN, 10s);
                    ++_segment;
                    _events.ScheduleEvent(EVENT_STAFF_RING_SEGMENT, 400ms);
                    break;
                }
                case EVENT_STAFF_RETURN:
                    _events.Reset();
                    _segment = 0;
                    me->AddAura(SPELL_PERMANENT_FEIGN_DEATH, me);
                    me->GetMotionMaster()->MovePoint(0, me->GetHomePosition());
                    break;
                default:
                    break;
            }
        }
    }

private:
    EventMap _events;
    Position _ringCenter;
    uint8 _segment;
};

// 119311 - Stream of Blades (damage, triggered by the 119315 aura of the corner launchers)
// The spell is a wide cone in the 7.3.5 data; the blades only fly in a narrow line in front of the launcher.
class spell_xin_stream_of_blades : public SpellScript
{
    PrepareSpellScript(spell_xin_stream_of_blades);

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        Unit* caster = GetCaster();
        targets.remove_if([caster](WorldObject* target)
        {
            Unit* unit = target->ToUnit();
            return !unit || !caster->HasInLine(unit, unit->GetCombatReach(), 2.0f);
        });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_xin_stream_of_blades::FilterTargets, EFFECT_0, TARGET_UNIT_CONE_CASTER_TO_DEST_ENEMY);
    }
};

void AddSC_boss_xin_the_weaponmaster()
{
    RegisterMogushanPalaceCreatureAI(boss_xin_the_weaponmaster);
    RegisterMogushanPalaceCreatureAI(npc_animated_staff);
    RegisterSpellScript(spell_xin_stream_of_blades);
}
