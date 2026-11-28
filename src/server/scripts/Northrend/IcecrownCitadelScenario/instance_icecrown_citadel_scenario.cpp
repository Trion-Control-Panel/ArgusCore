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

// Map 1480, the death knight's Icecrown Citadel: scenario 901 "The Blades of the Fallen Prince" (Frost artifact,
// quest 38990 The Call of Icecrown). The map shares ICC 631's coordinates; the client's WorldSafeLocs name every
// place the scenario moves the player to.

#include "ScriptMgr.h"
#include "AreaTrigger.h"
#include "AreaTriggerAI.h"
#include "Conversation.h"
#include "ConversationAI.h"
#include "Creature.h"
#include "DB2Stores.h"
#include "GameEventSender.h"
#include "GameObject.h"
#include "GameObjectAI.h"
#include "InstanceScenario.h"
#include "InstanceScript.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "PhasingHandler.h"
#include "Player.h"
#include "SceneMgr.h"
#include "ScriptedCreature.h"
#include "SharedDefines.h"
#include "SpellMgr.h"
#include "SpellScript.h"

#define DataHeader "IcecrownCitadelScenario"

enum IcecrownCitadelScenarioData
{
    MAP_ICECROWN_CITADEL_SCENARIO               = 1480,

    QUEST_THE_CALL_OF_ICECROWN                  = 38990,
    QUEST_OBJECTIVE_INTRO_SCENE                 = 279705,

    SCENARIO_STEP_THE_CALL_OF_THE_NORTH         = 1809,
    SCENARIO_STEP_THE_GATES_ARE_OPEN            = 1973,
    SCENARIO_STEP_SEEK_THE_FRAGMENTS            = 1810,
    SCENARIO_STEP_TRAVEL_TO_THE_FROZEN_THRONE   = 1811,
    SCENARIO_STEP_POWER_OVERWHELMING            = 1812,
    SCENARIO_STEP_THE_PURGE                     = 1814,
    SCENARIO_STEP_THE_HUNGERING_COLD            = 2224,
    SCENARIO_STEP_DEATHS_MARCH                  = 1827,
    SCENARIO_STEP_YOU_HAVE_YOUR_ORDERS          = 2923,

    GAME_EVENT_OPEN_THE_GATE_TO_ICECROWN        = 47614,
    GAME_EVENT_ENTER_ICECROWN_CITADEL           = 45677,

    SPELL_DEATH_GATE_TO_ACHERUS                 = 187753,
    SPELL_ENTER_ICECROWN_CREDIT                 = 185861,
    SPELL_FROST_DK_ENTRANCE                     = 196966, // conversation 744, Mograine's welcome
    SPELL_ICECROWN_MOGRAINE_PING                = 188022,
    SPELL_TELEPORT_TO_THRONE                    = 185869, // teleports to the Frozen Throne and sends event 45597 (step 1811)

    // The Frozen Throne: the hilt of Frostmourne in its ice. Its click casts 186264 Forging (the goober's own spell), whose
    // 4 s cast 186253 sends event 45692 when the fragments are forged
    GO_HILT_OF_FROSTMOURNE                      = 242502,
    GO_BLADES_OF_THE_FALLEN_PRINCE              = 247386,
    GAME_EVENT_FRAGMENTS_FORGED                 = 45692,
    SPELL_RETRIEVING_THE_TWIN_BLADES            = 186203, // force-casts 186202, which sends event 45608 (step 1812)

    NPC_HIGHLORD_DARION_MOGRAINE                = 95193,

    // The Lich King's "Enter, $n, there is much to be done." (line 1773) as a talking head; no sniffed conversation
    CONVERSATION_THE_LICH_KING_ENTER            = 14800001,
    CONVERSATION_SEEK_THE_FRAGMENTS             = 14800002,
    CONVERSATION_BAELGUN                        = 14800003,
    CONVERSATION_HALAHK                         = 14800004,
    CONVERSATION_MAGROTH                        = 14800005,
    CONVERSATION_GAVINRAD                       = 14800006,
    CONVERSATION_BEHOLD_THE_HILT                = 14800007, // line 1785, "Behold, the hilt of Frostmourne..."
    CONVERSATION_SPIRITS_REMAIN                 = 14800008, // lines 1782-1783, "It is done..." / "...purge them"
    CONVERSATION_THE_LICH_KINGS_BLESSING        = 14800010, // lines 1786-1787, the sigil
    CONVERSATION_YOUR_ORDERS                    = 14800011, // lines 1788-1789, the Broken Isles
    CONVERSATION_DEATH_KNIGHTS_OF_ACHERUS       = 14800012, // line 1794, "Death Knights of Acherus, I send to you $n..."
    CONVERSATION_DEATH_KNIGHTS_OF_ACHERUS_F     = 14800013, // line 1795, its female variant

    // The Purge: inside the blades the death knight fights Arthas while Ner'zhul, out of reach, lashes out. Nothing in the
    // client sends 1814's event; Arthas's death does. No sniff: Ner'zhul's spells are the client's frost spells of the shape
    // retail shows (a cast nuke and a ground blast)
    NPC_ARTHAS                                  = 95941,
    NPC_NERZHUL                                 = 95946,
    GAME_EVENT_THE_PURGE                        = 45607,
    SPELL_NERZHUL_FROSTBOLT                     = 195063,
    SPELL_NERZHUL_ICY_BLAST                     = 160090, // a missile at the target's spot, 5 yd blast and a slow
    SPELL_BLADES_OF_THE_FALLEN_PRINCE           = 186389, // 1.5 s channel back to the throne (spell_target_position)

    // The blades on the throne: opening them plays "Looting the Blades"; taking 128292 casts Blade Credit, which counts
    // "Obtain the Blades of the Fallen Prince", step 2224 (event 49193) and plays "You have done well" (197001, conversation 750)
    ITEM_BLADES_OF_THE_FALLEN_PRINCE            = 128292,
    SCENE_LOOTING_THE_BLADES                    = 14800001, // package 1466
    SPELL_BLADE_CREDIT                          = 197092,

    // The Lich King's blessing at his seat (1827: event 45753, which nothing sends), then his orders and the Acherus Waygate
    // (2923: event 54787, sent on its use; 186039 Icecrown Waygate takes the player to Acherus)
    GAME_EVENT_DEATHS_MARCH                     = 45753,
    GAME_EVENT_YOU_HAVE_YOUR_ORDERS             = 54787,
    GO_ACHERUS_WAYGATE                          = 242469,

    NPC_BAELGUN_FLAMEBEARD                      = 93948,
    NPC_HALAHK_THE_DEATHBRINGER                 = 93949,
    NPC_MAGROTH_THE_DEFENDER                    = 93950,
    NPC_GAVINRAD_THE_CRUEL                      = 93951,

    // Four chests, each its own piece of the blade
    GO_FRAGMENT_OF_FROSTMOURNE_1                = 251882,
    GO_FRAGMENT_OF_FROSTMOURNE_2                = 251884,
    GO_FRAGMENT_OF_FROSTMOURNE_3                = 251885,
    GO_FRAGMENT_OF_FROSTMOURNE_4                = 251886,

    // The souls' abilities as a retail recording names them; no sniff, so the ids are the client's spells of that
    // name that fit what the recording shows (a 6 s whirlwind, a self heal, a stun)
    SPELL_WHIRLWIND                             = 55266,  // Baelgun
    SPELL_FLASH_OF_LIGHT                        = 180571, // Halahk, 30 % self heal
    SPELL_AVENGING_WRATH                        = 185413, // Halahk, "angel wings"
    SPELL_HAMMER_OF_JUSTICE                     = 66940,  // Halahk, "lock you in place"
    SPELL_AVENGERS_SHIELD                       = 187219, // Magroth
    SPELL_HAMMER_OF_WRATH                       = 37259,  // Gavinrad

    // The gargoyle gate before Baelgun: two Gatekeepers on their pressure plates and the portcullis behind them
    NPC_STONESKIN_GATEKEEPER                    = 97320,
    GO_SPIRE_PORTCULLIS                         = 251449,
    SPELL_HARDENED                              = 192188,
    BROADCAST_TEXT_GARGOYLES_LIFT_OFF           = 99548,

    // The Spire's trash. No sniff: the ids are the client's spells of the name and shape the recording shows
    NPC_SPECTRAL_KNIGHT                         = 94907,
    NPC_PHANTOM_MAGE                            = 94913,
    NPC_ANGUISHED_SOUL                          = 95433,
    NPC_PHANTOM_SWORDSMAN                       = 95434,
    NPC_SPECTRAL_KNIGHT_2                       = 97659,
    SPELL_FROSTBOLT                             = 195063, // Phantom Mage
    SPELL_SPECTRAL_SLASH                        = 189288, // Phantom Swordsman, Spectral Knights
    SPELL_CHARGE                                = 190329, // Spectral Knights
    SPELL_WAIL_OF_THE_DEAD                      = 192651, // Anguished Soul

    WORLD_SAFE_LOC_ACHERUS_AREA                 = 5095,
    WORLD_SAFE_LOC_DEATHBRINGERS_RISE           = 5075,
    WORLD_SAFE_LOC_THE_SPIRE_AREA               = 5214,

    DATA_ENTERED_THE_CITADEL                    = 1,
    DATA_GATEKEEPER_LIFTED                      = 2,

    POINT_MOGRAINE_RAMP_FOOT                    = 1,
    POINT_MOGRAINE_RAMP_MIDDLE                  = 2,
    POINT_MOGRAINE_RAMP_TOP                     = 3
};

static constexpr Milliseconds SendBackDelay = 2s;
static constexpr Milliseconds MograineWait = 2s;
static constexpr Milliseconds SpireLineDelay = 3s;
static constexpr float SoulGreetRange = 40.0f;
// A soul often dies well away from its fragment, chased or pulled by the player (Magroth at ~18 yd, Gavinrad at
// ~21 yd); each fragment entry is unique in the instance, so the range only bounds the grid search
static constexpr float FragmentSearchRange = 100.0f;
static constexpr float HiltSearchRange = 30.0f;
// The hilt's model plays its whole sequence (snow pile, Frostmourne whole, the shatter, the hilt rising) when it is created
// in GO_STATE_ACTIVE; a live test counted 3 to 5 s on the live test (step 14), so the twin blades take its place after 6 s
static constexpr Milliseconds HiltSequenceDuration = 6s;
static constexpr Milliseconds PurgeReturnDelay = 2s;
static constexpr Milliseconds HeldBladesCreditDelay = 3s; // after 186389's 1.5 s channel and its teleport
static constexpr float PurgeSearchRange = 60.0f;
static constexpr float GargoyleGateRange = 60.0f;
static constexpr float PressurePlateRadius = 6.0f;
static constexpr Milliseconds PressurePlateCheck = 250ms;
static constexpr Milliseconds AcherusLandingCheck = 1s;
static constexpr uint8 AcherusLandingChecks = 30;
static constexpr uint32 MapBrokenIsles = 1220;
static constexpr float PhantomMageRange = 25.0f;
static constexpr float KnightChargeMinRange = 8.0f;

// Mograine's walk from the landing up the ramp to Acherus's exit, on the 1480 mesh; he stops beside the path at the top
static constexpr Position MograineRampFoot   = { -704.00f, 2205.87f, 535.96f };
static constexpr Position MograineRampMiddle = { -692.53f, 2206.67f, 541.56f };
static constexpr Position MograineRampTop    = { -683.50f, 2210.50f, 545.11f };

// Inside Frostmourne, where The Purge is fought: 631's own room inside the blade (Harvest Soul's destination, 73655)
static constexpr Position InsideFrostmourne  = { 495.708f, -2523.76f, 1049.87f, 0.0f };

// The Acherus Waygate, raised on the Frozen Throne's platform with the Lich King's orders
static constexpr Position AcherusWaygateSpot = { 518.00f, -2140.00f, 840.86f, 1.57f };

static bool IsOnStep(Map const* map, uint32 stepId)
{
    InstanceMap const* instance = map->ToInstanceMap();
    InstanceScenario const* scenario = instance ? instance->GetInstanceScenario() : nullptr;
    return scenario && scenario->GetStep() && scenario->GetStep()->ID == stepId;
}

// WorldSafeLocs keep their facing in degrees
static void TeleportToSafeLoc(Player* player, uint32 worldSafeLocId)
{
    if (WorldSafeLocsEntry const* loc = sWorldSafeLocsStore.LookupEntry(worldSafeLocId))
        player->NearTeleportTo(loc->Loc.X, loc->Loc.Y, loc->Loc.Z, loc->Facing * float(M_PI) / 180.0f);
}

// Only a death knight on The Call of Icecrown belongs here (a login inside after the quest, or a GM's `go`). Taking the
// blades completes the quest's objectives, and the scenario's last steps still follow, so a complete quest belongs too
static bool BelongsInTheScenario(Player const* player)
{
    if (player->GetClass() != CLASS_DEATH_KNIGHT)
        return false;

    QuestStatus const status = player->GetQuestStatus(QUEST_THE_CALL_OF_ICECROWN);
    return status == QUEST_STATUS_INCOMPLETE || status == QUEST_STATUS_COMPLETE;
}

// The player is still in the scenario, on the given step
static bool IsInTheScenarioOnStep(Player const* player, uint32 stepId)
{
    return player->IsInWorld() && player->GetMapId() == MAP_ICECROWN_CITADEL_SCENARIO && BelongsInTheScenario(player)
        && IsOnStep(player->GetMap(), stepId);
}

class instance_icecrown_citadel_scenario : public InstanceMapScript
{
public:
    instance_icecrown_citadel_scenario() : InstanceMapScript("instance_icecrown_citadel_scenario", MAP_ICECROWN_CITADEL_SCENARIO) { }

    struct instance_icecrown_citadel_scenario_InstanceMapScript : public InstanceScript
    {
        instance_icecrown_citadel_scenario_InstanceMapScript(InstanceMap* map) : InstanceScript(map)
        {
            SetHeaders(DataHeader);

            // Where a player who releases after dying comes back: Acherus beside the citadel, then the Spire
            SetEntranceLocation(WORLD_SAFE_LOC_ACHERUS_AREA);
        }

        void OnPlayerEnter(Player* player) override
        {
            if (player->IsGameMaster() || BelongsInTheScenario(player))
                return;

            // A teleport during the enter would strand the player on the loading screen: send them back once they stand here
            player->m_Events.AddEventAtOffset([player]
            {
                if (player->GetMapId() != MAP_ICECROWN_CITADEL_SCENARIO || player->IsBeingTeleported() || BelongsInTheScenario(player))
                    return;

                if (SpellTargetPosition const* acherus = sSpellMgr->GetSpellTargetPosition(SPELL_DEATH_GATE_TO_ACHERUS, EFFECT_0))
                    player->TeleportTo(*acherus);
            }, SendBackDelay);
        }

        void SetData(uint32 type, uint32 /*data*/) override
        {
            if (type == DATA_ENTERED_THE_CITADEL)
                SetEntranceLocation(WORLD_SAFE_LOC_THE_SPIRE_AREA);
        }
    };

    InstanceScript* GetInstanceScript(InstanceMap* map) const override
    {
        return new instance_icecrown_citadel_scenario_InstanceMapScript(map);
    }
};

// 95193 - Highlord Darion Mograine, at the landing beside the citadel. Pinged when the player arrives (188022), he
// greets them at once (744 Frost DK - Entrance) and speaks as he walks up the ramp to Acherus's exit, then stops beside
// it and turns back to the player. Once per scenario: he stays at the top afterwards
struct npc_icc_scenario_darion_mograine : public ScriptedAI
{
    using ScriptedAI::ScriptedAI;

    void SetGUID(ObjectGuid const& guid, int32 /*id*/) override
    {
        if (!_playerGuid.IsEmpty())
            return;

        _playerGuid = guid;
        if (Player* player = ObjectAccessor::GetPlayer(*me, _playerGuid))
            player->CastSpell(player, SPELL_FROST_DK_ENTRANCE, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });

        me->m_Events.AddEventAtOffset([this]
        {
            me->SetWalk(true);
            me->GetMotionMaster()->MovePoint(POINT_MOGRAINE_RAMP_FOOT, MograineRampFoot);
        }, MograineWait);
    }

    void MovementInform(uint32 type, uint32 pointId) override
    {
        if (type != POINT_MOTION_TYPE)
            return;

        switch (pointId)
        {
            case POINT_MOGRAINE_RAMP_FOOT:
                me->GetMotionMaster()->MovePoint(POINT_MOGRAINE_RAMP_MIDDLE, MograineRampMiddle);
                break;
            case POINT_MOGRAINE_RAMP_MIDDLE:
                me->GetMotionMaster()->MovePoint(POINT_MOGRAINE_RAMP_TOP, MograineRampTop);
                break;
            case POINT_MOGRAINE_RAMP_TOP:
                if (Player* player = ObjectAccessor::GetPlayer(*me, _playerGuid))
                    me->SetFacingToObject(player);
                break;
            default:
                break;
        }
    }

private:
    ObjectGuid _playerGuid;
};

// The transporter pad on the lower deck belongs to the map. Stepping onto it opens the gate to Icecrown (step 1's
// criteria is event 47614) and the Lich King bids the player enter; it does not carry them, they walk on to the door
struct at_icc_scenario_scourge_transporter : AreaTriggerAI
{
    using AreaTriggerAI::AreaTriggerAI;

    void OnUnitEnter(Unit* unit) override
    {
        Player* player = unit->ToPlayer();
        if (!player || !BelongsInTheScenario(player) || !IsOnStep(at->GetMap(), SCENARIO_STEP_THE_CALL_OF_THE_NORTH))
            return;

        // The core passes a game event on to the scenario only for a player who is its source
        GameEvents::Trigger(GAME_EVENT_OPEN_THE_GATE_TO_ICECROWN, player, nullptr);
        Conversation::CreateConversation(CONVERSATION_THE_LICH_KING_ENTER, player, *player, player->GetGUID());
    }
};

// Saurfang's door: through it, the player enters the citadel and comes out in the Spire, where the fragments are.
// Before the gate is open (the transporter not used) it does nothing
struct at_icc_scenario_door_to_deathbringers_rise : AreaTriggerAI
{
    using AreaTriggerAI::AreaTriggerAI;

    void OnUnitEnter(Unit* unit) override
    {
        Player* player = unit->ToPlayer();
        if (!player || IsOnStep(at->GetMap(), SCENARIO_STEP_THE_CALL_OF_THE_NORTH))
            return;

        bool const entering = IsOnStep(at->GetMap(), SCENARIO_STEP_THE_GATES_ARE_OPEN);
        if (entering)
        {
            GameEvents::Trigger(GAME_EVENT_ENTER_ICECROWN_CITADEL, player, nullptr);
            player->CastSpell(player, SPELL_ENTER_ICECROWN_CREDIT, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });
            if (InstanceScript* instance = at->GetInstanceScript())
                instance->SetData(DATA_ENTERED_THE_CITADEL, 1);
        }

        TeleportToSafeLoc(player, WORLD_SAFE_LOC_DEATHBRINGERS_RISE);

        // In the Spire the Lich King sends the player after the fragments
        if (entering)
            player->m_Events.AddEventAtOffset([player]
            {
                if (player->GetMapId() == MAP_ICECROWN_CITADEL_SCENARIO)
                    Conversation::CreateConversation(CONVERSATION_SEEK_THE_FRAGMENTS, player, *player, player->GetGUID());
            }, SpireLineDelay);
    }
};

struct FragmentSoul
{
    uint32 Entry;
    uint32 Conversation;
    uint32 Fragment;
};

static constexpr FragmentSoul FragmentSouls[] =
{
    { NPC_BAELGUN_FLAMEBEARD,      CONVERSATION_BAELGUN,  GO_FRAGMENT_OF_FROSTMOURNE_1 },
    { NPC_HALAHK_THE_DEATHBRINGER, CONVERSATION_HALAHK,   GO_FRAGMENT_OF_FROSTMOURNE_2 },
    { NPC_MAGROTH_THE_DEFENDER,    CONVERSATION_MAGROTH,  GO_FRAGMENT_OF_FROSTMOURNE_3 },
    { NPC_GAVINRAD_THE_CRUEL,      CONVERSATION_GAVINRAD, GO_FRAGMENT_OF_FROSTMOURNE_4 },
};

static FragmentSoul const* FindFragmentSoul(uint32 entry)
{
    for (FragmentSoul const& soul : FragmentSouls)
        if (soul.Entry == entry)
            return &soul;
    return nullptr;
}

enum FragmentSoulEvents
{
    EVENT_WHIRLWIND = 1,
    EVENT_HAMMER_OF_JUSTICE,
    EVENT_AVENGERS_SHIELD,
    EVENT_HAMMER_OF_WRATH
};

// 93948 Baelgun Flamebeard, 93949 Halahk the Deathbringer, 93950 Magroth the Defender, 93951 Gavinrad the Cruel: souls
// freed from Frostmourne, each guarding a fragment of the blade. The Lich King speaks of each as the player nears it, and
// the fragment it guards lies beside it, out of reach until it dies; the fragment inside counts for "Seek the Fragments"
struct npc_icc_scenario_fragment_soul : public ScriptedAI
{
    npc_icc_scenario_fragment_soul(Creature* creature) : ScriptedAI(creature), _soul(FindFragmentSoul(creature->GetEntry())) { }

    void MoveInLineOfSight(Unit* who) override
    {
        if (!_greeted && _soul)
            if (Player* player = who->ToPlayer())
                if (BelongsInTheScenario(player) && me->IsWithinDistInMap(player, SoulGreetRange)
                    && IsOnStep(me->GetMap(), SCENARIO_STEP_SEEK_THE_FRAGMENTS))
                {
                    _greeted = true;
                    Conversation::CreateConversation(_soul->Conversation, player, *player, player->GetGUID());
                }

        ScriptedAI::MoveInLineOfSight(who);
    }

    void Reset() override
    {
        _events.Reset();
        _healed = false;
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        switch (me->GetEntry())
        {
            case NPC_BAELGUN_FLAMEBEARD:
                _events.ScheduleEvent(EVENT_WHIRLWIND, 10s);
                break;
            case NPC_HALAHK_THE_DEATHBRINGER:
                _events.ScheduleEvent(EVENT_HAMMER_OF_JUSTICE, 15s);
                break;
            case NPC_MAGROTH_THE_DEFENDER:
                _events.ScheduleEvent(EVENT_AVENGERS_SHIELD, 5s);
                break;
            case NPC_GAVINRAD_THE_CRUEL:
                _events.ScheduleEvent(EVENT_HAMMER_OF_WRATH, 8s);
                break;
            default:
                break;
        }
    }

    // Halahk, at half health: wings and a heal, once
    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        if (_healed || me->GetEntry() != NPC_HALAHK_THE_DEATHBRINGER || !me->HealthBelowPctDamaged(50, damage))
            return;

        _healed = true;
        DoCastSelf(SPELL_AVENGING_WRATH, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });
        DoCastSelf(SPELL_FLASH_OF_LIGHT);
    }

    void JustDied(Unit* /*killer*/) override
    {
        if (_soul)
            if (GameObject* fragment = me->FindNearestGameObject(_soul->Fragment, FragmentSearchRange))
                fragment->RemoveFlag(GO_FLAG_NOT_SELECTABLE);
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
                case EVENT_WHIRLWIND:
                    DoCastSelf(SPELL_WHIRLWIND);
                    _events.Repeat(20s);
                    break;
                case EVENT_HAMMER_OF_JUSTICE:
                    DoCastVictim(SPELL_HAMMER_OF_JUSTICE);
                    _events.Repeat(25s);
                    break;
                case EVENT_AVENGERS_SHIELD:
                    DoCastVictim(SPELL_AVENGERS_SHIELD);
                    _events.Repeat(12s);
                    break;
                case EVENT_HAMMER_OF_WRATH:
                    DoCastVictim(SPELL_HAMMER_OF_WRATH);
                    _events.Repeat(14s);
                    break;
                default:
                    break;
            }
        }
    }

private:
    FragmentSoul const* _soul;
    bool _greeted = false;
    bool _healed = false;
    EventMap _events;
};

enum SpireTrashEvents
{
    EVENT_FROSTBOLT = 1,
    EVENT_SPECTRAL_SLASH,
    EVENT_KNIGHT_CHARGE,
    EVENT_WAIL_OF_THE_DEAD
};

// The Spire's trash between the fragments: Phantom Mages and Swordsmen at the landing, Spectral Knights before Halahk,
// Anguished Souls before Magroth and a pack around Gavinrad. Simple kits; the mage keeps its distance and casts
struct npc_icc_scenario_spire_trash : public ScriptedAI
{
    npc_icc_scenario_spire_trash(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        _events.Reset();
    }

    void AttackStart(Unit* who) override
    {
        if (me->GetEntry() != NPC_PHANTOM_MAGE)
        {
            ScriptedAI::AttackStart(who);
            return;
        }

        if (who && me->Attack(who, false))
            me->GetMotionMaster()->MoveChase(who, PhantomMageRange, 0.0f);
    }

    void JustEngagedWith(Unit* who) override
    {
        switch (me->GetEntry())
        {
            case NPC_PHANTOM_MAGE:
                _events.ScheduleEvent(EVENT_FROSTBOLT, 1s);
                break;
            case NPC_PHANTOM_SWORDSMAN:
                _events.ScheduleEvent(EVENT_SPECTRAL_SLASH, 4s);
                break;
            case NPC_SPECTRAL_KNIGHT:
            case NPC_SPECTRAL_KNIGHT_2:
                if (me->GetDistance(who) >= KnightChargeMinRange)
                    DoCast(who, SPELL_CHARGE);
                _events.ScheduleEvent(EVENT_SPECTRAL_SLASH, 5s);
                _events.ScheduleEvent(EVENT_KNIGHT_CHARGE, 15s);
                break;
            case NPC_ANGUISHED_SOUL:
                _events.ScheduleEvent(EVENT_WAIL_OF_THE_DEAD, 2s);
                break;
            default:
                break;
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
                case EVENT_FROSTBOLT:
                    DoCastVictim(SPELL_FROSTBOLT);
                    _events.Repeat(9s, 12s);
                    break;
                case EVENT_SPECTRAL_SLASH:
                    DoCastVictim(SPELL_SPECTRAL_SLASH);
                    _events.Repeat(8s, 10s);
                    break;
                case EVENT_KNIGHT_CHARGE:
                    // Only a target out of melee is worth charging; otherwise look again shortly
                    if (me->GetVictim() && me->GetDistance(me->GetVictim()) >= KnightChargeMinRange)
                    {
                        DoCastVictim(SPELL_CHARGE);
                        _events.Repeat(15s);
                    }
                    else
                        _events.Repeat(2s);
                    break;
                case EVENT_WAIL_OF_THE_DEAD:
                    DoCastVictim(SPELL_WAIL_OF_THE_DEAD);
                    _events.Repeat(6s, 8s);
                    break;
                default:
                    break;
            }
        }
    }

private:
    EventMap _events;
};

static void SetSpirePortcullis(WorldObject const* searcher, bool open)
{
    if (GameObject* portcullis = searcher->FindNearestGameObject(GO_SPIRE_PORTCULLIS, GargoyleGateRange))
        portcullis->SetGoState(open ? GO_STATE_ACTIVE : GO_STATE_READY);
}

// 97320 Stoneskin Gatekeeper: one of the two gargoyles sitting on their pressure plates in the Spire corridor. They lift
// off when a death knight comes near (at_icc_scenario_gargoyle_gate) and stay Hardened, heavy stone that damage cannot
// kill but that may still be moved. Pulled back onto its own plate (its spawn point), a lifted Gatekeeper dies; when both
// are dead the portcullis opens. A static areatrigger only sees players, so each one watches its own plate
struct npc_icc_scenario_stoneskin_gatekeeper : public ScriptedAI
{
    npc_icc_scenario_stoneskin_gatekeeper(Creature* creature) : ScriptedAI(creature) { }

    void JustAppeared() override
    {
        Land();
    }

    void JustReachedHome() override
    {
        // The death knight died or left: back on the plate, and the way stays open for another try
        Land();
        SetSpirePortcullis(me, true);
    }

    uint32 GetData(uint32 id) const override
    {
        return id == DATA_GATEKEEPER_LIFTED && _lifted ? 1 : 0;
    }

    void SetGUID(ObjectGuid const& guid, int32 id) override
    {
        if (id != DATA_GATEKEEPER_LIFTED || _lifted)
            return;

        _lifted = true;
        _leftPlate = false;
        me->SetImmuneToPC(false);
        me->SetReactState(REACT_AGGRESSIVE);
        if (Player* player = ObjectAccessor::GetPlayer(*me, guid))
            AttackStart(player);
    }

    void JustDied(Unit* /*killer*/) override
    {
        std::vector<Creature*> gatekeepers;
        me->GetCreatureListWithEntryInGrid(gatekeepers, NPC_STONESKIN_GATEKEEPER, GargoyleGateRange);
        for (Creature* gatekeeper : gatekeepers)
            if (gatekeeper->IsAlive())
                return;

        SetSpirePortcullis(me, true);
    }

    void UpdateAI(uint32 diff) override
    {
        if (_lifted && !me->IsInEvadeMode())
        {
            _plateTimer += Milliseconds(diff);
            if (_plateTimer >= PressurePlateCheck)
            {
                _plateTimer = 0ms;
                bool const onPlate = me->GetExactDist(me->GetHomePosition()) <= PressurePlateRadius;
                if (!onPlate)
                    _leftPlate = true;
                else if (_leftPlate)
                {
                    // Back on its plate: the stone gives way
                    me->RemoveAurasDueToSpell(SPELL_HARDENED);
                    me->KillSelf();
                    return;
                }
            }
        }

        UpdateVictim();
    }

private:
    void Land()
    {
        _lifted = false;
        _leftPlate = false;
        _plateTimer = 0ms;
        me->SetReactState(REACT_PASSIVE);
        me->SetImmuneToPC(true);
        if (!me->HasAura(SPELL_HARDENED))
            DoCastSelf(SPELL_HARDENED, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });
    }

    bool _lifted = false;
    bool _leftPlate = false;
    Milliseconds _plateTimer = 0ms;
};

// The corridor before the gargoyle gate: a death knight seeking the fragments wakes the two Gatekeepers, and the
// portcullis behind them slams shut
struct at_icc_scenario_gargoyle_gate : AreaTriggerAI
{
    using AreaTriggerAI::AreaTriggerAI;

    void OnUnitEnter(Unit* unit) override
    {
        Player* player = unit->ToPlayer();
        if (!player || !BelongsInTheScenario(player) || !IsOnStep(at->GetMap(), SCENARIO_STEP_SEEK_THE_FRAGMENTS))
            return;

        std::vector<Creature*> gatekeepers;
        at->GetCreatureListWithEntryInGrid(gatekeepers, NPC_STONESKIN_GATEKEEPER, GargoyleGateRange);
        std::erase_if(gatekeepers, [](Creature const* gatekeeper)
        {
            return !gatekeeper->IsAlive() || gatekeeper->IsInEvadeMode() || gatekeeper->AI()->GetData(DATA_GATEKEEPER_LIFTED);
        });
        if (gatekeepers.empty())
            return;

        gatekeepers.front()->TextEmote(BROADCAST_TEXT_GARGOYLES_LIFT_OFF, player, true);
        SetSpirePortcullis(at, false);
        for (Creature* gatekeeper : gatekeepers)
            gatekeeper->AI()->SetGUID(player->GetGUID(), DATA_GATEKEEPER_LIFTED);
    }
};

// The Scourge Teleporter at the heart of the Spire: with the four fragments gathered, a death knight who steps onto it is
// carried to the Frozen Throne. The spell's own event counts the step; before the fragments are in, the pad does nothing
struct at_icc_scenario_spire_teleporter : AreaTriggerAI
{
    using AreaTriggerAI::AreaTriggerAI;

    void OnUnitEnter(Unit* unit) override
    {
        Player* player = unit->ToPlayer();
        if (!player || !BelongsInTheScenario(player) || !IsOnStep(at->GetMap(), SCENARIO_STEP_TRAVEL_TO_THE_FROZEN_THRONE))
            return;

        player->CastSpell(player, SPELL_TELEPORT_TO_THRONE, true);

        // On the throne the Lich King shows the player the hilt
        player->m_Events.AddEventAtOffset([player]
        {
            if (player->GetMapId() == MAP_ICECROWN_CITADEL_SCENARIO && IsOnStep(player->GetMap(), SCENARIO_STEP_POWER_OVERWHELMING))
                Conversation::CreateConversation(CONVERSATION_BEHOLD_THE_HILT, player, *player, player->GetGUID());
        }, SpireLineDelay);
    }
};

// 45692 - sent by 186253 Forging, the 4 s cast the Hilt of Frostmourne's click starts. The fragments are forged: the
// blades are reforged (186203, whose 186202 counts "Power Overwhelming"). The hilt plays its sequence: its model does so
// only when created in GO_STATE_ACTIVE (a live state change shows the second half), so the clicked hilt gives way to a fresh
// one in that state. Once it has risen the twin blades hang in its place (247386, out of reach until the return from The
// Purge), the Lich King speaks of the spirits within, and when he is done the death knight is drawn inside Frostmourne
class event_icc_scenario_fragments_forged : public EventScript
{
public:
    event_icc_scenario_fragments_forged() : EventScript("event_icc_scenario_fragments_forged") { }

    void OnTrigger(WorldObject* /*object*/, WorldObject* invoker, uint32 /*eventId*/) override
    {
        Player* player = Object::ToPlayer(invoker);
        if (!player || player->GetMapId() != MAP_ICECROWN_CITADEL_SCENARIO || !BelongsInTheScenario(player)
            || !IsOnStep(player->GetMap(), SCENARIO_STEP_POWER_OVERWHELMING))
            return;

        player->CastSpell(player, SPELL_RETRIEVING_THE_TWIN_BLADES, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });

        if (GameObject* hilt = player->FindNearestGameObject(GO_HILT_OF_FROSTMOURNE, HiltSearchRange))
        {
            Position const spot = hilt->GetPosition();
            QuaternionData const rotation = QuaternionData::fromEulerAnglesZYX(spot.GetOrientation(), 0.0f, 0.0f);
            Map* map = hilt->GetMap();
            if (GameObject* sequence = GameObject::CreateGameObject(GO_HILT_OF_FROSTMOURNE, map, spot, rotation, 255, GO_STATE_ACTIVE))
            {
                PhasingHandler::InheritPhaseShift(sequence, hilt);
                sequence->SetRespawnTime(0);
                sequence->SetSpawnedByDefault(false);
                sequence->SetFlag(GO_FLAG_NOT_SELECTABLE);
                map->AddToMap(sequence);

                // On the hilt itself, so the blades hang there even if the death knight is gone by then
                sequence->m_Events.AddEventAtOffset([sequence]
                {
                    sequence->SummonGameObject(GO_BLADES_OF_THE_FALLEN_PRINCE, *sequence, QuaternionData::fromEulerAnglesZYX(sequence->GetOrientation(),
                        0.0f, 0.0f), 0s);
                    sequence->DespawnOrUnsummon();
                }, HiltSequenceDuration);
            }
            hilt->DespawnOrUnsummon();
        }

        player->m_Events.AddEventAtOffset([player]
        {
            if (!IsInTheScenarioOnStep(player, SCENARIO_STEP_THE_PURGE))
                return;

            // The teleport waits for the lines (conversation_icc_scenario_spirits_remain)
            if (!Conversation::CreateConversation(CONVERSATION_SPIRITS_REMAIN, player, *player, player->GetGUID()))
                player->NearTeleportTo(InsideFrostmourne);
        }, HiltSequenceDuration);
    }
};

// 14800008 - "It is done. From the shards of Frostmourne the twin blades are born!..." / "...Enter into the spiritual realm
// within and purge them of all that resist your domination!": at its end the death knight is drawn inside the blades
class conversation_icc_scenario_spirits_remain : public ConversationAI
{
public:
    using ConversationAI::ConversationAI;

    // OnRemove runs inside RemoveFromWorld (also on a logout or a map unload), so the teleport goes on the player's events
    void OnRemove() override
    {
        if (Player* player = ObjectAccessor::GetPlayer(*conversation, conversation->GetPrivateObjectOwner()))
            player->m_Events.AddEventAtOffset([player]
            {
                if (IsInTheScenarioOnStep(player, SCENARIO_STEP_THE_PURGE))
                    player->NearTeleportTo(InsideFrostmourne);
            }, 0ms);
    }
};

enum PurgeEvents
{
    EVENT_NERZHUL_FROSTBOLT = 1,
    EVENT_NERZHUL_ICY_BLAST
};

// 95941 Arthas, within the blades: the soul the death knight purges. A plain melee fight; his death ends The Purge (event
// 45607), his body stays, and the death knight is carried back to the throne (186389)
struct npc_icc_scenario_purge_arthas : public ScriptedAI
{
    using ScriptedAI::ScriptedAI;

    void JustDied(Unit* killer) override
    {
        Player* player = killer ? killer->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr;
        if (!player || !IsInTheScenarioOnStep(player, SCENARIO_STEP_THE_PURGE))
            return;

        GameEvents::Trigger(GAME_EVENT_THE_PURGE, player, me);

        player->m_Events.AddEventAtOffset([player]
        {
            if (!IsInTheScenarioOnStep(player, SCENARIO_STEP_THE_HUNGERING_COLD))
                return;

            player->CastSpell(player, SPELL_BLADES_OF_THE_FALLEN_PRINCE, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });

            // A death knight who already holds the blades (taken on an earlier run) has nothing to loot: once back on the
            // throne, Blade Credit counts them
            player->m_Events.AddEventAtOffset([player]
            {
                if (player->HasItemCount(ITEM_BLADES_OF_THE_FALLEN_PRINCE)
                    && IsInTheScenarioOnStep(player, SCENARIO_STEP_THE_HUNGERING_COLD))
                    player->CastSpell(player, SPELL_BLADE_CREDIT, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });
            }, HeldBladesCreditDelay);
        }, PurgeReturnDelay);
    }
};

// 95946 Ner'zhul, within the blades: out of reach (not selectable, takes no damage), he lashes out at whoever fights Arthas
struct npc_icc_scenario_purge_nerzhul : public ScriptedAI
{
    using ScriptedAI::ScriptedAI;

    void JustAppeared() override
    {
        me->SetReactState(REACT_PASSIVE);
        me->SetUnitFlag(UNIT_FLAG_UNINTERACTIBLE);
        me->SetControlled(true, UNIT_STATE_ROOT);
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        damage = 0;
    }

    void EnterEvadeMode(EvadeReason /*why*/) override { }

    void UpdateAI(uint32 diff) override
    {
        Creature* arthas = me->FindNearestCreature(NPC_ARTHAS, PurgeSearchRange);
        Unit* target = arthas && arthas->IsInCombat() ? arthas->GetVictim() : nullptr;
        if (!target)
        {
            if (_fighting)
            {
                _fighting = false;
                _events.Reset();
                me->CombatStop(true);
            }
            return;
        }

        if (!_fighting)
        {
            _fighting = true;
            _events.ScheduleEvent(EVENT_NERZHUL_FROSTBOLT, 4s);
            _events.ScheduleEvent(EVENT_NERZHUL_ICY_BLAST, 10s);
        }

        _events.Update(diff);
        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_NERZHUL_FROSTBOLT:
                    me->SetFacingToObject(target);
                    DoCast(target, SPELL_NERZHUL_FROSTBOLT);
                    _events.Repeat(8s);
                    break;
                case EVENT_NERZHUL_ICY_BLAST:
                    DoCast(target, SPELL_NERZHUL_ICY_BLAST);
                    _events.Repeat(15s);
                    break;
                default:
                    break;
            }
        }
    }

private:
    EventMap _events;
    bool _fighting = false;
};

// 247386 Blades of the Fallen Prince, hanging on the Frozen Throne after The Purge. Opening them plays "Looting the Blades";
// once the blades (128292, their only loot) are taken, Blade Credit counts the objective and step 2224 and plays the Lich
// King's "You have done well". The core has no hook for an item looted from a chest, and the loot release names no looter,
// so the opener is remembered. They hang there from the reforging on, but can be taken only on The Hungering Cold
struct go_icc_scenario_blades_of_the_fallen_prince : public GameObjectAI
{
    using GameObjectAI::GameObjectAI;

    void UpdateAI(uint32 /*diff*/) override
    {
        bool const takeable = IsOnStep(me->GetMap(), SCENARIO_STEP_THE_HUNGERING_COLD);
        if (takeable == !me->HasFlag(GO_FLAG_NOT_SELECTABLE))
            return;

        if (takeable)
            me->RemoveFlag(GO_FLAG_NOT_SELECTABLE);
        else
            me->SetFlag(GO_FLAG_NOT_SELECTABLE);
    }

    void OnLootStateChanged(uint32 state, Unit* unit) override
    {
        if (state == GO_ACTIVATED)
        {
            Player* player = unit ? unit->ToPlayer() : nullptr;
            if (!player || !IsInTheScenarioOnStep(player, SCENARIO_STEP_THE_HUNGERING_COLD) || _opener == player->GetGUID())
                return;

            _opener = player->GetGUID();
            player->GetSceneMgr().PlayScene(SCENE_LOOTING_THE_BLADES);
        }
        else if (state == GO_JUST_DEACTIVATED)
        {
            Player* player = ObjectAccessor::GetPlayer(*me, _opener);
            if (player && player->HasItemCount(ITEM_BLADES_OF_THE_FALLEN_PRINCE)
                && IsInTheScenarioOnStep(player, SCENARIO_STEP_THE_HUNGERING_COLD))
                player->CastSpell(player, SPELL_BLADE_CREDIT, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });
        }
    }

private:
    ObjectGuid _opener;
};

// The Lich King's seat at the top of the Frozen Throne: "Ascend to my throne and receive your charge." A death knight who
// reaches it once the blades are taken receives his blessing
struct at_icc_scenario_frozen_throne_seat : AreaTriggerAI
{
    using AreaTriggerAI::AreaTriggerAI;

    void OnUnitEnter(Unit* unit) override
    {
        Player* player = unit->ToPlayer();
        if (!player || !IsInTheScenarioOnStep(player, SCENARIO_STEP_DEATHS_MARCH) || _blessed.contains(player->GetGUID()))
            return;

        _blessed.insert(player->GetGUID());
        Conversation::CreateConversation(CONVERSATION_THE_LICH_KINGS_BLESSING, player, *player, player->GetGUID());
    }

private:
    GuidUnorderedSet _blessed;
};

// 14800010 - "Where the weak showed mercy, you did not hesitate to strike..." / "I now mark you with my sigil...": the
// blessing counts Death's March; then the Lich King gives his orders and the Acherus Waygate rises on the platform
class conversation_icc_scenario_the_lich_kings_blessing : public ConversationAI
{
public:
    using ConversationAI::ConversationAI;

    void OnRemove() override
    {
        if (Player* player = ObjectAccessor::GetPlayer(*conversation, conversation->GetPrivateObjectOwner()))
            player->m_Events.AddEventAtOffset([player]
            {
                if (!IsInTheScenarioOnStep(player, SCENARIO_STEP_DEATHS_MARCH))
                    return;

                GameEvents::Trigger(GAME_EVENT_DEATHS_MARCH, player, nullptr);
                Conversation::CreateConversation(CONVERSATION_YOUR_ORDERS, player, *player, player->GetGUID());
                player->SummonGameObject(GO_ACHERUS_WAYGATE, AcherusWaygateSpot,
                    QuaternionData::fromEulerAnglesZYX(AcherusWaygateSpot.GetOrientation(), 0.0f, 0.0f), 0s);
            }, 0ms);
    }
};

// Once the waygate has set the death knight down in Acherus, the Lich King names them to the Ebon Blade as his enforcer
// (line 1794, or 1795 for a woman; no data plays it, so a talking head of ours). Checked each second until the
// player is in the world on the Broken Isles, for as long as a loading screen may take
static void SayDeathKnightsOfAcherus(Player* player, uint8 checksLeft)
{
    player->m_Events.AddEventAtOffset([player, checksLeft]
    {
        if (!player->IsInWorld() || player->IsBeingTeleported() || player->GetMapId() != MapBrokenIsles)
        {
            if (checksLeft > 1)
                SayDeathKnightsOfAcherus(player, checksLeft - 1);
            return;
        }

        if (player->GetQuestStatus(QUEST_THE_CALL_OF_ICECROWN) != QUEST_STATUS_COMPLETE)
            return;

        Conversation::CreateConversation(player->GetNativeGender() == GENDER_FEMALE ? CONVERSATION_DEATH_KNIGHTS_OF_ACHERUS_F
            : CONVERSATION_DEATH_KNIGHTS_OF_ACHERUS, player, *player, player->GetGUID());
    }, AcherusLandingCheck);
}

// 186039 - Icecrown Waygate (the Acherus Waygate's spell): leaving the Frozen Throne by it ends the scenario. The event goes
// before the teleport (191275) takes the player off the map
class spell_icc_scenario_icecrown_waygate : public SpellScript
{
    void HandleBeforeCast()
    {
        if (Player* player = GetCaster()->ToPlayer())
        {
            if (IsInTheScenarioOnStep(player, SCENARIO_STEP_YOU_HAVE_YOUR_ORDERS))
            {
                GameEvents::Trigger(GAME_EVENT_YOU_HAVE_YOUR_ORDERS, player, nullptr);
                SayDeathKnightsOfAcherus(player, AcherusLandingChecks);
            }
        }
    }

    void Register() override
    {
        BeforeCast += SpellCastFn(spell_icc_scenario_icecrown_waygate::HandleBeforeCast);
    }
};

// The landing beside the citadel: a death knight who stands here at the start pings Mograine. An areatrigger needs the
// player in the world, so a login or a teleport under the loading screen does not start him unseen. On the first arrival
// the entrance scene plays here first, and its end pings him instead (event 45596)
struct at_icc_scenario_landing : AreaTriggerAI
{
    using AreaTriggerAI::AreaTriggerAI;

    void OnUnitEnter(Unit* unit) override
    {
        Player* player = unit->ToPlayer();
        if (!player || !BelongsInTheScenario(player) || !IsOnStep(at->GetMap(), SCENARIO_STEP_THE_CALL_OF_THE_NORTH)
            || player->GetQuestObjectiveData(QUEST_THE_CALL_OF_ICECROWN, QUEST_OBJECTIVE_INTRO_SCENE) == 0)
            return;

        player->CastSpell(nullptr, SPELL_ICECROWN_MOGRAINE_PING, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });
    }
};

// 188022 - Icecrown - Mograine Ping (aimed at Mograine by conditions)
class spell_icc_scenario_mograine_ping : public SpellScript
{
    void HandleDummy(SpellEffIndex /*effIndex*/) const
    {
        if (Creature* mograine = GetHitCreature())
            mograine->AI()->SetGUID(GetCaster()->GetGUID(), 0);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_icc_scenario_mograine_ping::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

void AddSC_instance_icecrown_citadel_scenario()
{
    new instance_icecrown_citadel_scenario();
    RegisterCreatureAI(npc_icc_scenario_darion_mograine);
    RegisterCreatureAI(npc_icc_scenario_fragment_soul);
    RegisterCreatureAI(npc_icc_scenario_stoneskin_gatekeeper);
    RegisterCreatureAI(npc_icc_scenario_spire_trash);
    RegisterAreaTriggerAI(at_icc_scenario_scourge_transporter);
    RegisterAreaTriggerAI(at_icc_scenario_door_to_deathbringers_rise);
    RegisterAreaTriggerAI(at_icc_scenario_landing);
    RegisterAreaTriggerAI(at_icc_scenario_gargoyle_gate);
    RegisterAreaTriggerAI(at_icc_scenario_spire_teleporter);
    new event_icc_scenario_fragments_forged();
    RegisterConversationAI(conversation_icc_scenario_spirits_remain);
    RegisterCreatureAI(npc_icc_scenario_purge_arthas);
    RegisterCreatureAI(npc_icc_scenario_purge_nerzhul);
    RegisterGameObjectAI(go_icc_scenario_blades_of_the_fallen_prince);
    RegisterAreaTriggerAI(at_icc_scenario_frozen_throne_seat);
    RegisterConversationAI(conversation_icc_scenario_the_lich_kings_blessing);
    RegisterSpellScript(spell_icc_scenario_icecrown_waygate);
    RegisterSpellScript(spell_icc_scenario_mograine_ping);
}
