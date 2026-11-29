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

// The Lost Isles (map 648, zone 4720), the second half of the goblin starting zone: the first island, from the crash
// on the beach (Don't Go Into the Light!) to It's a Town-In-A-Box.

#include "ScriptMgr.h"
#include "CrossPartitionGuard.h"
#include "GameObject.h"
#include "GameObjectAI.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "QuestDef.h"
#include "ScriptedCreature.h"
#include "ScriptedEscortAI.h"
#include "ScriptedGossip.h"
#include "SpellAuraEffects.h"
#include "SpellInfo.h"
#include "SpellScript.h"
#include "TaskScheduler.h"
#include "TemporarySummon.h"
#include "Vehicle.h"

#include <array>
#include <list>

namespace
{
// Map Partitioning: `action(a, b)` runs at once when this thread may touch both objects, otherwise at the serial barrier
// with both found again by GUID (dropped if either has left the world by then). The action captures values only.
template <typename Action>
void DoWithPair(WorldObject* a, WorldObject* b, Action action)
{
    if (!Trinity::MapPartitioning::GuardAndDeferCrossPartitionPair(a->GetMap(), a, b, false, action))
        action(a, b);
}

// `caster` casts `spellId` at `target`, on the thread that may touch both
void CastAt(Unit* caster, Unit* target, uint32 spellId)
{
    DoWithPair(caster, target, [spellId](WorldObject* self, WorldObject* other)
    {
        self->ToUnit()->CastSpell(other->ToUnit(), spellId, true);
    });
}

// `player` casts `spellId` on itself, on the thread that may touch it
void PlayerSelfCast(WorldObject* from, Player* player, uint32 spellId)
{
    DoWithPair(from, player, [spellId](WorldObject* /*from*/, WorldObject* target)
    {
        target->ToPlayer()->CastSpell(target, spellId, true);
    });
}

// Kill credit for `player`, on the thread that may touch it
void CreditPlayer(WorldObject* from, Player* player, uint32 creditEntry, ObjectGuid creditGuid = ObjectGuid::Empty)
{
    DoWithPair(from, player, [creditEntry, creditGuid](WorldObject* /*from*/, WorldObject* target)
    {
        target->ToPlayer()->KilledMonsterCredit(creditEntry, creditGuid);
    });
}

// A creature of `entry` near `searcher` that `owner` summoned
Creature* FindSummonOf(WorldObject* searcher, uint32 entry, ObjectGuid const& owner, float range)
{
    std::list<Creature*> creatures;
    searcher->GetCreatureListWithEntryInGrid(creatures, entry, range);
    for (Creature* creature : creatures)
        if (TempSummon* summon = creature->ToTempSummon())
            if (summon->GetSummonerGUID() == owner)
                return creature;
    return nullptr;
}

// The first player sitting in `vehicle`
Player* GetPlayerPassenger(Unit* vehicle)
{
    if (Vehicle* kit = vehicle->GetVehicleKit())
        for (auto const& [seatId, seat] : kit->Seats)
            if (seat.Passenger.Guid.IsPlayer())
                return ObjectAccessor::GetPlayer(*vehicle, seat.Passenger.Guid);
    return nullptr;
}

// A summoned vehicle that flies the player along a fixed path once boarded
struct LostIslesFlightAI : public EscortAI
{
    LostIslesFlightAI(Creature* creature, float speed) : EscortAI(creature), _speed(speed) { }

    void AttackStart(Unit* /*who*/) override { }
    void EnterEvadeMode(EvadeReason /*why*/) override { }
    void OnCharmed(bool /*isNew*/) override { }

    template <std::size_t N>
    void StartFlight(Player* player, std::array<Position, N> const& path)
    {
        me->SetCanFly(true);
        me->SetDisableGravity(true);
        me->SetSpeed(MOVE_FLIGHT, _speed);
        me->SetSpeed(MOVE_RUN, _speed);
        for (uint32 i = 0; i < path.size(); ++i)
            AddWaypoint(i, path[i].GetPositionX(), path[i].GetPositionY(), path[i].GetPositionZ(), true);
        Start(false, player->GetGUID());
    }

private:
    float _speed;
};
}

/*######
## Don't Go Into the Light! (14239)
######*/

enum DontGoIntoTheLight
{
    QUEST_DONT_GO_INTO_THE_LIGHT        = 14239,

    NPC_GEARGRINDER_GIZMO               = 36600,
    NPC_DOC_ZAPNOZZLE                   = 36608,

    SPELL_SUMMON_DOC_ZAPNOZZLE          = 69018,
    SPELL_JUMPER_CABLES                 = 69022,

    POINT_ZAPNOZZLE_SHORE               = 1,
    POINT_ZAPNOZZLE_JUMP_IN             = 2,
    POINT_ZAPNOZZLE_JUMP_OUT            = 3,
    POINT_ZAPNOZZLE_LEAVE               = 4,

    TALK_ZAPNOZZLE_GIZMO                = 0,
    TALK_ZAPNOZZLE_WHOLE_REASON         = 1,
    TALK_ZAPNOZZLE_STAY_BACK            = 2,
    TALK_ZAPNOZZLE_CLEAR                = 3,
    TALK_ZAPNOZZLE_ALL_IVE_GOT          = 4,
    TALK_ZAPNOZZLE_RIGHT_CHOICE         = 5,
    TALK_ZAPNOZZLE_MORE_SURVIVORS       = 6,

    TALK_GIZMO_THOUGHT_DEAD             = 1
};

Position const ZapnozzleShorePos = { 538.785034f, 3271.091797f, -1.082726f };
Position const ZapnozzleJumpInPos = { 537.296875f, 3272.306396f, 0.166942f, 3.011669f };
Position const ZapnozzleJumpOutPos = { 539.637451f, 3266.728516f, -1.139869f, 5.053704f };
Position const ZapnozzleLeavePos = { 617.317383f, 3142.259277f, -0.114589f };

// 69010 - Near Death!: the crash survivor lies on the beach until Doc Zapnozzle brings them back
class spell_lost_isles_near_death : public AuraScript
{
    void AfterApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        Unit* target = GetTarget();
        if (!FindSummonOf(target, NPC_DOC_ZAPNOZZLE, target->GetGUID(), 50.0f))
            target->CastSpell(target, SPELL_SUMMON_DOC_ZAPNOZZLE, true);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_lost_isles_near_death::AfterApply, EFFECT_0, SPELL_AURA_MOD_STUN, AURA_EFFECT_HANDLE_REAL);
    }
};

// 36608 - Doc Zapnozzle: swims up, jump-starts the player and offers Don't Go Into the Light!
struct npc_lost_isles_doc_zapnozzle : public ScriptedAI
{
    npc_lost_isles_doc_zapnozzle(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(WorldObject* summoner) override
    {
        _playerGuid = summoner->GetGUID();
        me->RemoveNpcFlag(UNIT_NPC_FLAG_QUESTGIVER);
        me->SetSwim(true);
        me->GetMotionMaster()->MovePoint(POINT_ZAPNOZZLE_SHORE, ZapnozzleShorePos);
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type != POINT_MOTION_TYPE && type != EFFECT_MOTION_TYPE)
            return;

        switch (id)
        {
            case POINT_ZAPNOZZLE_SHORE:
                me->SetSwim(false);
                me->GetMotionMaster()->MoveJump(ZapnozzleJumpInPos, 10.0f, 10.0f, POINT_ZAPNOZZLE_JUMP_IN);
                break;
            case POINT_ZAPNOZZLE_JUMP_IN:
                StartResuscitation();
                break;
            case POINT_ZAPNOZZLE_JUMP_OUT:
                me->SetSwim(true);
                Talk(TALK_ZAPNOZZLE_MORE_SURVIVORS, GetPlayer());
                me->GetMotionMaster()->MovePoint(POINT_ZAPNOZZLE_LEAVE, ZapnozzleLeavePos);
                me->DespawnOrUnsummon(5s);
                break;
            default:
                break;
        }
    }

    void StartResuscitation()
    {
        me->SetFacingToObject(GetPlayer());
        Talk(TALK_ZAPNOZZLE_GIZMO, GetPlayer());
        _scheduler
            .Schedule(5s, [this](TaskContext /*context*/) { Talk(TALK_ZAPNOZZLE_WHOLE_REASON, GetPlayer()); })
            .Schedule(9s, [this](TaskContext /*context*/)
            {
                if (Creature* gizmo = me->FindNearestCreature(NPC_GEARGRINDER_GIZMO, 15.0f))
                    DoWithPair(me, gizmo, [playerGuid = _playerGuid](WorldObject* /*self*/, WorldObject* target)
                    {
                        Creature* gizmo = target->ToCreature();
                        if (gizmo->IsAIEnabled())
                            gizmo->AI()->Talk(TALK_GIZMO_THOUGHT_DEAD, ObjectAccessor::GetPlayer(*gizmo, playerGuid));
                    });
            })
            .Schedule(15s, [this](TaskContext /*context*/) { Talk(TALK_ZAPNOZZLE_STAY_BACK, GetPlayer()); })
            .Schedule(21s, [this](TaskContext /*context*/) { CastJumperCables(); })
            .Schedule(27s, [this](TaskContext /*context*/) { Talk(TALK_ZAPNOZZLE_CLEAR, GetPlayer()); })
            .Schedule(31s, [this](TaskContext /*context*/) { CastJumperCables(); })
            .Schedule(37s, [this](TaskContext /*context*/)
            {
                Talk(TALK_ZAPNOZZLE_ALL_IVE_GOT, GetPlayer());
                me->SetNpcFlag(UNIT_NPC_FLAG_QUESTGIVER);
            });
    }

    void CastJumperCables()
    {
        if (Player* player = GetPlayer())
            CastAt(me, player, SPELL_JUMPER_CABLES);
    }

    void OnQuestReward(Player* /*player*/, Quest const* quest, LootItemType /*type*/, uint32 /*opt*/) override
    {
        if (quest->GetQuestId() != QUEST_DONT_GO_INTO_THE_LIGHT)
            return;

        me->RemoveNpcFlag(UNIT_NPC_FLAG_QUESTGIVER);
        _scheduler
            .Schedule(1s, [this](TaskContext /*context*/) { Talk(TALK_ZAPNOZZLE_RIGHT_CHOICE, GetPlayer()); })
            .Schedule(4s, [this](TaskContext /*context*/)
            {
                me->GetMotionMaster()->MoveJump(ZapnozzleJumpOutPos, 10.0f, 10.0f, POINT_ZAPNOZZLE_JUMP_OUT);
            });
    }

    void UpdateAI(uint32 diff) override
    {
        _scheduler.Update(diff);
    }

private:
    Player* GetPlayer() const { return ObjectAccessor::GetPlayer(*me, _playerGuid); }

    TaskScheduler _scheduler;
    ObjectGuid _playerGuid;
};

/*######
## Goblin Escape Pods (14001, 14474)
######*/

enum GoblinEscapePods
{
    NPC_GOBLIN_SURVIVOR                 = 34748,
    NPC_TRADE_PRINCE_GALLYWIX_POD       = 35649,

    SPELL_SUMMON_LIVE_GOBLIN_SURVIVOR   = 66137,
    SPELL_TRADE_PRINCE_CONTROLLER_AURA  = 67433,
    SPELL_SUMMON_TRADE_PRINCE           = 67845,

    POINT_SURVIVOR_BEACH                = 1
};

Position const EscapePodBeachPos = { 617.317383f, 3142.259277f, -0.114589f };

// 195188 - Goblin Escape Pod: the first pod a player opens holds the Trade Prince, the others a survivor
struct go_lost_isles_goblin_escape_pod : public GameObjectAI
{
    go_lost_isles_goblin_escape_pod(GameObject* go) : GameObjectAI(go) { }

    bool OnGossipHello(Player* player) override
    {
        DoWithPair(me, player, [](WorldObject* /*pod*/, WorldObject* target)
        {
            Player* player = target->ToPlayer();
            if (!player->HasAura(SPELL_TRADE_PRINCE_CONTROLLER_AURA))
            {
                player->CastSpell(player, SPELL_SUMMON_TRADE_PRINCE, true);
                player->CastSpell(player, SPELL_TRADE_PRINCE_CONTROLLER_AURA, true);
            }
            else
                player->CastSpell(player, SPELL_SUMMON_LIVE_GOBLIN_SURVIVOR, true);

            player->KilledMonsterCredit(NPC_GOBLIN_SURVIVOR);
        });

        me->DestroyForPlayer(player);
        return false;
    }
};

// 34748 - Goblin Survivor, 35649 - Trade Prince Gallywix: out of the pod, a word to the player and off to the beach
struct npc_lost_isles_escape_pod_survivor : public ScriptedAI
{
    npc_lost_isles_escape_pod_survivor(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(WorldObject* summoner) override
    {
        ObjectGuid playerGuid = summoner->GetGUID();
        me->SetSwim(true);
        _scheduler
            .Schedule(1s, [this, playerGuid](TaskContext /*context*/)
            {
                Player* player = ObjectAccessor::GetPlayer(*me, playerGuid);
                Talk(me->GetEntry() == NPC_TRADE_PRINCE_GALLYWIX_POD ? 0 : urand(0, 6), player);
            })
            .Schedule(2s, [this](TaskContext /*context*/)
            {
                me->GetMotionMaster()->MovePoint(POINT_SURVIVOR_BEACH, EscapePodBeachPos);
                me->DespawnOrUnsummon(3s);
            });
    }

    void UpdateAI(uint32 diff) override
    {
        _scheduler.Update(diff);
    }

private:
    TaskScheduler _scheduler;
};

/*######
## Monkey Business (14019)
######*/

enum MonkeyBusiness
{
    NPC_MONKEY_KILL_CREDIT              = 35760,

    SPELL_MONKEY_COSMETIC_THROW_BOMB    = 66142,
    SPELL_NITRO_POTASSIUM_BANANAS       = 67917,
    SPELL_EXPLODING_BANANAS             = 67919
};

// 34699 - Bomb-Throwing Monkey
struct npc_lost_isles_bomb_monkey : public ScriptedAI
{
    npc_lost_isles_bomb_monkey(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        _scheduler.CancelAll();
        _scheduler.Schedule(5s, 30s, [this](TaskContext context)
        {
            if (!me->IsInCombat())
                DoCastSelf(SPELL_MONKEY_COSMETIC_THROW_BOMB);
            context.Repeat(5s, 30s);
        });
    }

    void SpellHit(WorldObject* caster, SpellInfo const* spellInfo) override
    {
        if (spellInfo->Id != SPELL_NITRO_POTASSIUM_BANANAS || _exploded)
            return;

        Player* player = caster->ToPlayer();
        if (!player)
            return;

        _exploded = true;
        _scheduler.CancelAll();
        me->InterruptNonMeleeSpells(true);
        CreditPlayer(me, player, NPC_MONKEY_KILL_CREDIT);
        DoCastSelf(SPELL_EXPLODING_BANANAS, true);
        me->DespawnOrUnsummon(3s);
    }

    void UpdateAI(uint32 diff) override
    {
        _scheduler.Update(diff);
        ScriptedAI::UpdateAI(diff);
    }

private:
    TaskScheduler _scheduler;
    bool _exploded = false;
};

/*######
## Miner Troubles (14021)
######*/

enum MinerTroubles
{
    QUEST_MINER_TROUBLES                = 14021,

    NPC_ORE_CART                        = 35814,
    NPC_MINER_TROUBLES_CREDIT           = 35816,

    SPELL_MINER_TROUBLES_QUEST_ACCEPT   = 68061,
    SPELL_SUMMON_ORE_CART               = 68064,
    SPELL_MINER_TROUBLES_CHAINS         = 68122,

    TALK_DAMPWICK_MINE                  = 1,

    TALK_MINER_START                    = 0,
    TALK_MINER_CAVE_PAINTINGS           = 1,
    TALK_MINER_ALL_THE_WORK             = 2,
    TALK_MINER_ACCOUNTANT               = 3,
    TALK_MINER_DONE                     = 4
};

// Frightened Miner's walk through the mine, with a ten second stop at each of the four kaja'mite veins
std::array<Position, 14> const FrightenedMinerPath =
{ {
    { 498.656f, 2974.73f, 7.58185f }, { 513.852f, 2973.64f, 8.12042f }, { 529.972f, 2957.91f, 6.77907f }, { 558.182f, 2933.34f, 0.843215f },
    { 588.137f, 2964.54f, -2.43300f }, { 598.471f, 2952.82f, -5.86114f }, { 576.819f, 2916.44f, -7.28581f }, { 576.566f, 2907.31f, -7.16680f },
    { 573.927f, 2904.92f, -7.54599f }, { 577.658f, 2878.72f, -8.62971f }, { 608.599f, 2857.32f, -7.12896f }, { 633.022f, 2920.86f, -0.868127f },
    { 665.740f, 2948.91f, -0.0379976f }, { 640.430f, 2932.24f, 0.413035f }
} };

uint32 constexpr MinerVeinNodes[] = { 4, 7, 10, 12 };

// 35769 - Foreman Dampwick
struct npc_lost_isles_foreman_dampwick : public ScriptedAI
{
    npc_lost_isles_foreman_dampwick(Creature* creature) : ScriptedAI(creature) { }

    void OnQuestAccept(Player* player, Quest const* quest) override
    {
        if (quest->GetQuestId() != QUEST_MINER_TROUBLES)
            return;

        Talk(TALK_DAMPWICK_MINE, player);
        // Force casts the Frightened Miner's controller aura, which summons the miner
        CastAt(me, player, SPELL_MINER_TROUBLES_QUEST_ACCEPT);
    }
};

// 35813 - Frightened Miner: mines the four veins with the player as escort, the ore cart chained behind
struct npc_lost_isles_frightened_miner : public EscortAI
{
    npc_lost_isles_frightened_miner(Creature* creature) : EscortAI(creature) { }

    void AttackStart(Unit* /*who*/) override { }
    void EnterEvadeMode(EvadeReason /*why*/) override { }
    void OnCharmed(bool /*isNew*/) override { }

    void IsSummonedBy(WorldObject* summoner) override
    {
        Player* player = summoner->ToPlayer();
        if (!player)
            return;

        _playerGuid = player->GetGUID();
        DoCastSelf(SPELL_SUMMON_ORE_CART, true);
        if (Creature* cart = FindSummonOf(me, NPC_ORE_CART, me->GetGUID(), 30.0f))
            DoWithPair(me, cart, [](WorldObject* self, WorldObject* target)
            {
                Creature* cart = target->ToCreature();
                cart->CastSpell(self->ToUnit(), SPELL_MINER_TROUBLES_CHAINS, true);
                cart->GetMotionMaster()->MoveFollow(self->ToUnit(), 1.0f, ChaseAngle(float(M_PI)));
            });

        for (uint32 i = 0; i < FrightenedMinerPath.size(); ++i)
        {
            Optional<Milliseconds> wait;
            for (uint32 vein : MinerVeinNodes)
                if (vein == i)
                    wait = 10s;
            // The miner runs off to the exit on the last leg
            AddWaypoint(i, FrightenedMinerPath[i].GetPositionX(), FrightenedMinerPath[i].GetPositionY(), FrightenedMinerPath[i].GetPositionZ(),
                0.0f, wait, i == FrightenedMinerPath.size() - 1);
        }

        Talk(TALK_MINER_START, player);
        Start(false, _playerGuid);
    }

    void WaypointStarted(uint32 /*waypointId*/, uint32 /*pathId*/) override
    {
        me->SetEmoteState(EMOTE_ONESHOT_NONE);
    }

    void WaypointReached(uint32 waypointId, uint32 /*pathId*/) override
    {
        Player* player = ObjectAccessor::GetPlayer(*me, _playerGuid);
        switch (waypointId)
        {
            case 3:
                Talk(TALK_MINER_CAVE_PAINTINGS, player);
                break;
            case 7:
                Talk(TALK_MINER_ALL_THE_WORK, player);
                break;
            case 10:
                Talk(TALK_MINER_ACCOUNTANT, player);
                break;
            case 13:
                Talk(TALK_MINER_DONE, player);
                if (player)
                    CreditPlayer(me, player, NPC_MINER_TROUBLES_CREDIT);
                if (Creature* cart = FindSummonOf(me, NPC_ORE_CART, me->GetGUID(), 30.0f))
                    DoWithPair(me, cart, [](WorldObject* /*owner*/, WorldObject* summon) { summon->ToCreature()->DespawnOrUnsummon(); });
                break;
            default:
                break;
        }

        for (uint32 vein : MinerVeinNodes)
            if (vein == waypointId)
                me->SetEmoteState(EMOTE_STATE_WORK_MINING);
    }

private:
    ObjectGuid _playerGuid;
};

/*######
## Capturing the Unknown (14031)
######*/

enum CapturingTheUnknown
{
    NPC_CTU_BUNNY_1                     = 37872,
    NPC_CTU_BUNNY_2                     = 37895,
    NPC_CTU_BUNNY_3                     = 37896,
    NPC_CTU_BUNNY_4                     = 37897,

    SPELL_CTU_FLASH                     = 68281,
    SPELL_CTU_BIND_SIGHT                = 70641,
    SPELL_CTU_SCREEN_EFFECT             = 70649,
    SPELL_CTU_SEE_INVIS_1               = 70661,
    SPELL_CTU_SEE_INVIS_2               = 70678,
    SPELL_CTU_SEE_INVIS_3               = 70680,
    SPELL_CTU_SEE_INVIS_4               = 70681
};

uint32 GetCtuSeeInvisSpell(uint32 bunnyEntry)
{
    switch (bunnyEntry)
    {
        case NPC_CTU_BUNNY_1: return SPELL_CTU_SEE_INVIS_1;
        case NPC_CTU_BUNNY_2: return SPELL_CTU_SEE_INVIS_2;
        case NPC_CTU_BUNNY_3: return SPELL_CTU_SEE_INVIS_3;
        case NPC_CTU_BUNNY_4: return SPELL_CTU_SEE_INVIS_4;
        default: return 0;
    }
}

// 68280 - KTC Snapflash: a photo of one of the four strange sights
class spell_lost_isles_ctu_snapflash : public SpellScript
{
    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Player* player = GetCaster()->ToPlayer();
        Unit* bunny = GetHitUnit();
        if (!player || !bunny)
            return;

        uint32 seeInvisSpell = GetCtuSeeInvisSpell(bunny->GetEntry());
        if (!seeInvisSpell || !player->HasAura(seeInvisSpell))
            return;

        player->RemoveAurasDueToSpell(seeInvisSpell);
        player->CastSpell(player, SPELL_CTU_BIND_SIGHT, true);
        player->CastSpell(player, SPELL_CTU_SCREEN_EFFECT, true);

        // The player's own event queue: the credit lands when the flash is over
        uint32 bunnyEntry = bunny->GetEntry();
        ObjectGuid bunnyGuid = bunny->GetGUID();
        player->m_Events.AddEventAtOffset([player, bunnyEntry, bunnyGuid]()
        {
            player->RemoveAurasDueToSpell(SPELL_CTU_SCREEN_EFFECT);
            player->KilledMonsterCredit(bunnyEntry, bunnyGuid);
        }, 3s);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_lost_isles_ctu_snapflash::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 70641 - Capturing The Unknown: Player's Bind Sight: the bunny the player looks through flashes
class spell_lost_isles_ctu_bind_sight : public SpellScript
{
    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        if (Unit* bunny = GetHitUnit())
            DoWithPair(GetCaster(), bunny, [](WorldObject* /*caster*/, WorldObject* target)
            {
                target->ToUnit()->CastSpell(target, SPELL_CTU_FLASH, true);
            });
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_lost_isles_ctu_bind_sight::HandleHit, EFFECT_0, SPELL_EFFECT_APPLY_AURA);
    }
};

/*######
## Weed Whacker (14236)
######*/

enum WeedWhacker
{
    QUEST_WEED_WHACKER          = 14236,
    SPELL_WEED_WHACKER_AURA     = 68212
};

// 35896 - Poison Spitter, 35897 - Freezya, 35995 - Strangle Vine: plants do not fight back
struct npc_lost_isles_weed : public ScriptedAI
{
    npc_lost_isles_weed(Creature* creature) : ScriptedAI(creature) { }

    void AttackStart(Unit* /*who*/) override { }
    void UpdateAI(uint32 /*diff*/) override { }
};

// 68211 - Weed Whacker (item 49108): switches the whirling blades on and off
class spell_lost_isles_weed_whacker : public SpellScript
{
    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Player* player = GetCaster()->ToPlayer();
        if (!player)
            return;

        if (player->HasAura(SPELL_WEED_WHACKER_AURA))
            player->RemoveAurasDueToSpell(SPELL_WEED_WHACKER_AURA);
        else if (player->GetQuestStatus(QUEST_WEED_WHACKER) == QUEST_STATUS_INCOMPLETE)
            player->CastSpell(player, SPELL_WEED_WHACKER_AURA, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_lost_isles_weed_whacker::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

/*######
## Infrared = Infradead (14238), To the Cliffs (14240)
######*/

enum InfraredToTheCliffs
{
    QUEST_INFRARED_INFRADEAD        = 14238,
    QUEST_TO_THE_CLIFFS             = 14240,

    NPC_ORC_SCOUT                   = 36100,

    SPELL_INFRARED_QUEST_ACCEPT     = 68344,
    SPELL_INFRARED_ORC_SCOUT_AURA   = 68338,
    SPELL_TO_THE_CLIFFS_ACCEPT      = 68973,

    TALK_KILAG_HEAT_FOCALS          = 0,
    TALK_KILAG_RIDE_BASTIA          = 1
};

// 35917 - Kilag Gorefang
struct npc_lost_isles_kilag_gorefang : public ScriptedAI
{
    npc_lost_isles_kilag_gorefang(Creature* creature) : ScriptedAI(creature) { }

    void OnQuestAccept(Player* player, Quest const* quest) override
    {
        switch (quest->GetQuestId())
        {
            case QUEST_INFRARED_INFRADEAD:
                Talk(TALK_KILAG_HEAT_FOCALS, player);
                // Force casts the orc scout aura, which summons the scout
                CastAt(me, player, SPELL_INFRARED_QUEST_ACCEPT);
                break;
            case QUEST_TO_THE_CLIFFS:
                Talk(TALK_KILAG_RIDE_BASTIA, player);
                PlayerSelfCast(me, player, SPELL_TO_THE_CLIFFS_ACCEPT);
                break;
            default:
                break;
        }
    }

    void OnQuestReward(Player* player, Quest const* quest, LootItemType /*type*/, uint32 /*opt*/) override
    {
        if (quest->GetQuestId() == QUEST_INFRARED_INFRADEAD)
            DoWithPair(me, player, [](WorldObject* /*self*/, WorldObject* target)
            {
                target->ToPlayer()->RemoveAurasDueToSpell(SPELL_INFRARED_ORC_SCOUT_AURA);
            });
    }
};

// 68338 - Orc Scout: the scout leaves with the aura
class spell_lost_isles_infrared_orc_scout : public AuraScript
{
    void AfterRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        Unit* target = GetTarget();
        if (Creature* scout = FindSummonOf(target, NPC_ORC_SCOUT, target->GetGUID(), 100.0f))
            DoWithPair(target, scout, [](WorldObject* /*owner*/, WorldObject* summon) { summon->ToCreature()->DespawnOrUnsummon(); });
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_lost_isles_infrared_orc_scout::AfterRemove, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// Bastia's run up the cliffs to Brax
std::array<Position, 21> const BastiaPath =
{ {
    { 868.362f, 2830.14f, 105.524f }, { 868.498f, 2865.06f, 101.143f }, { 875.859f, 2871.74f, 100.686f }, { 896.847f, 2876.02f, 99.8100f },
    { 910.631f, 2884.86f, 99.9498f }, { 919.198f, 2903.35f, 100.760f }, { 940.969f, 2918.34f, 105.378f }, { 951.992f, 2945.99f, 109.540f },
    { 1040.47f, 2952.25f, 110.763f }, { 1049.41f, 2977.52f, 112.625f }, { 1074.74f, 2997.53f, 117.164f }, { 1074.47f, 3022.87f, 121.391f },
    { 1088.90f, 3041.96f, 123.211f }, { 1087.73f, 3061.20f, 123.738f }, { 1070.91f, 3099.40f, 125.230f }, { 1047.68f, 3119.57f, 125.253f },
    { 1026.96f, 3127.10f, 124.978f }, { 1023.41f, 3168.93f, 119.783f }, { 1054.61f, 3192.71f, 114.612f }, { 1062.09f, 3224.90f, 96.4815f },
    { 1078.86f, 3240.03f, 81.2089f }
} };

// 36585 - Bastia (To the Cliffs)
struct npc_lost_isles_cliff_bastia : public EscortAI
{
    npc_lost_isles_cliff_bastia(Creature* creature) : EscortAI(creature) { }

    void AttackStart(Unit* /*who*/) override { }
    void EnterEvadeMode(EvadeReason /*why*/) override { }
    void OnCharmed(bool /*isNew*/) override { }

    void PassengerBoarded(Unit* passenger, int8 /*seatId*/, bool apply) override
    {
        if (!passenger->IsPlayer())
            return;

        if (!apply)
        {
            if (_rideStarted)
                me->DespawnOrUnsummon(1s);
            return;
        }

        if (_rideStarted)
            return;

        _rideStarted = true;
        me->SetSpeed(MOVE_RUN, 14.0f);
        for (uint32 i = 0; i < BastiaPath.size(); ++i)
            AddWaypoint(i, BastiaPath[i].GetPositionX(), BastiaPath[i].GetPositionY(), BastiaPath[i].GetPositionZ(), true);
        Start(false, passenger->GetGUID());
    }

private:
    bool _rideStarted = false;
};

/*######
## Precious Cargo (14242), Meet Me Up Top (14326)
######*/

enum PreciousCargo
{
    QUEST_PRECIOUS_CARGO                = 14242,

    SPELL_PRECIOUS_CARGO_QUEST_ACCEPT   = 68386,
    SPELL_PRECIOUS_CARGO_KILL_CREDIT    = 69081
};

std::array<Position, 3> const GyrochoppaPath =
{ {
    { 671.514f, 3468.13f, 52.9430f }, { 1040.01f, 3759.19f, 46.8878f }, { 971.488f, 3804.29f, 15.0729f }
} };

// 36127 - Gyrochoppa (quest giver)
struct npc_lost_isles_gyrochoppa_quest_giver : public ScriptedAI
{
    npc_lost_isles_gyrochoppa_quest_giver(Creature* creature) : ScriptedAI(creature) { }

    void OnQuestAccept(Player* player, Quest const* quest) override
    {
        if (quest->GetQuestId() == QUEST_PRECIOUS_CARGO)
            PlayerSelfCast(me, player, SPELL_PRECIOUS_CARGO_QUEST_ACCEPT);
    }
};

// 36143 - Gyrochoppa: flies the player over the Alliance ships to Thrall's cage
struct npc_lost_isles_precious_cargo_gyrochoppa : public LostIslesFlightAI
{
    npc_lost_isles_precious_cargo_gyrochoppa(Creature* creature) : LostIslesFlightAI(creature, 21.0f) { }

    void PassengerBoarded(Unit* passenger, int8 /*seatId*/, bool apply) override
    {
        if (apply && passenger->IsPlayer() && !_flightStarted)
        {
            _flightStarted = true;
            StartFlight(passenger->ToPlayer(), GyrochoppaPath);
        }
    }

    void WaypointReached(uint32 waypointId, uint32 /*pathId*/) override
    {
        if (waypointId != GyrochoppaPath.size() - 1)
            return;

        if (Player* player = GetPlayerForEscort())
            CastAt(me, player, SPELL_PRECIOUS_CARGO_KILL_CREDIT);
        me->DespawnOrUnsummon(1s);
    }

private:
    bool _flightStarted = false;
};

// 36145 - Thrall (in the Arcane Cage)
struct npc_lost_isles_thrall_prisoner : public ScriptedAI
{
    npc_lost_isles_thrall_prisoner(Creature* creature) : ScriptedAI(creature) { }

    void MoveInLineOfSight(Unit* who) override
    {
        Player* player = who->ToPlayer();
        if (!player || !me->IsWithinDist(player, 5.0f) || player->GetQuestStatus(QUEST_PRECIOUS_CARGO) != QUEST_STATUS_INCOMPLETE)
            return;

        CreditPlayer(me, player, me->GetEntry());
    }
};

/*######
## Warchief's Revenge (14243)
######*/

enum WarchiefsRevenge
{
    QUEST_WARCHIEFS_REVENGE     = 14243,
    SPELL_WR_QUEST_ACCEPT       = 68408,

    POINT_CYCLONE_START         = 1,
    POINT_CYCLONE_LOOP          = 2,
    POINT_CYCLONE_LEAVE         = 3,
    POINT_CYCLONE_LAND          = 4
};

std::array<Position, 13> const CyclonePath =
{ {
    { 1048.99f, 3860.00f, 33.2749f }, { 1101.95f, 3812.89f, 30.3696f }, { 1067.27f, 3740.67f, 29.7548f }, { 1019.16f, 3777.24f, 32.0205f },
    { 1022.40f, 3865.68f, 32.8839f }, { 978.305f, 3877.43f, 29.1646f }, { 878.821f, 3827.45f, 29.7215f }, { 883.349f, 3910.59f, 26.0531f },
    { 949.782f, 3933.79f, 30.7593f }, { 946.961f, 3842.94f, 34.7302f }, { 954.366f, 3766.00f, 41.9682f }, { 1009.65f, 3791.36f, 35.2096f },
    { 1021.12f, 3834.18f, 36.3348f }
} };

Position const CycloneStartPos = { 1001.373047f, 3832.485840f, 14.062465f };
Position const CycloneLeavePos = { 885.869568f, 3104.882324f, 175.560944f };
Position const CycloneLandPos = { 863.672180f, 2778.023193f, 126.243454f };

// 36161 - Thrall (on the boat)
struct npc_lost_isles_thrall_boat : public ScriptedAI
{
    npc_lost_isles_thrall_boat(Creature* creature) : ScriptedAI(creature) { }

    void OnQuestAccept(Player* player, Quest const* quest) override
    {
        if (quest->GetQuestId() == QUEST_WARCHIEFS_REVENGE)
            PlayerSelfCast(me, player, SPELL_WR_QUEST_ACCEPT);
    }
};

// 36178 - Cyclone of the Elements: circles the Alliance fleet until the player is done, then carries them back
struct npc_lost_isles_warchiefs_revenge_cyclone : public ScriptedAI
{
    npc_lost_isles_warchiefs_revenge_cyclone(Creature* creature) : ScriptedAI(creature) { }

    void AttackStart(Unit* /*who*/) override { }
    void EnterEvadeMode(EvadeReason /*why*/) override { }
    void OnCharmed(bool /*isNew*/) override { }

    void PassengerBoarded(Unit* passenger, int8 /*seatId*/, bool apply) override
    {
        if (!passenger->IsPlayer())
            return;

        if (!apply)
        {
            me->DespawnOrUnsummon(1s);
            return;
        }

        if (_flying)
            return;

        _flying = true;
        me->SetCanFly(true);
        me->SetDisableGravity(true);
        me->SetSpeed(MOVE_FLIGHT, 7.0f);
        me->GetMotionMaster()->MovePoint(POINT_CYCLONE_START, CycloneStartPos, false);
    }

    void MoveToNode()
    {
        me->GetMotionMaster()->MovePoint(POINT_CYCLONE_LOOP, CyclonePath[_node], false);
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type != POINT_MOTION_TYPE)
            return;

        switch (id)
        {
            case POINT_CYCLONE_START:
                MoveToNode();
                break;
            case POINT_CYCLONE_LOOP:
            {
                Player* player = GetPlayerPassenger(me);
                if (player && player->GetQuestStatus(QUEST_WARCHIEFS_REVENGE) == QUEST_STATUS_COMPLETE)
                {
                    me->SetSpeed(MOVE_FLIGHT, 35.0f);
                    me->GetMotionMaster()->MovePoint(POINT_CYCLONE_LEAVE, CycloneLeavePos, false);
                    break;
                }

                _node = (_node + 1) % CyclonePath.size();
                MoveToNode();
                break;
            }
            case POINT_CYCLONE_LEAVE:
                me->GetMotionMaster()->MovePoint(POINT_CYCLONE_LAND, CycloneLandPos, false);
                break;
            case POINT_CYCLONE_LAND:
                if (Vehicle* kit = me->GetVehicleKit())
                    kit->RemoveAllPassengers();
                me->DespawnOrUnsummon(1s);
                break;
            default:
                break;
        }
    }

    void UpdateAI(uint32 /*diff*/) override { }

private:
    uint32 _node = 0;
    bool _flying = false;
};

/*######
## Up, Up & Away! (14244)
######*/

enum UpUpAndAway
{
    QUEST_UP_UP_AND_AWAY            = 14244,

    SPELL_ROCKET_BLAST              = 66110,
    SPELL_SUMMON_CHARACTER_ROCKET   = 68806,
    SPELL_UUAA_KILL_CREDIT          = 68813,
    SPELL_UUAA_SUMMON_GALLYWIX      = 68815,
    SPELL_SUMMON_GALLYWIX_ROCKET    = 68819,

    TALK_SASSY_TRADE_PRINCE         = 0,

    POINT_GALLYWIX_ROCKET           = 1,
    POINT_GALLYWIX_ROCKET_UP        = 2,

    TALK_GALLYWIX_BIGSHOT           = 0,
    TALK_GALLYWIX_CRUSH             = 1,
    TALK_GALLYWIX_MARK_MY_WORDS     = 2
};

Position const GallywixRocketWalkPos = { 869.895996f, 2744.302246f, 122.355782f };
Position const GallywixRocketFlyPos = { 907.387085f, 2662.028320f, 193.833740f };

std::array<Position, 4> const SlingRocketPath =
{ {
    { 893.967f, 2687.62f, 179.202f }, { 910.878f, 2566.45f, 145.732f }, { 924.846f, 2420.48f, 48.903f }, { 930.617f, 2385.13f, 7.11655f }
} };

// 36425 - Sassy Hardwrench (Rocket Sling)
struct npc_lost_isles_sassy_rocket_sling : public ScriptedAI
{
    npc_lost_isles_sassy_rocket_sling(Creature* creature) : ScriptedAI(creature) { }

    void OnQuestAccept(Player* player, Quest const* quest) override
    {
        if (quest->GetQuestId() != QUEST_UP_UP_AND_AWAY)
            return;

        Talk(TALK_SASSY_TRADE_PRINCE, player);
        PlayerSelfCast(me, player, SPELL_UUAA_SUMMON_GALLYWIX);
    }
};

// 36513 - Trade Prince Gallywix: rants at the player and escapes in his own sling rocket
struct npc_lost_isles_gallywix_sling : public ScriptedAI
{
    npc_lost_isles_gallywix_sling(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(WorldObject* summoner) override
    {
        ObjectGuid playerGuid = summoner->GetGUID();
        me->SetReactState(REACT_PASSIVE);
        Talk(TALK_GALLYWIX_BIGSHOT);
        _scheduler
            .Schedule(5s, [this](TaskContext /*context*/) { Talk(TALK_GALLYWIX_CRUSH); })
            .Schedule(10s, [this, playerGuid](TaskContext /*context*/)
            {
                Talk(TALK_GALLYWIX_MARK_MY_WORDS, ObjectAccessor::GetPlayer(*me, playerGuid));
                me->GetMotionMaster()->MovePoint(POINT_GALLYWIX_ROCKET, GallywixRocketWalkPos);
            });
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type != POINT_MOTION_TYPE || id != POINT_GALLYWIX_ROCKET)
            return;

        // His rocket brings its own Gallywix in the seat
        DoCastSelf(SPELL_SUMMON_GALLYWIX_ROCKET, true);
        me->DespawnOrUnsummon();
    }

    void UpdateAI(uint32 diff) override
    {
        _scheduler.Update(diff);
    }

private:
    TaskScheduler _scheduler;
};

// 36514 - Sling Rocket (Trade Prince Gallywix's)
struct npc_lost_isles_gallywix_rocket : public ScriptedAI
{
    npc_lost_isles_gallywix_rocket(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        me->SetReactState(REACT_PASSIVE);
        me->SetCanFly(true);
        me->SetDisableGravity(true);
        me->SetSpeed(MOVE_FLIGHT, 21.0f);
        _scheduler.Schedule(2s, [this](TaskContext /*context*/)
        {
            DoCastSelf(SPELL_ROCKET_BLAST, true);
            me->GetMotionMaster()->MovePoint(POINT_GALLYWIX_ROCKET_UP, GallywixRocketFlyPos, false);
            me->DespawnOrUnsummon(5s);
        });
    }

    void UpdateAI(uint32 diff) override
    {
        _scheduler.Update(diff);
    }

private:
    TaskScheduler _scheduler;
};

// 196439 - Rocket Sling
struct go_lost_isles_rocket_sling : public GameObjectAI
{
    go_lost_isles_rocket_sling(GameObject* go) : GameObjectAI(go) { }

    bool OnGossipSelect(Player* player, uint32 /*menuId*/, uint32 /*gossipListId*/) override
    {
        CloseGossipMenuFor(player);
        if (player->GetQuestStatus(QUEST_UP_UP_AND_AWAY) != QUEST_STATUS_NONE)
            PlayerSelfCast(me, player, SPELL_SUMMON_CHARACTER_ROCKET);
        return true;
    }
};

// 36505 - Sling Rocket: shoots the player across the island
struct npc_lost_isles_sling_rocket : public LostIslesFlightAI
{
    npc_lost_isles_sling_rocket(Creature* creature) : LostIslesFlightAI(creature, 21.0f) { }

    void PassengerBoarded(Unit* passenger, int8 /*seatId*/, bool apply) override
    {
        if (apply && passenger->IsPlayer() && !_flightStarted)
        {
            _flightStarted = true;
            DoCastSelf(SPELL_ROCKET_BLAST, true);
            StartFlight(passenger->ToPlayer(), SlingRocketPath);
        }
    }

    void WaypointReached(uint32 waypointId, uint32 /*pathId*/) override
    {
        if (waypointId != SlingRocketPath.size() - 1)
            return;

        if (Player* player = GetPlayerPassenger(me))
            CastAt(me, player, SPELL_UUAA_KILL_CREDIT);
        me->DespawnOrUnsummon(1s);
    }

private:
    bool _flightStarted = false;
};

/*######
## It's a Town-In-A-Box (14245)
######*/

enum TownInABox
{
    NPC_TOWN_IN_A_BOX_CREDIT = 38024
};

// 71091 - It's A Town-In-A-Box: Town-In-A-Box Plunger - Effect 2
class spell_lost_isles_town_in_a_box_plunger : public SpellScript
{
    void HandleForceCast(SpellEffIndex effIndex)
    {
        // The forced Quest Phase 05 aura belongs to the old phasing; phase_area moves the player on with the quest
        PreventHitDefaultEffect(effIndex);
        if (Player* player = GetCaster()->ToPlayer())
            player->KilledMonsterCredit(NPC_TOWN_IN_A_BOX_CREDIT);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_lost_isles_town_in_a_box_plunger::HandleForceCast, EFFECT_0, SPELL_EFFECT_FORCE_CAST);
    }
};

void AddSC_lost_isles()
{
    // Don't Go Into the Light!, Goblin Escape Pods
    RegisterSpellScript(spell_lost_isles_near_death);
    RegisterCreatureAI(npc_lost_isles_doc_zapnozzle);
    RegisterGameObjectAI(go_lost_isles_goblin_escape_pod);
    RegisterCreatureAI(npc_lost_isles_escape_pod_survivor);

    // Monkey Business, Miner Troubles, Capturing the Unknown
    RegisterCreatureAI(npc_lost_isles_bomb_monkey);
    RegisterCreatureAI(npc_lost_isles_foreman_dampwick);
    RegisterCreatureAI(npc_lost_isles_frightened_miner);
    RegisterSpellScript(spell_lost_isles_ctu_snapflash);
    RegisterSpellScript(spell_lost_isles_ctu_bind_sight);

    // Weed Whacker, Infrared = Infradead, To the Cliffs
    RegisterCreatureAI(npc_lost_isles_weed);
    RegisterSpellScript(spell_lost_isles_weed_whacker);
    RegisterCreatureAI(npc_lost_isles_kilag_gorefang);
    RegisterSpellScript(spell_lost_isles_infrared_orc_scout);
    RegisterCreatureAI(npc_lost_isles_cliff_bastia);

    // Precious Cargo, Meet Me Up Top, Warchief's Revenge
    RegisterCreatureAI(npc_lost_isles_gyrochoppa_quest_giver);
    RegisterCreatureAI(npc_lost_isles_precious_cargo_gyrochoppa);
    RegisterCreatureAI(npc_lost_isles_thrall_prisoner);
    RegisterCreatureAI(npc_lost_isles_thrall_boat);
    RegisterCreatureAI(npc_lost_isles_warchiefs_revenge_cyclone);

    // Up, Up & Away!, It's a Town-In-A-Box
    RegisterCreatureAI(npc_lost_isles_sassy_rocket_sling);
    RegisterCreatureAI(npc_lost_isles_gallywix_sling);
    RegisterCreatureAI(npc_lost_isles_gallywix_rocket);
    RegisterGameObjectAI(go_lost_isles_rocket_sling);
    RegisterCreatureAI(npc_lost_isles_sling_rocket);
    RegisterSpellScript(spell_lost_isles_town_in_a_box_plunger);
}
