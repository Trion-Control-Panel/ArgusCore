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

// Kezan (map 648, zone 4737), the goblin starting zone. Most of the zone is world DB content (quests, phases, SmartAI);
// this file holds the vehicle and event parts of the main quest chain that SmartAI cannot express.

#include "ScriptMgr.h"
#include "Containers.h"
#include "CrossPartitionGuard.h"
#include "GameObject.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "ScriptedEscortAI.h"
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
}

/*######
## Rolling with my Homies (14071)
######*/

enum RollingWithMyHomies
{
    QUEST_ROLLING_WITH_MY_HOMIES            = 14071,
    OBJECTIVE_IZZY_PICKED_UP                = 265516,
    OBJECTIVE_ACE_PICKED_UP                 = 265517,
    OBJECTIVE_GOBBER_PICKED_UP              = 265518,

    NPC_HOT_ROD                             = 34840,
    NPC_IZZY                                = 34890,
    NPC_ACE                                 = 34892,
    NPC_GOBBER                              = 34954,
    NPC_ACE_SUMMON                          = 34957,
    NPC_GOBBER_SUMMON                       = 34958,
    NPC_IZZY_SUMMON                         = 34959,

    SPELL_GENERIC_INVISIBILITY_DETECTION_1  = 49416,
    SPELL_GENERIC_INVISIBILITY_DETECTION_2  = 49417,
    SPELL_GENERIC_INVISIBILITY_DETECTION_3  = 60922,
    SPELL_SUMMON_ACE                        = 66597,
    SPELL_SUMMON_GOBBER                     = 66599,
    SPELL_SUMMON_IZZY                       = 66600,
    SPELL_RESUMMON_ACE                      = 66644,
    SPELL_RESUMMON_GOBBER                   = 66645,
    SPELL_RESUMMON_IZZY                     = 66646,
    SPELL_HOT_ROD_KNOCKBACK                 = 66301,

    SOUND_HOT_ROD_RADIO                     = 23406
};

struct HomieData
{
    uint32 StaticEntry;
    uint32 SummonEntry;
    uint32 ObjectiveId;
    uint32 SummonSpell;
    uint32 ResummonSpell;
    uint32 DetectionSpell;
};

std::array<HomieData, 3> const Homies =
{ {
    { NPC_ACE,    NPC_ACE_SUMMON,    OBJECTIVE_ACE_PICKED_UP,    SPELL_SUMMON_ACE,    SPELL_RESUMMON_ACE,    SPELL_GENERIC_INVISIBILITY_DETECTION_1 },
    { NPC_GOBBER, NPC_GOBBER_SUMMON, OBJECTIVE_GOBBER_PICKED_UP, SPELL_SUMMON_GOBBER, SPELL_RESUMMON_GOBBER, SPELL_GENERIC_INVISIBILITY_DETECTION_2 },
    { NPC_IZZY,   NPC_IZZY_SUMMON,   OBJECTIVE_IZZY_PICKED_UP,   SPELL_SUMMON_IZZY,   SPELL_RESUMMON_IZZY,   SPELL_GENERIC_INVISIBILITY_DETECTION_3 }
} };

HomieData const* GetHomieData(uint32 entry)
{
    for (HomieData const& homie : Homies)
        if (homie.StaticEntry == entry || homie.SummonEntry == entry)
            return &homie;
    return nullptr;
}

// 34840 - Hot Rod (summoned and boarded through the Keys to the Hot Rod, 66393)
struct npc_kezan_hot_rod : public ScriptedAI
{
    npc_kezan_hot_rod(Creature* creature) : ScriptedAI(creature) { }

    void OnCharmed(bool /*isNew*/) override { }

    void PassengerBoarded(Unit* passenger, int8 /*seatId*/, bool apply) override
    {
        Player* player = passenger->ToPlayer();
        if (!player)
            return;

        if (!apply)
        {
            _driverGuid.Clear();
            return;
        }

        _driverGuid = player->GetGUID();
        bool rewarded = player->GetQuestStatus(QUEST_ROLLING_WITH_MY_HOMIES) == QUEST_STATUS_REWARDED;
        for (HomieData const& homie : Homies)
        {
            if (Creature* summon = FindSummonOf(me, homie.SummonEntry, player->GetGUID(), 50.0f))
            {
                // Picked up earlier: back into the car
                DoWithPair(me, summon, [](WorldObject* car, WorldObject* target)
                {
                    target->ToCreature()->EnterVehicle(car->ToUnit());
                });
            }
            else if (rewarded)
            {
                uint32 resummonSpell = homie.ResummonSpell;
                DoWithPair(me, player, [resummonSpell](WorldObject* /*car*/, WorldObject* target)
                {
                    target->ToPlayer()->CastSpell(target, resummonSpell, true);
                });
            }
        }
    }

    void UpdateAI(uint32 diff) override
    {
        if (_driverGuid.IsEmpty())
            return;

        // Kezan citizens in front of a moving car jump out of the way
        if (_knockbackTimer <= diff)
        {
            if (me->isMoving())
                DoCastSelf(SPELL_HOT_ROD_KNOCKBACK, true);
            _knockbackTimer = 500;
        }
        else
            _knockbackTimer -= diff;
    }

private:
    ObjectGuid _driverGuid;
    uint32 _knockbackTimer = 500;
};

// 66299 - Radio
class spell_kezan_hot_rod_radio : public SpellScript
{
    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        if (Player* player = GetCaster()->GetCharmerOrOwnerPlayerOrPlayerItself())
            GetCaster()->PlayDistanceSound(SOUND_HOT_ROD_RADIO, player);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_kezan_hot_rod_radio::HandleHit, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 34890 - Izzy, 34892 - Ace, 34954 - Gobber: picked up when the player drives up to them
struct npc_kezan_homie : public ScriptedAI
{
    npc_kezan_homie(Creature* creature) : ScriptedAI(creature) { }

    void MoveInLineOfSight(Unit* who) override
    {
        if (who->GetEntry() != NPC_HOT_ROD || !me->IsWithinDist(who, 10.0f))
            return;

        Player* player = GetPlayerPassenger(who);
        if (!player || player->GetQuestStatus(QUEST_ROLLING_WITH_MY_HOMIES) != QUEST_STATUS_INCOMPLETE)
            return;

        HomieData const* homie = GetHomieData(me->GetEntry());
        if (!homie || player->IsQuestObjectiveComplete(QUEST_ROLLING_WITH_MY_HOMIES, homie->ObjectiveId))
            return;

        // Line of sight fires again before a deferred pick up has run: the summon check happens where it runs
        DoWithPair(me, player, [homie](WorldObject* /*self*/, WorldObject* target)
        {
            Player* player = target->ToPlayer();
            if (FindSummonOf(player, homie->SummonEntry, player->GetGUID(), 50.0f))
                return;

            player->RemoveAurasDueToSpell(homie->DetectionSpell);
            player->CastSpell(player, homie->SummonSpell, true);
        });
    }
};

// 34957 - Ace, 34958 - Gobber, 34959 - Izzy: the homie the player picked up, credits the pick up and gets in the car
struct npc_kezan_homie_summon : public ScriptedAI
{
    npc_kezan_homie_summon(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(WorldObject* summoner) override
    {
        Player* player = summoner->ToPlayer();
        if (!player)
            return;

        uint32 entry = me->GetEntry();
        DoWithPair(me, player, [entry](WorldObject* /*self*/, WorldObject* target)
        {
            Player* player = target->ToPlayer();
            if (player->GetQuestStatus(QUEST_ROLLING_WITH_MY_HOMIES) == QUEST_STATUS_INCOMPLETE)
                player->KilledMonsterCredit(entry);
        });

        if (Unit* car = player->GetVehicleBase())
            if (car->GetEntry() == NPC_HOT_ROD)
                DoWithPair(me, car, [](WorldObject* self, WorldObject* target)
                {
                    self->ToCreature()->EnterVehicle(target->ToUnit());
                });
    }
};

/*######
## Life of the Party (14113, 14153)
######*/

enum LifeOfTheParty
{
    QUEST_LIFE_OF_THE_PARTY_MALE    = 14113,
    QUEST_LIFE_OF_THE_PARTY_FEMALE  = 14153,

    NPC_PARTYGOER_CREDIT            = 35175,

    SPELL_HAPPY_PARTYGOER           = 66916,
    SPELL_COSMETIC_STUN             = 46957,
    SPELL_COSMETIC_DRUNKEN          = 55664,
    SPELL_FIREWORKS_BLUE            = 66917,
    SPELL_FIREWORKS_GREEN           = 66918,
    SPELL_FIREWORKS_RED             = 66919,
    SPELL_SUMMON_DISCO_BALL         = 66930,
    SPELL_SUMMON_BUCKET             = 66931,

    SPELL_DRINK                     = 66909,
    SPELL_BUCKET                    = 66910,
    SPELL_DANCE                     = 66911,
    SPELL_FIREWORKS                 = 66912,
    SPELL_FOOD                      = 66913,

    SPELL_NEED_DRINK                = 75042,
    SPELL_NEED_BUCKET               = 75044,
    SPELL_NEED_DANCE                = 75046,
    SPELL_NEED_FIREWORKS            = 75048,
    SPELL_NEED_FOOD                 = 75050,

    TALK_NEED_DANCE                 = 0,
    TALK_NEED_BUCKET                = 1,
    TALK_NEED_DRINK                 = 2,
    TALK_NEED_FIREWORKS             = 3,
    TALK_NEED_FOOD                  = 4,
    TALK_DRINK                      = 5,
    TALK_BUCKET                     = 6,
    TALK_DANCE                      = 7,
    TALK_FIREWORKS                  = 8,
    TALK_FOOD                       = 9
};

struct PartygoerNeed
{
    uint32 FixSpell;
    uint32 NeedAura;
    uint8 NeedTalk;
    uint8 ThanksTalk;
};

std::array<PartygoerNeed, 5> const PartygoerNeeds =
{ {
    { SPELL_DRINK,     SPELL_NEED_DRINK,     TALK_NEED_DRINK,     TALK_DRINK     },
    { SPELL_BUCKET,    SPELL_NEED_BUCKET,    TALK_NEED_BUCKET,    TALK_BUCKET    },
    { SPELL_DANCE,     SPELL_NEED_DANCE,     TALK_NEED_DANCE,     TALK_DANCE     },
    { SPELL_FIREWORKS, SPELL_NEED_FIREWORKS, TALK_NEED_FIREWORKS, TALK_FIREWORKS },
    { SPELL_FOOD,      SPELL_NEED_FOOD,      TALK_NEED_FOOD,      TALK_FOOD      }
} };

// 35175 - Kezan Partygoer: wants one of five things; the party ensemble's matching button makes it happy for a while
struct npc_kezan_partygoer : public ScriptedAI
{
    npc_kezan_partygoer(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        _scheduler.CancelAll();
        ApplyNeed();
    }

    void ApplyNeed()
    {
        me->RemoveAurasDueToSpell(SPELL_HAPPY_PARTYGOER);
        _need = urand(0, PartygoerNeeds.size() - 1);
        PartygoerNeed const& need = PartygoerNeeds[_need];
        DoCastSelf(need.NeedAura, true);
        if (need.NeedAura == SPELL_NEED_BUCKET)
        {
            DoCastSelf(SPELL_COSMETIC_STUN, true);
            DoCastSelf(SPELL_COSMETIC_DRUNKEN, true);
        }

        _scheduler.Schedule(10s, 120s, [this](TaskContext context)
        {
            Talk(PartygoerNeeds[_need].NeedTalk);
            context.Repeat(10s, 120s);
        });
    }

    void SpellHit(WorldObject* caster, SpellInfo const* spellInfo) override
    {
        if (me->HasAura(SPELL_HAPPY_PARTYGOER))
            return;

        PartygoerNeed const& need = PartygoerNeeds[_need];
        if (spellInfo->Id != need.FixSpell)
            return;

        Player* player = caster->ToPlayer();
        if (!player || (player->GetQuestStatus(QUEST_LIFE_OF_THE_PARTY_MALE) != QUEST_STATUS_INCOMPLETE
            && player->GetQuestStatus(QUEST_LIFE_OF_THE_PARTY_FEMALE) != QUEST_STATUS_INCOMPLETE))
            return;

        _scheduler.CancelAll();
        me->RemoveAurasDueToSpell(need.NeedAura);
        me->RemoveAurasDueToSpell(SPELL_COSMETIC_STUN);
        me->RemoveAurasDueToSpell(SPELL_COSMETIC_DRUNKEN);
        Talk(need.ThanksTalk, player);
        DoCastSelf(SPELL_HAPPY_PARTYGOER, true);

        if (spellInfo->Id == SPELL_BUCKET)
            DoCastSelf(SPELL_SUMMON_BUCKET, true);
        else if (spellInfo->Id == SPELL_DANCE)
            DoCastSelf(SPELL_SUMMON_DISCO_BALL, true);

        DoWithPair(me, player, [](WorldObject* /*self*/, WorldObject* target)
        {
            target->ToPlayer()->KilledMonsterCredit(NPC_PARTYGOER_CREDIT);
        });

        _scheduler.Schedule(30s, [this](TaskContext /*context*/)
        {
            ApplyNeed();
        });
    }

    void UpdateAI(uint32 diff) override
    {
        _scheduler.Update(diff);
    }

private:
    TaskScheduler _scheduler;
    uint8 _need = 0;
};

// 66912 - Fireworks
class spell_kezan_fireworks : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_FIREWORKS_BLUE, SPELL_FIREWORKS_GREEN, SPELL_FIREWORKS_RED });
    }

    void HandleScript(SpellEffIndex /*effIndex*/)
    {
        GetCaster()->CastSpell(GetCaster(), RAND(SPELL_FIREWORKS_BLUE, SPELL_FIREWORKS_GREEN, SPELL_FIREWORKS_RED), true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_kezan_fireworks::HandleScript, EFFECT_1, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

/*######
## The Great Bank Heist (14122)
######*/

enum GreatBankHeist
{
    NPC_FBOK_VAULT                  = 35486,

    SPELL_VAULT_CRACKING_TOOLSET    = 67476,
    SPELL_BLASTCRACKERS             = 67508,
    SPELL_KAJAMITE_DRILL            = 67522,
    SPELL_EAR_O_SCOPE               = 67524,
    SPELL_INFINIFOLD_LOCKPICK       = 67525,
    SPELL_AMAZING_G_RAY             = 67526,
    SPELL_POWER_CORRECT             = 67493,
    SPELL_POWER_INCORRECT           = 67494,
    SPELL_TIMER                     = 67502,
    SPELL_VAULT_CRACKED             = 67492,

    TALK_VAULT_CLEAR                = 0,
    TALK_VAULT_INTRO_1              = 1,
    TALK_VAULT_INTRO_2              = 2,
    TALK_VAULT_INTRO_3              = 3,
    TALK_VAULT_INTRO_4              = 4,
    TALK_VAULT_CORRECT              = 5,
    TALK_VAULT_TIMED_OUT            = 6,
    TALK_VAULT_INCORRECT            = 7,
    TALK_VAULT_USE_BLASTCRACKERS    = 8,
    TALK_VAULT_USE_EAR_O_SCOPE      = 9,
    TALK_VAULT_USE_LOCKPICK         = 10,
    TALK_VAULT_USE_DRILL            = 11,
    TALK_VAULT_USE_G_RAY            = 12,
    TALK_VAULT_SUCCESS              = 13
};

struct VaultStep
{
    uint32 Spell;
    uint8 Talk;
};

std::array<VaultStep, 5> const VaultSteps =
{ {
    { SPELL_BLASTCRACKERS,      TALK_VAULT_USE_BLASTCRACKERS },
    { SPELL_KAJAMITE_DRILL,     TALK_VAULT_USE_DRILL         },
    { SPELL_EAR_O_SCOPE,        TALK_VAULT_USE_EAR_O_SCOPE   },
    { SPELL_INFINIFOLD_LOCKPICK, TALK_VAULT_USE_LOCKPICK     },
    { SPELL_AMAZING_G_RAY,      TALK_VAULT_USE_G_RAY         }
} };

// 67555 - The Great Bank Heist: Vault Interact
class spell_kezan_great_bank_heist_vault_interact : public SpellScript
{
    void HandleScript(SpellEffIndex /*effIndex*/)
    {
        Player* player = GetCaster()->ToPlayer();
        if (!player || player->GetVehicle())
            return;

        if (TempSummon* vault = player->SummonCreature(NPC_FBOK_VAULT, player->GetPosition(), TEMPSUMMON_MANUAL_DESPAWN, 0s, 0, 0,
            player->GetGUID()))
            player->CastSpell(vault, SPELL_VAULT_CRACKING_TOOLSET, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_kezan_great_bank_heist_vault_interact::HandleScript, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 35486 - First Bank of Kezan Vault: asks for a random tool every few seconds, ten right answers crack it
struct npc_kezan_first_bank_vault : public ScriptedAI
{
    npc_kezan_first_bank_vault(Creature* creature) : ScriptedAI(creature) { }

    void OnCharmed(bool /*isNew*/) override { }

    void PassengerBoarded(Unit* passenger, int8 /*seatId*/, bool apply) override
    {
        if (!apply)
        {
            _scheduler.CancelAll();
            _playerGuid.Clear();
            me->DespawnOrUnsummon(2s);
            return;
        }

        Player* player = passenger->ToPlayer();
        if (!player || !_playerGuid.IsEmpty())
            return;

        _playerGuid = player->GetGUID();
        me->SetMaxPower(POWER_MANA, 100);
        me->SetPower(POWER_MANA, 0);
        me->SetControlled(true, UNIT_STATE_ROOT);

        _scheduler
            .Schedule(1s, [this](TaskContext /*context*/) { VaultTalk(TALK_VAULT_INTRO_1); })
            .Schedule(6s, [this](TaskContext /*context*/) { VaultTalk(TALK_VAULT_INTRO_2); })
            .Schedule(13s, [this](TaskContext /*context*/) { VaultTalk(TALK_VAULT_INTRO_3); })
            .Schedule(20s, [this](TaskContext /*context*/) { VaultTalk(TALK_VAULT_INTRO_4); })
            .Schedule(23s, [this](TaskContext /*context*/) { NextStep(); });
    }

    void NextStep()
    {
        _waitingForTool = false;
        _scheduler.Schedule(1s, [this](TaskContext /*context*/)
        {
            Player* player = GetPlayer();
            if (!player)
                return;

            _step = urand(0, VaultSteps.size() - 1);
            VaultTalk(VaultSteps[_step].Talk);
            CastAt(me, player, SPELL_TIMER);
            _waitingForTool = true;

            _scheduler.Schedule(5s, [this](TaskContext /*context*/)
            {
                VaultTalk(TALK_VAULT_TIMED_OUT);
                NextStep();
            });
        });
    }

    void SpellHit(WorldObject* caster, SpellInfo const* spellInfo) override
    {
        if (!_waitingForTool || caster->GetGUID() != _playerGuid)
            return;

        bool isTool = false;
        for (VaultStep const& step : VaultSteps)
            if (step.Spell == spellInfo->Id)
                isTool = true;
        if (!isTool)
            return;

        _scheduler.CancelAll();
        _waitingForTool = false;
        if (Player* player = caster->ToPlayer())
            DoWithPair(me, player, [](WorldObject* /*self*/, WorldObject* target)
            {
                target->ToPlayer()->RemoveAurasDueToSpell(SPELL_TIMER);
            });

        if (spellInfo->Id != VaultSteps[_step].Spell)
        {
            VaultTalk(TALK_VAULT_INCORRECT);
            DoCastSelf(SPELL_POWER_INCORRECT, true);
            NextStep();
            return;
        }

        VaultTalk(TALK_VAULT_CORRECT);
        DoCastSelf(SPELL_POWER_CORRECT, true);
        if (me->GetPower(POWER_MANA) < 100)
        {
            NextStep();
            return;
        }

        VaultTalk(TALK_VAULT_SUCCESS);
        if (Player* player = caster->ToPlayer())
        {
            CastAt(me, player, SPELL_VAULT_CRACKED);
            DoWithPair(me, player, [](WorldObject* /*self*/, WorldObject* target)
            {
                target->ToPlayer()->KilledMonsterCredit(NPC_FBOK_VAULT);
            });
        }
        me->KillSelf();
    }

    void UpdateAI(uint32 diff) override
    {
        _scheduler.Update(diff);
    }

private:
    Player* GetPlayer() const { return ObjectAccessor::GetPlayer(*me, _playerGuid); }

    void VaultTalk(uint8 id)
    {
        Player* player = GetPlayer();
        if (!player)
            return;

        Talk(id, player);
        Talk(TALK_VAULT_CLEAR, player);
    }

    TaskScheduler _scheduler;
    ObjectGuid _playerGuid;
    uint8 _step = 0;
    bool _waitingForTool = false;
};

/*######
## Waltz Right In (14123)
######*/

enum WaltzRightIn
{
    NPC_MOOK_DISGUISE = 48925
};

// 67435 - Hobart's Ingenious Cap of Mook Foolery: the mook disguise rides the player, who gets its vehicle id
class spell_kezan_hobart_cap_of_mook_foolery : public AuraScript
{
    void AfterApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        Unit* target = GetTarget();
        if (Creature* disguise = target->SummonCreature(NPC_MOOK_DISGUISE, target->GetPosition(), TEMPSUMMON_MANUAL_DESPAWN))
            disguise->EnterVehicle(target);
    }

    void AfterRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        Unit* target = GetTarget();
        if (Creature* disguise = FindSummonOf(target, NPC_MOOK_DISGUISE, target->GetGUID(), 10.0f))
            DoWithPair(target, disguise, [](WorldObject* /*owner*/, WorldObject* summon) { summon->ToCreature()->DespawnOrUnsummon(); });
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_kezan_hobart_cap_of_mook_foolery::AfterApply, EFFECT_1, SPELL_AURA_SET_VEHICLE_ID,
            AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_kezan_hobart_cap_of_mook_foolery::AfterRemove, EFFECT_1, SPELL_AURA_SET_VEHICLE_ID,
            AURA_EFFECT_HANDLE_REAL);
    }
};

/*######
## Liberate the Kaja'mite (14124)
######*/

enum LiberateTheKajamite
{
    QUEST_LIBERATE_THE_KAJAMITE = 14124,
    GO_KAJAMITE_DEPOSIT         = 195488,
    GO_KAJAMITE_CHUNK           = 195492
};

// 67682 - Kablooey Bombs: blows a Kaja'mite Deposit into three lootable chunks
class spell_kezan_kablooey_bombs : public SpellScript
{
    void HandleOpen(SpellEffIndex effIndex)
    {
        PreventHitDefaultEffect(effIndex);

        Player* player = GetCaster()->ToPlayer();
        GameObject* deposit = GetHitGObj();
        if (!player || !deposit || deposit->GetEntry() != GO_KAJAMITE_DEPOSIT || !deposit->isSpawned()
            || player->GetQuestStatus(QUEST_LIBERATE_THE_KAJAMITE) != QUEST_STATUS_INCOMPLETE)
            return;

        for (float offset : { -1.0f, 0.0f, 1.0f })
            player->SummonGameObject(GO_KAJAMITE_CHUNK, deposit->GetPositionX() - 1.0f, deposit->GetPositionY() + offset,
                deposit->GetPositionZ() + 1.0f, 0.0f, QuaternionData(), 60s, GO_SUMMON_TIMED_DESPAWN);

        // The deposit is a world spawn: hide it for a while instead of deleting it
        deposit->DespawnOrUnsummon(0ms, 30s);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_kezan_kablooey_bombs::HandleOpen, EFFECT_0, SPELL_EFFECT_ACTIVATE_OBJECT);
    }
};

/*######
## Kezan Citizen
######*/

// 35063 - Kezan Citizen: wanders the streets and shouts at a Hot Rod that runs it over
struct npc_kezan_citizen : public ScriptedAI
{
    npc_kezan_citizen(Creature* creature) : ScriptedAI(creature) { }

    void JustAppeared() override
    {
        me->GetMotionMaster()->MoveRandom(20.0f);
    }

    void SpellHit(WorldObject* caster, SpellInfo const* spellInfo) override
    {
        if (spellInfo->Id != SPELL_HOT_ROD_KNOCKBACK || !caster->IsUnit())
            return;

        if (roll_chance_i(50))
            Talk(urand(0, 7), caster->ToUnit()->GetCharmerOrOwnerPlayerOrPlayerItself());

        _scheduler.CancelAll();
        _scheduler.Schedule(3s, [this](TaskContext /*context*/)
        {
            me->GetMotionMaster()->MoveRandom(20.0f);
        });
    }

    void UpdateAI(uint32 diff) override
    {
        _scheduler.Update(diff);
        ScriptedAI::UpdateAI(diff);
    }

private:
    TaskScheduler _scheduler;
};

/*######
## 447 (14125)
######*/

enum FourFourSeven
{
    NPC_GASBOT                  = 37598,

    SPELL_GASBOT_GAS_STREAM     = 70256,
    SPELL_GASBOT_EXPLOSION      = 70259,
    SPELL_GASBOT_EXPLOSION_FIRE = 70262,
    SPELL_GASBOT_MASTER         = 70254,

    POINT_GASBOT_HEADQUARTERS   = 1
};

Position const GasbotTargetPos = { -8423.85f, 1365.88f, 104.7f };

// 70253 - 447: AICast Gasbot Master (cast by the Gasbot Control Panel)
class spell_kezan_summon_gasbot : public SpellScript
{
    void HandleScript(SpellEffIndex /*effIndex*/)
    {
        // 447: Summon Gasbot (70252) targets a nearby entry no reference confirms, so the gasbot is summoned directly
        Unit* caster = GetCaster();
        caster->SummonCreature(NPC_GASBOT, caster->GetPosition(), TEMPSUMMON_TIMED_DESPAWN, 60s);
        caster->CastSpell(caster, SPELL_GASBOT_MASTER, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_kezan_summon_gasbot::HandleScript, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 37598 - Gasbot: walks into the KTC Headquarters spraying gas and blows it up
struct npc_kezan_gasbot : public ScriptedAI
{
    npc_kezan_gasbot(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(WorldObject* summoner) override
    {
        _playerGuid = summoner->GetGUID();
        me->SetReactState(REACT_PASSIVE);
        DoCastSelf(SPELL_GASBOT_GAS_STREAM, true);
        _scheduler.Schedule(500ms, [this](TaskContext /*context*/)
        {
            me->GetMotionMaster()->MovePoint(POINT_GASBOT_HEADQUARTERS, GasbotTargetPos);
        });
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type != POINT_MOTION_TYPE || id != POINT_GASBOT_HEADQUARTERS || _done)
            return;

        _done = true;
        DoCastSelf(SPELL_GASBOT_EXPLOSION, true);
        DoCastSelf(SPELL_GASBOT_EXPLOSION_FIRE, true);
        if (Player* player = ObjectAccessor::GetPlayer(*me, _playerGuid))
            DoWithPair(me, player, [](WorldObject* /*self*/, WorldObject* target)
            {
                target->ToPlayer()->KilledMonsterCredit(NPC_GASBOT);
            });
        me->DespawnOrUnsummon(3s);
    }

    void UpdateAI(uint32 diff) override
    {
        _scheduler.Update(diff);
    }

private:
    TaskScheduler _scheduler;
    ObjectGuid _playerGuid;
    bool _done = false;
};

/*######
## Necessary Roughness (24502), Fourth and Goal (24503, 28414)
######*/

enum KezanFootball
{
    QUEST_NECESSARY_ROUGHNESS           = 24502,
    QUEST_FOURTH_AND_GOAL               = 24503,
    QUEST_FOURTH_AND_GOAL_2             = 28414,

    NPC_BILGEWATER_BUCCANEER            = 37179,
    NPC_BILGEWATER_BUCCANEER_2          = 37213,
    NPC_STEAMWHEEDLE_SHARK              = 37114,
    NPC_FOURTH_AND_GOAL_TARGET          = 37203,

    SPELL_DESPAWN_SHARKS                = 69987,
    SPELL_SUMMON_BILGWATER_BUCCANEER_2  = 70075,
    SPELL_GROUND_RUMBLE_EARTHQUAKE      = 78607,
    SPELL_THROW_FOOTBOMB                = 69993,
    SPELL_KICK_FOOTBOMB                 = 70052,
    SPELL_SUMMON_DEATHWING              = 66322,

    POINT_SHARK_RUN                     = 1
};

Position const FourthAndGoalStartPos = { -8250.910156f, 1484.290039f, 41.499901f, 3.124140f };

std::array<Position, 8> const SharkPos =
{ {
    { -8278.00f, 1485.00f, 43.14f, 6.28f },
    { -8285.00f, 1485.00f, 43.90f, 6.28f },
    { -8285.61f, 1489.94f, 43.90f, 6.28f },
    { -8285.76f, 1480.03f, 43.90f, 6.28f },
    { -8290.68f, 1475.38f, 43.95f, 6.28f },
    { -8291.06f, 1480.00f, 43.98f, 6.28f },
    { -8290.98f, 1487.85f, 43.99f, 6.28f },
    { -8290.90f, 1492.98f, 43.90f, 6.28f }
} };

// 24503, 28414 - Fourth and Goal
class quest_kezan_fourth_and_goal : public QuestScript
{
public:
    quest_kezan_fourth_and_goal() : QuestScript("quest_kezan_fourth_and_goal") { }

    void OnQuestStatusChange(Player* player, Quest const* /*quest*/, QuestStatus /*oldStatus*/, QuestStatus newStatus) override
    {
        switch (newStatus)
        {
            case QUEST_STATUS_INCOMPLETE:
                player->ExitVehicle();
                // The player's own event queue: the teleport lands before the field-goal shredder is summoned at the tee
                player->m_Events.AddEventAtOffset([player]()
                {
                    player->NearTeleportTo(FourthAndGoalStartPos);
                    player->m_Events.AddEventAtOffset([player]()
                    {
                        player->CastSpell(player, SPELL_SUMMON_BILGWATER_BUCCANEER_2, true);
                    }, 1s);
                }, 1s);
                break;
            case QUEST_STATUS_COMPLETE:
                player->CastSpell(player, SPELL_GROUND_RUMBLE_EARTHQUAKE, true);
                player->CastSpell(player, SPELL_SUMMON_DEATHWING, true);
                break;
            case QUEST_STATUS_REWARDED:
                player->CastSpell(player, SPELL_GROUND_RUMBLE_EARTHQUAKE, true);
                break;
            default:
                break;
        }
    }
};

// 37179, 37213 - Bilgewater Buccaneer: the shredder of Necessary Roughness (with its sharks) and of Fourth and Goal
struct npc_kezan_bilgewater_buccaneer : public ScriptedAI
{
    npc_kezan_bilgewater_buccaneer(Creature* creature) : ScriptedAI(creature) { }

    void OnCharmed(bool /*isNew*/) override { }

    void IsSummonedBy(WorldObject* summoner) override
    {
        // 70075 has no ride spell of its own
        if (me->GetEntry() != NPC_BILGEWATER_BUCCANEER_2)
            return;

        if (Player* player = summoner->ToPlayer())
            DoWithPair(me, player, [](WorldObject* self, WorldObject* target)
            {
                target->ToPlayer()->EnterVehicle(self->ToUnit());
            });
    }

    void PassengerBoarded(Unit* passenger, int8 /*seatId*/, bool apply) override
    {
        Player* player = passenger->ToPlayer();
        if (!player)
            return;

        if (apply)
        {
            me->SetControlled(true, UNIT_STATE_ROOT);
            if (me->GetEntry() == NPC_BILGEWATER_BUCCANEER && player->GetQuestStatus(QUEST_NECESSARY_ROUGHNESS) == QUEST_STATUS_INCOMPLETE)
                for (Position const& pos : SharkPos)
                    me->SummonCreature(NPC_STEAMWHEEDLE_SHARK, pos, TEMPSUMMON_TIMED_OR_CORPSE_DESPAWN, 120s);
            return;
        }

        DoCastSelf(SPELL_DESPAWN_SHARKS, true);
        me->DespawnOrUnsummon(1s);
    }
};

// 37114 - Steamwheedle Shark: runs at the shredder until a footbomb hits it
struct npc_kezan_steamwheedle_shark : public ScriptedAI
{
    npc_kezan_steamwheedle_shark(Creature* creature) : ScriptedAI(creature) { }

    void JustAppeared() override
    {
        me->SetReactState(REACT_PASSIVE);
        me->SetUninteractible(true);
        me->SetWalk(true);
        _scheduler.Schedule(3s, [this](TaskContext /*context*/)
        {
            me->GetMotionMaster()->MovePoint(POINT_SHARK_RUN, -8260.0f, me->GetPositionY(), me->GetPositionZ());
        });
    }

    void SpellHit(WorldObject* caster, SpellInfo const* spellInfo) override
    {
        if (spellInfo->Id != SPELL_THROW_FOOTBOMB || !me->IsAlive() || !caster->IsUnit())
            return;

        if (Player* player = caster->IsPlayer() ? caster->ToPlayer() : GetPlayerPassenger(caster->ToUnit()))
        {
            ObjectGuid sharkGuid = me->GetGUID();
            DoWithPair(me, player, [sharkGuid](WorldObject* /*self*/, WorldObject* target)
            {
                target->ToPlayer()->KilledMonsterCredit(NPC_STEAMWHEEDLE_SHARK, sharkGuid);
            });
        }

        me->KillSelf();
    }

    void JustReachedHome() override { }

    void UpdateAI(uint32 diff) override
    {
        _scheduler.Update(diff);
    }

private:
    TaskScheduler _scheduler;
};

// 37203 - Fourth And Goal Target: the footbomb kicked through the smokestacks
struct npc_kezan_fourth_and_goal_target : public ScriptedAI
{
    npc_kezan_fourth_and_goal_target(Creature* creature) : ScriptedAI(creature) { }

    void InitializeAI() override
    {
        me->setActive(true);
    }

    void SpellHit(WorldObject* caster, SpellInfo const* spellInfo) override
    {
        if (spellInfo->Id != SPELL_KICK_FOOTBOMB || !caster->IsUnit())
            return;

        if (Player* player = caster->IsPlayer() ? caster->ToPlayer() : GetPlayerPassenger(caster->ToUnit()))
        {
            ObjectGuid targetGuid = me->GetGUID();
            DoWithPair(me, player, [targetGuid](WorldObject* /*self*/, WorldObject* target)
            {
                target->ToPlayer()->KilledMonsterCredit(NPC_FOURTH_AND_GOAL_TARGET, targetGuid);
            });
        }
    }

    void JustReachedHome() override { }
};

// 69987 - Necessary Roughness: Despawn Summoned Steamwheedle Sharks
class spell_kezan_despawn_sharks : public SpellScript
{
    void HandleScript(SpellEffIndex /*effIndex*/)
    {
        if (Creature* shark = GetHitCreature())
            if (TempSummon* summon = shark->ToTempSummon())
                if (summon->GetSummonerGUID() == GetCaster()->GetGUID())
                    shark->DespawnOrUnsummon();
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_kezan_despawn_sharks::HandleScript, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

/*######
## Life Savings (14126)
######*/

enum LifeSavings
{
    NPC_SASSY_HARDWRENCH        = 37680,

    SPELL_LIFE_SAVINGS_COMPLETE = 91847,
    SPELL_LIFE_SAVINGS_TELEPORT = 74100,

    MOVIE_LIFE_SAVINGS          = 22,

    TALK_SASSY_GO_AROUND        = 0,
    TALK_SASSY_OUT_OF_THE_WAY   = 1,
    TALK_SASSY_DOUBLE_CROSSED   = 2
};

// Hot Rod's road from the KTC Headquarters to the docks
std::array<Position, 48> const EndHotRodPath =
{ {
    { -8424.31f, 1334.04f, 102.364f }, { -8395.26f, 1339.11f, 101.928f }, { -8377.55f, 1350.08f, 102.145f }, { -8363.19f, 1347.12f, 100.045f },
    { -8344.14f, 1338.37f, 89.6854f }, { -8320.57f, 1321.89f, 87.9474f }, { -8307.73f, 1313.42f, 84.2066f }, { -8295.22f, 1307.14f, 76.8203f },
    { -8274.81f, 1298.73f, 58.8299f }, { -8250.19f, 1293.47f, 44.3981f }, { -8213.84f, 1291.52f, 31.8984f }, { -8190.75f, 1292.87f, 28.6014f },
    { -8164.21f, 1296.02f, 24.5870f }, { -8140.45f, 1297.16f, 21.0370f }, { -8133.45f, 1297.25f, 20.4148f }, { -8130.83f, 1312.85f, 19.2280f },
    { -8125.35f, 1357.09f, 18.6857f }, { -8122.24f, 1383.68f, 23.6738f }, { -8119.39f, 1402.93f, 21.8595f }, { -8112.72f, 1436.86f, 11.3698f },
    { -8108.13f, 1466.51f, 10.0960f }, { -8119.96f, 1482.16f, 10.4551f }, { -8105.09f, 1496.53f, 9.99180f }, { -8101.60f, 1537.49f, 9.30604f },
    { -8100.56f, 1564.91f, 8.77478f }, { -8099.34f, 1605.21f, 8.71264f }, { -8099.08f, 1633.49f, 8.99040f }, { -8100.52f, 1667.15f, 11.9768f },
    { -8105.33f, 1693.50f, 15.5051f }, { -8122.26f, 1707.98f, 25.4757f }, { -8134.12f, 1724.65f, 32.6605f }, { -8137.79f, 1743.64f, 35.0798f },
    { -8128.81f, 1768.88f, 32.0084f }, { -8111.32f, 1785.55f, 28.8177f }, { -8100.22f, 1798.32f, 31.8748f }, { -8082.41f, 1822.76f, 40.0052f },
    { -8067.03f, 1823.19f, 42.8797f }, { -8041.84f, 1822.83f, 41.9796f }, { -8019.45f, 1822.06f, 32.2842f }, { -7995.66f, 1821.51f, 22.5476f },
    { -7977.23f, 1828.20f, 14.1152f }, { -7961.44f, 1833.92f, 10.3923f }, { -7947.59f, 1835.62f, 6.62476f }, { -7922.40f, 1835.76f, 5.69160f },
    { -7901.27f, 1835.24f, 4.90805f }, { -7881.67f, 1834.74f, 4.18200f }, { -7875.67f, 1835.35f, 9.73849f }, { -7863.19f, 1837.04f, 15.3964f }
} };

// 37676 - Hot Rod: Sassy drives the player to the docks, where Gallywix is waiting
struct npc_kezan_end_hot_rod : public EscortAI
{
    npc_kezan_end_hot_rod(Creature* creature) : EscortAI(creature) { }

    void EnterEvadeMode(EvadeReason /*why*/) override { }
    void OnCharmed(bool /*isNew*/) override { }

    void PassengerBoarded(Unit* passenger, int8 /*seatId*/, bool apply) override
    {
        if (!apply || !passenger->IsPlayer() || _rideStarted)
            return;

        _rideStarted = true;
        me->AddUnitState(UNIT_STATE_IGNORE_PATHFINDING);
        me->SetSpeed(MOVE_RUN, 20.0f);
        for (uint32 i = 0; i < EndHotRodPath.size(); ++i)
            AddWaypoint(i, EndHotRodPath[i].GetPositionX(), EndHotRodPath[i].GetPositionY(), EndHotRodPath[i].GetPositionZ(), true);
        SetDespawnAtEnd(false);
        Start(false, passenger->GetGUID());
    }

    void WaypointReached(uint32 waypointId, uint32 /*pathId*/) override
    {
        switch (waypointId)
        {
            case 3:
                SassyTalk(TALK_SASSY_GO_AROUND);
                break;
            case 13:
                SassyTalk(TALK_SASSY_OUT_OF_THE_WAY);
                break;
            case 46:
                SassyTalk(TALK_SASSY_DOUBLE_CROSSED);
                break;
            case 47:
                me->KillSelf();
                break;
            default:
                break;
        }
    }

private:
    void SassyTalk(uint8 id)
    {
        Vehicle* kit = me->GetVehicleKit();
        if (!kit)
            return;

        Creature* sassy = nullptr;
        for (auto const& [seatId, seat] : kit->Seats)
            if (seat.Passenger.Guid.GetEntry() == NPC_SASSY_HARDWRENCH)
                sassy = ObjectAccessor::GetCreature(*me, seat.Passenger.Guid);

        if (!sassy || !sassy->IsAIEnabled())
            return;

        Player* player = GetPlayerPassenger(me);
        DoWithPair(me, sassy, [id, playerGuid = player ? player->GetGUID() : ObjectGuid::Empty](WorldObject* /*self*/, WorldObject* target)
        {
            Creature* sassy = target->ToCreature();
            sassy->AI()->Talk(id, ObjectAccessor::GetPlayer(*sassy, playerGuid));
        });
    }

    bool _rideStarted = false;
};

// Life Savings: Quest Complete (91847) plays the movie of the yacht's escape; the player wakes up on the Lost Isles
class player_kezan_life_savings : public PlayerScript
{
public:
    player_kezan_life_savings() : PlayerScript("player_kezan_life_savings") { }

    void OnMovieComplete(Player* player, uint32 movieId) override
    {
        if (movieId != MOVIE_LIFE_SAVINGS || !player->HasAura(SPELL_LIFE_SAVINGS_COMPLETE))
            return;

        player->RemoveAurasDueToSpell(SPELL_LIFE_SAVINGS_COMPLETE);
        player->CastSpell(player, SPELL_LIFE_SAVINGS_TELEPORT, true);
    }
};

void AddSC_kezan()
{
    // Rolling with my Homies
    RegisterCreatureAI(npc_kezan_hot_rod);
    RegisterSpellScript(spell_kezan_hot_rod_radio);
    RegisterCreatureAI(npc_kezan_homie);
    RegisterCreatureAI(npc_kezan_homie_summon);
    RegisterCreatureAI(npc_kezan_citizen);

    // Life of the Party
    RegisterCreatureAI(npc_kezan_partygoer);
    RegisterSpellScript(spell_kezan_fireworks);

    // The Great Bank Heist, Waltz Right In, Liberate the Kaja'mite
    RegisterSpellScript(spell_kezan_great_bank_heist_vault_interact);
    RegisterCreatureAI(npc_kezan_first_bank_vault);
    RegisterSpellScript(spell_kezan_hobart_cap_of_mook_foolery);
    RegisterSpellScript(spell_kezan_kablooey_bombs);

    // 447
    RegisterSpellScript(spell_kezan_summon_gasbot);
    RegisterCreatureAI(npc_kezan_gasbot);

    // Necessary Roughness, Fourth and Goal
    new quest_kezan_fourth_and_goal();
    RegisterCreatureAI(npc_kezan_bilgewater_buccaneer);
    RegisterCreatureAI(npc_kezan_steamwheedle_shark);
    RegisterCreatureAI(npc_kezan_fourth_and_goal_target);
    RegisterSpellScript(spell_kezan_despawn_sharks);

    // Life Savings
    RegisterCreatureAI(npc_kezan_end_hot_rod);
    new player_kezan_life_savings();
}
