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
#include "dragon_soul.h"
#include "Containers.h"
#include "GossipDef.h"
#include "InstanceScript.h"
#include "Map.h"
#include "MotionMaster.h"
#include "MoveSplineInit.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "SpellInfo.h"
#include "SpellScript.h"
#include "TemporarySummon.h"

enum BlackhornTexts
{
    // Warmaster Blackhorn
    SAY_AGGRO               = 0,
    SAY_DEATH               = 1,
    SAY_PHASE_TWO           = 2,
    SAY_BERSERK             = 3,
    SAY_INTRO               = 4,
    SAY_KILL                = 5,
    SAY_SHOCKWAVE           = 6,
    EMOTE_SIPHON_VITALITY   = 7,

    // Goriona
    EMOTE_BROADSIDE         = 0,

    // Sky Captain Swayze
    SAY_SWAYZE_INTRO        = 0,
    SAY_SWAYZE_BATTLE       = 1,
    SAY_SWAYZE_PHASE_TWO    = 2,
    SAY_SWAYZE_SAPPER       = 3,
    SAY_SWAYZE_LOW_HEALTH   = 4,
    SAY_SWAYZE_SHIP_DOWN    = 5
};

enum BlackhornSpells
{
    // Warmaster Blackhorn
    SPELL_BERSERK                   = 26662,
    SPELL_VENGEANCE                 = 108045,
    SPELL_DEVASTATE                 = 108042,
    SPELL_DISRUPTING_ROAR           = 108044,
    SPELL_SHOCKWAVE_AOE             = 110137,
    SPELL_SHOCKWAVE                 = 108046,
    SPELL_SIPHON_VITALITY           = 110312,

    // Goriona
    SPELL_TWILIGHT_ONSLAUGHT_MARKER = 107927,
    SPELL_TWILIGHT_ONSLAUGHT        = 107588,
    SPELL_TWILIGHT_ONSLAUGHT_SHIP   = 107589,
    SPELL_BROADSIDE_AOE             = 110153,
    SPELL_BROADSIDE_SHIP            = 110157,
    SPELL_TWILIGHT_BREATH           = 110212,
    SPELL_CONSUMING_SHROUD          = 110214,
    SPELL_CONSUMING_SHROUD_DMG      = 110215,
    SPELL_TWILIGHT_MISSILE          = 108050,

    // Twilight Assault Drake
    SPELL_TWILIGHT_BARRAGE          = 107286,
    SPELL_TWILIGHT_BARRAGE_SHIP     = 107501,

    // Twilight Elite Dreadblade / Slayer
    SPELL_BLADE_RUSH                = 107594,
    SPELL_BRUTAL_STRIKE             = 107567,
    SPELL_DEGENERATION              = 107558,

    // Twilight Sapper
    SPELL_DETONATE                  = 107518,
    SPELL_SMOKE_BOMB                = 107752,

    // The Skyfire
    SPELL_MASSIVE_EXPLOSION         = 108132,
    SPELL_ARTILLERY_BARRAGE         = 108040,
    SPELL_HARPOON                   = 108038
};

enum BlackhornCreatures
{
    NPC_ONSLAUGHT_TARGET            = 57238,
    NPC_SKYFIRE_HARPOON_GUN         = 56681,
    NPC_SKYFIRE_CANNON              = 57260
};

enum BlackhornEvents
{
    // Warmaster Blackhorn
    EVENT_SUMMON_DRAKE = 1,
    EVENT_HARPOON,
    EVENT_SUMMON_INFILTRATOR,
    EVENT_CHECK_PLAYERS,
    EVENT_PHASE_TWO_1,
    EVENT_PHASE_TWO_2,
    EVENT_PHASE_TWO_3,
    EVENT_PHASE_TWO_4,
    EVENT_BERSERK,
    EVENT_DISRUPTING_ROAR,
    EVENT_SHOCKWAVE,
    EVENT_SHOCKWAVE_END,
    EVENT_DEVASTATE,
    EVENT_SIPHON_VITALITY,
    EVENT_SHIP_EXPLOSION,
    EVENT_END_BATTLE,

    // Goriona
    EVENT_TWILIGHT_ONSLAUGHT,
    EVENT_BROADSIDE,
    EVENT_GORIONA_ATTACK,
    EVENT_TWILIGHT_BREATH,
    EVENT_TWILIGHT_FLAMES,
    EVENT_CONSUMING_SHROUD,

    // Adds
    EVENT_SUMMON_ELITE,
    EVENT_TWILIGHT_BARRAGE,
    EVENT_BLADE_RUSH,
    EVENT_ELITE_ATTACK,
    EVENT_DEGENERATION,
    EVENT_BRUTAL_STRIKE,
    EVENT_HARPOON_END,
    EVENT_SUMMON_SAPPER,
    EVENT_DESPAWN_INFILTRATOR,
    EVENT_SMOKE_BOMB,
    EVENT_SAPPER_MOVE,
    EVENT_SAPPER_CHECK,
    EVENT_SAPPER_KILL,

    // Sky Captain Swayze
    EVENT_INTRO_1,
    EVENT_INTRO_2,
    EVENT_INTRO_3,
    EVENT_INTRO_4
};

enum BlackhornActions
{
    ACTION_START_BATTLE     = 10,
    ACTION_RESET_ENCOUNTER  = 11,
    ACTION_GORIONA_MOVE     = 12,
    ACTION_GORIONA_PHASE_2  = 13,
    ACTION_HARPOON          = 14,
    ACTION_HARPOON_END      = 15,
    ACTION_SAPPER           = 16,
    ACTION_SHIP_LOW_HEALTH  = 17,
    ACTION_SHIP_DESTROYED   = 18,
    ACTION_DECK_DAMAGED     = 19,
    ACTION_BLACKHORN_DIED   = 20
};

enum BlackhornMisc
{
    DATA_WAVE               = 1,
    DATA_DRAKE_READY        = 2,
    DATA_DECK_DEFENDER      = 3,

    WORLD_STATE_DECK_DAMAGED = 6205,    // criteria 18444 (Deck Defender) is only eligible while this is 0

    POINT_GORIONA_LAND      = 1,
    POINT_SAPPER_ENGINE     = 2,

    GOSSIP_START_BLACKHORN  = GOSSIP_ACTION_INFO_DEF + 1,
    GOSSIP_TO_THE_SKYFIRE   = GOSSIP_ACTION_INFO_DEF + 2,
    GOSSIP_START_SPINE      = GOSSIP_ACTION_INFO_DEF + 3,
    GOSSIP_TO_THE_MAELSTROM = GOSSIP_ACTION_INFO_DEF + 4
};

Position const BlackhornAddsPos[2] =
{
    { 13460.484375f, -12140.264648f, 150.94f, 3.12f },
    { 13461.267578f, -12125.923828f, 150.91f, 3.12f }
};

Position const GorionaPos[8] =
{
    { 13535.674805f, -12078.470703f, 173.678528f, 3.44f },  // summon
    { 13462.571289f, -12099.389648f, 170.569244f, 3.74f },  // 1 - 5 circle around the ship
    { 13404.500977f, -12078.250000f, 171.446808f, 2.79f },
    { 13384.118164f, -12086.089844f, 203.179932f, 3.81f },
    { 13356.727539f, -12137.280273f, 190.198181f, 5.80f },
    { 13404.380859f, -12137.167969f, 220.006042f, 0.01f },
    { 13417.297852f, -12131.917969f, 158.682953f, 0.01f },  // phase two hover
    { 13418.731445f, -12132.061523f, 151.18f,     0.01f }   // heroic landing
};

Position const BlackhornPos = { 13465.208008f, -12134.354492f, 151.18f, 3.07f };

Position const SapperPos[2] =
{
    { 13418.580078f, -12132.129883f, 151.18f, 6.23f },      // drop point
    { 13475.221680f, -12134.425781f, 150.81f, 6.21f }       // engine room
};

Position const AssaultDrakePos[2][10] =
{
    {
        { 13577.010742f, -12103.028320f, 190.578171f, 3.121954f },
        { 13494.199219f, -12099.243164f, 176.920135f, 3.094465f },
        { 13454.507813f, -12121.130859f, 178.000046f, 4.449275f },
        { 13445.428711f, -12160.473633f, 175.161163f, 4.622059f },
        { 13447.944336f, -12200.644531f, 165.377121f, 4.732017f },
        { 13443.133789f, -12226.258789f, 158.177963f, 3.781684f },
        { 13426.954102f, -12226.230469f, 163.336884f, 3.004140f },
        { 13424.333008f, -12218.577148f, 161.056274f, 1.574715f },  // wave 1
        { 13434.357422f, -12218.577148f, 161.056274f, 1.574715f },  // wave 2
        { 13444.357422f, -12218.577148f, 161.056274f, 1.574715f }   // wave 3
    },
    {
        { 13575.193359f, -12163.241211f, 184.960953f, 3.200490f },
        { 13542.266602f, -12165.166016f, 178.630081f, 3.196563f },
        { 13466.172852f, -12163.715820f, 178.813126f, 2.760667f },
        { 13457.486328f, -12137.351563f, 176.079620f, 1.617912f },
        { 13456.574219f, -12098.388672f, 173.212738f, 1.574715f },
        { 13455.607422f, -12063.203125f, 167.212631f, 1.688598f },
        { 13440.848633f, -12038.719727f, 160.979233f, 2.799937f },
        { 13429.656250f, -12051.176758f, 171.688934f, 4.700602f },  // wave 1
        { 13439.656250f, -12051.176758f, 171.688934f, 4.700602f },  // wave 2
        { 13449.656250f, -12051.176758f, 171.688934f, 4.700602f }   // wave 3
    }
};

Position const HarpoonPos[2] =
{
    { 13430.200195f, -12159.500000f, 157.082993f, 1.574715f },
    { 13432.299805f, -12105.599609f, 157.080994f, 4.700602f }
};

Position const InfiltratorPos[12] =
{
    { 13541.888672f, -12186.561523f, 203.783569f, 3.007129f },  // summon
    { 13532.317383f, -12185.048828f, 201.008087f, 2.979640f },
    { 13498.613281f, -12179.343750f, 192.365067f, 2.999275f },
    { 13466.781250f, -12173.522461f, 185.990555f, 2.857904f },
    { 13442.281250f, -12162.753906f, 180.560501f, 2.559452f },
    { 13421.481445f, -12148.215820f, 184.845322f, 2.374884f },
    { 13421.510742f, -12138.209961f, 185.604309f, 1.507018f },
    { 13421.115234f, -12129.624023f, 183.585434f, 1.487383f },
    { 13422.138672f, -12114.662109f, 181.685379f, 1.526653f },
    { 13428.985352f, -12071.628906f, 173.242645f, 1.106465f },
    { 13440.401367f, -12053.503906f, 169.434265f, 0.870846f },
    { 13460.568359f, -12036.537109f, 164.934387f, 0.474219f }
};

// points on the deck the Twilight Barrage can be aimed at
Position const BarragePos[25] =
{
    { 13454.019531f, -12145.916016f, 150.848190f, 0.0f },
    { 13450.817383f, -12145.891602f, 150.835846f, 0.0f },
    { 13438.057617f, -12144.996094f, 150.792618f, 0.0f },
    { 13427.594727f, -12144.453125f, 150.826096f, 0.0f },
    { 13421.816406f, -12139.198242f, 150.869705f, 0.0f },
    { 13421.554688f, -12133.157227f, 150.904327f, 0.0f },
    { 13425.701172f, -12121.360352f, 150.849319f, 0.0f },
    { 13432.725586f, -12117.585938f, 150.783554f, 0.0f },
    { 13444.881836f, -12116.272461f, 150.797028f, 0.0f },
    { 13453.388672f, -12117.736328f, 150.838058f, 0.0f },
    { 13458.963867f, -12125.794922f, 150.895737f, 0.0f },
    { 13459.808594f, -12135.036133f, 151.005478f, 0.0f },
    { 13453.108398f, -12139.578125f, 150.848068f, 0.0f },
    { 13449.031250f, -12138.920898f, 150.837769f, 0.0f },
    { 13439.470703f, -12138.541016f, 150.819260f, 0.0f },
    { 13437.735352f, -12138.223633f, 150.819504f, 0.0f },
    { 13437.649414f, -12130.649414f, 150.835358f, 0.0f },
    { 13437.736328f, -12125.137695f, 150.806595f, 0.0f },
    { 13437.736328f, -12125.137695f, 150.806595f, 0.0f },
    { 13442.063477f, -12120.550781f, 150.796692f, 0.0f },
    { 13446.126953f, -12120.872070f, 150.814728f, 0.0f },
    { 13451.086914f, -12122.584961f, 150.834702f, 0.0f },
    { 13444.467773f, -12131.013672f, 150.839783f, 0.0f },
    { 13444.047852f, -12136.783203f, 150.836441f, 0.0f },
    { 13444.695313f, -12140.809570f, 150.828217f, 0.0f }
};

namespace
{
// flies the creature through the given points, starting from where it is now
void LaunchFlightPath(Creature* creature, Position const* points, std::size_t count, uint32 pointId = 0)
{
    Movement::PointsArray path;
    path.reserve(count + 1);
    path.emplace_back(creature->GetPositionX(), creature->GetPositionY(), creature->GetPositionZ());
    for (std::size_t i = 0; i < count; ++i)
        path.emplace_back(points[i].GetPositionX(), points[i].GetPositionY(), points[i].GetPositionZ());

    creature->GetMotionMaster()->LaunchMoveSpline([path](Movement::MoveSplineInit& init)
    {
        init.MovebyPath(path);
        init.SetFly();
    }, pointId, MOTION_PRIORITY_NORMAL, POINT_MOTION_TYPE);
}

void SetFlying(Creature* creature, bool apply)
{
    creature->SetCanFly(apply);
    creature->SetDisableGravity(apply);
}

void ForEachCreatureOnShip(WorldObject* source, uint32 entry, std::function<void(Creature*)> const& action)
{
    std::list<Creature*> creatures;
    source->GetCreatureListWithEntryInGrid(creatures, entry, 250.0f);
    for (Creature* creature : creatures)
        action(creature);
}

void StopCannons(WorldObject* source)
{
    ForEachCreatureOnShip(source, NPC_SKYFIRE_CANNON, [](Creature* cannon)
    {
        cannon->InterruptNonMeleeSpells(false);
        if (cannon->IsAIEnabled())
            cannon->AI()->EnterEvadeMode();
    });
}
}

// 56427 - Warmaster Blackhorn
struct boss_warmaster_blackhorn : public BossAI
{
    boss_warmaster_blackhorn(Creature* creature) : BossAI(creature, BOSS_WARMASTER_BLACKHORN), _deadDrakes(0), _wave(0),
        _phaseTwo(false), _deckDefender(true), _ended(false) { }

    void Reset() override
    {
        _Reset();
        me->SetReactState(REACT_PASSIVE);
        me->SetVisible(false);
        me->SetUninteractible(true);
        _deadDrakes = 0;
        _wave = 0;
        _phaseTwo = false;
        _deckDefender = true;
        _ended = false;
    }

    void IsSummonedBy(WorldObject* summoner) override
    {
        _swayzeGUID = summoner->GetGUID();

        // the whole encounter is owned by Blackhorn so a wipe cleans everything up
        if (Creature* goriona = me->SummonCreature(NPC_GORIONA, GorionaPos[0]))
            _gorionaGUID = goriona->GetGUID();
        if (Creature* ship = me->SummonCreature(NPC_SKYFIRE, DSSkyfirePos))
        {
            _shipGUID = ship->GetGUID();
            ship->SetMaxHealth(RAID_MODE<uint32>(4000000, 10000000, 6000000, 15000000));
            ship->SetFullHealth();
        }
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        // the encounter is started by Sky Captain Swayze, see ACTION_START_BATTLE
    }

    void JustSummoned(Creature* summon) override
    {
        summons.Summon(summon);
        if (me->IsEngaged() && summon->GetEntry() != NPC_SKYFIRE)
            DoZoneInCombat(summon);
    }

    void SummonedCreatureDies(Creature* summon, Unit* /*killer*/) override
    {
        if (summon->GetEntry() != NPC_TWILIGHT_ASSAULT_DRAKE_1 && summon->GetEntry() != NPC_TWILIGHT_ASSAULT_DRAKE_2)
            return;

        // all three waves of drakes are down: Blackhorn joins the fight
        if (++_deadDrakes < 6 || _phaseTwo)
            return;

        _phaseTwo = true;
        events.CancelEvent(EVENT_HARPOON);
        events.CancelEvent(EVENT_SUMMON_DRAKE);
        events.CancelEvent(EVENT_SUMMON_INFILTRATOR);
        ForEachCreatureOnShip(me, NPC_SKYFIRE_HARPOON_GUN, [](Creature* gun)
        {
            if (gun->IsAIEnabled())
                gun->AI()->DoAction(ACTION_RESET_ENCOUNTER);
        });

        DoCastSelf(SPELL_VENGEANCE, true);
        events.ScheduleEvent(EVENT_PHASE_TWO_1, 5s);
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_START_BATTLE:
                Talk(SAY_AGGRO);
                instance->SetBossState(BOSS_WARMASTER_BLACKHORN, IN_PROGRESS);
                instance->DoUpdateWorldState(WORLD_STATE_DECK_DAMAGED, 0);
                DoZoneInCombat();
                if (Creature* goriona = ObjectAccessor::GetCreature(*me, _gorionaGUID))
                {
                    DoZoneInCombat(goriona);
                    goriona->AI()->DoAction(ACTION_GORIONA_MOVE);
                }
                if (Creature* ship = ObjectAccessor::GetCreature(*me, _shipGUID))
                    instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, ship);

                events.ScheduleEvent(EVENT_SUMMON_DRAKE, 10s);
                events.ScheduleEvent(EVENT_HARPOON, 40s);
                events.ScheduleEvent(EVENT_SUMMON_INFILTRATOR, 58s);
                events.ScheduleEvent(EVENT_CHECK_PLAYERS, 5s);
                break;
            case ACTION_DECK_DAMAGED:
                if (_deckDefender)
                    instance->DoUpdateWorldState(WORLD_STATE_DECK_DAMAGED, 1);
                _deckDefender = false;
                break;
            case ACTION_SAPPER:
                if (Creature* swayze = ObjectAccessor::GetCreature(*me, _swayzeGUID))
                    swayze->AI()->DoAction(ACTION_SAPPER);
                break;
            case ACTION_SHIP_LOW_HEALTH:
                if (Creature* swayze = ObjectAccessor::GetCreature(*me, _swayzeGUID))
                    swayze->AI()->Talk(SAY_SWAYZE_LOW_HEALTH);
                break;
            case ACTION_SHIP_DESTROYED:
                if (_ended)
                    break;
                events.Reset();
                if (Creature* swayze = ObjectAccessor::GetCreature(*me, _swayzeGUID))
                    swayze->AI()->Talk(SAY_SWAYZE_SHIP_DOWN);
                events.ScheduleEvent(EVENT_SHIP_EXPLOSION, 5s);
                break;
            default:
                break;
        }
    }

    uint32 GetData(uint32 type) const override
    {
        if (type == DATA_DECK_DEFENDER)
            return _deckDefender ? 1 : 0;
        return 0;
    }

    void EnterEvadeMode(EvadeReason /*why*/) override
    {
        EndBattle();
    }

    void KilledUnit(Unit* victim) override
    {
        if (victim->IsPlayer())
            Talk(SAY_KILL);
    }

    void JustDied(Unit* /*killer*/) override
    {
        _ended = true;
        Talk(SAY_DEATH);
        if (Creature* ship = ObjectAccessor::GetCreature(*me, _shipGUID))
            instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, ship);
        CleanupDeck();
        _JustDied();

        if (Creature* swayze = ObjectAccessor::GetCreature(*me, _swayzeGUID))
            swayze->AI()->DoAction(ACTION_BLACKHORN_DIED);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_SUMMON_DRAKE:
                    if (_wave < 3)
                    {
                        ++_wave;
                        for (uint32 entry : { NPC_TWILIGHT_ASSAULT_DRAKE_1, NPC_TWILIGHT_ASSAULT_DRAKE_2 })
                        {
                            uint8 side = entry == NPC_TWILIGHT_ASSAULT_DRAKE_2 ? 1 : 0;
                            if (Creature* drake = me->SummonCreature(entry, AssaultDrakePos[side][0], TEMPSUMMON_CORPSE_TIMED_DESPAWN, 2s))
                                drake->AI()->SetData(DATA_WAVE, _wave);
                        }
                        events.Repeat(1min);
                    }
                    break;
                case EVENT_HARPOON:
                    ForEachCreatureOnShip(me, NPC_SKYFIRE_HARPOON_GUN, [](Creature* gun)
                    {
                        if (gun->IsAIEnabled())
                            gun->AI()->DoAction(ACTION_HARPOON);
                    });
                    events.Repeat(35s);
                    break;
                case EVENT_SUMMON_INFILTRATOR:
                    me->SummonCreature(NPC_TWILIGHT_INFILTRATOR, InfiltratorPos[0]);
                    events.Repeat(40s);
                    break;
                case EVENT_CHECK_PLAYERS:
                    if (!HasPlayersOnShip())
                    {
                        EndBattle();
                        return;
                    }
                    events.Repeat(5s);
                    break;
                case EVENT_PHASE_TWO_1:
                    if (Creature* swayze = ObjectAccessor::GetCreature(*me, _swayzeGUID))
                        swayze->AI()->Talk(SAY_SWAYZE_PHASE_TWO);
                    events.ScheduleEvent(EVENT_PHASE_TWO_2, 3s);
                    break;
                case EVENT_PHASE_TWO_2:
                    if (Creature* goriona = ObjectAccessor::GetCreature(*me, _gorionaGUID))
                        ForEachCreatureOnShip(me, NPC_SKYFIRE_CANNON, [goriona](Creature* cannon)
                        {
                            cannon->SetFacingToObject(goriona);
                            cannon->CastSpell(goriona, SPELL_ARTILLERY_BARRAGE);
                        });
                    events.ScheduleEvent(EVENT_PHASE_TWO_3, 5s);
                    break;
                case EVENT_PHASE_TWO_3:
                    Talk(SAY_PHASE_TWO);
                    if (Creature* goriona = ObjectAccessor::GetCreature(*me, _gorionaGUID))
                        goriona->AI()->DoAction(ACTION_GORIONA_PHASE_2);
                    events.ScheduleEvent(EVENT_PHASE_TWO_4, 3s);
                    break;
                case EVENT_PHASE_TWO_4:
                    me->SetVisible(true);
                    me->SetUninteractible(false);
                    me->SetReactState(REACT_AGGRESSIVE);
                    StopCannons(me);
                    events.ScheduleEvent(EVENT_BERSERK, 4min);
                    events.ScheduleEvent(EVENT_DISRUPTING_ROAR, 10s);
                    events.ScheduleEvent(EVENT_SHOCKWAVE, 13s, 16s);
                    events.ScheduleEvent(EVENT_DEVASTATE, 6s, 8500ms);
                    if (IsHeroic())
                        events.ScheduleEvent(EVENT_SIPHON_VITALITY, 5s);
                    break;
                case EVENT_BERSERK:
                    Talk(SAY_BERSERK);
                    DoCastSelf(SPELL_BERSERK, true);
                    break;
                case EVENT_DISRUPTING_ROAR:
                    DoCastAOE(SPELL_DISRUPTING_ROAR);
                    events.Repeat(18500ms, 23s);
                    break;
                case EVENT_SHOCKWAVE:
                    Talk(SAY_SHOCKWAVE);
                    me->SetReactState(REACT_PASSIVE);
                    me->AttackStop();
                    DoCastAOE(SPELL_SHOCKWAVE_AOE);
                    events.ScheduleEvent(EVENT_SHOCKWAVE_END, 3s);
                    events.Repeat(23s);
                    break;
                case EVENT_SHOCKWAVE_END:
                    me->SetReactState(REACT_AGGRESSIVE);
                    break;
                case EVENT_DEVASTATE:
                    DoCastVictim(SPELL_DEVASTATE);
                    events.Repeat(8500ms);
                    break;
                case EVENT_SIPHON_VITALITY:
                    if (me->HealthBelowPct(60))
                        if (Creature* goriona = ObjectAccessor::GetCreature(*me, _gorionaGUID))
                            if (goriona->IsAlive() && goriona->GetHealthPct() >= 30.0f)
                            {
                                Talk(EMOTE_SIPHON_VITALITY);
                                DoCast(goriona, SPELL_SIPHON_VITALITY);
                            }
                    events.Repeat(10s);
                    break;
                case EVENT_SHIP_EXPLOSION:
                    if (Creature* explosion = me->SummonCreature(NPC_MASSIVE_EXPLOSION, DSSkyfirePos, TEMPSUMMON_TIMED_DESPAWN, 5s))
                        explosion->CastSpell(explosion, SPELL_MASSIVE_EXPLOSION);
                    events.ScheduleEvent(EVENT_END_BATTLE, 2s);
                    break;
                case EVENT_END_BATTLE:
                    EndBattle();
                    return;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    bool HasPlayersOnShip() const
    {
        for (MapReference const& ref : me->GetMap()->GetPlayers())
            if (Player* player = ref.GetSource())
                if (player->IsAlive() && !player->IsGameMaster() && me->IsWithinDist2d(player, 200.0f))
                    return true;
        return false;
    }

    void CleanupDeck()
    {
        ForEachCreatureOnShip(me, NPC_TWILIGHT_FLAMES, [](Creature* flames) { flames->DespawnOrUnsummon(); });
        ForEachCreatureOnShip(me, NPC_SKYFIRE_HARPOON_GUN, [](Creature* gun)
        {
            if (gun->IsAIEnabled())
                gun->AI()->DoAction(ACTION_RESET_ENCOUNTER);
        });
        StopCannons(me);
    }

    // wipe or ship destroyed: everything is removed and Swayze offers the encounter again
    void EndBattle()
    {
        if (_ended)
            return;

        _ended = true;
        events.Reset();
        if (Creature* ship = ObjectAccessor::GetCreature(*me, _shipGUID))
            instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, ship);
        CleanupDeck();
        summons.DespawnAll();
        instance->SetBossState(BOSS_WARMASTER_BLACKHORN, FAIL);

        if (Creature* swayze = ObjectAccessor::GetCreature(*me, _swayzeGUID))
            swayze->AI()->DoAction(ACTION_RESET_ENCOUNTER);

        me->DespawnOrUnsummon();
    }

    ObjectGuid _swayzeGUID;
    ObjectGuid _gorionaGUID;
    ObjectGuid _shipGUID;
    uint8 _deadDrakes;
    uint8 _wave;
    bool _phaseTwo;
    bool _deckDefender;
    bool _ended;
};

// 56781 - Goriona
struct npc_warmaster_blackhorn_goriona : public ScriptedAI
{
    npc_warmaster_blackhorn_goriona(Creature* creature) : ScriptedAI(creature), _phase(0) { }

    void Reset() override
    {
        _events.Reset();
        _phase = 0;
        me->SetReactState(REACT_PASSIVE);
        SetFlying(me, true);
        me->SetUninteractible(true);
        me->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
    }

    void EnterEvadeMode(EvadeReason /*why*/) override
    {
        // Blackhorn decides when the encounter is over
    }

    void DoAction(int32 action) override
    {
        if (action == ACTION_GORIONA_MOVE)
        {
            me->SetSpeedRate(MOVE_RUN, 2.0f);
            me->SetSpeedRate(MOVE_FLIGHT, 2.0f);
            LaunchFlightPath(me, &GorionaPos[1], 5);
            me->SetUninteractible(false);
            me->RemoveUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
            _events.ScheduleEvent(EVENT_TWILIGHT_ONSLAUGHT, 46s);
            if (IsHeroic())
                _events.ScheduleEvent(EVENT_BROADSIDE, 57s);
        }
        else if (action == ACTION_GORIONA_PHASE_2)
        {
            _phase = 1;
            me->InterruptNonMeleeSpells(false);
            _events.CancelEvent(EVENT_TWILIGHT_ONSLAUGHT);
            _events.CancelEvent(EVENT_BROADSIDE);
            LaunchFlightPath(me, &GorionaPos[6], 1);
            _events.ScheduleEvent(EVENT_TWILIGHT_FLAMES, 15s);
            if (IsHeroic())
                _events.ScheduleEvent(EVENT_CONSUMING_SHROUD, 45s);
        }
    }

    void MovementInform(uint32 type, uint32 pointId) override
    {
        if (type != POINT_MOTION_TYPE || pointId != POINT_GORIONA_LAND)
            return;

        SetFlying(me, false);
        _events.ScheduleEvent(EVENT_GORIONA_ATTACK, 1s);
        _events.ScheduleEvent(EVENT_TWILIGHT_BREATH, 10s, 20s);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _events.Update(diff);

        // heroic: at 90% Goriona lands on the deck and fights in melee
        if (_phase == 1 && IsHeroic() && me->HealthBelowPct(90))
        {
            _phase = 2;
            me->GetMotionMaster()->MovePoint(POINT_GORIONA_LAND, GorionaPos[7], false);
            return;
        }

        // at 20% she flees
        if (_phase != 3 && me->HealthBelowPct(20))
        {
            _phase = 3;
            _events.Reset();
            me->InterruptNonMeleeSpells(false);
            me->SetReactState(REACT_PASSIVE);
            me->AttackStop();
            me->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
            me->RemoveAllAuras();
            SetFlying(me, true);
            LaunchFlightPath(me, &GorionaPos[4], 1);
            me->DespawnOrUnsummon(4s);
            return;
        }

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_TWILIGHT_ONSLAUGHT:
                {
                    std::list<Creature*> targets;
                    me->GetCreatureListWithEntryInGrid(targets, NPC_ONSLAUGHT_TARGET, 300.0f);
                    if (!targets.empty())
                    {
                        Creature* target = Trinity::Containers::SelectRandomContainerElement(targets);
                        target->CastSpell(target, SPELL_TWILIGHT_ONSLAUGHT_MARKER, true);
                        DoCast(target, SPELL_TWILIGHT_ONSLAUGHT);
                    }
                    _events.Repeat(35s);
                    break;
                }
                case EVENT_BROADSIDE:
                    Talk(EMOTE_BROADSIDE);
                    DoCastAOE(SPELL_BROADSIDE_AOE);
                    _events.Repeat(90s);
                    break;
                case EVENT_GORIONA_ATTACK:
                    me->SetReactState(REACT_AGGRESSIVE);
                    break;
                case EVENT_TWILIGHT_BREATH:
                    DoCastVictim(SPELL_TWILIGHT_BREATH);
                    _events.Repeat(20500ms);
                    break;
                case EVENT_TWILIGHT_FLAMES:
                {
                    // aimed at players who are away from Blackhorn
                    Creature* blackhorn = me->GetInstanceScript() ? me->GetInstanceScript()->GetCreature(BOSS_WARMASTER_BLACKHORN) : nullptr;
                    Unit* target = SelectTarget(SelectTargetMethod::Random, 0, [blackhorn](Unit* unit)
                    {
                        return unit->IsPlayer() && (!blackhorn || !unit->IsWithinDist(blackhorn, 14.0f));
                    });
                    if (!target)
                        target = SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true);
                    if (target)
                        DoCast(target, SPELL_TWILIGHT_MISSILE, true);
                    _events.Repeat(9s);
                    break;
                }
                case EVENT_CONSUMING_SHROUD:
                    DoCastAOE(SPELL_CONSUMING_SHROUD);
                    _events.Repeat(30s);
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
    uint8 _phase;
};

// 56855, 56587 - Twilight Assault Drake
struct npc_warmaster_blackhorn_twilight_assault_drake : public ScriptedAI
{
    npc_warmaster_blackhorn_twilight_assault_drake(Creature* creature) : ScriptedAI(creature),
        _side(creature->GetEntry() == NPC_TWILIGHT_ASSAULT_DRAKE_2 ? 1 : 0), _wave(1), _ready(false) { }

    void Reset() override
    {
        me->SetReactState(REACT_PASSIVE);
        SetFlying(me, true);
    }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        _events.ScheduleEvent(EVENT_SUMMON_ELITE, 9s);
        _events.ScheduleEvent(EVENT_TWILIGHT_BARRAGE, 23s, 28s);
    }

    void EnterEvadeMode(EvadeReason /*why*/) override { }

    Position const& HoverPos() const
    {
        return AssaultDrakePos[_side][6 + std::min<uint8>(std::max<uint8>(_wave, 1), 3)];
    }

    void SetData(uint32 type, uint32 data) override
    {
        if (type != DATA_WAVE)
            return;

        _wave = uint8(data);
        me->SetSpeedRate(MOVE_RUN, 2.0f);
        me->SetSpeedRate(MOVE_FLIGHT, 2.0f);

        Position path[7];
        for (uint8 i = 0; i < 6; ++i)
            path[i] = AssaultDrakePos[_side][i + 1];
        path[6] = HoverPos();
        LaunchFlightPath(me, path, 7);
    }

    uint32 GetData(uint32 type) const override
    {
        if (type == DATA_DRAKE_READY)
            return _ready ? 1 : 0;
        return 0;
    }

    void SpellHit(WorldObject* /*caster*/, SpellInfo const* spellInfo) override
    {
        if (spellInfo->Id != SPELL_HARPOON)
            return;

        // pulled next to the deck where the raid can reach it
        me->InterruptNonMeleeSpells(false);
        LaunchFlightPath(me, &HarpoonPos[_side], 1);
    }

    void DoAction(int32 action) override
    {
        if (action != ACTION_HARPOON_END)
            return;

        me->InterruptNonMeleeSpells(false);
        me->RemoveAurasDueToSpell(SPELL_HARPOON);
        Position const& hover = HoverPos();
        LaunchFlightPath(me, &hover, 1);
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
                case EVENT_SUMMON_ELITE:
                    if (InstanceScript* instance = me->GetInstanceScript())
                        if (Creature* blackhorn = instance->GetCreature(BOSS_WARMASTER_BLACKHORN))
                            blackhorn->SummonCreature(_side == 1 ? NPC_TWILIGHT_ELITE_DREADBLADE : NPC_TWILIGHT_ELITE_SLAYER, BlackhornAddsPos[_side],
                                TEMPSUMMON_CORPSE_TIMED_DESPAWN, 1min);
                    break;
                case EVENT_TWILIGHT_BARRAGE:
                    _ready = true;
                    if (!me->isMoving() && !me->HasAura(SPELL_HARPOON))
                        me->CastSpell(BarragePos[urand(0, std::size(BarragePos) - 1)], SPELL_TWILIGHT_BARRAGE, false);
                    _events.Repeat(10s, 15s);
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
    uint8 _side;
    uint8 _wave;
    bool _ready;
};

// 56854 - Twilight Elite Dreadblade, 56848 - Twilight Elite Slayer
struct npc_warmaster_blackhorn_twilight_elite_dreadblade_slayer : public ScriptedAI
{
    npc_warmaster_blackhorn_twilight_elite_dreadblade_slayer(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        me->SetReactState(REACT_PASSIVE);
    }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        _events.ScheduleEvent(EVENT_ELITE_ATTACK, 1500ms);
        _events.ScheduleEvent(me->GetEntry() == NPC_TWILIGHT_ELITE_DREADBLADE ? EVENT_DEGENERATION : EVENT_BRUTAL_STRIKE, 8500ms, 9500ms);
        _events.ScheduleEvent(EVENT_BLADE_RUSH, 20s);
    }

    // Blade Rush only hits what stands on the line the elite charges along
    bool IsBladeRushAffected(WorldObject const* target) const
    {
        float dist = target->GetExactDist2d(_rushStart);
        if (dist * dist >= _rushStart.GetExactDist2dSq(_rushEnd))
            return false;

        float size = target->GetCombatReach() / 2.0f;
        float angle = _rushStart.GetAbsoluteAngle(_rushEnd);
        return size * size >= target->GetExactDist2dSq(_rushStart.GetPositionX() + std::cos(angle) * dist,
            _rushStart.GetPositionY() + std::sin(angle) * dist);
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
                case EVENT_ELITE_ATTACK:
                    me->SetReactState(REACT_AGGRESSIVE);
                    break;
                case EVENT_BLADE_RUSH:
                    if (Unit* target = SelectTarget(SelectTargetMethod::MaxDistance, 0, 30.0f, true))
                    {
                        _rushStart = me->GetPosition();
                        _rushEnd = target->GetPosition();
                        me->CastSpell(_rushEnd, SPELL_BLADE_RUSH, false);
                    }
                    _events.Repeat(20s);
                    break;
                case EVENT_DEGENERATION:
                case EVENT_BRUTAL_STRIKE:
                {
                    uint32 spellId = eventId == EVENT_DEGENERATION ? SPELL_DEGENERATION : SPELL_BRUTAL_STRIKE;
                    if (Unit* victim = me->GetVictim())
                    {
                        if (Aura* aura = victim->GetAura(spellId, me->GetGUID()))
                            aura->ModStackAmount(1);
                        else
                            DoCast(victim, spellId);
                    }
                    _events.Repeat(8500ms, 9500ms);
                    break;
                }
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    EventMap _events;
    Position _rushStart;
    Position _rushEnd;
};

// 56681 - Skyfire Harpoon Gun
struct npc_warmaster_blackhorn_skyfire_harpoon_gun : public ScriptedAI
{
    npc_warmaster_blackhorn_skyfire_harpoon_gun(Creature* creature) : ScriptedAI(creature),
        _drakeEntry(creature->GetPositionY() < -12130.0f ? NPC_TWILIGHT_ASSAULT_DRAKE_1 : NPC_TWILIGHT_ASSAULT_DRAKE_2)
    {
        SetCombatMovement(false);
    }

    void Reset() override
    {
        me->SetReactState(REACT_PASSIVE);
    }

    void DoAction(int32 action) override
    {
        if (action == ACTION_HARPOON)
        {
            std::list<Creature*> drakes;
            me->GetCreatureListWithEntryInGrid(drakes, _drakeEntry, 200.0f);
            for (Creature* drake : drakes)
            {
                if (!drake->IsAlive() || !drake->IsAIEnabled() || !drake->AI()->GetData(DATA_DRAKE_READY))
                    continue;

                DoCast(drake, SPELL_HARPOON);
                _events.ScheduleEvent(EVENT_HARPOON_END, IsHeroic() ? 20s : 25s);
                break;
            }
        }
        else if (action == ACTION_RESET_ENCOUNTER)
        {
            me->InterruptNonMeleeSpells(true);
            _events.Reset();
        }
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            if (eventId != EVENT_HARPOON_END)
                continue;

            me->InterruptNonMeleeSpells(true);
            std::list<Creature*> drakes;
            me->GetCreatureListWithEntryInGrid(drakes, _drakeEntry, 200.0f);
            for (Creature* drake : drakes)
                if (drake->IsAlive() && drake->HasAura(SPELL_HARPOON, me->GetGUID()) && drake->IsAIEnabled())
                    drake->AI()->DoAction(ACTION_HARPOON_END);
        }
    }

private:
    EventMap _events;
    uint32 _drakeEntry;
};

// 56922 - Twilight Infiltrator
struct npc_warmaster_blackhorn_twilight_infiltrator : public ScriptedAI
{
    npc_warmaster_blackhorn_twilight_infiltrator(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        me->SetReactState(REACT_PASSIVE);
    }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        me->SetSpeedRate(MOVE_RUN, 2.0f);
        me->SetSpeedRate(MOVE_FLIGHT, 2.0f);
        SetFlying(me, true);
        LaunchFlightPath(me, &InfiltratorPos[1], 11);
        _events.ScheduleEvent(EVENT_SUMMON_SAPPER, 9s);
        _events.ScheduleEvent(EVENT_DESPAWN_INFILTRATOR, 19s);
    }

    void EnterEvadeMode(EvadeReason /*why*/) override { }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_SUMMON_SAPPER:
                    if (InstanceScript* instance = me->GetInstanceScript())
                        if (Creature* blackhorn = instance->GetCreature(BOSS_WARMASTER_BLACKHORN))
                            blackhorn->SummonCreature(NPC_TWILIGHT_SAPPER, SapperPos[0], TEMPSUMMON_CORPSE_TIMED_DESPAWN, 2s);
                    break;
                case EVENT_DESPAWN_INFILTRATOR:
                    me->DespawnOrUnsummon(1s);
                    break;
                default:
                    break;
            }
        }
    }

private:
    EventMap _events;
};

// 56923 - Twilight Sapper
struct npc_warmaster_blackhorn_twilight_sapper : public ScriptedAI
{
    npc_warmaster_blackhorn_twilight_sapper(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        me->SetReactState(REACT_PASSIVE);
    }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        _events.ScheduleEvent(EVENT_SMOKE_BOMB, 500ms);
        _events.ScheduleEvent(EVENT_SAPPER_MOVE, 1500ms);
    }

    void EnterEvadeMode(EvadeReason /*why*/) override { }

    void MovementInform(uint32 type, uint32 pointId) override
    {
        if (type == POINT_MOTION_TYPE && pointId == POINT_SAPPER_ENGINE)
            _events.ScheduleEvent(EVENT_SAPPER_CHECK, 0s);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_SMOKE_BOMB:
                    DoCastSelf(SPELL_SMOKE_BOMB);
                    break;
                case EVENT_SAPPER_MOVE:
                    me->RemoveAurasDueToSpell(SPELL_SMOKE_BOMB);
                    me->GetMotionMaster()->MovePoint(POINT_SAPPER_ENGINE, SapperPos[1], false);
                    break;
                case EVENT_SAPPER_CHECK:
                    // reached the engine room alive: blows up and damages the Skyfire
                    DoCastAOE(SPELL_DETONATE);
                    _events.ScheduleEvent(EVENT_SAPPER_KILL, 1s);
                    break;
                case EVENT_SAPPER_KILL:
                    if (InstanceScript* instance = me->GetInstanceScript())
                        if (Creature* blackhorn = instance->GetCreature(BOSS_WARMASTER_BLACKHORN))
                            blackhorn->AI()->DoAction(ACTION_SAPPER);
                    me->KillSelf(false);
                    break;
                default:
                    break;
            }
        }
    }

private:
    EventMap _events;
};

// 56598 - The Skyfire
struct npc_warmaster_blackhorn_skyfire : public ScriptedAI
{
    npc_warmaster_blackhorn_skyfire(Creature* creature) : ScriptedAI(creature), _lowHealth(false)
    {
        SetCombatMovement(false);
    }

    void Reset() override
    {
        me->SetReactState(REACT_PASSIVE);
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        if (!_lowHealth && me->HealthBelowPctDamaged(30, damage))
        {
            _lowHealth = true;
            NotifyBlackhorn(ACTION_SHIP_LOW_HEALTH);
        }
    }

    void JustDied(Unit* /*killer*/) override
    {
        NotifyBlackhorn(ACTION_SHIP_DESTROYED);
    }

    void UpdateAI(uint32 /*diff*/) override { }

private:
    void NotifyBlackhorn(int32 action)
    {
        if (InstanceScript* instance = me->GetInstanceScript())
            if (Creature* blackhorn = instance->GetCreature(BOSS_WARMASTER_BLACKHORN))
                if (blackhorn->IsAIEnabled())
                    blackhorn->AI()->DoAction(action);
    }

    bool _lowHealth;
};

// 55870 - Sky Captain Swayze
struct npc_dragon_soul_sky_captain_swayze : public ScriptedAI
{
    npc_dragon_soul_sky_captain_swayze(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript()), _sapperWarned(false) { }

    void Reset() override
    {
        _events.Reset();
        me->SetReactState(REACT_PASSIVE);
        _sapperWarned = false;
    }

    bool IsOnSummit() const
    {
        return me->GetPositionZ() > 200.0f;
    }

    bool OnGossipHello(Player* player) override
    {
        if (!_instance || player->IsInCombat() || _instance->IsEncounterInProgress() || _instance->GetBossState(BOSS_ULTRAXION) != DONE)
            return true;

        if (_instance->instance->IsHeroic() && !_instance->GetData(DATA_ALL_HEROIC))
            return true;

        if (IsOnSummit())
            AddGossipItemFor(player, GossipOptionNpc::None, "Let's go!", GOSSIP_SENDER_MAIN, GOSSIP_TO_THE_SKYFIRE);
        else if (_instance->GetBossState(BOSS_WARMASTER_BLACKHORN) != DONE)
        {
            if (!_instance->GetCreature(BOSS_WARMASTER_BLACKHORN))
                AddGossipItemFor(player, GossipOptionNpc::None, "Bring us closer.", GOSSIP_SENDER_MAIN, GOSSIP_START_BLACKHORN);
        }
        else if (_instance->GetBossState(BOSS_SPINE_OF_DEATHWING) != DONE)
        {
            if (!_instance->GetCreature(BOSS_SPINE_OF_DEATHWING))
                AddGossipItemFor(player, GossipOptionNpc::None, "Let's go!", GOSSIP_SENDER_MAIN, GOSSIP_START_SPINE);
        }
        else
            AddGossipItemFor(player, GossipOptionNpc::None, "Let's go!", GOSSIP_SENDER_MAIN, GOSSIP_TO_THE_MAELSTROM);

        SendGossipMenuFor(player, player->GetGossipTextId(me), me->GetGUID());
        return true;
    }

    bool OnGossipSelect(Player* player, uint32 /*menuId*/, uint32 gossipListId) override
    {
        uint32 const action = player->PlayerTalkClass->GetGossipOptionAction(gossipListId);
        CloseGossipMenuFor(player);

        if (!_instance || player->IsInCombat() || _instance->IsEncounterInProgress() || _instance->GetBossState(BOSS_ULTRAXION) != DONE)
            return true;

        switch (action)
        {
            case GOSSIP_TO_THE_SKYFIRE:
                for (MapReference const& ref : _instance->instance->GetPlayers())
                    if (Player* member = ref.GetSource())
                        if (member->IsAlive() && me->IsWithinDist(member, 100.0f))
                            member->NearTeleportTo(DSSkyfirePos);
                break;
            case GOSSIP_START_BLACKHORN:
                if (_instance->GetBossState(BOSS_WARMASTER_BLACKHORN) == DONE || _instance->GetCreature(BOSS_WARMASTER_BLACKHORN))
                    break;
                if (me->SummonCreature(NPC_BLACKHORN, BlackhornPos))
                {
                    me->RemoveNpcFlag(UNIT_NPC_FLAG_GOSSIP);
                    _events.ScheduleEvent(EVENT_INTRO_1, 3s);
                }
                break;
            case GOSSIP_START_SPINE:
                if (_instance->GetBossState(BOSS_WARMASTER_BLACKHORN) != DONE || _instance->GetBossState(BOSS_SPINE_OF_DEATHWING) == DONE
                    || _instance->GetCreature(BOSS_SPINE_OF_DEATHWING))
                    break;
                if (Creature* spine = me->SummonCreature(NPC_SPINE_OF_DEATHWING, DSSpineDeathwingPos))
                {
                    spine->AI()->DoAction(ACTION_START_SPINE);
                    for (MapReference const& ref : _instance->instance->GetPlayers())
                        if (Player* member = ref.GetSource())
                            if (member->IsAlive() && me->IsWithinDist(member, 100.0f))
                            {
                                member->SendMovieStart(74);
                                member->CastSpell(member, SPELL_PARACHUTE, true);
                                member->NearTeleportTo(DSTeleportPos[5].GetPositionX() + frand(-2.0f, 2.0f),
                                    DSTeleportPos[5].GetPositionY() + frand(-2.0f, 2.0f), DSTeleportPos[5].GetPositionZ(), DSTeleportPos[5].GetOrientation());
                            }
                }
                break;
            case GOSSIP_TO_THE_MAELSTROM:
                if (_instance->GetBossState(BOSS_SPINE_OF_DEATHWING) == DONE)
                    DSTeleportAllPlayers(me->GetMap(), DSMadnessDeathwingPos);
                break;
            default:
                break;
        }
        return true;
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_SAPPER:
                if (!_sapperWarned)
                {
                    _sapperWarned = true;
                    Talk(SAY_SWAYZE_SAPPER);
                }
                break;
            case ACTION_RESET_ENCOUNTER:
            case ACTION_BLACKHORN_DIED:
                _events.Reset();
                _sapperWarned = false;
                me->SetNpcFlag(UNIT_NPC_FLAG_GOSSIP);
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
                case EVENT_INTRO_1:
                    Talk(SAY_SWAYZE_INTRO);
                    _events.ScheduleEvent(EVENT_INTRO_2, 7s);
                    break;
                case EVENT_INTRO_2:
                    if (Creature* blackhorn = _instance->GetCreature(BOSS_WARMASTER_BLACKHORN))
                        blackhorn->AI()->Talk(SAY_INTRO);
                    _events.ScheduleEvent(EVENT_INTRO_3, 13s);
                    break;
                case EVENT_INTRO_3:
                    if (Creature* blackhorn = _instance->GetCreature(BOSS_WARMASTER_BLACKHORN))
                        blackhorn->AI()->DoAction(ACTION_START_BATTLE);
                    _events.ScheduleEvent(EVENT_INTRO_4, 7s);
                    break;
                case EVENT_INTRO_4:
                    Talk(SAY_SWAYZE_BATTLE);
                    break;
                default:
                    break;
            }
        }
    }

private:
    InstanceScript* _instance;
    EventMap _events;
    bool _sapperWarned;
};

// 107439 - Twilight Barrage
class spell_warmaster_blackhorn_twilight_barrage_dmg : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_TWILIGHT_BARRAGE_SHIP });
    }

    // a barrage nobody intercepts hits the Skyfire for 150% damage
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        if (!targets.empty())
            return;

        Unit* caster = GetCaster();
        if (InstanceScript* instance = caster->GetInstanceScript())
            if (Creature* blackhorn = instance->GetCreature(BOSS_WARMASTER_BLACKHORN))
                if (blackhorn->IsAIEnabled())
                    blackhorn->AI()->DoAction(ACTION_DECK_DAMAGED);

        if (Creature* ship = caster->FindNearestCreature(NPC_SKYFIRE, 300.0f))
            caster->CastSpell(ship, SPELL_TWILIGHT_BARRAGE_SHIP, CastSpellExtraArgs(TRIGGERED_FULL_MASK)
                .AddSpellMod(SPELLVALUE_BASE_POINT0, GetEffectInfo(EFFECT_0).CalcValue(caster) * 3 / 2));
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_warmaster_blackhorn_twilight_barrage_dmg::FilterTargets,
            EFFECT_0, TARGET_UNIT_DEST_AREA_ENEMY);
    }
};

// 106401 - Twilight Onslaught
class spell_warmaster_blackhorn_twilight_onslaught_dmg : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_TWILIGHT_ONSLAUGHT_SHIP });
    }

    // the damage is split between the players soaking it and the Skyfire
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        Unit* caster = GetCaster();
        if (Creature* ship = caster->FindNearestCreature(NPC_SKYFIRE, 300.0f))
            caster->CastSpell(ship, SPELL_TWILIGHT_ONSLAUGHT_SHIP, CastSpellExtraArgs(TRIGGERED_FULL_MASK)
                .AddSpellMod(SPELLVALUE_BASE_POINT0, GetEffectInfo(EFFECT_0).CalcValue(caster) / int32(targets.size() + 1)));
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_warmaster_blackhorn_twilight_onslaught_dmg::FilterTargets,
            EFFECT_0, TARGET_UNIT_DEST_AREA_ENEMY);
    }
};

// 107588 - Twilight Onslaught
// 108038 - Harpoon
// the nearby-entry search would take the closest matching npc; keep the one the script aimed at
class spell_warmaster_blackhorn_explicit_target : public SpellScript
{
    void SelectTarget(WorldObject*& target)
    {
        if (Unit* explicitTarget = GetExplTargetUnit())
            if (target && explicitTarget->GetEntry() == target->GetEntry())
                target = explicitTarget;
    }

    void Register() override
    {
        if (m_scriptSpellId == SPELL_HARPOON)
            OnObjectTargetSelect += SpellObjectTargetSelectFn(spell_warmaster_blackhorn_explicit_target::SelectTarget, EFFECT_0, TARGET_UNIT_NEARBY_ENTRY);
        else
            OnObjectTargetSelect += SpellObjectTargetSelectFn(spell_warmaster_blackhorn_explicit_target::SelectTarget, EFFECT_0, TARGET_DEST_NEARBY_ENTRY);
    }
};

// 107595 - Blade Rush
class spell_warmaster_blackhorn_blade_rush_dmg : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        Creature* caster = GetCaster()->ToCreature();
        auto* ai = caster ? dynamic_cast<npc_warmaster_blackhorn_twilight_elite_dreadblade_slayer*>(caster->AI()) : nullptr;
        targets.remove_if([ai](WorldObject* target)
        {
            return !target->IsPlayer() || !ai || !ai->IsBladeRushAffected(target);
        });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_warmaster_blackhorn_blade_rush_dmg::FilterTargets,
            EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

// 110214 - Consuming Shroud
class spell_warmaster_blackhorn_consuming_shroud : public SpellScript
{
    // never the tanks while there are other choices
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        if (targets.size() > 2)
        {
            if (InstanceScript* instance = GetCaster()->GetInstanceScript())
                if (Creature* blackhorn = instance->GetCreature(BOSS_WARMASTER_BLACKHORN))
                    if (Unit* victim = blackhorn->GetVictim())
                        targets.remove(victim);

            if (Unit* victim = GetCaster()->GetVictim())
                targets.remove(victim);
        }

        if (targets.size() > 1)
            Trinity::Containers::RandomResize(targets, 1);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_warmaster_blackhorn_consuming_shroud::FilterTargets,
            EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

class spell_warmaster_blackhorn_consuming_shroud_aura : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_CONSUMING_SHROUD_DMG });
    }

    void AfterRemove(AuraEffect const* aurEff, AuraEffectHandleModes /*mode*/)
    {
        if (GetTargetApplication()->GetRemoveMode() != AURA_REMOVE_BY_DEATH)
            return;

        GetTarget()->CastSpell(nullptr, SPELL_CONSUMING_SHROUD_DMG, CastSpellExtraArgs(aurEff).AddSpellMod(SPELLVALUE_BASE_POINT0, aurEff->GetAmount()));
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_warmaster_blackhorn_consuming_shroud_aura::AfterRemove, EFFECT_0, SPELL_AURA_SCHOOL_HEAL_ABSORB,
            AURA_EFFECT_HANDLE_REAL);
    }
};

// 108045 - Vengeance
class spell_warmaster_blackhorn_vengeance : public AuraScript
{
    // damage done grows by 1% for every 1% of health Blackhorn has lost
    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        if (AuraEffect* damageEffect = GetEffect(EFFECT_0))
            damageEffect->ChangeAmount(int32(100.0f - GetUnitOwner()->GetHealthPct()));
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_warmaster_blackhorn_vengeance::HandlePeriodic, EFFECT_1, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 110137 - Shockwave
class spell_warmaster_blackhorn_shockwave_aoe : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHOCKWAVE });
    }

    // prefers a target at least 15 yards away
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        Unit* caster = GetCaster();
        std::list<WorldObject*> farTargets;
        for (WorldObject* target : targets)
            if (caster->GetDistance(target) >= 15.0f)
                farTargets.push_back(target);

        if (farTargets.size() >= 2)
        {
            targets.clear();
            targets.push_back(Trinity::Containers::SelectRandomContainerElement(farTargets));
        }
        else if (targets.size() > 1)
            Trinity::Containers::RandomResize(targets, 1);
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        GetCaster()->SetFacingToObject(GetHitUnit());
        GetCaster()->CastSpell(GetHitUnit(), SPELL_SHOCKWAVE, false);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_warmaster_blackhorn_shockwave_aoe::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_warmaster_blackhorn_shockwave_aoe::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 110153 - Broadside
class spell_warmaster_blackhorn_broadside : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_BROADSIDE_SHIP });
    }

    // takes 20% of the Skyfire's remaining health
    void HandleAfterCast()
    {
        Unit* caster = GetCaster();
        if (Creature* ship = caster->FindNearestCreature(NPC_SKYFIRE, 300.0f))
            caster->CastSpell(ship, SPELL_BROADSIDE_SHIP, CastSpellExtraArgs(TRIGGERED_FULL_MASK)
                .AddSpellMod(SPELLVALUE_BASE_POINT0, int32(ship->CountPctFromCurHealth(20))));
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_warmaster_blackhorn_broadside::HandleAfterCast);
    }
};

// 18444 - Deck Defender
class achievement_deck_defender : public AchievementCriteriaScript
{
public:
    achievement_deck_defender() : AchievementCriteriaScript("achievement_deck_defender") { }

    bool OnCheck(Player* /*source*/, Unit* target) override
    {
        return target && target->IsAIEnabled() && target->GetAI()->GetData(DATA_DECK_DEFENDER) != 0;
    }
};

void AddSC_boss_warmaster_blackhorn()
{
    RegisterDragonSoulCreatureAI(boss_warmaster_blackhorn);
    RegisterDragonSoulCreatureAI(npc_warmaster_blackhorn_goriona);
    RegisterDragonSoulCreatureAI(npc_warmaster_blackhorn_twilight_assault_drake);
    RegisterDragonSoulCreatureAI(npc_warmaster_blackhorn_twilight_elite_dreadblade_slayer);
    RegisterDragonSoulCreatureAI(npc_warmaster_blackhorn_skyfire_harpoon_gun);
    RegisterDragonSoulCreatureAI(npc_warmaster_blackhorn_twilight_infiltrator);
    RegisterDragonSoulCreatureAI(npc_warmaster_blackhorn_twilight_sapper);
    RegisterDragonSoulCreatureAI(npc_warmaster_blackhorn_skyfire);
    RegisterDragonSoulCreatureAI(npc_dragon_soul_sky_captain_swayze);
    RegisterSpellScript(spell_warmaster_blackhorn_twilight_barrage_dmg);
    RegisterSpellScript(spell_warmaster_blackhorn_twilight_onslaught_dmg);
    RegisterSpellScript(spell_warmaster_blackhorn_explicit_target);
    RegisterSpellScript(spell_warmaster_blackhorn_blade_rush_dmg);
    RegisterSpellAndAuraScriptPair(spell_warmaster_blackhorn_consuming_shroud, spell_warmaster_blackhorn_consuming_shroud_aura);
    RegisterSpellScript(spell_warmaster_blackhorn_vengeance);
    RegisterSpellScript(spell_warmaster_blackhorn_shockwave_aoe);
    RegisterSpellScript(spell_warmaster_blackhorn_broadside);
    new achievement_deck_defender();
}
