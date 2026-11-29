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
#include "stormstout_brewery.h"
#include "Containers.h"
#include "InstanceScript.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "ScriptedCreature.h"
#include "SpellScript.h"
#include <iterator>

enum SBTrashSpells
{
    // Hozen Party Animal
    SPELL_HOZEN_PIRATE_HAT          = 115762,
    SPELL_HOZEN_HAT                 = 118916,
    SPELL_HOZU_PARTY_HAT_1          = 106655,
    SPELL_HOZU_PARTY_HAT_2          = 127852,
    SPELL_HOZU_PARTY_HAT_3          = 127853,
    SPELL_HOZU_PARTY_HAT_4          = 127854,
    SPELL_FIREWORKS                 = 124556,
    SPELL_FIREWORK_COSMETIC_1       = 126169,
    SPELL_FIREWORK_COSMETIC_2       = 128313,
    SPELL_FIREWORK_COSMETIC_3       = 128314,
    SPELL_FIREWORK_COSMETIC_5       = 128316,
    SPELL_FIREWORK_COSMETIC_6       = 128317,
    SPELL_FIREWORK_COSMETIC_7       = 128318,

    // Aqua Dancer and Fiery Trickster
    SPELL_SPLASH                    = 107030,
    SPELL_AQUATIC_ILLUSION          = 107044,
    SPELL_FIERY_ILLUSION            = 107175,

    // Habanero Brew
    SPELL_HABANERO_INFUSED          = 106787
};

enum SBTrashEvents
{
    EVENT_FIREWORK                  = 1,
    EVENT_PARTY_MOVE,
    EVENT_FIND_HOZEN
};

enum SBTrashMisc
{
    ACTION_PARTY_LINKED             = 10,
    SAY_ENTERTAINER_DEATH           = 0
};

uint32 const PartyHats[] =
{
    SPELL_HOZEN_PIRATE_HAT, SPELL_HOZEN_HAT, SPELL_HOZU_PARTY_HAT_1, SPELL_HOZU_PARTY_HAT_2, SPELL_HOZU_PARTY_HAT_3, SPELL_HOZU_PARTY_HAT_4
};

uint32 const PartyFireworks[] =
{
    SPELL_FIREWORKS, SPELL_FIREWORK_COSMETIC_1, SPELL_FIREWORK_COSMETIC_2, SPELL_FIREWORK_COSMETIC_3, SPELL_FIREWORK_COSMETIC_5,
    SPELL_FIREWORK_COSMETIC_6, SPELL_FIREWORK_COSMETIC_7
};

// The partygoers leave through the barrel door once Ook-Ook has been called
Position const PartyExitPath[] =
{
    { -766.2f,  1390.8f,  146.7f, 1.8f  },
    { -775.55f, 1422.47f, 139.5f, 3.4f  },
    { -801.81f, 1415.04f, 139.7f, 3.38f },
    { -814.9f,  1411.7f,  134.6f, 3.38f },
    { -811.6f,  1399.9f,  132.3f, 4.98f },
    { -804.4f,  1383.6f,  126.7f, 5.9f  },
    { -783.2f,  1383.4f,  126.7f, 4.9f  }
};

// 57097, 56927, 59684 - Hozen Party Animal
struct npc_sb_hozen_party_animal : public ScriptedAI
{
    npc_sb_hozen_party_animal(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript()), _linked(false), _leaving(false),
        _nextPoint(0) { }

    void JustAppeared() override
    {
        // The party is already over in this instance
        if (_instance->GetData(DATA_HOZEN_SLAIN) >= HOZEN_SLAIN_FOR_OOK_OOK || _instance->GetBossState(BOSS_OOK_OOK) == DONE)
        {
            me->DespawnOrUnsummon(0s, Seconds(WEEK));
            return;
        }

        DoCastSelf(Trinity::Containers::SelectRandomContainerElement(PartyHats), true);
    }

    void Reset() override
    {
        _linked = false;
        _events.Reset();
        if (!_leaving)
            _events.ScheduleEvent(EVENT_FIREWORK, 2s, 28s);
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_PARTY_LINKED:
                _linked = true;
                break;
            case ACTION_PARTY_OVER:
                if (_leaving || me->IsInCombat())
                    break;
                _leaving = true;
                _events.Reset();
                me->SetReactState(REACT_PASSIVE);
                _nextPoint = me->GetDistance(PartyExitPath[0]) > me->GetDistance(PartyExitPath[1]) ? 1 : 0;
                _events.ScheduleEvent(EVENT_PARTY_MOVE, 100ms);
                break;
            default:
                break;
        }
    }

    void JustEngagedWith(Unit* who) override
    {
        _events.CancelEvent(EVENT_FIREWORK);

        // A disrupted party: the nearby partygoers join in, without pulling their own neighbours
        if (_linked)
            return;

        std::list<Creature*> partyAnimals;
        GetCreatureListWithEntryInGrid(partyAnimals, me, me->GetEntry(), 15.0f);
        for (Creature* partyAnimal : partyAnimals)
        {
            if (partyAnimal == me || !partyAnimal->IsAlive() || partyAnimal->IsInCombat() || !partyAnimal->IsAIEnabled())
                continue;

            partyAnimal->AI()->DoAction(ACTION_PARTY_LINKED);
            partyAnimal->AI()->AttackStart(who);
        }
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        if (_leaving)
            return;

        ScriptedAI::EnterEvadeMode(why);
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (!_leaving || type != POINT_MOTION_TYPE || id != _nextPoint)
            return;

        ++_nextPoint;
        if (_nextPoint >= std::size(PartyExitPath))
        {
            me->DespawnOrUnsummon(0s, Seconds(WEEK));
            return;
        }

        _events.ScheduleEvent(EVENT_PARTY_MOVE, 100ms);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_FIREWORK:
                    if (!me->IsInCombat())
                        DoCastSelf(Trinity::Containers::SelectRandomContainerElement(PartyFireworks));
                    _events.Repeat(2s, 28s);
                    break;
                case EVENT_PARTY_MOVE:
                    me->GetMotionMaster()->MovePoint(_nextPoint, PartyExitPath[_nextPoint]);
                    break;
                default:
                    break;
            }
        }

        if (_leaving)
            return;

        UpdateVictim();
    }

private:
    InstanceScript* _instance;
    EventMap _events;
    bool _linked;
    bool _leaving;
    uint32 _nextPoint;
};

// Base for the Aqua Dancers and Fiery Tricksters: entertainers that keep a hozen brawler under an illusion.
// They die to a single hit, and each one that dies hurts its brawler for half of its health and wakes it up.
struct npc_sb_hozen_entertainer : public ScriptedAI
{
    npc_sb_hozen_entertainer(Creature* creature, uint32 brawlerEntry, uint32 illusionSpell, float searchRange, bool exclusive, SpellSchoolMask school)
        : ScriptedAI(creature), _brawlerEntry(brawlerEntry), _illusionSpell(illusionSpell), _searchRange(searchRange), _exclusive(exclusive),
        _school(school) { }

    void JustAppeared() override
    {
        me->SetReactState(REACT_PASSIVE);
        me->SetDisableGravity(true);
        _hozenGuid.Clear();

        // Wait for the brawlers of the grid to be loaded
        _events.ScheduleEvent(EVENT_FIND_HOZEN, 1s);
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        damage = me->GetHealth();
    }

    void JustDied(Unit* killer) override
    {
        if (_illusionSpell == SPELL_AQUATIC_ILLUSION)
            DoCastSelf(SPELL_SPLASH, true);

        Creature* hozen = ObjectAccessor::GetCreature(*me, _hozenGuid);
        if (!hozen || !hozen->IsAlive())
            return;

        Talk(SAY_ENTERTAINER_DEATH);

        Unit* attacker = killer ? killer : me;
        Unit::DealDamage(attacker, hozen, uint32(hozen->GetMaxHealth() / 2), nullptr, DIRECT_DAMAGE, _school);

        if (killer && hozen->IsAlive() && hozen->IsAIEnabled() && hozen->IsValidAttackTarget(killer))
            hozen->AI()->AttackStart(killer);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        if (_events.ExecuteEvent() != EVENT_FIND_HOZEN)
            return;

        Creature* hozen = GetClosestCreatureWithEntry(me, _brawlerEntry, _searchRange);
        if (!hozen || (_exclusive && hozen->HasAura(_illusionSpell)))
            return;

        DoCast(hozen, _illusionSpell, true);
        _hozenGuid = hozen->GetGUID();
    }

private:
    EventMap _events;
    ObjectGuid _hozenGuid;
    uint32 _brawlerEntry;
    uint32 _illusionSpell;
    float _searchRange;
    bool _exclusive;
    SpellSchoolMask _school;
};

// 56865 - Aqua Dancer
struct npc_sb_aqua_dancer : public npc_sb_hozen_entertainer
{
    npc_sb_aqua_dancer(Creature* creature)
        : npc_sb_hozen_entertainer(creature, NPC_SODDEN_HOZEN_BRAWLER, SPELL_AQUATIC_ILLUSION, 30.0f, false, SPELL_SCHOOL_MASK_FROST) { }
};

// 56867 - Fiery Trickster
struct npc_sb_fiery_trickster : public npc_sb_hozen_entertainer
{
    npc_sb_fiery_trickster(Creature* creature)
        : npc_sb_hozen_entertainer(creature, NPC_INFLAMED_HOZEN_BRAWLER, SPELL_FIERY_ILLUSION, 39.0f, true, SPELL_SCHOOL_MASK_FIRE) { }
};

// 56731 - Habanero Brew
struct npc_sb_habanero_brew : public ScriptedAI
{
    npc_sb_habanero_brew(Creature* creature) : ScriptedAI(creature) { }

    void JustAppeared() override
    {
        me->SetReactState(REACT_PASSIVE);

        // Habanero-Infused: a brew hit by another explosion goes off as well
        if (!me->HasAura(SPELL_HABANERO_INFUSED))
            DoCastSelf(SPELL_HABANERO_INFUSED, true);

        // Clicking the brew makes it cast Spicy Explosion (npc_spellclick_spells)
        me->SetNpcFlag(UNIT_NPC_FLAG_SPELLCLICK);
    }

    void OnSpellClick(Unit* /*clicker*/, bool spellClickHandled) override
    {
        if (spellClickHandled)
            me->RemoveNpcFlag(UNIT_NPC_FLAG_SPELLCLICK);
    }

    void JustDied(Unit* /*killer*/) override
    {
        me->RemoveNpcFlag(UNIT_NPC_FLAG_SPELLCLICK);
        me->DespawnOrUnsummon(1s);
    }

    void UpdateAI(uint32 /*diff*/) override { }
};

// 107205 - Spicy Explosion
class spell_sb_spicy_explosion : public SpellScript
{
    static bool IsHozen(uint32 entry)
    {
        switch (entry)
        {
            case NPC_HOZEN_PARTY_ANIMAL_1:
            case NPC_HOZEN_PARTY_ANIMAL_2:
            case NPC_HOZEN_PARTY_ANIMAL_3:
            case NPC_DRUNKEN_HOZEN_BRAWLER:
            case NPC_SLEEPY_HOZEN_BRAWLER:
            case NPC_INFLAMED_HOZEN_BRAWLER:
            case NPC_SODDEN_HOZEN_BRAWLER:
                return true;
            default:
                return false;
        }
    }

    void FilterInstakillTargets(std::list<WorldObject*>& targets)
    {
        // The explosion only blows up the partying hozen; other brews are set off by the damage effect instead
        targets.remove_if([](WorldObject* target) { return target->GetTypeId() != TYPEID_UNIT || !IsHozen(target->GetEntry()); });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_sb_spicy_explosion::FilterInstakillTargets, EFFECT_1, TARGET_UNIT_SRC_AREA_ENTRY);
    }
};

void AddSC_stormstout_brewery()
{
    RegisterStormstoutBreweryCreatureAI(npc_sb_hozen_party_animal);
    RegisterStormstoutBreweryCreatureAI(npc_sb_aqua_dancer);
    RegisterStormstoutBreweryCreatureAI(npc_sb_fiery_trickster);
    RegisterStormstoutBreweryCreatureAI(npc_sb_habanero_brew);
    RegisterSpellScript(spell_sb_spicy_explosion);
}
