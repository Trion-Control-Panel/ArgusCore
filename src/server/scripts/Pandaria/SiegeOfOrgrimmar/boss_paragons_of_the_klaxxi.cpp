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

// Siege of Orgrimmar - Paragons of the Klaxxi (encounter 1593).
// The Klaxxi Paragons (71592) is a static, invisible controller. It summons the nine paragons on their amber pillars and the
// Mantid Amber fight starter; talking to the amber starts the encounter. Three paragons are always active: when one dies the
// paragon marked with Ready to Fight jumps down and the next one in the sequence is marked. The encounter is done when all nine
// paragons are dead.

#include "ScriptMgr.h"
#include "Containers.h"
#include "InstanceScript.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "SpellInfo.h"
#include "SpellScript.h"
#include "TemporarySummon.h"
#include "siege_of_orgrimmar.h"

#include <array>
#include <cmath>
#include <list>
#include <vector>

namespace
{
enum KlaxxiParagonTexts
{
    // shared by every paragon
    SAY_PARAGON_AGGRO               = 0,
    SAY_PARAGON_DEATH               = 1,
    SAY_PARAGON_WIPE                = 2,
    SAY_PARAGON_KILL                = 3,
    SAY_PARAGON_SPELL               = 4,

    // Xaril
    EMOTE_XARIL_CATALYST_BLUE       = 5,
    EMOTE_XARIL_CATALYST_RED        = 6,
    EMOTE_XARIL_CATALYST_YELLOW     = 7,

    // The Klaxxi Paragons (controller)
    EMOTE_KLAXXI_BERSERK            = 0
};

enum KlaxxiParagonSpells
{
    // encounter
    SPELL_KLAXXI_BERSERK                = 146982,
    SPELL_READY_TO_FIGHT                = 143542,
    SPELL_PARAGONS_PURPOSE_AURA         = 143482,
    SPELL_PARAGONS_PURPOSE_HEAL         = 143483,
    SPELL_COSMETIC_FOR_FIGHT_STARTER    = 143548,
    SPELL_KLAXXI_ZERO_ENERGY            = 72242,

    // Kil'ruk the Wind-Reaver
    SPELL_KILRUK_THE_WIND_REAVER        = 142926, // triggers 142918 Razor Sharp Blades (melee override)
    SPELL_EXPOSED_VEINS                 = 142931,
    SPELL_GOUGE                         = 143939,
    SPELL_MUTILATE                      = 143941,
    SPELL_DEATH_FROM_ABOVE_DMG          = 142232,
    SPELL_DEATH_FROM_ABOVE_MARK         = 144126,
    SPELL_REAVE_AOE                     = 148677,
    SPELL_REAVE                         = 148681,

    // Xaril the Poisoned Mind
    SPELL_XARIL_THE_POISONED_MIND       = 142932, // triggers 142927 Tenderizing Strikes (melee override)
    SPELL_TENDERIZING_STRIKES_DMG       = 142929,
    SPELL_CAUSTIC_BLOOD                 = 142315,
    SPELL_BLOODY_EXPLOSION_DUMMY        = 142782,
    SPELL_BLOODY_EXPLOSION_DMG          = 142317,
    SPELL_TOXIC_INJECTION               = 142528,
    SPELL_TOXIN_BLUE                    = 142532,
    SPELL_TOXIN_RED                     = 142533,
    SPELL_TOXIN_YELLOW                  = 142534,
    SPELL_CATALYST_BLUE                 = 142725,
    SPELL_CATALYST_RED                  = 142726,
    SPELL_CATALYST_YELLOW               = 142727,
    SPELL_REACTION_BLUE                 = 142735,
    SPELL_REACTION_RED                  = 142736,
    SPELL_REACTION_YELLOW               = 142737,

    // Kaz'tik the Manipulator
    SPELL_MESMERIZE_AOE                 = 142668,
    SPELL_MESMERIZE                     = 142671,

    // Hungry Kunchong
    SPELL_KUNCHONG_SWIPE                = 142655,
    SPELL_MOLT                          = 142651,
    SPELL_DEVOUR_CHANNEL                = 142649,
    SPELL_HUNGRY                        = 142630, // triggers 142638 every second
    SPELL_DEVOUR_KILL                   = 142638,
    SPELL_DEVOUR_MARK                   = 142636,
    SPELL_THICK_SHELL                   = 142667,

    // Korven the Prime
    SPELL_ENCASE_IN_AMBER               = 142564,
    SPELL_AMBER_REGENERATION            = 144119,
    SPELL_AMBER_BARRIER                 = 144120,
    SPELL_SHIELD_BASH                   = 143974,
    SPELL_VICIOUS_ASSAULT_BLEED         = 143979,
    SPELL_VICIOUS_ASSAULT_DMG           = 143981,

    // Iyyokuk the Lucid
    SPELL_GREEN_MANTID_WINGS            = 126316,
    SPELL_DIMINISH                      = 143666,
    SPELL_INSANE_CALCULATION            = 142416,
    SPELL_FIERY_EDGE_BEAM               = 142808,
    SPELL_FIERY_EDGE_PREPARE            = 142811,
    SPELL_FIERY_EDGE_DMG                = 142809,

    // Ka'roz the Locust
    SPELL_STORE_KINETIC_ENERGY          = 143709,
    SPELL_FLASH_AURA                    = 143700,
    SPELL_FLASH_DMG                     = 148594, // triggers 143701 Whirling
    SPELL_WHIRLING                      = 143701,
    SPELL_HURL_AMBER_PERIODIC           = 143759,
    SPELL_HURL_AMBER_MISSILE            = 143733,

    // Skeer the Bloodseeker
    SPELL_HEWER_OF_FOES                 = 143273, // melee override (143274 Hew)
    SPELL_HEWN                          = 143275,
    SPELL_BLOODLETTING                  = 143280,
    SPELL_GROW                          = 44833,
    SPELL_BLOOD_INFUSION                = 143294,

    // Rik'kal the Dissector
    SPELL_MAD_SCIENTIST                 = 143277, // melee override (143278 Genetic Alteration)
    SPELL_GENETIC_ALTERATION_DMG        = 143279,
    SPELL_INJECTION                     = 143339,
    SPELL_INJECTION_REACTION            = 143340, // triggers 143383 five times
    SPELL_HUNGER                        = 143358,
    SPELL_FEED                          = 143362,
    SPELL_GENETIC_MODIFICATIONS         = 143355,
    SPELL_REGENERATE                    = 143356,
    SPELL_MUTATE_AOE                    = 143336,
    SPELL_MUTATE                        = 143337,
    SPELL_FAULTY_MUTATION               = 148589,
    SPELL_FAULTY_MUTATION_DMG           = 148587,

    // Hisek the Swarmkeeper
    SPELL_MULTI_SHOT                    = 144839,
    SPELL_AIM                           = 142948,
    SPELL_POINT_BLANK_SHOT              = 143505,
    SPELL_FIRE                          = 142950
};

enum KlaxxiParagonCreatures
{
    NPC_KLAXXI_MANTID_AMBER         = 71628,
    NPC_KLAXXI_HUNGRY_KUNCHONG      = 71420,
    NPC_KLAXXI_AMBER                = 71407,
    NPC_KLAXXI_BLOOD                = 71542,
    NPC_KLAXXI_AMBER_PARASITE       = 71578
};

enum KlaxxiParagonActions
{
    ACTION_KLAXXI_BEGIN_BATTLE      = 1,
    ACTION_KLAXXI_PARAGON_DIED,
    ACTION_KLAXXI_ENTER_BATTLE,
    ACTION_KLAXXI_MARK_NEXT,
    ACTION_KLAXXI_PARAGONS_PURPOSE,
    ACTION_KLAXXI_RESET,
    ACTION_KLAXXI_MESMERIZE,
    ACTION_KLAXXI_DEVOURED
};

enum KlaxxiParagonData
{
    DATA_KLAXXI_IN_FIGHT            = 1,
    DATA_KLAXXI_CAN_BE_ENCASED,
    DATA_KLAXXI_IS_BUSY,
    DATA_KLAXXI_ENCASE_TARGET
};

enum KlaxxiParagonPoints
{
    POINT_KLAXXI_JUMP_CENTER        = 1,
    POINT_KLAXXI_DFA_UP,
    POINT_KLAXXI_DFA_DOWN,
    POINT_KLAXXI_HURL_AMBER,
    POINT_KLAXXI_HURL_RETURN
};

enum KlaxxiParagonEvents
{
    // controller
    EVENT_KLAXXI_CHECK_WIPE         = 1,
    EVENT_KLAXXI_BERSERK,

    // shared by every paragon
    EVENT_KLAXXI_PARAGONS_PURPOSE,

    EVENT_KILRUK_GOUGE,
    EVENT_KILRUK_DEATH_FROM_ABOVE,
    EVENT_KILRUK_REAVE,
    EVENT_XARIL_CATALYST,
    EVENT_KAZTIK_KUNCHONGS,
    EVENT_KAZTIK_MESMERIZE,
    EVENT_KORVEN_SHIELD_BASH,
    EVENT_KORVEN_ENCASE_IN_AMBER,
    EVENT_IYYOKUK_DIMINISH,
    EVENT_IYYOKUK_INSANE_CALCULATION,
    EVENT_KAROZ_FLASH,
    EVENT_KAROZ_FLASH_TIMEOUT,
    EVENT_KAROZ_HURL_AMBER,
    EVENT_KAROZ_HURL_AMBER_END,
    EVENT_SKEER_BLOODLETTING,
    EVENT_RIKKAL_MUTATE,
    EVENT_HISEK_MULTI_SHOT,
    EVENT_HISEK_AIM,

    // adds
    EVENT_KUNCHONG_CHECK,
    EVENT_KUNCHONG_SWIPE,
    EVENT_AMBER_CHECK,
    EVENT_BLOOD_RETARGET,
    EVENT_BLOOD_CHECK,
    EVENT_PARASITE_HUNGER,
    EVENT_PARASITE_FEED
};

// Index order of the controller's paragon table
enum KlaxxiParagonIndex : uint8
{
    PARAGON_KILRUK                  = 0,
    PARAGON_XARIL,
    PARAGON_KAZTIK,
    PARAGON_KORVEN,
    PARAGON_IYYOKUK,
    PARAGON_KAROZ,
    PARAGON_SKEER,
    PARAGON_RIKKAL,
    PARAGON_HISEK
};

constexpr uint8 KLAXXI_ACTIVE_PARAGONS = 3;

constexpr std::array<uint32, MAX_PARAGONS_OF_THE_KLAXXI> ParagonEntries =
{
    NPC_KILRUK_THE_WIND_REAVER,
    NPC_XARIL_THE_POISONED_MIND,
    NPC_KAZTIK_THE_MANIPULATOR,
    NPC_KORVEN_THE_PRIME,
    NPC_IYYOKUK_THE_LUCID,
    NPC_KAROZ_THE_LOCUST,
    NPC_SKEER_THE_BLOODSEEKER,
    NPC_RIKKAL_THE_DISSECTOR,
    NPC_HISEK_THE_SWARMKEEPER
};

// Order in which the paragons join the fight; the first three start it.
constexpr std::array<uint8, MAX_PARAGONS_OF_THE_KLAXXI> ParagonSequence =
{
    PARAGON_SKEER, PARAGON_RIKKAL, PARAGON_HISEK, PARAGON_KAROZ, PARAGON_KORVEN,
    PARAGON_IYYOKUK, PARAGON_XARIL, PARAGON_KAZTIK, PARAGON_KILRUK
};

// Amber pillars, same index order as ParagonEntries
std::array<Position, MAX_PARAGONS_OF_THE_KLAXXI> const ParagonPositions =
{ {
    { 1589.198f, -5701.658f, -270.516f, 3.497437f },
    { 1602.252f, -5765.936f, -291.0546f, 1.814512f },
    { 1561.88f, -5608.125f, -291.0987f, 4.969732f },
    { 1650.016f, -5732.452f, -291.0862f, 2.539645f },
    { 1570.316f, -5674.297f, -270.566f, 6.128078f },
    { 1552.964f, -5640.806f, -291.1562f, 5.289442f },
    { 1608.894f, -5740.578f, -290.9958f, 2.023022f },
    { 1624.321f, -5730.018f, -291.0036f, 2.331927f },
    { 1519.401f, -5637.149f, -291.1007f, 5.62359f }
} };

Position const FightStarterPos      = { 1582.37f, -5685.979f, -314.4391f, 0.0f };
Position const ParagonArenaCenter   = { 1582.877f, -5696.859f, -314.6728f, 0.0f };
Position const HurlAmberPos         = { 1552.96f, -5640.80f, -291.14f, 5.28f };

constexpr uint8 KUNCHONG_POSITION_COUNT = 7;
std::array<Position, KUNCHONG_POSITION_COUNT> const KunchongPositions =
{ {
    { 1557.860718f, -5662.815918f, -314.76f, 4.002026f },
    { 1604.425415f, -5708.747070f, -314.76f, 1.634913f },
    { 1576.648926f, -5648.898926f, -314.76f, 3.482789f },
    { 1546.280640f, -5681.856934f, -314.72f, 4.548748f },
    { 1609.594849f, -5659.476074f, -314.65f, 2.251890f },
    { 1594.268555f, -5647.822266f, -314.72f, 3.073507f },
    { 1617.234131f, -5680.670898f, -314.70f, 1.439438f }
} };

std::array<Position, 4> const BloodlettingPositions =
{ {
    { 1590.69f, -5631.69f, -313.679f, 0.0f },
    { 1634.86f, -5697.51f, -313.696f, 0.0f },
    { 1575.19f, -5738.07f, -313.713f, 0.0f },
    { 1531.34f, -5672.67f, -313.68f, 0.0f }
} };

// Blue, red, yellow: same order as the EMOTE_XARIL_CATALYST_* texts
constexpr std::array<uint32, 3> XarilCatalysts = { SPELL_CATALYST_BLUE, SPELL_CATALYST_RED, SPELL_CATALYST_YELLOW };

// Player debuffs that must not survive a wipe or the end of the encounter
constexpr std::array<uint32, 18> KlaxxiPlayerDebuffs =
{
    SPELL_EXPOSED_VEINS, SPELL_TENDERIZING_STRIKES_DMG, SPELL_CAUSTIC_BLOOD, SPELL_TOXIN_BLUE, SPELL_TOXIN_RED, SPELL_TOXIN_YELLOW,
    SPELL_MESMERIZE, SPELL_DEVOUR_CHANNEL, SPELL_DEVOUR_MARK, SPELL_HEWN, SPELL_GENETIC_ALTERATION_DMG, SPELL_INJECTION,
    SPELL_HUNGER, SPELL_FEED, SPELL_MUTATE, SPELL_FAULTY_MUTATION, SPELL_FIERY_EDGE_PREPARE, SPELL_FIERY_EDGE_BEAM
};

// Active Mitigation buffs of the 7.3.5 tank specs: Shield of the Righteous, Shield Block, Ironfur, Blood Shield, Ironskin Brew,
// Demon Spikes. Caustic Blood and Injection do not apply to a tank that has one of them up.
constexpr std::array<uint32, 6> ActiveMitigationAuras = { 132403, 132404, 192081, 77535, 215479, 203819 };

bool IsUsingActiveMitigation(Unit const* target)
{
    for (uint32 spellId : ActiveMitigationAuras)
        if (target->HasAura(spellId))
            return true;

    return false;
}

bool IsDamageDealer(Player const* player)
{
    ChrSpecializationEntry const* spec = player->GetPrimarySpecializationEntry();
    return spec && spec->GetRole() == ChrSpecializationRole::Dps;
}

// Keeps one random damage dealer if there is one, otherwise one random player
void SelectOnePreferringDamageDealers(std::list<WorldObject*>& targets)
{
    targets.remove_if([](WorldObject const* object) { return !object->IsPlayer(); });

    std::list<WorldObject*> dps;
    for (WorldObject* object : targets)
        if (IsDamageDealer(object->ToPlayer()))
            dps.push_back(object);

    if (!dps.empty())
        targets.swap(dps);

    Trinity::Containers::RandomResize(targets, 1);
}

// Alive paragons that are currently fighting, within range of the searcher
std::vector<Creature*> GetFightingParagons(WorldObject const* searcher, float range)
{
    std::vector<Creature*> paragons;
    for (uint32 entry : ParagonEntries)
    {
        std::list<Creature*> found;
        searcher->GetCreatureListWithEntryInGrid(found, entry, range);
        for (Creature* paragon : found)
            if (paragon->IsAlive() && paragon->IsAIEnabled() && paragon->AI()->GetData(DATA_KLAXXI_IN_FIGHT))
                paragons.push_back(paragon);
    }

    return paragons;
}

void JumpWithArc(Unit* unit, Position const& pos, uint32 pointId)
{
    float const speedZ = 15.0f;
    float const speedXY = std::max(unit->GetExactDist2d(pos), 1.0f) * 10.0f / speedZ;
    unit->GetMotionMaster()->MoveJump(pos, speedXY, speedZ, pointId);
}
}

// 71592 - The Klaxxi Paragons
struct npc_soo_klaxxi_paragons : public ScriptedAI
{
    npc_soo_klaxxi_paragons(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript()), _summons(creature)
    {
        SetCombatMovement(false);
    }

    void Reset() override
    {
        me->SetReactState(REACT_PASSIVE);
    }

    void JustAppeared() override
    {
        ScriptedAI::JustAppeared();
        me->setActive(true);
        ResetBattle();
    }

    void JustSummoned(Creature* summon) override
    {
        _summons.Summon(summon);
    }

    void SummonedCreatureDespawn(Creature* summon) override
    {
        _summons.Despawn(summon);
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_KLAXXI_BEGIN_BATTLE:
                BeginBattle();
                break;
            case ACTION_KLAXXI_PARAGON_DIED:
                ParagonDied();
                break;
            default:
                break;
        }
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_KLAXXI_CHECK_WIPE:
                    if (IsWiped())
                    {
                        Wipe();
                        return;
                    }
                    _events.Repeat(5s);
                    break;
                case EVENT_KLAXXI_BERSERK:
                    Talk(EMOTE_KLAXXI_BERSERK);
                    for (ObjectGuid const& guid : _paragonGuids)
                        if (Creature* paragon = ObjectAccessor::GetCreature(*me, guid))
                            if (paragon->IsAlive())
                                paragon->AddAura(SPELL_KLAXXI_BERSERK, paragon);
                    break;
                default:
                    break;
            }
        }
    }

private:
    Creature* GetParagon(uint8 index) const
    {
        return ObjectAccessor::GetCreature(*me, _paragonGuids[index]);
    }

    void ResetBattle()
    {
        _events.Reset();
        _summons.DespawnAll();
        _paragonGuids.fill(ObjectGuid::Empty);
        _sequenceIndex = 0;
        _deadParagons = 0;
        _inProgress = false;

        if (!_instance)
            return;

        ClearPlayerDebuffs();

        if (_instance->GetBossState(DATA_PARAGONS_OF_THE_KLAXXI) == DONE)
            return;

        for (uint8 i = 0; i < MAX_PARAGONS_OF_THE_KLAXXI; ++i)
        {
            Creature* paragon = me->SummonCreature(ParagonEntries[i], ParagonPositions[i]);
            if (!paragon)
                continue;

            _paragonGuids[i] = paragon->GetGUID();

            for (uint8 j = 0; j < KLAXXI_ACTIVE_PARAGONS; ++j)
                if (ParagonSequence[j] == i)
                    paragon->AddAura(SPELL_READY_TO_FIGHT, paragon);
        }

        me->SummonCreature(NPC_KLAXXI_MANTID_AMBER, FightStarterPos);

        _instance->SetBossState(DATA_PARAGONS_OF_THE_KLAXXI, NOT_STARTED);
    }

    void BeginBattle()
    {
        if (_inProgress || !_instance)
            return;

        EncounterState const state = _instance->GetBossState(DATA_PARAGONS_OF_THE_KLAXXI);
        if (state == DONE || state == IN_PROGRESS)
            return;

        _inProgress = true;
        _instance->SetBossState(DATA_PARAGONS_OF_THE_KLAXXI, IN_PROGRESS);

        for (ObjectGuid const& guid : _paragonGuids)
            if (Creature* paragon = ObjectAccessor::GetCreature(*me, guid))
                if (paragon->IsAlive() && paragon->IsAIEnabled())
                    paragon->AI()->DoAction(ACTION_KLAXXI_ENTER_BATTLE);

        MarkNextParagon();

        _events.ScheduleEvent(EVENT_KLAXXI_CHECK_WIPE, 5s);
        _events.ScheduleEvent(EVENT_KLAXXI_BERSERK, 12min);
    }

    void ParagonDied()
    {
        if (!_inProgress)
            return;

        if (++_deadParagons >= MAX_PARAGONS_OF_THE_KLAXXI)
        {
            FinishBattle();
            return;
        }

        // the fighting paragons heal up and grow stronger, then the marked paragon joins the fight
        for (ObjectGuid const& guid : _paragonGuids)
        {
            Creature* paragon = ObjectAccessor::GetCreature(*me, guid);
            if (!paragon || !paragon->IsAlive() || !paragon->IsAIEnabled())
                continue;

            paragon->AI()->DoAction(ACTION_KLAXXI_PARAGONS_PURPOSE);
            paragon->AI()->DoAction(ACTION_KLAXXI_ENTER_BATTLE);
        }

        MarkNextParagon();
    }

    void MarkNextParagon()
    {
        uint32 const next = uint32(_sequenceIndex) + KLAXXI_ACTIVE_PARAGONS;
        if (next >= MAX_PARAGONS_OF_THE_KLAXXI)
            return;

        if (Creature* paragon = GetParagon(ParagonSequence[next]))
            if (paragon->IsAlive() && paragon->IsAIEnabled())
                paragon->AI()->DoAction(ACTION_KLAXXI_MARK_NEXT);

        ++_sequenceIndex;
    }

    void FinishBattle()
    {
        _inProgress = false;
        _events.Reset();
        ClearPlayerDebuffs();

        // the corpses stay; the summon list is only emptied by a reset
        _instance->SetBossState(DATA_PARAGONS_OF_THE_KLAXXI, DONE);
    }

    bool IsWiped() const
    {
        bool playerInRange = false;
        me->GetMap()->DoOnPlayers([&](Player* player)
        {
            if (!playerInRange && player->IsAlive() && !player->IsGameMaster() && me->IsWithinDistInMap(player, 100.0f))
                playerInRange = true;
        });

        if (!playerInRange)
            return true;

        // a fighting paragon pulled out of the arena resets the encounter
        for (ObjectGuid const& guid : _paragonGuids)
            if (Creature* paragon = ObjectAccessor::GetCreature(*me, guid))
                if (paragon->IsAlive() && paragon->IsAIEnabled() && paragon->AI()->GetData(DATA_KLAXXI_IN_FIGHT)
                    && !me->IsWithinDistInMap(paragon, 100.0f))
                    return true;

        return false;
    }

    void Wipe()
    {
        for (ObjectGuid const& guid : _paragonGuids)
            if (Creature* paragon = ObjectAccessor::GetCreature(*me, guid))
                if (paragon->IsAlive() && paragon->IsAIEnabled())
                    paragon->AI()->DoAction(ACTION_KLAXXI_RESET);

        _instance->SetBossState(DATA_PARAGONS_OF_THE_KLAXXI, FAIL);
        ResetBattle();
    }

    void ClearPlayerDebuffs()
    {
        for (uint32 spellId : KlaxxiPlayerDebuffs)
            _instance->DoRemoveAurasDueToSpellOnPlayers(spellId);
    }

    InstanceScript* _instance;
    SummonList _summons;
    EventMap _events;
    std::array<ObjectGuid, MAX_PARAGONS_OF_THE_KLAXXI> _paragonGuids = { };
    uint8 _sequenceIndex = 0;
    uint8 _deadParagons = 0;
    bool _inProgress = false;
};

// Shared behaviour of the nine paragons: they wait on their pillar until the controller lets them jump into the arena, never
// evade on their own (the controller resets the encounter) and report their death to the controller.
struct npc_soo_klaxxi_paragonAI : public ScriptedAI
{
    npc_soo_klaxxi_paragonAI(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript()), _summons(creature) { }

    void Reset() override
    {
        events.Reset();
        _active = false;
        me->SetReactState(REACT_PASSIVE);
        me->SetImmuneToPC(true);
        me->SetDisableGravity(true);
    }

    void JustAppeared() override
    {
        ScriptedAI::JustAppeared();
        ApplyWaitingAuras();
    }

    void EnterEvadeMode(EvadeReason /*why*/) override { }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_KLAXXI_ENTER_BATTLE:
                EnterBattle();
                break;
            case ACTION_KLAXXI_MARK_NEXT:
                me->AddAura(SPELL_READY_TO_FIGHT, me);
                break;
            case ACTION_KLAXXI_PARAGONS_PURPOSE:
                if (_active)
                {
                    DoCastSelf(SPELL_PARAGONS_PURPOSE_HEAL, true);
                    DoCastSelf(SPELL_PARAGONS_PURPOSE_AURA, true);
                }
                break;
            case ACTION_KLAXXI_RESET:
                if (_active)
                    Talk(SAY_PARAGON_WIPE);
                _active = false;
                events.Reset();
                _summons.DespawnAll();
                me->RemoveAllAreaTriggers();
                break;
            default:
                break;
        }
    }

    uint32 GetData(uint32 type) const override
    {
        switch (type)
        {
            case DATA_KLAXXI_IN_FIGHT:
                return (_active && me->IsAlive()) ? 1 : 0;
            case DATA_KLAXXI_CAN_BE_ENCASED:
                return CanBeEncased() ? 1 : 0;
            default:
                break;
        }

        return 0;
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type == EFFECT_MOTION_TYPE && id == POINT_KLAXXI_JUMP_CENTER && !_active && me->IsAlive())
            Activate();
    }

    void JustSummoned(Creature* summon) override
    {
        _summons.Summon(summon);
        if (_active)
            DoZoneInCombat(summon);
    }

    void SummonedCreatureDespawn(Creature* summon) override
    {
        _summons.Despawn(summon);
    }

    void KilledUnit(Unit* victim) override
    {
        if (victim->IsPlayer())
            Talk(SAY_PARAGON_KILL);
    }

    void JustDied(Unit* /*killer*/) override
    {
        _active = false;
        events.Reset();
        _summons.DespawnAll();
        me->RemoveAllAreaTriggers();

        Talk(SAY_PARAGON_DEATH);
        OnParagonDied();

        if (_instance)
        {
            _instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
            if (Creature* controller = _instance->GetCreature(DATA_PARAGONS_OF_THE_KLAXXI))
                if (controller->IsAIEnabled())
                    controller->AI()->DoAction(ACTION_KLAXXI_PARAGON_DIED);
        }
    }

    void UpdateAI(uint32 diff) override
    {
        if (!_active)
            return;

        // a paragon never evades: as long as the encounter runs it looks for players in the instance
        if (!UpdateVictim())
        {
            DoZoneInCombat();
            return;
        }

        events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING) || IsBusy())
            return;

        while (uint32 eventId = events.ExecuteEvent())
        {
            if (eventId == EVENT_KLAXXI_PARAGONS_PURPOSE)
            {
                DoCastSelf(SPELL_PARAGONS_PURPOSE_AURA, true);
                events.Repeat(50s);
            }
            else
                ExecuteParagonEvent(eventId);

            if (me->HasUnitState(UNIT_STATE_CASTING) || IsBusy())
                return;
        }
    }

protected:
    // cosmetic auras worn on the pillar (some of them trigger the paragon's melee-override aura)
    virtual void ApplyWaitingAuras() { }
    // the paragon landed in the arena: schedule its abilities
    virtual void OnActivated() { }
    // clean-up of the paragon's own player debuffs
    virtual void OnParagonDied() { }
    virtual void ExecuteParagonEvent(uint32 /*eventId*/) { }
    virtual bool CanBeEncased() const { return true; }
    // while true no event is executed (jumps that must not be interrupted)
    virtual bool IsBusy() const { return false; }

    bool IsActive() const { return _active; }

    InstanceScript* _instance;
    SummonList _summons;
    EventMap events;

private:
    void EnterBattle()
    {
        if (!me->IsAlive() || _active || !me->HasAura(SPELL_READY_TO_FIGHT))
            return;

        me->RemoveAurasDueToSpell(SPELL_READY_TO_FIGHT);
        me->SetDisableGravity(false);
        JumpWithArc(me, ParagonArenaCenter, POINT_KLAXXI_JUMP_CENTER);
    }

    void Activate()
    {
        _active = true;
        me->SetImmuneToPC(false);
        me->SetReactState(REACT_AGGRESSIVE);
        DoZoneInCombat();

        if (_instance)
            _instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);

        Talk(SAY_PARAGON_AGGRO);

        if (me->GetMap()->IsHeroicOrHigher())
            events.ScheduleEvent(EVENT_KLAXXI_PARAGONS_PURPOSE, 50s);

        OnActivated();
    }

    bool _active = false;
};

// 71161 - Kil'ruk the Wind-Reaver
struct boss_soo_kilruk_the_wind_reaver : public npc_soo_klaxxi_paragonAI
{
    boss_soo_kilruk_the_wind_reaver(Creature* creature) : npc_soo_klaxxi_paragonAI(creature) { }

    void Reset() override
    {
        npc_soo_klaxxi_paragonAI::Reset();
        _inDeathFromAbove = false;
        _deathFromAboveTargetGuid.Clear();
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        npc_soo_klaxxi_paragonAI::MovementInform(type, id);

        if (type != EFFECT_MOTION_TYPE || !_inDeathFromAbove)
            return;

        if (id == POINT_KLAXXI_DFA_UP)
        {
            Unit* target = ObjectAccessor::GetUnit(*me, _deathFromAboveTargetGuid);
            if (!target || !target->IsAlive())
            {
                EndDeathFromAbove();
                return;
            }

            DoCast(target, SPELL_DEATH_FROM_ABOVE_MARK, true);
            me->GetMotionMaster()->MoveJump(target->GetPosition(), 20.0f, 10.0f, POINT_KLAXXI_DFA_DOWN);
        }
        else if (id == POINT_KLAXXI_DFA_DOWN)
        {
            DoCastAOE(SPELL_DEATH_FROM_ABOVE_DMG, true);
            EndDeathFromAbove();
        }
    }

protected:
    void ApplyWaitingAuras() override
    {
        DoCastSelf(SPELL_KILRUK_THE_WIND_REAVER, true);
    }

    void OnActivated() override
    {
        me->RemoveAurasDueToSpell(SPELL_KILRUK_THE_WIND_REAVER);

        events.ScheduleEvent(EVENT_KILRUK_GOUGE, 10s);
        events.ScheduleEvent(EVENT_KILRUK_DEATH_FROM_ABOVE, 20s);
        if (me->GetMap()->IsHeroicOrHigher())
            events.ScheduleEvent(EVENT_KILRUK_REAVE, 33s);
    }

    void OnParagonDied() override
    {
        if (_instance)
            _instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_EXPOSED_VEINS);
    }

    void ExecuteParagonEvent(uint32 eventId) override
    {
        switch (eventId)
        {
            case EVENT_KILRUK_GOUGE:
                DoCastVictim(SPELL_GOUGE);
                events.Repeat(20s);
                break;
            case EVENT_KILRUK_DEATH_FROM_ABOVE:
                StartDeathFromAbove();
                events.Repeat(34s);
                break;
            case EVENT_KILRUK_REAVE:
                DoCastAOE(SPELL_REAVE_AOE);
                events.Repeat(38s);
                break;
            default:
                break;
        }
    }

    bool CanBeEncased() const override { return !_inDeathFromAbove; }
    bool IsBusy() const override { return _inDeathFromAbove; }

private:
    void StartDeathFromAbove()
    {
        Unit* target = SelectTarget(SelectTargetMethod::Random, 0, [this](Unit* unit)
        {
            return unit->IsPlayer() && !me->IsWithinDistInMap(unit, 15.0f);
        });
        if (!target)
            target = SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true);
        if (!target)
            return;

        Talk(SAY_PARAGON_SPELL);

        _inDeathFromAbove = true;
        _deathFromAboveTargetGuid = target->GetGUID();

        me->SetReactState(REACT_PASSIVE);
        me->AttackStop();

        // up into the air above the target, then straight down onto it
        Position above = target->GetPosition();
        above.m_positionZ += 20.0f;
        me->GetMotionMaster()->MoveJump(above, 28.0f, 10.0f, POINT_KLAXXI_DFA_UP);
    }

    void EndDeathFromAbove()
    {
        _inDeathFromAbove = false;
        _deathFromAboveTargetGuid.Clear();
        me->SetReactState(REACT_AGGRESSIVE);
    }

    bool _inDeathFromAbove = false;
    ObjectGuid _deathFromAboveTargetGuid;
};

// 71157 - Xaril the Poisoned Mind
struct boss_soo_xaril_the_poisoned_mind : public npc_soo_klaxxi_paragonAI
{
    boss_soo_xaril_the_poisoned_mind(Creature* creature) : npc_soo_klaxxi_paragonAI(creature) { }

protected:
    void ApplyWaitingAuras() override
    {
        DoCastSelf(SPELL_XARIL_THE_POISONED_MIND, true);
    }

    void OnActivated() override
    {
        me->RemoveAurasDueToSpell(SPELL_XARIL_THE_POISONED_MIND);
        DoCastAOE(SPELL_TOXIC_INJECTION, true);

        events.ScheduleEvent(EVENT_XARIL_CATALYST, 20s);
    }

    void OnParagonDied() override
    {
        if (!_instance)
            return;

        _instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_TOXIN_BLUE);
        _instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_TOXIN_RED);
        _instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_TOXIN_YELLOW);
    }

    void ExecuteParagonEvent(uint32 eventId) override
    {
        if (eventId != EVENT_XARIL_CATALYST)
            return;

        uint8 const color = urand(0, 2);

        Talk(SAY_PARAGON_SPELL);
        Talk(EMOTE_XARIL_CATALYST_BLUE + color);
        DoCastAOE(XarilCatalysts[color]);
        events.Repeat(33s);
    }
};

// 71156 - Kaz'tik the Manipulator
struct boss_soo_kaztik_the_manipulator : public npc_soo_klaxxi_paragonAI
{
    boss_soo_kaztik_the_manipulator(Creature* creature) : npc_soo_klaxxi_paragonAI(creature) { }

    void Reset() override
    {
        npc_soo_klaxxi_paragonAI::Reset();
        _kunchongGuids.fill(ObjectGuid::Empty);
    }

    void SummonedCreatureDies(Creature* summon, Unit* /*killer*/) override
    {
        if (summon->GetEntry() != NPC_KLAXXI_HUNGRY_KUNCHONG)
            return;

        for (ObjectGuid& guid : _kunchongGuids)
            if (guid == summon->GetGUID())
                guid.Clear();

        if (IsActive())
            SpawnKunchongs(1);
    }

protected:
    void OnActivated() override
    {
        events.ScheduleEvent(EVENT_KAZTIK_KUNCHONGS, 2s);
        events.ScheduleEvent(EVENT_KAZTIK_MESMERIZE, 20s);
    }

    void OnParagonDied() override
    {
        _kunchongGuids.fill(ObjectGuid::Empty);

        if (!_instance)
            return;

        _instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_MESMERIZE);
        _instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_DEVOUR_CHANNEL);
        _instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_DEVOUR_MARK);
    }

    void ExecuteParagonEvent(uint32 eventId) override
    {
        switch (eventId)
        {
            case EVENT_KAZTIK_KUNCHONGS:
                SpawnKunchongs(3);
                break;
            case EVENT_KAZTIK_MESMERIZE:
                Talk(SAY_PARAGON_SPELL);
                DoCastAOE(SPELL_MESMERIZE_AOE);
                events.Repeat(34s);
                break;
            default:
                break;
        }
    }

private:
    // the kunchongs use fixed spots on the arena floor; a dead one is replaced on a free spot
    void SpawnKunchongs(uint8 count)
    {
        for (uint8 i = 0; i < KUNCHONG_POSITION_COUNT && count > 0; ++i)
        {
            if (!_kunchongGuids[i].IsEmpty())
                continue;

            if (Creature* kunchong = me->SummonCreature(NPC_KLAXXI_HUNGRY_KUNCHONG, KunchongPositions[i], TEMPSUMMON_CORPSE_TIMED_DESPAWN, 5s))
            {
                _kunchongGuids[i] = kunchong->GetGUID();
                --count;
            }
        }
    }

    std::array<ObjectGuid, KUNCHONG_POSITION_COUNT> _kunchongGuids = { };
};

// 71155 - Korven the Prime
struct boss_soo_korven_the_prime : public npc_soo_klaxxi_paragonAI
{
    boss_soo_korven_the_prime(Creature* creature) : npc_soo_klaxxi_paragonAI(creature) { }

    void JustSummoned(Creature* summon) override
    {
        npc_soo_klaxxi_paragonAI::JustSummoned(summon);

        if (summon->GetEntry() == NPC_KLAXXI_AMBER && summon->IsAIEnabled())
            summon->AI()->SetGUID(_encaseTargetGuid, DATA_KLAXXI_ENCASE_TARGET);
    }

protected:
    void OnActivated() override
    {
        events.ScheduleEvent(EVENT_KORVEN_SHIELD_BASH, 20s);
        events.ScheduleEvent(EVENT_KORVEN_ENCASE_IN_AMBER, 30s);
    }

    void ExecuteParagonEvent(uint32 eventId) override
    {
        switch (eventId)
        {
            case EVENT_KORVEN_SHIELD_BASH:
                DoCastVictim(SPELL_SHIELD_BASH);
                events.Repeat(17s);
                break;
            case EVENT_KORVEN_ENCASE_IN_AMBER:
                EncaseInAmber();
                events.Repeat(30s);
                break;
            default:
                break;
        }
    }

private:
    // encases a fighting paragon at or below half health; it heals to full unless the players break the amber in time
    void EncaseInAmber()
    {
        std::vector<Creature*> candidates;
        for (Creature* paragon : GetFightingParagons(me, 60.0f))
        {
            if (paragon == me || paragon->GetHealthPct() > 50.0f || paragon->HasAura(SPELL_ENCASE_IN_AMBER))
                continue;

            if (!paragon->AI()->GetData(DATA_KLAXXI_CAN_BE_ENCASED))
                continue;

            candidates.push_back(paragon);
        }

        if (candidates.empty())
            return;

        Creature* target = Trinity::Containers::SelectRandomContainerElement(candidates);
        Talk(SAY_PARAGON_SPELL);
        _encaseTargetGuid = target->GetGUID();
        DoCast(target, SPELL_ENCASE_IN_AMBER);
    }

    ObjectGuid _encaseTargetGuid;
};

// 71160 - Iyyokuk the Lucid
struct boss_soo_iyyokuk_the_lucid : public npc_soo_klaxxi_paragonAI
{
    boss_soo_iyyokuk_the_lucid(Creature* creature) : npc_soo_klaxxi_paragonAI(creature) { }

protected:
    void ApplyWaitingAuras() override
    {
        DoCastSelf(SPELL_GREEN_MANTID_WINGS, true);
    }

    void OnActivated() override
    {
        me->RemoveAurasDueToSpell(SPELL_GREEN_MANTID_WINGS);

        events.ScheduleEvent(EVENT_IYYOKUK_DIMINISH, 15s);
        events.ScheduleEvent(EVENT_IYYOKUK_INSANE_CALCULATION, 25s, 50s);
    }

    void ExecuteParagonEvent(uint32 eventId) override
    {
        switch (eventId)
        {
            case EVENT_IYYOKUK_DIMINISH:
                DoCastAOE(SPELL_DIMINISH);
                events.Repeat(20s);
                break;
            case EVENT_IYYOKUK_INSANE_CALCULATION:
                Talk(SAY_PARAGON_SPELL);
                DoCastAOE(SPELL_INSANE_CALCULATION);
                events.Repeat(25s, 50s);
                break;
            default:
                break;
        }
    }
};

// 71154 - Ka'roz the Locust
struct boss_soo_karoz_the_locust : public npc_soo_klaxxi_paragonAI
{
    boss_soo_karoz_the_locust(Creature* creature) : npc_soo_klaxxi_paragonAI(creature) { }

    void Reset() override
    {
        npc_soo_klaxxi_paragonAI::Reset();
        _inFlash = false;
        _inHurlAmber = false;
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        npc_soo_klaxxi_paragonAI::MovementInform(type, id);

        if (type == POINT_MOTION_TYPE && id == EVENT_CHARGE && _inFlash)
        {
            // Whirling hits the players along the charge path (see spell_soo_klaxxi_whirling)
            _inFlash = false;
            _flashEnd = me->GetPosition();
            me->RemoveAurasDueToSpell(SPELL_FLASH_AURA);
            DoCastSelf(SPELL_FLASH_DMG, true);
        }
        else if (type == EFFECT_MOTION_TYPE && id == POINT_KLAXXI_HURL_AMBER && _inHurlAmber)
        {
            me->SetFacingTo(HurlAmberPos.GetOrientation());
            DoCastSelf(SPELL_HURL_AMBER_PERIODIC);
            events.ScheduleEvent(EVENT_KAROZ_HURL_AMBER_END, 5s);
        }
        else if (type == EFFECT_MOTION_TYPE && id == POINT_KLAXXI_HURL_RETURN)
        {
            _inHurlAmber = false;
            me->SetReactState(REACT_AGGRESSIVE);
        }
    }

    bool IsOnFlashPath(WorldObject const* target) const
    {
        return target->IsInBetween(_flashStart, _flashEnd, 1.0f) || target->IsWithinDist3d(&_flashEnd, 3.0f);
    }

protected:
    void OnActivated() override
    {
        events.ScheduleEvent(EVENT_KAROZ_FLASH, 15s);
    }

    void ExecuteParagonEvent(uint32 eventId) override
    {
        switch (eventId)
        {
            case EVENT_KAROZ_FLASH:
                Talk(SAY_PARAGON_SPELL);
                _flashStart = me->GetPosition();
                _flashEnd = _flashStart;
                _inFlash = true;
                DoCastAOE(SPELL_STORE_KINETIC_ENERGY);
                events.ScheduleEvent(EVENT_KAROZ_FLASH_TIMEOUT, 10s);
                events.ScheduleEvent(EVENT_KAROZ_HURL_AMBER, 30s);
                break;
            case EVENT_KAROZ_FLASH_TIMEOUT:
                // no target was found or the charge was interrupted
                _inFlash = false;
                me->RemoveAurasDueToSpell(SPELL_FLASH_AURA);
                break;
            case EVENT_KAROZ_HURL_AMBER:
                _inHurlAmber = true;
                me->SetReactState(REACT_PASSIVE);
                me->AttackStop();
                JumpWithArc(me, HurlAmberPos, POINT_KLAXXI_HURL_AMBER);
                events.ScheduleEvent(EVENT_KAROZ_FLASH, 30s);
                break;
            case EVENT_KAROZ_HURL_AMBER_END:
                me->InterruptNonMeleeSpells(false);
                JumpWithArc(me, ParagonArenaCenter, POINT_KLAXXI_HURL_RETURN);
                break;
            default:
                break;
        }
    }

    bool CanBeEncased() const override { return !_inFlash && !_inHurlAmber; }

private:
    bool _inFlash = false;
    bool _inHurlAmber = false;
    Position _flashStart;
    Position _flashEnd;
};

// 71152 - Skeer the Bloodseeker
struct boss_soo_skeer_the_bloodseeker : public npc_soo_klaxxi_paragonAI
{
    boss_soo_skeer_the_bloodseeker(Creature* creature) : npc_soo_klaxxi_paragonAI(creature) { }

protected:
    void ApplyWaitingAuras() override
    {
        DoCastSelf(SPELL_HEWER_OF_FOES, true);
    }

    void OnActivated() override
    {
        events.ScheduleEvent(EVENT_SKEER_BLOODLETTING, 6s);
    }

    void OnParagonDied() override
    {
        if (_instance)
            _instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_HEWN);
    }

    void ExecuteParagonEvent(uint32 eventId) override
    {
        if (eventId != EVENT_SKEER_BLOODLETTING)
            return;

        Talk(SAY_PARAGON_SPELL);
        DoCastVictim(SPELL_BLOODLETTING);
        events.Repeat(35s);
    }
};

// 71158 - Rik'kal the Dissector
struct boss_soo_rikkal_the_dissector : public npc_soo_klaxxi_paragonAI
{
    boss_soo_rikkal_the_dissector(Creature* creature) : npc_soo_klaxxi_paragonAI(creature) { }

protected:
    void ApplyWaitingAuras() override
    {
        DoCastSelf(SPELL_MAD_SCIENTIST, true);
    }

    void OnActivated() override
    {
        events.ScheduleEvent(EVENT_RIKKAL_MUTATE, 23s);
    }

    void OnParagonDied() override
    {
        if (!_instance)
            return;

        _instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_GENETIC_ALTERATION_DMG);
        _instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_INJECTION);
        _instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_HUNGER);
        _instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_FEED);
        _instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_MUTATE);
        _instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_FAULTY_MUTATION);
    }

    void ExecuteParagonEvent(uint32 eventId) override
    {
        if (eventId != EVENT_RIKKAL_MUTATE)
            return;

        Talk(SAY_PARAGON_SPELL);
        DoCastAOE(SPELL_MUTATE_AOE);
        events.Repeat(32s);
    }
};

// 71153 - Hisek the Swarmkeeper
struct boss_soo_hisek_the_swarmkeeper : public npc_soo_klaxxi_paragonAI
{
    boss_soo_hisek_the_swarmkeeper(Creature* creature) : npc_soo_klaxxi_paragonAI(creature)
    {
        // a marksman: he stays where he landed and shoots
        SetCombatMovement(false);
    }

protected:
    void OnActivated() override
    {
        events.ScheduleEvent(EVENT_HISEK_MULTI_SHOT, 2s);
        events.ScheduleEvent(EVENT_HISEK_AIM, 32s);
    }

    void ExecuteParagonEvent(uint32 eventId) override
    {
        switch (eventId)
        {
            case EVENT_HISEK_MULTI_SHOT:
                if (Unit* victim = me->GetVictim())
                    me->SetFacingToObject(victim);
                DoCastVictim(SPELL_MULTI_SHOT);
                events.Repeat(5s);
                break;
            case EVENT_HISEK_AIM:
                Talk(SAY_PARAGON_SPELL);
                DoCastAOE(SPELL_AIM);
                // hold the other shots so that Fire leaves in the aimed direction
                events.DelayEvents(5s);
                events.Repeat(40s);
                break;
            default:
                break;
        }
    }
};

// 71628 - Mantid Amber (fight starter)
struct npc_soo_klaxxi_mantid_amber : public ScriptedAI
{
    npc_soo_klaxxi_mantid_amber(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript())
    {
        SetCombatMovement(false);
    }

    void Reset() override
    {
        me->SetReactState(REACT_PASSIVE);
    }

    void JustAppeared() override
    {
        ScriptedAI::JustAppeared();
        me->SetNpcFlag(UNIT_NPC_FLAG_GOSSIP);
        me->AddAura(SPELL_COSMETIC_FOR_FIGHT_STARTER, me);
    }

    bool OnGossipHello(Player* player) override
    {
        CloseGossipMenuFor(player);

        if (player->IsInCombat() || !_instance || _instance->GetBossState(DATA_PARAGONS_OF_THE_KLAXXI) == DONE)
            return true;

        Creature* controller = _instance->GetCreature(DATA_PARAGONS_OF_THE_KLAXXI);
        if (!controller || !controller->IsAIEnabled())
            return true;

        me->RemoveNpcFlag(UNIT_NPC_FLAG_GOSSIP);
        controller->AI()->DoAction(ACTION_KLAXXI_BEGIN_BATTLE);
        me->DespawnOrUnsummon(100ms);
        return true;
    }

private:
    InstanceScript* _instance;
};

// 71420 - Hungry Kunchong
struct npc_soo_klaxxi_hungry_kunchong : public ScriptedAI
{
    npc_soo_klaxxi_hungry_kunchong(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        _events.Reset();
        _mesmerizeTargetGuid.Clear();
        _molted = false;
        me->SetReactState(REACT_PASSIVE);
    }

    void JustAppeared() override
    {
        ScriptedAI::JustAppeared();

        me->AddAura(SPELL_KLAXXI_ZERO_ENERGY, me);
        me->SetPowerType(POWER_ENERGY);
        me->SetMaxPower(POWER_ENERGY, 100);
        me->SetPower(POWER_ENERGY, 0);

        DoCastSelf(SPELL_HUNGRY, true);
        DoCastSelf(SPELL_THICK_SHELL, true);

        _events.ScheduleEvent(EVENT_KUNCHONG_CHECK, 1s);
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_KLAXXI_MESMERIZE:
                StartMesmerize();
                break;
            case ACTION_KLAXXI_DEVOURED:
                if (!_molted)
                    me->SetPower(POWER_ENERGY, 100);
                break;
            default:
                break;
        }
    }

    uint32 GetData(uint32 type) const override
    {
        if (type == DATA_KLAXXI_IS_BUSY)
            return (_molted || !_mesmerizeTargetGuid.IsEmpty()) ? 1 : 0;

        return 0;
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        if (_mesmerizeTargetGuid.IsEmpty() || !me->GetMaxHealth())
            return;

        // Devour breaks once the kunchong has lost 25% of its health (142649 tooltip)
        uint64 const remaining = me->GetHealth() > damage ? me->GetHealth() - damage : 0;
        float const healthPctAfter = 100.0f * float(remaining) / float(me->GetMaxHealth());
        if (_mesmerizeStartHealthPct - healthPctAfter >= 25.0f)
            StopMesmerize(true);
    }

    void JustDied(Unit* /*killer*/) override
    {
        StopMesmerize(false);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_KUNCHONG_CHECK:
                    CheckMesmerizeTarget();
                    if (!_molted && me->GetPower(POWER_ENERGY) >= 100)
                        Molt();
                    _events.Repeat(1s);
                    break;
                case EVENT_KUNCHONG_SWIPE:
                    if (me->HasUnitState(UNIT_STATE_CASTING))
                    {
                        _events.Repeat(1s);
                        break;
                    }
                    DoCastVictim(SPELL_KUNCHONG_SWIPE);
                    _events.Repeat(25s);
                    break;
                default:
                    break;
            }
        }
    }

private:
    void StartMesmerize()
    {
        if (_molted || !_mesmerizeTargetGuid.IsEmpty())
            return;

        Unit* target = SelectTarget(SelectTargetMethod::Random, 0, [this](Unit* unit)
        {
            return unit->IsPlayer() && !me->IsWithinDistInMap(unit, 20.0f);
        });
        if (!target)
            target = SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true);
        if (!target)
            return;

        _mesmerizeTargetGuid = target->GetGUID();
        _mesmerizeStartHealthPct = me->GetHealthPct();

        me->RemoveAurasDueToSpell(SPELL_THICK_SHELL);
        DoCast(target, SPELL_MESMERIZE, true);
        DoCast(target, SPELL_DEVOUR_CHANNEL, true);
    }

    void StopMesmerize(bool restoreShell)
    {
        if (_mesmerizeTargetGuid.IsEmpty())
            return;

        me->RemoveAurasDueToSpell(SPELL_DEVOUR_CHANNEL);
        if (Unit* target = ObjectAccessor::GetUnit(*me, _mesmerizeTargetGuid))
        {
            target->RemoveAurasDueToSpell(SPELL_DEVOUR_CHANNEL, me->GetGUID());
            target->RemoveAurasDueToSpell(SPELL_MESMERIZE, me->GetGUID());
        }

        _mesmerizeTargetGuid.Clear();

        if (restoreShell && me->IsAlive() && !_molted)
            DoCastSelf(SPELL_THICK_SHELL, true);
    }

    void CheckMesmerizeTarget()
    {
        if (_mesmerizeTargetGuid.IsEmpty())
            return;

        Unit* target = ObjectAccessor::GetUnit(*me, _mesmerizeTargetGuid);
        if (!target || !target->IsAlive() || !target->HasAura(SPELL_MESMERIZE, me->GetGUID()))
        {
            StopMesmerize(true);
            return;
        }

        // the victim reached the kunchong: it is devoured (142638 only hits units marked with 142636)
        if (me->GetDistance(target) <= 3.0f)
        {
            StopMesmerize(false);
            me->AddAura(SPELL_DEVOUR_MARK, target);
            DoCastAOE(SPELL_DEVOUR_KILL, true);
        }
    }

    void Molt()
    {
        StopMesmerize(false);
        _molted = true;

        me->RemoveAurasDueToSpell(SPELL_THICK_SHELL);
        DoCastSelf(SPELL_MOLT, true);
        me->SetReactState(REACT_AGGRESSIVE);

        _events.ScheduleEvent(EVENT_KUNCHONG_SWIPE, 8s);
    }

    EventMap _events;
    ObjectGuid _mesmerizeTargetGuid;
    float _mesmerizeStartHealthPct = 100.0f;
    bool _molted = false;
};

// 71407 - Amber (Encase in Amber)
struct npc_soo_klaxxi_amber : public ScriptedAI
{
    npc_soo_klaxxi_amber(Creature* creature) : ScriptedAI(creature)
    {
        SetCombatMovement(false);
    }

    void Reset() override
    {
        me->SetReactState(REACT_PASSIVE);
    }

    void JustAppeared() override
    {
        ScriptedAI::JustAppeared();
        DoCastSelf(SPELL_AMBER_BARRIER, true);
        DoCastSelf(SPELL_AMBER_REGENERATION);
        _events.ScheduleEvent(EVENT_AMBER_CHECK, 1s);
    }

    void SetGUID(ObjectGuid const& guid, int32 id) override
    {
        if (id == DATA_KLAXXI_ENCASE_TARGET)
            _encasedGuid = guid;
    }

    void JustDied(Unit* /*killer*/) override
    {
        // broken in time: the paragon is released without the heal
        if (Unit* encased = ObjectAccessor::GetUnit(*me, _encasedGuid))
            encased->RemoveAurasDueToSpell(SPELL_ENCASE_IN_AMBER);

        me->DespawnOrUnsummon(1s);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            if (eventId != EVENT_AMBER_CHECK)
                continue;

            Unit* encased = ObjectAccessor::GetUnit(*me, _encasedGuid);
            if (!encased || !encased->IsAlive() || !encased->HasAura(SPELL_ENCASE_IN_AMBER))
            {
                me->DespawnOrUnsummon();
                return;
            }

            _events.Repeat(1s);
        }
    }

private:
    EventMap _events;
    ObjectGuid _encasedGuid;
};

// 71542 - Blood (Bloodletting)
struct npc_soo_klaxxi_blood : public ScriptedAI
{
    npc_soo_klaxxi_blood(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        me->SetReactState(REACT_PASSIVE);
    }

    void JustAppeared() override
    {
        ScriptedAI::JustAppeared();
        me->SetSpeedRate(MOVE_RUN, 0.7142857f);
        DoCastSelf(SPELL_GROW, true);
        _events.ScheduleEvent(EVENT_BLOOD_RETARGET, 1s);
        _events.ScheduleEvent(EVENT_BLOOD_CHECK, 1s);
    }

    void JustDied(Unit* /*killer*/) override
    {
        me->DespawnOrUnsummon(1s);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_BLOOD_RETARGET:
                    UpdateFollowTarget();
                    _events.Repeat(3s);
                    break;
                case EVENT_BLOOD_CHECK:
                    if (Creature* paragon = ObjectAccessor::GetCreature(*me, _paragonGuid))
                    {
                        if (paragon->IsAlive() && me->GetDistance(paragon) <= 1.0f)
                        {
                            // heals the paragon based on the globule's remaining health
                            DoCast(paragon, SPELL_BLOOD_INFUSION, CastSpellExtraArgs(TRIGGERED_FULL_MASK).AddSpellBP0(int32(me->GetHealthPct())));
                            _events.Reset();
                            me->DespawnOrUnsummon(100ms);
                            return;
                        }
                    }
                    _events.Repeat(1s);
                    break;
                default:
                    break;
            }
        }
    }

private:
    void UpdateFollowTarget()
    {
        Creature* nearest = nullptr;
        for (Creature* paragon : GetFightingParagons(me, 100.0f))
            if (!nearest || me->GetDistance(paragon) < me->GetDistance(nearest))
                nearest = paragon;

        if (!nearest)
        {
            if (!_paragonGuid.IsEmpty())
            {
                _paragonGuid.Clear();
                me->GetMotionMaster()->Clear();
                me->GetMotionMaster()->MoveIdle();
            }
            return;
        }

        if (nearest->GetGUID() == _paragonGuid)
            return;

        _paragonGuid = nearest->GetGUID();
        me->GetMotionMaster()->Clear();
        me->GetMotionMaster()->MoveFollow(nearest, 0.0f);
    }

    EventMap _events;
    ObjectGuid _paragonGuid;
};

// 71578 - Amber Parasite
struct npc_soo_klaxxi_amber_parasite : public ScriptedAI
{
    npc_soo_klaxxi_amber_parasite(Creature* creature) : ScriptedAI(creature)
    {
        SetCombatMovement(false);
    }

    void Reset() override
    {
        me->SetReactState(REACT_PASSIVE);
    }

    void JustAppeared() override
    {
        ScriptedAI::JustAppeared();

        me->AddAura(SPELL_KLAXXI_ZERO_ENERGY, me);
        me->SetPowerType(POWER_ENERGY);
        me->SetMaxPower(POWER_ENERGY, 100);
        me->SetPower(POWER_ENERGY, 0);

        DoCastSelf(SPELL_GENETIC_MODIFICATIONS, true);
        _events.ScheduleEvent(EVENT_PARASITE_HUNGER, 1s);
    }

    void JustDied(Unit* /*killer*/) override
    {
        me->DespawnOrUnsummon(1s);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_PARASITE_HUNGER:
                    DoCastAOE(SPELL_HUNGER);
                    _events.ScheduleEvent(EVENT_PARASITE_FEED, 1s);
                    break;
                case EVENT_PARASITE_FEED:
                    if (me->GetPower(POWER_ENERGY) < 100)
                    {
                        DoCastAOE(SPELL_FEED);
                        _events.Repeat(10s);
                    }
                    else
                    {
                        // full of energy: it spends it to heal to full
                        DoCastSelf(SPELL_REGENERATE);
                        me->SetPower(POWER_ENERGY, 0);
                        _events.Repeat(1s);
                    }
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    EventMap _events;
};

// 142232 - Death from Above
class spell_soo_klaxxi_death_from_above : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        targets.remove_if([](WorldObject const* object) { return !object->IsPlayer(); });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_soo_klaxxi_death_from_above::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENTRY);
    }
};

// 143941 - Mutilate
class spell_soo_klaxxi_mutilate : public SpellScript
{
    // Gouge forces the caster to cast Mutilate on itself (effect 160); strike the current victim instead
    void RedirectTarget(WorldObject*& target)
    {
        if (Unit* victim = GetCaster()->GetVictim())
            target = victim;
    }

    void Register() override
    {
        OnObjectTargetSelect += SpellObjectTargetSelectFn(spell_soo_klaxxi_mutilate::RedirectTarget, EFFECT_0, TARGET_UNIT_TARGET_ANY);
        OnObjectTargetSelect += SpellObjectTargetSelectFn(spell_soo_klaxxi_mutilate::RedirectTarget, EFFECT_1, TARGET_UNIT_TARGET_ANY);
    }
};

// 148677 - Reave
class spell_soo_klaxxi_reave : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_REAVE });
    }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        targets.remove_if([](WorldObject const* object) { return !object->IsPlayer(); });
        Trinity::Containers::RandomResize(targets, 1);
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        GetCaster()->CastSpell(GetHitUnit(), SPELL_REAVE, true);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_soo_klaxxi_reave::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_soo_klaxxi_reave::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 142929 - Tenderizing Strikes
class spell_soo_klaxxi_tenderizing_strikes : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_CAUSTIC_BLOOD, SPELL_BLOODY_EXPLOSION_DUMMY, SPELL_BLOODY_EXPLOSION_DMG });
    }

    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (!target->IsPlayer() || IsUsingActiveMitigation(target))
            return;

        caster->CastSpell(target, SPELL_CAUSTIC_BLOOD, true);

        // at 10 stacks the victim's blood explodes over the whole raid
        if (Aura* causticBlood = target->GetAura(SPELL_CAUSTIC_BLOOD, caster->GetGUID()))
        {
            if (causticBlood->GetStackAmount() >= 10)
            {
                causticBlood->Remove();
                target->CastSpell(target, SPELL_BLOODY_EXPLOSION_DUMMY, true);
                target->CastSpell(target, SPELL_BLOODY_EXPLOSION_DMG, true);
            }
        }
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_soo_klaxxi_tenderizing_strikes::HandleHit, EFFECT_0, SPELL_EFFECT_WEAPON_PERCENT_DAMAGE);
    }
};

// 142528 - Toxic Injection
class spell_soo_klaxxi_toxic_injection : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_TOXIN_BLUE, SPELL_TOXIN_RED, SPELL_TOXIN_YELLOW });
    }

    // every player gets a toxin, red, yellow and blue in a 5:3:2 ratio (the reference's 10 and 25 player counts)
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        targets.remove_if([](WorldObject const* object) { return !object->IsPlayer(); });

        std::vector<WorldObject*> shuffled(targets.begin(), targets.end());
        Trinity::Containers::RandomShuffle(shuffled);

        _toxins.clear();
        std::size_t const count = shuffled.size();
        for (std::size_t i = 0; i < count; ++i)
        {
            std::size_t const slot = i * 10 / count;
            uint32 const toxin = slot < 5 ? SPELL_TOXIN_RED : (slot < 8 ? SPELL_TOXIN_YELLOW : SPELL_TOXIN_BLUE);
            _toxins.emplace_back(shuffled[i]->GetGUID(), toxin);
        }
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        ObjectGuid const targetGuid = GetHitUnit()->GetGUID();
        for (auto const& [guid, toxin] : _toxins)
        {
            if (guid != targetGuid)
                continue;

            GetCaster()->CastSpell(GetHitUnit(), toxin, true);
            break;
        }
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_soo_klaxxi_toxic_injection::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_soo_klaxxi_toxic_injection::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }

    std::vector<std::pair<ObjectGuid, uint32>> _toxins;
};

// 142725 - Catalyst: Blue
// 142726 - Catalyst: Red
// 142727 - Catalyst: Yellow
class spell_soo_klaxxi_catalyst : public SpellScript
{
public:
    spell_soo_klaxxi_catalyst(uint32 toxinSpellId, uint32 reactionSpellId) : _toxinSpellId(toxinSpellId), _reactionSpellId(reactionSpellId) { }

private:
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ _toxinSpellId, _reactionSpellId });
    }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        targets.remove_if([this](WorldObject const* object)
        {
            return !object->IsPlayer() || !object->ToPlayer()->HasAura(_toxinSpellId);
        });
    }

    void HandleScript(SpellEffIndex /*effIndex*/)
    {
        GetCaster()->CastSpell(GetHitUnit(), _reactionSpellId, true);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_soo_klaxxi_catalyst::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_soo_klaxxi_catalyst::HandleScript, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }

    uint32 _toxinSpellId;
    uint32 _reactionSpellId;
};

// 142668 - Mesmerize
class spell_soo_klaxxi_mesmerize : public SpellScript
{
    // one idle Hungry Kunchong takes the mesmerize
    void FilterKunchongs(std::list<WorldObject*>& targets)
    {
        targets.remove_if([](WorldObject const* object)
        {
            Creature const* creature = object->ToCreature();
            return !creature || creature->GetEntry() != NPC_KLAXXI_HUNGRY_KUNCHONG || !creature->IsAlive() || !creature->IsAIEnabled()
                || creature->AI()->GetData(DATA_KLAXXI_IS_BUSY);
        });

        Trinity::Containers::RandomResize(targets, 1);
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        if (Creature* kunchong = GetHitCreature())
            if (kunchong->IsAIEnabled())
                kunchong->AI()->DoAction(ACTION_KLAXXI_MESMERIZE);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_soo_klaxxi_mesmerize::FilterKunchongs, EFFECT_1, TARGET_UNIT_SRC_AREA_ENTRY);
        OnEffectHitTarget += SpellEffectFn(spell_soo_klaxxi_mesmerize::HandleDummy, EFFECT_1, SPELL_EFFECT_DUMMY);
    }
};

// 142638 - Devour
class spell_soo_klaxxi_devour_kill : public SpellScript
{
    // only the victim marked with 142636 is devoured (also enforced by conditions)
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        targets.remove_if([](WorldObject const* object)
        {
            return !object->IsPlayer() || !object->ToPlayer()->HasAura(SPELL_DEVOUR_MARK);
        });
    }

    void HandleKill(SpellEffIndex /*effIndex*/)
    {
        Creature* kunchong = GetCaster()->ToCreature();
        if (kunchong && kunchong->IsAIEnabled())
            kunchong->AI()->DoAction(ACTION_KLAXXI_DEVOURED);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_soo_klaxxi_devour_kill::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENTRY);
        OnEffectHitTarget += SpellEffectFn(spell_soo_klaxxi_devour_kill::HandleKill, EFFECT_0, SPELL_EFFECT_INSTAKILL);
    }
};

// 142564 - Encase in Amber
class spell_soo_klaxxi_encase_in_amber : public AuraScript
{
    // the amber was not broken in time: the paragon re-emerges at full health
    void AfterRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (GetTargetApplication()->GetRemoveMode() != AURA_REMOVE_BY_EXPIRE)
            return;

        if (GetTarget()->IsAlive())
            GetTarget()->SetFullHealth();
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_soo_klaxxi_encase_in_amber::AfterRemove, EFFECT_0, SPELL_AURA_MOD_STUN, AURA_EFFECT_HANDLE_REAL);
    }
};

// 143977 - Vicious Assault
class spell_soo_klaxxi_vicious_assault_periodic : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_VICIOUS_ASSAULT_DMG });
    }

    // the aura ticks every 500 ms; the strike lands every second
    void HandlePeriodic(AuraEffect const* aurEff)
    {
        if (!(aurEff->GetTickNumber() % 2))
            return;

        Unit* target = GetTarget();
        if (Unit* victim = target->GetVictim())
            target->CastSpell(victim, SPELL_VICIOUS_ASSAULT_DMG, true);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_soo_klaxxi_vicious_assault_periodic::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 143981 - Vicious Assault
class spell_soo_klaxxi_vicious_assault : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_VICIOUS_ASSAULT_BLEED });
    }

    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        GetCaster()->AddAura(SPELL_VICIOUS_ASSAULT_BLEED, GetHitUnit());
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_soo_klaxxi_vicious_assault::HandleHit, EFFECT_0, SPELL_EFFECT_WEAPON_PERCENT_DAMAGE);
    }
};

// 143666 - Diminish
class spell_soo_klaxxi_diminish : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } });
    }

    // cuts the target's health by effect 1 percent; a target that is already low perishes
    void HandleDamage(SpellEffIndex /*effIndex*/)
    {
        Unit* target = GetHitUnit();
        if (target->GetHealthPct() > 25.0f)
            SetHitDamage(int32(target->CountPctFromCurHealth(GetEffectInfo(EFFECT_1).CalcValue(GetCaster()))));
        else
            SetHitDamage(int32(target->GetHealth()));
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_soo_klaxxi_diminish::HandleDamage, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 142416 - Insane Calculation: Fiery Edge
class spell_soo_klaxxi_insane_calculation : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_FIERY_EDGE_PREPARE });
    }

    // three random players are linked in a ring, each beam forms between a player and the next one
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        targets.remove_if([](WorldObject const* object) { return !object->IsPlayer(); });
        Trinity::Containers::RandomResize(targets, 3);

        _ring.clear();
        for (WorldObject const* target : targets)
            _ring.push_back(target->GetGUID());
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        if (_ring.size() < 2)
            return;

        Unit* target = GetHitUnit();
        for (std::size_t i = 0; i < _ring.size(); ++i)
        {
            if (_ring[i] != target->GetGUID())
                continue;

            if (Unit* next = ObjectAccessor::GetUnit(*target, _ring[(i + 1) % _ring.size()]))
                target->CastSpell(next, SPELL_FIERY_EDGE_PREPARE, true);
            break;
        }
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_soo_klaxxi_insane_calculation::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENTRY);
        OnEffectHitTarget += SpellEffectFn(spell_soo_klaxxi_insane_calculation::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }

    std::vector<ObjectGuid> _ring;
};

// 142811 - Fiery Edge
class spell_soo_klaxxi_fiery_edge_prepare : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_FIERY_EDGE_BEAM });
    }

    void AfterRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (GetTargetApplication()->GetRemoveMode() != AURA_REMOVE_BY_EXPIRE)
            return;

        Unit* caster = GetCaster();
        if (caster && caster->IsAlive() && GetTarget()->IsAlive())
            caster->CastSpell(GetTarget(), SPELL_FIERY_EDGE_BEAM, true);
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_soo_klaxxi_fiery_edge_prepare::AfterRemove, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 142808 - Fiery Edge
class spell_soo_klaxxi_fiery_edge_beam : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_FIERY_EDGE_DMG });
    }

    // every second the beam burns both ends and the players in between for the aura amount
    void HandlePeriodic(AuraEffect const* aurEff)
    {
        Unit* caster = GetCaster();
        if (!caster || !caster->IsAlive())
            return;

        CastSpellExtraArgs args(aurEff);
        args.AddSpellMod(SPELLVALUE_BASE_POINT0, aurEff->GetAmount());
        args.AddSpellMod(SPELLVALUE_BASE_POINT1, aurEff->GetAmount());
        GetTarget()->CastSpell(caster, SPELL_FIERY_EDGE_DMG, args);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_soo_klaxxi_fiery_edge_beam::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 142809 - Fiery Edge
class spell_soo_klaxxi_fiery_edge_damage : public SpellScript
{
    // effect 0 hits the other end of the beam, effect 1 the players standing in the beam
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        Unit* caster = GetCaster();
        Unit* otherEnd = GetExplTargetUnit();
        if (!otherEnd)
        {
            targets.clear();
            return;
        }

        targets.remove_if([caster, otherEnd](WorldObject const* object)
        {
            return !object->IsPlayer() || object == caster || object == otherEnd || !object->IsInBetween(caster, otherEnd, 1.0f);
        });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_soo_klaxxi_fiery_edge_damage::FilterTargets, EFFECT_1, TARGET_UNIT_SRC_AREA_ALLY);
    }
};

// 143709 - Store Kinetic Energy
class spell_soo_klaxxi_store_kinetic_energy : public SpellScript
{
    // charges a random player, preferring one at least 15 yards away
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        Unit* caster = GetCaster();
        targets.remove_if([](WorldObject const* object) { return !object->IsPlayer(); });

        std::list<WorldObject*> farTargets;
        for (WorldObject* target : targets)
            if (!caster->IsWithinDistInMap(target, 15.0f))
                farTargets.push_back(target);

        if (!farTargets.empty())
            targets.swap(farTargets);

        Trinity::Containers::RandomResize(targets, 1);
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Unit* target = GetHitUnit();
        GetCaster()->GetMotionMaster()->MoveCharge(target->GetPositionX(), target->GetPositionY(), target->GetPositionZ());
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_soo_klaxxi_store_kinetic_energy::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_soo_klaxxi_store_kinetic_energy::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 143701 - Whirling
class spell_soo_klaxxi_whirling : public SpellScript
{
    // only the players Ka'roz flashed through are caught
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        Creature* karoz = GetCaster()->ToCreature();
        boss_soo_karoz_the_locust* karozAI = karoz ? CAST_AI(boss_soo_karoz_the_locust, karoz->AI()) : nullptr;
        if (!karozAI)
        {
            targets.clear();
            return;
        }

        targets.remove_if([karozAI](WorldObject const* object)
        {
            return !object->IsPlayer() || !karozAI->IsOnFlashPath(object);
        });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_soo_klaxxi_whirling::FilterTargets, EFFECT_ALL, TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

// 143761 - Hurl Amber
class spell_soo_klaxxi_hurl_amber : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_HURL_AMBER_MISSILE });
    }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        targets.remove_if([](WorldObject const* object) { return !object->IsPlayer(); });
        Trinity::Containers::RandomResize(targets, 1);
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        GetCaster()->CastSpell(GetHitUnit()->GetPosition(), SPELL_HURL_AMBER_MISSILE, true);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_soo_klaxxi_hurl_amber::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENTRY);
        OnEffectHitTarget += SpellEffectFn(spell_soo_klaxxi_hurl_amber::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 143282 - Bloodletting
class spell_soo_klaxxi_bloodletting : public SpellScript
{
    // the triggered missile 143819 is not in the 7.3.5 client data: summon the blood globules directly
    void HandleMissile(SpellEffIndex effIndex)
    {
        PreventHitDefaultEffect(effIndex);

        Unit* caster = GetCaster();
        std::size_t count = 3;
        switch (caster->GetMap()->GetDifficultyID())
        {
            case DIFFICULTY_LFR_NEW:
                count = 2;
                break;
            case DIFFICULTY_MYTHIC_RAID:
                count = 4;
                break;
            default:
                break;
        }

        for (std::size_t i = 0; i < count && i < BloodlettingPositions.size(); ++i)
            caster->SummonCreature(NPC_KLAXXI_BLOOD, BloodlettingPositions[i], TEMPSUMMON_DEAD_DESPAWN);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_soo_klaxxi_bloodletting::HandleMissile, EFFECT_0, SPELL_EFFECT_TRIGGER_MISSILE);
    }
};

// 143278 - Genetic Alteration
class spell_soo_klaxxi_genetic_alteration : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_INJECTION });
    }

    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        Unit* target = GetHitUnit();
        if (!target->IsPlayer() || IsUsingActiveMitigation(target))
            return;

        GetCaster()->CastSpell(target, SPELL_INJECTION, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_soo_klaxxi_genetic_alteration::HandleHit, EFFECT_0, SPELL_EFFECT_WEAPON_PERCENT_DAMAGE);
    }
};

// 143339 - Injection
class spell_soo_klaxxi_injection : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_INJECTION_REACTION });
    }

    // when the injection fades (the tank was not hit for its whole duration) the reaction spawns Amber Parasites
    void AfterRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (GetTargetApplication()->GetRemoveMode() != AURA_REMOVE_BY_EXPIRE)
            return;

        Unit* caster = GetCaster();
        if (caster && caster->IsAlive() && GetTarget()->IsAlive())
            caster->CastSpell(GetTarget(), SPELL_INJECTION_REACTION, true);
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_soo_klaxxi_injection::AfterRemove, EFFECT_0, SPELL_AURA_PERIODIC_DAMAGE, AURA_EFFECT_HANDLE_REAL);
    }
};

// 143358 - Hunger
class spell_soo_klaxxi_hunger : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        ObjectGuid const casterGuid = GetCaster()->GetGUID();
        targets.remove_if([casterGuid](WorldObject const* object)
        {
            return !object->IsPlayer() || object->ToPlayer()->HasAura(SPELL_HUNGER, casterGuid);
        });

        Trinity::Containers::RandomResize(targets, 1);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_soo_klaxxi_hunger::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

// 143362 - Feed
class spell_soo_klaxxi_feed : public SpellScript
{
    // the parasite feeds on the player it fixated with Hunger
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        ObjectGuid const casterGuid = GetCaster()->GetGUID();
        targets.remove_if([casterGuid](WorldObject const* object)
        {
            return !object->IsPlayer() || !object->ToPlayer()->HasAura(SPELL_HUNGER, casterGuid);
        });

        Trinity::Containers::RandomResize(targets, 1);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_soo_klaxxi_feed::FilterTargets, EFFECT_ALL, TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

// 143336 - Mutate
class spell_soo_klaxxi_mutate : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MUTATE, SPELL_FAULTY_MUTATION });
    }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        SelectOnePreferringDamageDealers(targets);
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        caster->CastSpell(GetHitUnit(), SPELL_MUTATE, true);

        if (caster->GetMap()->IsHeroicOrHigher())
            caster->CastSpell(GetHitUnit(), SPELL_FAULTY_MUTATION, true);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_soo_klaxxi_mutate::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_soo_klaxxi_mutate::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 148589 - Faulty Mutation
class spell_soo_klaxxi_faulty_mutation : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_FAULTY_MUTATION_DMG });
    }

    // the mutated player did not prey on an Amber Parasite in time
    void AfterRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (GetTargetApplication()->GetRemoveMode() != AURA_REMOVE_BY_EXPIRE)
            return;

        if (Unit* caster = GetCaster())
            caster->CastSpell(GetTarget(), SPELL_FAULTY_MUTATION_DMG, true);
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_soo_klaxxi_faulty_mutation::AfterRemove, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 144286 - Prey
class spell_soo_klaxxi_prey : public SpellScript
{
    void HandleKill(SpellEffIndex /*effIndex*/)
    {
        GetCaster()->RemoveAurasDueToSpell(SPELL_FAULTY_MUTATION);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_soo_klaxxi_prey::HandleKill, EFFECT_0, SPELL_EFFECT_INSTAKILL);
    }
};

// 142948 - Aim
class spell_soo_klaxxi_aim : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_POINT_BLANK_SHOT });
    }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        SelectOnePreferringDamageDealers(targets);
    }

    // a target standing closer than 40 yards is knocked out to 40 yards by Point Blank Shot
    void HandleScript(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        caster->SetFacingToObject(target);

        if (caster->GetExactDist2d(target) >= 40.0f)
            return;

        float const angle = caster->GetAbsoluteAngle(target);
        Position const dest(caster->GetPositionX() + 40.0f * std::cos(angle), caster->GetPositionY() + 40.0f * std::sin(angle),
            caster->GetPositionZ() + 3.0f);
        target->CastSpell(dest, SPELL_POINT_BLANK_SHOT, true);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_soo_klaxxi_aim::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_soo_klaxxi_aim::FilterTargets, EFFECT_1, TARGET_UNIT_SRC_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_soo_klaxxi_aim::HandleScript, EFFECT_1, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

class spell_soo_klaxxi_aim_aura : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_FIRE });
    }

    // the shot leaves when the aim completes
    void AfterRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (GetTargetApplication()->GetRemoveMode() != AURA_REMOVE_BY_EXPIRE)
            return;

        Unit* caster = GetCaster();
        if (!caster || !caster->IsAlive())
            return;

        caster->SetFacingToObject(GetTarget());
        caster->CastSpell(GetTarget(), SPELL_FIRE, true);
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_soo_klaxxi_aim_aura::AfterRemove, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 142950 - Fire
class spell_soo_klaxxi_fire : public SpellScript
{
    // the shot hits every player in the line between Hisek and the aimed target (damage shared, spell_custom_attr)
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        targets.remove_if([](WorldObject const* object) { return !object->IsPlayer(); });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_soo_klaxxi_fire::FilterTargets, EFFECT_1, TARGET_UNIT_RECT_CASTER);
    }
};

void AddSC_boss_paragons_of_the_klaxxi()
{
    RegisterSiegeOfOrgrimmarCreatureAI(npc_soo_klaxxi_paragons);
    RegisterSiegeOfOrgrimmarCreatureAI(boss_soo_skeer_the_bloodseeker);
    RegisterSiegeOfOrgrimmarCreatureAI(boss_soo_rikkal_the_dissector);
    RegisterSiegeOfOrgrimmarCreatureAI(boss_soo_hisek_the_swarmkeeper);
    RegisterSiegeOfOrgrimmarCreatureAI(boss_soo_karoz_the_locust);
    RegisterSiegeOfOrgrimmarCreatureAI(boss_soo_korven_the_prime);
    RegisterSiegeOfOrgrimmarCreatureAI(boss_soo_iyyokuk_the_lucid);
    RegisterSiegeOfOrgrimmarCreatureAI(boss_soo_xaril_the_poisoned_mind);
    RegisterSiegeOfOrgrimmarCreatureAI(boss_soo_kaztik_the_manipulator);
    RegisterSiegeOfOrgrimmarCreatureAI(boss_soo_kilruk_the_wind_reaver);

    RegisterSiegeOfOrgrimmarCreatureAI(npc_soo_klaxxi_mantid_amber);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_soo_klaxxi_hungry_kunchong);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_soo_klaxxi_amber);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_soo_klaxxi_blood);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_soo_klaxxi_amber_parasite);

    RegisterSpellScript(spell_soo_klaxxi_death_from_above);
    RegisterSpellScript(spell_soo_klaxxi_mutilate);
    RegisterSpellScript(spell_soo_klaxxi_reave);
    RegisterSpellScript(spell_soo_klaxxi_tenderizing_strikes);
    RegisterSpellScript(spell_soo_klaxxi_toxic_injection);
    RegisterSpellScriptWithArgs(spell_soo_klaxxi_catalyst, "spell_soo_klaxxi_catalyst_blue", SPELL_TOXIN_BLUE, SPELL_REACTION_BLUE);
    RegisterSpellScriptWithArgs(spell_soo_klaxxi_catalyst, "spell_soo_klaxxi_catalyst_red", SPELL_TOXIN_RED, SPELL_REACTION_RED);
    RegisterSpellScriptWithArgs(spell_soo_klaxxi_catalyst, "spell_soo_klaxxi_catalyst_yellow", SPELL_TOXIN_YELLOW, SPELL_REACTION_YELLOW);
    RegisterSpellScript(spell_soo_klaxxi_mesmerize);
    RegisterSpellScript(spell_soo_klaxxi_devour_kill);
    RegisterSpellScript(spell_soo_klaxxi_encase_in_amber);
    RegisterSpellScript(spell_soo_klaxxi_vicious_assault_periodic);
    RegisterSpellScript(spell_soo_klaxxi_vicious_assault);
    RegisterSpellScript(spell_soo_klaxxi_diminish);
    RegisterSpellScript(spell_soo_klaxxi_insane_calculation);
    RegisterSpellScript(spell_soo_klaxxi_fiery_edge_prepare);
    RegisterSpellScript(spell_soo_klaxxi_fiery_edge_beam);
    RegisterSpellScript(spell_soo_klaxxi_fiery_edge_damage);
    RegisterSpellScript(spell_soo_klaxxi_store_kinetic_energy);
    RegisterSpellScript(spell_soo_klaxxi_whirling);
    RegisterSpellScript(spell_soo_klaxxi_hurl_amber);
    RegisterSpellScript(spell_soo_klaxxi_bloodletting);
    RegisterSpellScript(spell_soo_klaxxi_genetic_alteration);
    RegisterSpellScript(spell_soo_klaxxi_injection);
    RegisterSpellScript(spell_soo_klaxxi_hunger);
    RegisterSpellScript(spell_soo_klaxxi_feed);
    RegisterSpellScript(spell_soo_klaxxi_mutate);
    RegisterSpellScript(spell_soo_klaxxi_faulty_mutation);
    RegisterSpellScript(spell_soo_klaxxi_prey);
    RegisterSpellAndAuraScriptPair(spell_soo_klaxxi_aim, spell_soo_klaxxi_aim_aura);
    RegisterSpellScript(spell_soo_klaxxi_fire);
}
