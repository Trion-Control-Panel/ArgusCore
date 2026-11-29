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
 * Duskhaven (map 654, zone 4714): the worgen starting zone from Last Chance at Humanity (14375) to Alas, Gilneas! (14467).
 *
 * Map 654 is an open-world map, so it can be partitioned: every touch of an object other than `me` (a player's quest
 * credit, another unit's auras or vehicle seat) goes through DoWithPair below. Combat (AttackStart), spells cast by `me`
 * and vehicle seats are guarded by the engine itself. Quest accept/reward hooks run from a packet handler, which never
 * overlaps a map update, so they act directly.
 *
 * Phases are driven by spell_area (68481 -> 68482 -> 68483, 69077 for Greymane Manor), not by the scripts.
 */

#include "ScriptMgr.h"
#include "CombatAI.h"
#include "CrossPartitionGuard.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "QuestDef.h"
#include "ScriptedCreature.h"
#include "SpellInfo.h"
#include "SpellScript.h"
#include "TemporarySummon.h"
#include "Vehicle.h"
#include "World.h"

// Map Partitioning (map 654 can be partitioned): `action(a, b)` runs at once when this thread may touch both objects,
// otherwise at the serial barrier with both found again by GUID (dropped if either has left the world by then). The
// action captures values only.
template <typename Action>
static void DoWithPair(WorldObject* a, WorldObject* b, Action action)
{
    if (!Trinity::MapPartitioning::GuardAndDeferCrossPartitionPair(a->GetMap(), a, b, false, action))
        action(a, b);
}

static void CreditPlayerFrom(WorldObject* from, Player* player, uint32 credit)
{
    DoWithPair(from, player, [credit](WorldObject* /*from*/, WorldObject* target)
    {
        target->ToPlayer()->KilledMonsterCredit(credit);
    });
}

enum DuskhavenData
{
    // Quest 14375 - Last Chance at Humanity
    QUEST_LAST_CHANCE_AT_HUMANITY       = 14375,
    SPELL_CURSE_OF_THE_WORGEN           = 68630,
    SPELL_FORCECAST_SUMMON_GODFREY      = 68635,
    SPELL_FORCECAST_SUMMON_GREYMANE     = 68636,
    SPELL_WORGEN_INTRO_COMPLETION       = 68638,
    SAY_CURSE_KRENNAN                   = 0,
    SAY_CURSE_GODFREY                   = 0,
    SAY_CURSE_GREYMANE_PROTOCOL         = 0,
    SAY_CURSE_GREYMANE_POTION           = 1,

    // Quests 14313 Among Humans Again / 14319 Further Treatment
    QUEST_AMONG_HUMANS_AGAIN            = 14313,
    QUEST_FURTHER_TREATMENT             = 14319,
    NPC_GWEN_ARMSTEAD_DUSKHAVEN         = 34571,
    SAY_GWEN_WELCOME_BACK               = 0,
    SAY_KRENNAN_CAUTION                 = 0,

    // Quest 14321 - Invasion
    QUEST_INVASION                      = 14321,
    SPELL_FORCECAST_SUMMON_ASSASSIN     = 68492,

    // Quest 14348 - You Can't Take 'Em Alone
    NPC_HORRID_ABOMINATION_CREDIT       = 36233,
    SPELL_KEG_PLACED                    = 68555,
    SPELL_ABOMINATION_KILL_ME           = 68558,
    SPELL_LIAM_SHOOT                    = 68559,
    SPELL_RANDOM_CIRCUMFERENCE_POISON   = 42266,
    SPELL_RANDOM_CIRCUMFERENCE_BONE     = 42267,
    SPELL_RANDOM_CIRCUMFERENCE_BONE_2   = 42274,
    SPELL_HORRID_ABOMINATION_EXPLOSION  = 68560,
    SPELL_RESTITCHING                   = 68864,
    SAY_ABOMINATION_KEG                 = 0,

    // Quest 14368 - Save the Children!
    SPELL_SAVE_JAMES                    = 68596,
    SPELL_SAVE_CYNTHIA                  = 68597,
    SPELL_SAVE_ASHLEY                   = 68598,
    NPC_CYNTHIA                         = 36287,
    NPC_ASHLEY                          = 36288,
    NPC_JAMES                           = 36289,
    SAY_CHILD_RESCUED                   = 0,

    // Quest 14382 - Two By Sea
    NPC_FORSAKEN_MACHINIST              = 36292,
    SPELL_LAUNCH_TAKE_SEAT              = 96114,
    SPELL_LAUNCH_PERIODIC               = 96185,
    SPELL_LAUNCH_PASSENGER              = 66251,
    SAY_CATAPULT_RETURN                 = 0,

    // Quest 14395 - Gasping for Breath
    NPC_PRINCE_LIAM_GREYMANE_SHORE      = 36451,
    NPC_DROWNING_WATCHMAN_CREDIT        = 36450,
    SPELL_RESCUE_DROWNING_WATCHMAN      = 68735,
    SPELL_DROWNING                      = 68730,
    SPELL_RIDE_VEHICLE_HARDCODED        = 46598,
    SAY_WATCHMAN_THANKS                 = 0,

    // Quest 14416 - The Hungry Ettin
    NPC_LORNA_CROWLEY_ORCHARD           = 36457,
    NPC_MOUNTAIN_HORSE_CREDIT           = 36560,

    // Quest 14467 - Alas, Gilneas!
    QUEST_ALAS_GILNEAS                  = 14467,
    CINEMATIC_KING_GREYMANES_TELESCOPE  = 167        // King Greymane's Telescope (197334) camera, not spawned in any dump
};

/*######
## Quest 14375 - Last Chance at Humanity
######*/

// Curse of the Worgen (68630) triggers 69123, which summons Krennan (36331) for the player only. Krennan makes the player
// summon Godfrey (68635 -> 68632, 36330) and Genn (68636 -> 68634, 36332); Genn then offers the quest. The quest's reward
// spell (68639) ends with Worgen Intro Completion (68638), which despawns the three.
Position const KrennanCursePos  = { -1819.53f, 2291.25f, 42.3269f };
Position const GreymaneCursePos = { -1821.09f, 2292.6f, 42.2336f };

// 36331 - Krennan Aranas
struct npc_gilneas_krennan_aranas_curse : public ScriptedAI
{
    npc_gilneas_krennan_aranas_curse(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(WorldObject* summoner) override
    {
        if (summoner->GetTypeId() != TYPEID_PLAYER)
            return;

        _playerGuid = summoner->GetGUID();
        me->SetWalk(true);
        _events.ScheduleEvent(EVENT_CURSE_MOVE, 1200ms);
        _events.ScheduleEvent(EVENT_CURSE_TALK, 6500ms);
        _events.ScheduleEvent(EVENT_CURSE_GODFREY, 11200ms);
        _events.ScheduleEvent(EVENT_CURSE_GREYMANE, 19600ms);
    }

    void SpellHit(WorldObject* /*caster*/, SpellInfo const* spellInfo) override
    {
        if (spellInfo->Id == SPELL_WORGEN_INTRO_COMPLETION)
            me->DespawnOrUnsummon();
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            Player* player = ObjectAccessor::GetPlayer(*me, _playerGuid);
            switch (eventId)
            {
                case EVENT_CURSE_MOVE:
                    me->GetMotionMaster()->MovePoint(0, KrennanCursePos);
                    break;
                case EVENT_CURSE_TALK:
                    Talk(SAY_CURSE_KRENNAN, player);
                    break;
                case EVENT_CURSE_GODFREY:
                    if (player)
                        DoCast(player, SPELL_FORCECAST_SUMMON_GODFREY, true);
                    break;
                case EVENT_CURSE_GREYMANE:
                    if (player)
                        DoCast(player, SPELL_FORCECAST_SUMMON_GREYMANE, true);
                    break;
                default:
                    break;
            }
        }
    }

private:
    enum
    {
        EVENT_CURSE_MOVE = 1,
        EVENT_CURSE_TALK,
        EVENT_CURSE_GODFREY,
        EVENT_CURSE_GREYMANE
    };

    EventMap _events;
    ObjectGuid _playerGuid;
};

// 36330 - Lord Godfrey
struct npc_gilneas_lord_godfrey_curse : public ScriptedAI
{
    npc_gilneas_lord_godfrey_curse(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(WorldObject* summoner) override
    {
        _playerGuid = summoner->GetGUID();
        _events.ScheduleEvent(EVENT_CURSE_TALK, 6500ms);
    }

    void SpellHit(WorldObject* /*caster*/, SpellInfo const* spellInfo) override
    {
        if (spellInfo->Id == SPELL_WORGEN_INTRO_COMPLETION)
            me->DespawnOrUnsummon();
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        if (_events.ExecuteEvent() == EVENT_CURSE_TALK)
            Talk(SAY_CURSE_GODFREY, ObjectAccessor::GetPlayer(*me, _playerGuid));
    }

private:
    enum
    {
        EVENT_CURSE_TALK = 1
    };

    EventMap _events;
    ObjectGuid _playerGuid;
};

// 36332 - King Genn Greymane (gives and ends Last Chance at Humanity)
struct npc_gilneas_king_genn_greymane_curse : public ScriptedAI
{
    npc_gilneas_king_genn_greymane_curse(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(WorldObject* summoner) override
    {
        _playerGuid = summoner->GetGUID();
        me->RemoveNpcFlag(UNIT_NPC_FLAG_QUESTGIVER);
        me->SetWalk(true);
        _events.ScheduleEvent(EVENT_CURSE_MOVE, 400ms);
        _events.ScheduleEvent(EVENT_CURSE_PROTOCOL, 11400ms);
        _events.ScheduleEvent(EVENT_CURSE_POTION, 21s);
        _events.ScheduleEvent(EVENT_CURSE_OFFER, 24600ms);
    }

    void SpellHit(WorldObject* /*caster*/, SpellInfo const* spellInfo) override
    {
        if (spellInfo->Id == SPELL_WORGEN_INTRO_COMPLETION)
            me->DespawnOrUnsummon();
    }

    // The reward spell (68639) is cast by the quest itself; only the curse has to go
    void OnQuestReward(Player* player, Quest const* quest, LootItemType /*type*/, uint32 /*opt*/) override
    {
        if (quest->GetQuestId() == QUEST_LAST_CHANCE_AT_HUMANITY)
            player->RemoveAurasDueToSpell(SPELL_CURSE_OF_THE_WORGEN);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            Player* player = ObjectAccessor::GetPlayer(*me, _playerGuid);
            switch (eventId)
            {
                case EVENT_CURSE_MOVE:
                    me->GetMotionMaster()->MovePoint(0, GreymaneCursePos);
                    break;
                case EVENT_CURSE_PROTOCOL:
                    me->SetFacingTo(1.32645f);
                    Talk(SAY_CURSE_GREYMANE_PROTOCOL, player);
                    break;
                case EVENT_CURSE_POTION:
                    Talk(SAY_CURSE_GREYMANE_POTION, player);
                    break;
                case EVENT_CURSE_OFFER:
                    me->SetFacingTo(5.49779f);
                    me->SetNpcFlag(UNIT_NPC_FLAG_QUESTGIVER);
                    break;
                default:
                    break;
            }
        }
    }

private:
    enum
    {
        EVENT_CURSE_MOVE = 1,
        EVENT_CURSE_PROTOCOL,
        EVENT_CURSE_POTION,
        EVENT_CURSE_OFFER
    };

    EventMap _events;
    ObjectGuid _playerGuid;
};

// 68638 - Worgen Intro Completion: effect 1 (entries from conditions) only despawns the caster's own scene
class spell_gilneas_worgen_intro_completion : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        ObjectGuid casterGuid = GetCaster()->GetGUID();
        targets.remove_if([casterGuid](WorldObject* target)
        {
            Unit* unit = target->ToUnit();
            TempSummon* summon = unit ? unit->ToTempSummon() : nullptr;
            return !summon || summon->GetSummonerGUID() != casterGuid;
        });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_gilneas_worgen_intro_completion::FilterTargets, EFFECT_1, TARGET_UNIT_SRC_AREA_ENTRY);
    }
};

/*######
## Quests 14313 Among Humans Again / 14319 Further Treatment
######*/

// 36132 - Krennan Aranas (Duskhaven)
struct npc_gilneas_krennan_aranas_duskhaven : public ScriptedAI
{
    npc_gilneas_krennan_aranas_duskhaven(Creature* creature) : ScriptedAI(creature) { }

    void OnQuestReward(Player* player, Quest const* quest, LootItemType /*type*/, uint32 /*opt*/) override
    {
        if (quest->GetQuestId() != QUEST_AMONG_HUMANS_AGAIN && quest->GetQuestId() != QUEST_FURTHER_TREATMENT)
            return;

        if (Creature* gwen = me->FindNearestCreature(NPC_GWEN_ARMSTEAD_DUSKHAVEN, 40.0f))
            if (gwen->IsAIEnabled())
                gwen->AI()->Talk(SAY_GWEN_WELCOME_BACK, player);

        _events.ScheduleEvent(EVENT_KRENNAN_CAUTION, 6s);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        if (_events.ExecuteEvent() == EVENT_KRENNAN_CAUTION)
            Talk(SAY_KRENNAN_CAUTION);

        UpdateVictim();
    }

private:
    enum
    {
        EVENT_KRENNAN_CAUTION = 1
    };

    EventMap _events;
};

/*######
## Quest 14321 - Invasion
######*/

// 36205 - Slain Watchman: accepting the quest makes the player summon a Forsaken Assassin (68492 -> 68491, 36207)
struct npc_gilneas_slain_watchman : public ScriptedAI
{
    npc_gilneas_slain_watchman(Creature* creature) : ScriptedAI(creature) { }

    void OnQuestAccept(Player* player, Quest const* quest) override
    {
        if (quest->GetQuestId() == QUEST_INVASION)
            DoCast(player, SPELL_FORCECAST_SUMMON_ASSASSIN, true);
    }

    void UpdateAI(uint32 /*diff*/) override { }
};

/*######
## Quest 14348 - You Can't Take 'Em Alone
######*/

// 36231 - Horrid Abomination: cannot be killed outright (it restitches). A keg (69094 -> 68555) makes it call for
// Prince Liam's shot (68558, Liam 36140 by condition); his Shoot (68559) blows it up and counts.
struct npc_gilneas_horrid_abomination : public ScriptedAI
{
    npc_gilneas_horrid_abomination(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        _events.Reset();
        _playerGuid.Clear();
        _kegged = false;
        _exploded = false;
    }

    void SpellHit(WorldObject* caster, SpellInfo const* spellInfo) override
    {
        if (spellInfo->Id == SPELL_KEG_PLACED)
        {
            Player* player = caster->ToPlayer();
            if (!player || _kegged)
                return;

            _kegged = true;
            _playerGuid = player->GetGUID();
            Talk(SAY_ABOMINATION_KEG);
            me->AttackStop();
            me->SetReactState(REACT_PASSIVE);
            me->GetMotionMaster()->Clear();
            me->StopMoving();
            _events.ScheduleEvent(EVENT_CALL_FOR_SHOT, 2s);
            // Liam stands in Duskhaven; an abomination out of his sight still goes off
            _events.ScheduleEvent(EVENT_EXPLODE, 5s);
        }
        else if (spellInfo->Id == SPELL_LIAM_SHOOT && _kegged)
            Explode();
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        if (damage < me->GetHealth())
            return;

        damage = 0;
        if (!me->HasUnitState(UNIT_STATE_CASTING) && !me->HasAura(SPELL_RESTITCHING))
            DoCastSelf(SPELL_RESTITCHING);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_CALL_FOR_SHOT:
                    DoCastAOE(SPELL_ABOMINATION_KILL_ME, true);
                    break;
                case EVENT_EXPLODE:
                    Explode();
                    break;
                default:
                    break;
            }
        }

        if (!_kegged)
            UpdateVictim();
    }

private:
    void Explode()
    {
        if (_exploded)
            return;

        _exploded = true;
        _events.Reset();

        if (Player* player = ObjectAccessor::GetPlayer(*me, _playerGuid))
            CreditPlayerFrom(me, player, NPC_HORRID_ABOMINATION_CREDIT);

        me->RemoveAurasDueToSpell(SPELL_KEG_PLACED);
        for (uint8 i = 0; i < 11; ++i)
            DoCastSelf(SPELL_RANDOM_CIRCUMFERENCE_POISON, true);
        for (uint8 i = 0; i < 6; ++i)
            DoCastSelf(SPELL_RANDOM_CIRCUMFERENCE_BONE, true);
        for (uint8 i = 0; i < 4; ++i)
            DoCastSelf(SPELL_RANDOM_CIRCUMFERENCE_BONE_2, true);
        DoCastSelf(SPELL_HORRID_ABOMINATION_EXPLOSION, true);
        me->SetUninteractible(true);
        me->DespawnOrUnsummon(5s);
    }

    enum
    {
        EVENT_CALL_FOR_SHOT = 1,
        EVENT_EXPLODE
    };

    EventMap _events;
    ObjectGuid _playerGuid;
    bool _kegged = false;
    bool _exploded = false;
};

// 36140 - Prince Liam Greymane (Duskhaven): shoots the abomination that called for it
struct npc_gilneas_prince_liam_greymane_duskhaven : public ScriptedAI
{
    npc_gilneas_prince_liam_greymane_duskhaven(Creature* creature) : ScriptedAI(creature) { }

    void SpellHit(WorldObject* caster, SpellInfo const* spellInfo) override
    {
        if (spellInfo->Id != SPELL_ABOMINATION_KILL_ME)
            return;

        if (Unit* abomination = caster->ToUnit())
            DoCast(abomination, SPELL_LIAM_SHOOT, true);
    }

    void UpdateAI(uint32 /*diff*/) override
    {
        UpdateVictim();
    }
};

/*######
## Quest 14368 - Save the Children!
######*/

// 68596 Save James, 68597 Save Cynthia, 68598 Save Ashley (spellclick): the player says the line in the dummy's base
// points (a broadcast text) and gets the child's credit
class spell_gilneas_save_the_children : public SpellScript
{
    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Player* player = GetCaster()->ToPlayer();
        Creature* child = GetHitCreature();
        if (!player || !child)
            return;

        player->Talk(uint32(GetEffectInfo().BasePoints), CHAT_MSG_SAY, sWorld->getFloatConfig(CONFIG_LISTEN_RANGE_SAY), child);
        player->KilledMonsterCredit(child->GetEntry());
    }

    void Register() override
    {
        if (m_scriptSpellId == SPELL_SAVE_JAMES)
            OnEffectHitTarget += SpellEffectFn(spell_gilneas_save_the_children::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
        else
            OnEffectHitTarget += SpellEffectFn(spell_gilneas_save_the_children::HandleDummy, EFFECT_1, SPELL_EFFECT_DUMMY);
    }
};

// Where the children run to (the Allens' basement next to Allen Farmstead)
Position const JamesEscapePos = { -1913.021f, 2558.333f, 1.511007f };
Position const AshleyEscapePos[] =
{
    { -1923.283f, 2552.308f, 12.73581f },
    { -1920.023f, 2558.055f, 7.076692f }
};
Position const CynthiaEscapePos[] =
{
    { -1969.23f,  2517.465f, 2.580818f },
    { -1947.472f, 2515.521f, 2.318746f },
    { -1926.536f, 2519.312f, 2.246772f }
};

// 36287 Cynthia, 36288 Ashley, 36289 James
struct npc_gilneas_allens_child : public ScriptedAI
{
    npc_gilneas_allens_child(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        _events.Reset();
        _playerGuid.Clear();
        _rescued = false;
        if (me->GetEntry() == NPC_CYNTHIA)
            _events.ScheduleEvent(EVENT_CRY, 1s);
    }

    void SpellHit(WorldObject* caster, SpellInfo const* spellInfo) override
    {
        if (_rescued)
            return;

        if (spellInfo->Id != SPELL_SAVE_JAMES && spellInfo->Id != SPELL_SAVE_CYNTHIA && spellInfo->Id != SPELL_SAVE_ASHLEY)
            return;

        _rescued = true;
        _playerGuid = caster->GetGUID();
        me->SetUninteractible(true);
        _events.CancelEvent(EVENT_CRY);
        _events.ScheduleEvent(EVENT_TALK_RESCUED, 2500ms);
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type != POINT_MOTION_TYPE)
            return;

        if (id == POINT_BASEMENT_1)
        {
            if (me->GetEntry() == NPC_ASHLEY)
                me->GetMotionMaster()->MovePoint(0, AshleyEscapePos[1]);
            else
                me->GetMotionMaster()->MovePoint(POINT_BASEMENT_2, CynthiaEscapePos[1]);
        }
        else if (id == POINT_BASEMENT_2)
            me->GetMotionMaster()->MovePoint(0, CynthiaEscapePos[2]);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_TALK_RESCUED:
                    Talk(SAY_CHILD_RESCUED, ObjectAccessor::GetPlayer(*me, _playerGuid));
                    _events.ScheduleEvent(EVENT_RUN_TO_BASEMENT, me->GetEntry() == NPC_JAMES ? 3600ms : 2300ms);
                    break;
                case EVENT_RUN_TO_BASEMENT:
                    RunToBasement();
                    break;
                case EVENT_CRY:
                    me->HandleEmoteCommand(EMOTE_ONESHOT_CRY);
                    _events.Repeat(1s, 1500ms);
                    break;
                default:
                    break;
            }
        }
    }

private:
    // The children are also spawned at Hammond Farmstead, far from the basement: those just go
    void RunToBasement()
    {
        Position const& firstPoint = me->GetEntry() == NPC_JAMES ? JamesEscapePos
            : (me->GetEntry() == NPC_ASHLEY ? AshleyEscapePos[0] : CynthiaEscapePos[0]);
        if (!me->IsWithinDist2d(&firstPoint, 60.0f))
        {
            me->DespawnOrUnsummon(1s);
            return;
        }

        switch (me->GetEntry())
        {
            case NPC_JAMES:
                me->GetMotionMaster()->MovePoint(0, JamesEscapePos);
                me->DespawnOrUnsummon(5200ms);
                break;
            case NPC_ASHLEY:
                me->GetMotionMaster()->MovePoint(POINT_BASEMENT_1, AshleyEscapePos[0]);
                me->DespawnOrUnsummon(3800ms);
                break;
            default:
                me->GetMotionMaster()->MovePoint(POINT_BASEMENT_1, CynthiaEscapePos[0]);
                me->DespawnOrUnsummon(8500ms);
                break;
        }
    }

    enum
    {
        EVENT_TALK_RESCUED = 1,
        EVENT_RUN_TO_BASEMENT,
        EVENT_CRY,

        POINT_BASEMENT_1 = 1,
        POINT_BASEMENT_2
    };

    EventMap _events;
    ObjectGuid _playerGuid;
    bool _rescued = false;
};

/*######
## Quest 14382 - Two By Sea
######*/

// 36283 - Forsaken Catapult: unusable while its Forsaken Machinist (36292, accessory) is aboard. Its Launch (68659)
// moves the driver to the launch seat (96114); being hit by 96114 starts 96185, whose 66251 throws the passenger to
// the point aimed with Launch.
struct npc_gilneas_forsaken_catapult : public VehicleAI
{
    npc_gilneas_forsaken_catapult(Creature* creature) : VehicleAI(creature) { }

    void SetLaunchDestination(Position const& pos)
    {
        _launchDest = pos;
    }

    void PassengerBoarded(Unit* passenger, int8 /*seatId*/, bool apply) override
    {
        if (passenger->GetEntry() == NPC_FORSAKEN_MACHINIST)
        {
            if (apply)
            {
                me->SetUninteractible(true);
                DoWithPair(me, passenger, [](WorldObject* /*catapult*/, WorldObject* target)
                {
                    Creature* machinist = target->ToCreature();
                    machinist->SetUninteractible(false);
                    machinist->SetReactState(REACT_PASSIVE);
                });
            }
            else
            {
                // The machinist is dead: the catapult is free for the taking
                me->SetUninteractible(false);
                me->SetFaction(FACTION_FRIENDLY);
            }
            return;
        }

        if (passenger->GetTypeId() != TYPEID_PLAYER)
            return;

        if (apply)
            _events.RescheduleEvent(EVENT_CHECK_LEASH, 2s);
        else
            me->DespawnOrUnsummon(9s);
    }

    void SpellHit(WorldObject* /*caster*/, SpellInfo const* spellInfo) override
    {
        if (spellInfo->Id == SPELL_LAUNCH_TAKE_SEAT)
            DoCastSelf(SPELL_LAUNCH_PERIODIC, true);
    }

    void SpellHitTarget(WorldObject* target, SpellInfo const* spellInfo) override
    {
        if (spellInfo->Id != SPELL_LAUNCH_PASSENGER)
            return;

        Unit* passenger = target->ToUnit();
        if (!passenger || passenger->GetVehicleBase() != me)
            return;

        me->RemoveAurasDueToSpell(SPELL_LAUNCH_PERIODIC);
        Optional<Position> dest = _launchDest;
        DoWithPair(me, passenger, [dest](WorldObject* /*catapult*/, WorldObject* launched)
        {
            Unit* unit = launched->ToUnit();
            Position exitPos = unit->GetPosition();
            exitPos.m_positionZ += 6.0f;
            unit->ExitVehicle(&exitPos);
            if (dest)
                unit->GetMotionMaster()->MoveJump(*dest, 58.62504f, 12.75955f);
        });
    }

    void UpdateAI(uint32 diff) override
    {
        VehicleAI::UpdateAI(diff);

        _events.Update(diff);

        if (_events.ExecuteEvent() != EVENT_CHECK_LEASH)
            return;

        Vehicle* vehicle = me->GetVehicleKit();
        Unit* driver = vehicle ? vehicle->GetPassenger(0) : nullptr;
        if (!driver || driver->GetTypeId() != TYPEID_PLAYER)
            return;

        if (me->IsWithinDist2d(&me->GetHomePosition(), LeashDistance))
        {
            _warned = false;
            _events.Repeat(2s);
        }
        else if (!_warned)
        {
            Talk(SAY_CATAPULT_RETURN, driver);
            _warned = true;
            _events.Repeat(10s);
        }
        else
        {
            vehicle->RemoveAllPassengers();
            me->DespawnOrUnsummon(1s);
        }
    }

private:
    static constexpr float LeashDistance = 80.0f;

    enum
    {
        EVENT_CHECK_LEASH = 1
    };

    EventMap _events;
    Optional<Position> _launchDest;
    bool _warned = false;
};

// 68659 - Launch (catapult action bar): remembers the point aimed at for the throw that follows
class spell_gilneas_catapult_launch : public SpellScript
{
    void StoreDestination(SpellEffIndex /*effIndex*/)
    {
        Creature* catapult = GetCaster()->ToCreature();
        WorldLocation const* dest = GetExplTargetDest();
        if (!catapult || !dest)
            return;

        if (npc_gilneas_forsaken_catapult* catapultAI = CAST_AI(npc_gilneas_forsaken_catapult, catapult->AI()))
            catapultAI->SetLaunchDestination(dest->GetPosition());
    }

    void Register() override
    {
        OnEffectLaunch += SpellEffectFn(spell_gilneas_catapult_launch::StoreDestination, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

/*######
## Quest 14395 - Gasping for Breath
######*/

// 36440 - Drowning Watchman: Rescue Drowning Watchman (68735, spellclick) makes the player a vehicle (520); the
// watchman climbs on and counts once carried out of the water next to Prince Liam (36451).
struct npc_gilneas_drowning_watchman : public ScriptedAI
{
    npc_gilneas_drowning_watchman(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        _events.Reset();
        _playerGuid.Clear();
        _rescued = false;
        _saved = false;
    }

    void SpellHit(WorldObject* caster, SpellInfo const* spellInfo) override
    {
        if (spellInfo->Id != SPELL_RESCUE_DROWNING_WATCHMAN || _rescued || caster->GetTypeId() != TYPEID_PLAYER)
            return;

        _rescued = true;
        _playerGuid = caster->GetGUID();
        me->RemoveNpcFlag(UNIT_NPC_FLAG_SPELLCLICK);
        me->RemoveAurasDueToSpell(SPELL_DROWNING);
        // The vehicle the spell gives the player has to exist before boarding it
        _events.ScheduleEvent(EVENT_BOARD_PLAYER, 500ms);
        _events.ScheduleEvent(EVENT_CHECK_SHORE, 1500ms);
        _events.ScheduleEvent(EVENT_GIVE_UP, 1min);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_BOARD_PLAYER:
                    if (Player* player = ObjectAccessor::GetPlayer(*me, _playerGuid))
                        DoCast(player, SPELL_RIDE_VEHICLE_HARDCODED, true);
                    break;
                case EVENT_CHECK_SHORE:
                {
                    Unit* base = me->GetVehicleBase();
                    Player* player = base ? base->ToPlayer() : nullptr;
                    if (!player)
                    {
                        me->DespawnOrUnsummon(1s);
                        break;
                    }

                    if (me->GetPositionZ() > 0.75f && me->FindNearestCreature(NPC_PRINCE_LIAM_GREYMANE_SHORE, 15.0f))
                    {
                        Save(player);
                        break;
                    }

                    _events.Repeat(1s);
                    break;
                }
                case EVENT_GIVE_UP:
                    if (Player* player = ObjectAccessor::GetPlayer(*me, _playerGuid))
                        ReleaseFrom(player);
                    me->DespawnOrUnsummon(1s);
                    break;
                case EVENT_KNEEL:
                    me->SetStandState(UNIT_STAND_STATE_KNEEL);
                    break;
                default:
                    break;
            }
        }
    }

private:
    void Save(Player* player)
    {
        _saved = true;
        _events.Reset();
        CreditPlayerFrom(me, player, NPC_DROWNING_WATCHMAN_CREDIT);
        Talk(SAY_WATCHMAN_THANKS, player);
        ReleaseFrom(player);
        _events.ScheduleEvent(EVENT_KNEEL, 1500ms);
        me->DespawnOrUnsummon(10s);
    }

    // Removing the rescue aura takes the vehicle away from the player, which sets the watchman down
    void ReleaseFrom(Player* player)
    {
        DoWithPair(me, player, [](WorldObject* /*watchman*/, WorldObject* target)
        {
            target->ToUnit()->RemoveAurasDueToSpell(SPELL_RESCUE_DROWNING_WATCHMAN);
        });
    }

    enum
    {
        EVENT_BOARD_PLAYER = 1,
        EVENT_CHECK_SHORE,
        EVENT_GIVE_UP,
        EVENT_KNEEL
    };

    EventMap _events;
    ObjectGuid _playerGuid;
    bool _rescued = false;
    bool _saved = false;
};

/*######
## Quest 14416 - The Hungry Ettin
######*/

// 36540 - Mountain Horse (Crowley Stable Grounds): ridden to Lorna Crowley (36457), it counts and goes back
struct npc_gilneas_mountain_horse : public VehicleAI
{
    npc_gilneas_mountain_horse(Creature* creature) : VehicleAI(creature) { }

    void PassengerBoarded(Unit* passenger, int8 /*seatId*/, bool apply) override
    {
        if (passenger->GetTypeId() != TYPEID_PLAYER)
            return;

        if (apply)
        {
            _playerGuid = passenger->GetGUID();
            _events.RescheduleEvent(EVENT_CHECK_LORNA, 1s);
        }
        else
        {
            _playerGuid.Clear();
            _events.Reset();
        }
    }

    void UpdateAI(uint32 diff) override
    {
        VehicleAI::UpdateAI(diff);

        _events.Update(diff);

        if (_events.ExecuteEvent() != EVENT_CHECK_LORNA)
            return;

        Player* player = ObjectAccessor::GetPlayer(*me, _playerGuid);
        if (!player)
            return;

        if (!me->FindNearestCreature(NPC_LORNA_CROWLEY_ORCHARD, 7.0f))
        {
            _events.Repeat(1s);
            return;
        }

        CreditPlayerFrom(me, player, NPC_MOUNTAIN_HORSE_CREDIT);
        if (Vehicle* vehicle = me->GetVehicleKit())
            vehicle->RemoveAllPassengers();
        me->DespawnOrUnsummon(1s);
    }

private:
    enum
    {
        EVENT_CHECK_LORNA = 1
    };

    EventMap _events;
    ObjectGuid _playerGuid;
};

/*######
## Quest 14467 - Alas, Gilneas!
######*/

// 36743 - King Genn Greymane (Greymane Manor). The reward spell (69257) would open King Greymane's Telescope
// (197334), which no dump spawns; its camera is played here instead.
struct npc_gilneas_king_genn_greymane_manor : public ScriptedAI
{
    npc_gilneas_king_genn_greymane_manor(Creature* creature) : ScriptedAI(creature) { }

    void OnQuestReward(Player* player, Quest const* quest, LootItemType /*type*/, uint32 /*opt*/) override
    {
        if (quest->GetQuestId() == QUEST_ALAS_GILNEAS)
            player->SendCinematicStart(CINEMATIC_KING_GREYMANES_TELESCOPE);
    }

    void UpdateAI(uint32 /*diff*/) override
    {
        UpdateVictim();
    }
};

void AddSC_zone_gilneas_duskhaven()
{
    RegisterCreatureAI(npc_gilneas_krennan_aranas_curse);
    RegisterCreatureAI(npc_gilneas_lord_godfrey_curse);
    RegisterCreatureAI(npc_gilneas_king_genn_greymane_curse);
    RegisterSpellScript(spell_gilneas_worgen_intro_completion);
    RegisterCreatureAI(npc_gilneas_krennan_aranas_duskhaven);
    RegisterCreatureAI(npc_gilneas_slain_watchman);
    RegisterCreatureAI(npc_gilneas_horrid_abomination);
    RegisterCreatureAI(npc_gilneas_prince_liam_greymane_duskhaven);
    RegisterSpellScript(spell_gilneas_save_the_children);
    RegisterCreatureAI(npc_gilneas_allens_child);
    RegisterCreatureAI(npc_gilneas_forsaken_catapult);
    RegisterSpellScript(spell_gilneas_catapult_launch);
    RegisterCreatureAI(npc_gilneas_drowning_watchman);
    RegisterCreatureAI(npc_gilneas_mountain_horse);
    RegisterCreatureAI(npc_gilneas_king_genn_greymane_manor);
}
