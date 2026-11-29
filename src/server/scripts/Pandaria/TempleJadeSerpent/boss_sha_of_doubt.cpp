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
#include "temple_of_jade_serpent.h"
#include "Containers.h"
#include "InstanceScript.h"
#include "Item.h"
#include "Map.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "SpellScript.h"
#include "TemporarySummon.h"

enum ShaOfDoubtSpells
{
    SPELL_WITHER_WILL               = 106736,
    SPELL_TOUCH_OF_NOTHINGNESS      = 106113,
    SPELL_BOUNDS_OF_REALITY         = 117665,
    SPELL_CHI_WAVE                  = 132464,
    SPELL_INVISIBILITY_DETECTION    = 126839,

    // Figment of Doubt
    SPELL_FIGMENT_OF_DOUBT_CLONE    = 106935,
    SPELL_FIGMENT_OF_DOUBT_SUMMON   = 106936,
    SPELL_GROW                      = 104921,
    SPELL_DROWNED_STATE             = 117509,
    SPELL_GATHERING_DOUBT           = 117570,
    SPELL_GATHERING_DOUBT_STACK     = 117571,
    SPELL_RELEASE_DOUBT             = 106112
};

enum ShaOfDoubtTexts
{
    SAY_AGGRO                       = 0,
    SAY_DEATH                       = 1,
    SAY_FIGMENT                     = 2,
    SAY_FIGMENT_2                   = 3,
    SAY_RESET                       = 4,
    SAY_KILL                        = 5,
    SAY_KILL_2                      = 6
};

enum ShaOfDoubtEvents
{
    EVENT_WITHER_WILL               = 1,
    EVENT_TOUCH_OF_NOTHINGNESS,
    EVENT_BOUNDS_OF_REALITY,
    EVENT_CHECK_FIGMENTS,

    // Figment of Doubt
    EVENT_GATHERING_DOUBT
};

enum ShaOfDoubtMisc
{
    GATHERING_DOUBT_MAX_STACKS      = 30
};

// 56439 - Sha of Doubt
struct boss_sha_of_doubt : public BossAI
{
    boss_sha_of_doubt(Creature* creature) : BossAI(creature, BOSS_SHA_OF_DOUBT) { }

    void JustAppeared() override
    {
        BossAI::JustAppeared();
        DoCastSelf(SPELL_INVISIBILITY_DETECTION, true);
    }

    void Reset() override
    {
        _Reset();
        DespawnFigments();
        me->RemoveAurasDueToSpell(SPELL_BOUNDS_OF_REALITY);
        me->SetCanMelee(true);
    }

    void JustReachedHome() override
    {
        BossAI::JustReachedHome();
        Talk(SAY_RESET);
    }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);
        Talk(SAY_AGGRO);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);
        events.ScheduleEvent(EVENT_WITHER_WILL, 5s);
        events.ScheduleEvent(EVENT_TOUCH_OF_NOTHINGNESS, 500ms);
        events.ScheduleEvent(EVENT_BOUNDS_OF_REALITY, 3s);
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        BossAI::EnterEvadeMode(why);
    }

    void KilledUnit(Unit* victim) override
    {
        if (victim->GetTypeId() == TYPEID_PLAYER)
            Talk(urand(0, 1) ? SAY_KILL : SAY_KILL_2);
    }

    void JustDied(Unit* killer) override
    {
        BossAI::JustDied(killer);
        DespawnFigments();
        Talk(SAY_DEATH);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
    }

    // Figments are summoned by the players, they report themselves here
    void SetGUID(ObjectGuid const& guid, int32 id) override
    {
        if (id == NPC_FIGMENT_OF_DOUBT)
            _figments.insert(guid);
    }

    // A figment that releases its doubt heals the Sha
    void DoAction(int32 action) override
    {
        if (action == NPC_FIGMENT_OF_DOUBT)
            DoCastSelf(SPELL_CHI_WAVE, true);
    }

    void ExecuteEvent(uint32 eventId) override
    {
        switch (eventId)
        {
            case EVENT_WITHER_WILL:
                if (!me->HasAura(SPELL_BOUNDS_OF_REALITY))
                    DoCastAOE(SPELL_WITHER_WILL);
                events.Repeat(5s);
                break;
            case EVENT_TOUCH_OF_NOTHINGNESS:
                if (!me->HasAura(SPELL_BOUNDS_OF_REALITY))
                    DoCastAOE(SPELL_TOUCH_OF_NOTHINGNESS);
                events.Repeat(30s);
                break;
            case EVENT_BOUNDS_OF_REALITY:
            {
                Talk(urand(0, 1) ? SAY_FIGMENT : SAY_FIGMENT_2);
                DespawnFigments();
                DoCastSelf(SPELL_BOUNDS_OF_REALITY, true);
                me->SetCanMelee(false);

                // Every player summons a figment of himself
                me->GetMap()->DoOnPlayers([](Player* player)
                {
                    if (player->IsAlive() && !player->IsGameMaster())
                        player->CastSpell(player, SPELL_FIGMENT_OF_DOUBT_SUMMON, true);
                });

                events.ScheduleEvent(EVENT_CHECK_FIGMENTS, 3s);
                events.Repeat(60s);
                break;
            }
            case EVENT_CHECK_FIGMENTS:
            {
                bool figmentAlive = false;
                for (ObjectGuid const& guid : _figments)
                    if (Creature* figment = ObjectAccessor::GetCreature(*me, guid))
                        if (figment->IsAlive())
                            figmentAlive = true;

                if (figmentAlive)
                {
                    events.Repeat(1s);
                    break;
                }

                // All figments are gone: reality is restored
                _figments.clear();
                me->RemoveAurasDueToSpell(SPELL_BOUNDS_OF_REALITY);
                me->SetCanMelee(true);
                break;
            }
            default:
                break;
        }
    }

private:
    void DespawnFigments()
    {
        for (ObjectGuid const& guid : _figments)
            if (Creature* figment = ObjectAccessor::GetCreature(*me, guid))
                figment->DespawnOrUnsummon();
        _figments.clear();
    }

    GuidSet _figments;
};

// 56792 - Figment of Doubt
struct npc_figment_of_doubt : public ScriptedAI
{
    npc_figment_of_doubt(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript()), _released(false) { }

    void IsSummonedBy(WorldObject* summoner) override
    {
        Unit* unitSummoner = summoner->ToUnit();
        if (!unitSummoner)
            return;

        // The figment is a mirror image of its summoner
        unitSummoner->CastSpell(me, SPELL_FIGMENT_OF_DOUBT_CLONE, true);
        if (Player* player = unitSummoner->ToPlayer())
        {
            if (Item* mainHand = player->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_MAINHAND))
                me->SetVirtualItem(0, mainHand->GetEntry());
            if (Item* offHand = player->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_OFFHAND))
                me->SetVirtualItem(1, offHand->GetEntry());
        }

        DoCastSelf(SPELL_GROW, true);

        if (Creature* sha = _instance->GetCreature(BOSS_SHA_OF_DOUBT))
            if (sha->IsAIEnabled())
                sha->AI()->SetGUID(me->GetGUID(), NPC_FIGMENT_OF_DOUBT);

        if (me->IsValidAttackTarget(unitSummoner))
            AttackStart(unitSummoner);
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        DoCastSelf(SPELL_GATHERING_DOUBT, true);
        _events.ScheduleEvent(EVENT_GATHERING_DOUBT, 1s);
    }

    void JustDied(Unit* /*killer*/) override
    {
        me->RemoveAurasDueToSpell(SPELL_GATHERING_DOUBT);
        DoCastSelf(SPELL_DROWNED_STATE, true);
        me->DespawnOrUnsummon(5s);
    }

    void UpdateAI(uint32 diff) override
    {
        if (_released || !UpdateVictim())
            return;

        _events.Update(diff);

        if (_events.ExecuteEvent() != EVENT_GATHERING_DOUBT)
            return;

        if (me->GetAuraCount(SPELL_GATHERING_DOUBT_STACK) < GATHERING_DOUBT_MAX_STACKS)
        {
            _events.Repeat(1s);
            return;
        }

        // Fully gathered: the doubt is released on the group and heals the Sha (Release Doubt effect 1, see conditions)
        _released = true;
        me->RemoveAurasDueToSpell(SPELL_GATHERING_DOUBT);
        DoCastAOE(SPELL_RELEASE_DOUBT, true);
        if (Creature* sha = _instance->GetCreature(BOSS_SHA_OF_DOUBT))
            if (sha->IsAIEnabled())
                sha->AI()->DoAction(NPC_FIGMENT_OF_DOUBT);
        me->KillSelf();
    }

private:
    InstanceScript* _instance;
    EventMap _events;
    bool _released;
};

// 106113 - Touch of Nothingness
class spell_sha_of_doubt_touch_of_nothingness : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        // The area-entry effect has no target condition of its own: it touches one random player
        targets.remove_if([](WorldObject* target) { return target->GetTypeId() != TYPEID_PLAYER; });
        Trinity::Containers::RandomResize(targets, 1);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_sha_of_doubt_touch_of_nothingness::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENTRY);
    }
};

void AddSC_boss_sha_of_doubt()
{
    RegisterTempleOfJadeSerpentCreatureAI(boss_sha_of_doubt);
    RegisterTempleOfJadeSerpentCreatureAI(npc_figment_of_doubt);
    RegisterSpellScript(spell_sha_of_doubt_touch_of_nothingness);
}
