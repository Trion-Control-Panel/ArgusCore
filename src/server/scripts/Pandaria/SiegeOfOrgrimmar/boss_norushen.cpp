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
#include "AreaTrigger.h"
#include "AreaTriggerAI.h"
#include "DB2Structure.h"
#include "GameObject.h"
#include "InstanceScript.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "Pet.h"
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
#include <map>
#include <vector>

namespace
{
enum NorushenTexts
{
    SAY_NORUSHEN_AGGRO          = 0,
    SAY_NORUSHEN_WIPE           = 1,
    SAY_NORUSHEN_WIN            = 2,
    SAY_NORUSHEN_START_1        = 8,
    SAY_NORUSHEN_START_2        = 9
};

enum NorushenSpells
{
    // Norushen
    SPELL_EXTRACT_CORRUPTION                = 145143,

    // Amalgam of Corruption
    SPELL_CORRUPTION                        = 144421,
    SPELL_UNCHECKED_CORRUPTION              = 145679, // when nobody is in melee range
    SPELL_UNLEASHED_ANGER                   = 145214,
    SPELL_UNLEASHED_ANGER_DUMMY             = 145216,
    SPELL_UNLEASHED_ANGER_DAMAGE            = 145212,
    SPELL_SELF_DOUBT                        = 146124,
    SPELL_BLIND_HATRED                      = 145226, // beam to the Blind Hatred trigger
    SPELL_BLIND_HATRED_DAMAGE               = 145227,
    SPELL_BLIND_HATRED_PERIODIC             = 145573,
    SPELL_FUSION                            = 145765,
    SPELL_FUSION_AURA                       = 145132,
    SPELL_ICY_FEAR_PERIODIC                 = 145733,
    SPELL_FRAYED                            = 146179,
    SPELL_UNLEASH_CORRUPTION_ESSENCE        = 145768, // missile, summons 72263 through 145006
    SPELL_UNLEASH_CORRUPTION_MANIFESTATION  = 145769, // missile, summons 72264 through 145007

    // Purifying Light and the Look Within tests
    SPELL_LOOK_WITHIN_VISUAL                = 144717,
    SPELL_LOOK_WITHIN_1                     = 144724, // each one puts the player into its own phase
    SPELL_LOOK_WITHIN_2                     = 144725,
    SPELL_LOOK_WITHIN_3                     = 144726,
    SPELL_LOOK_WITHIN_4                     = 144727,
    SPELL_LOOK_WITHIN_5                     = 146826,
    SPELL_LOOK_WITHIN_6                     = 146827,
    SPELL_LOOK_WITHIN_7                     = 146828,
    SPELL_LOOK_WITHIN_8                     = 146829,
    SPELL_LOOK_WITHIN_9                     = 146830,
    SPELL_LOOK_WITHIN_10                    = 146831,
    SPELL_LOOK_WITHIN_11                    = 146832,
    SPELL_LOOK_WITHIN_12                    = 146833,
    SPELL_LOOK_WITHIN_13                    = 146834,
    SPELL_LOOK_WITHIN_14                    = 146835,
    SPELL_LOOK_WITHIN_15                    = 146836,
    SPELL_LOOK_WITHIN_16                    = 146837,
    SPELL_TEST_OF_SERENITY                  = 144849, // damage dealers
    SPELL_TEST_OF_RELIANCE                  = 144850, // healers
    SPELL_TEST_OF_CONFIDENCE                = 144851, // tanks
    SPELL_CLEANSE_15                        = 144449,
    SPELL_CLEANSE_40                        = 144450,
    SPELL_CLEANSE_100                       = 147657,
    SPELL_PURIFIED                          = 144452,
    SPELL_PURIFIED_IMMUNE                   = 146022,

    // Unleashed Manifestation / Essence of Corruption
    SPELL_UNLEASHED_MANIFESTATION           = 146173,
    SPELL_UNLEASHED_ESSENCE                 = 146174,
    SPELL_FOUL_LINK                         = 148974,

    // Manifestation of Corruption
    SPELL_TEAR_REALITY                      = 144482,
    SPELL_BURST_OF_ANGER                    = 147082,
    SPELL_RESIDUAL_CORRUPTION               = 145074,
    SPELL_CORRUPT                           = 145052,

    // Essence of Corruption
    SPELL_ESSENCE_OF_CORRUPTION             = 148452,
    SPELL_EXPEL_CORRUPTION_TEST             = 144479,
    SPELL_EXPELLED_CORRUPTION_TEST          = 144480,
    SPELL_EXPEL_CORRUPTION                  = 145064,
    SPELL_EXPELLED_CORRUPTION               = 145134,

    // Greater Corruption
    SPELL_DISHEARTENING_LAUGH               = 146707,
    SPELL_LINGERING_CORRUPTION              = 144514,

    // Titanic Corruption
    SPELL_BURST_OF_CORRUPTION               = 144654,
    SPELL_HURL_CORRUPTION                   = 144649,
    SPELL_PIERCING_CORRUPTION               = 144657,
    SPELL_TITANIC_SMASH                     = 144628
};

enum NorushenCreatures
{
    NPC_BLIND_HATRED                        = 72565,
    NPC_PURIFYING_LIGHT                     = 72065,
    NPC_MANIFESTATION_OF_CORRUPTION_TEST    = 71977, // inside the Test of Serenity
    NPC_ESSENCE_OF_CORRUPTION_TEST          = 71976, // inside the Test of Serenity
    NPC_MANIFESTATION_OF_CORRUPTION         = 72264, // in the real world
    NPC_ESSENCE_OF_CORRUPTION               = 72263, // in the real world
    NPC_RESIDUAL_CORRUPTION                 = 72550,
    NPC_GREATER_CORRUPTION                  = 72001, // Test of Reliance
    NPC_TITANIC_CORRUPTION                  = 72051  // Test of Confidence
};

enum NorushenEvents
{
    // Amalgam of Corruption
    EVENT_BERSERK = 1,
    EVENT_UNCHECKED_CORRUPTION,
    EVENT_UNLEASHED_ANGER,
    EVENT_SELF_DOUBT,
    EVENT_BLIND_HATRED,
    EVENT_PURIFYING_LIGHT,

    // Norushen
    EVENT_NORUSHEN_TALK_1,
    EVENT_NORUSHEN_TALK_2,
    EVENT_ACTIVATE_AMALGAM,
    EVENT_TELEPORT_TO_EXIT,

    // Adds
    EVENT_ADD_ACTIVATE,
    EVENT_TEAR_REALITY,
    EVENT_BURST_OF_ANGER,
    EVENT_EXPEL_CORRUPTION,
    EVENT_DISHEARTENING_LAUGH,
    EVENT_LINGERING_CORRUPTION,
    EVENT_BURST_OF_CORRUPTION,
    EVENT_HURL_CORRUPTION,
    EVENT_PIERCING_CORRUPTION,
    EVENT_TITANIC_SMASH,
    EVENT_BLIND_HATRED_MOVE
};

enum NorushenActions
{
    ACTION_NORUSHEN_START_EVENT = 1,
    ACTION_NORUSHEN_EVADE,
    ACTION_NORUSHEN_COMPLETE,
    ACTION_ACTIVATE_AMALGAM
};

enum NorushenAIData
{
    DATA_BLIND_HATRED_POINT = 1,
    DATA_BLIND_HATRED_MOVING,
    DATA_PURIFYING_LIGHT_ID,

    DATA_PLAYER_TEST_ADD,
    DATA_PLAYER_TEST_REMOVED,
    DATA_PLAYER_TEST_DIED,
    DATA_PLAYER_TEST_PASSED,
    DATA_PLAYER_TEST_KILLED_CREATURE,

    DATA_EXPEL_CORRUPTION_TARGET
};

enum NorushenMisc
{
    POINT_BLIND_HATRED              = 1,
    DISPLAY_ID_INVISIBLE            = 11686,
    GOSSIP_ACTION_START_ENCOUNTER   = GOSSIP_ACTION_INFO_DEF + 1
};

enum class NorushenTestType : uint8
{
    None,
    Serenity,
    Reliance,
    Confidence
};

constexpr float AMALGAM_COMBAT_REACH = 11.0f;
constexpr uint32 MAX_PURIFYING_LIGHT_POINTS = 12;
// The reference spawned 5 or 12 lights on the pre-6.0 25-man/heroic difficulties, which do not exist on this map
// in 7.3.5, so all four current raid difficulties get the 10-man count.
constexpr uint32 PURIFYING_LIGHTS_PER_WAVE = 2;
constexpr uint32 MAX_BLIND_HATRED_POINTS = 4;
constexpr uint32 MAX_ESSENCES = 4;
constexpr uint32 MAX_FRAYED_STEPS = 5;
constexpr Milliseconds TEST_TIMEOUT = 65s; // the test auras last 60 and 61 seconds, this is only a fallback
constexpr Milliseconds TEST_SUMMON_DURATION = 65s;
constexpr float BLIND_HATRED_BEAM_HALF_WIDTH = 3.0f;

Position const AmalgamSpawnPos      = { 777.24f, 974.06f, 356.34f, 4.92f };
Position const NorushenStartPos     = { 768.84f, 1013.45f, 356.08f, 4.98f };
Position const NorushenExitPos      = { 794.67f, 892.50f, 371.13f, 1.76f };
Position const TestCorruptionPos    = { 777.564575f, 974.335632f, 356.35f, 2.584832f };

std::array<Position, MAX_PURIFYING_LIGHT_POINTS> const PurifyingLightPos =
{ {
    { 804.5843f, 955.5048f, 356.3400f, 2.53f },
    { 759.9286f, 946.2224f, 356.3400f, 0.99f },
    { 770.5687f, 1006.4410f, 356.7991f, 4.95f },
    { 803.3580f, 994.7569f, 356.3400f, 3.79f },
    { 745.4035f, 982.6478f, 356.3400f, 6.02f },
    { 784.4426f, 1006.5900f, 356.3400f, 4.48f },
    { 794.9124f, 1002.3000f, 356.3400f, 4.08f },
    { 809.5897f, 981.0729f, 356.8000f, 3.33f },
    { 757.9774f, 1001.039f, 356.3400f, 5.32f },
    { 750.1006f, 992.8862f, 356.3400f, 5.69f },
    { 745.1585f, 967.5299f, 356.8001f, 0.20f },
    { 784.1593f, 942.0058f, 356.7998f, 1.78f }
} };

std::array<Position, MAX_BLIND_HATRED_POINTS> const BlindHatredPos =
{ {
    { 830.26f, 927.20f, 360.0f, 1.80f },
    { 809.09f, 1023.42f, 360.0f, 3.38f },
    { 728.46f, 1006.08f, 360.0f, 3.45f },
    { 748.99f, 909.47f, 360.0f, 0.30f }
} };

std::array<Position, MAX_ESSENCES> const TestEssencePos =
{ {
    { 787.456848f, 985.921326f, 356.34f, 2.606646f },
    { 765.036438f, 983.373108f, 356.34f, 4.118547f },
    { 767.934448f, 962.017456f, 356.34f, 5.700681f },
    { 790.376404f, 965.921204f, 356.35f, 2.453494f }
} };

std::array<uint32, 16> const LookWithinPhaseSpells =
{ {
    SPELL_LOOK_WITHIN_1, SPELL_LOOK_WITHIN_2, SPELL_LOOK_WITHIN_3, SPELL_LOOK_WITHIN_4,
    SPELL_LOOK_WITHIN_5, SPELL_LOOK_WITHIN_6, SPELL_LOOK_WITHIN_7, SPELL_LOOK_WITHIN_8,
    SPELL_LOOK_WITHIN_9, SPELL_LOOK_WITHIN_10, SPELL_LOOK_WITHIN_11, SPELL_LOOK_WITHIN_12,
    SPELL_LOOK_WITHIN_13, SPELL_LOOK_WITHIN_14, SPELL_LOOK_WITHIN_15, SPELL_LOOK_WITHIN_16
} };

std::array<uint32, 6> const LightContainmentData =
{ {
    DATA_LIGHT_CONTAINMENT_1, DATA_LIGHT_CONTAINMENT_2, DATA_LIGHT_CONTAINMENT_3,
    DATA_LIGHT_CONTAINMENT_4, DATA_LIGHT_CONTAINMENT_TOP, DATA_LIGHT_CONTAINMENT_BOTTOM
} };

std::array<float, MAX_FRAYED_STEPS> const FrayedHealthSteps = { { 50.0f, 40.0f, 30.0f, 20.0f, 10.0f } };

// The test creatures live in their tester's phase, so they cannot search for the Amalgam and need the instance's guid.
Creature* GetAmalgam(WorldObject const* searcher)
{
    InstanceScript* instance = searcher->GetInstanceScript();
    if (!instance)
        return nullptr;

    Creature* amalgam = ObjectAccessor::GetCreature(*searcher, instance->GetGuidData(DATA_AMALGAM_OF_CORRUPTION));
    if (!amalgam || amalgam->GetEntry() != NPC_AMALGAM_OF_CORRUPTION)
        return nullptr;

    return amalgam;
}

bool HasAnyTestAura(Unit const* unit)
{
    return unit->HasAura(SPELL_TEST_OF_SERENITY) || unit->HasAura(SPELL_TEST_OF_RELIANCE) || unit->HasAura(SPELL_TEST_OF_CONFIDENCE);
}

// A test creature reports its death for the player who summoned it (the killer may be a pet or nobody).
void ReportTestCreatureDeath(Creature* me)
{
    Creature* amalgam = GetAmalgam(me);
    if (!amalgam)
        return;

    if (TempSummon* summon = me->ToTempSummon())
        amalgam->AI()->SetGUID(summon->GetSummonerGUID(), DATA_PLAYER_TEST_KILLED_CREATURE);
}

// The test creatures forward the damage they take to the Amalgam, without ever killing it.
void ShareDamageWithAmalgam(Creature* me, uint32 damage)
{
    Creature* amalgam = GetAmalgam(me);
    if (!amalgam || !amalgam->IsAlive())
        return;

    uint64 shared = std::min<uint64>(damage, me->GetHealth());
    if (shared && amalgam->GetHealth() > shared)
        amalgam->ModifyHealth(-int64(shared));
}
}

// 72276 - Amalgam of Corruption
struct boss_norushen_amalgam_of_corruption : public BossAI
{
    boss_norushen_amalgam_of_corruption(Creature* creature) : BossAI(creature, DATA_NORUSHEN), _combatAuraHelper(creature),
        _frayedCount(0), _despawning(false), _firstBlindHatred(true), _lastBlindHatredPoint(0)
    {
        SetCombatMovement(false);
        _combatAuraHelper.RegisterCombatAura(SPELL_CORRUPTION);
    }

    struct PlayerTest
    {
        NorushenTestType Type = NorushenTestType::None;
        uint32 TestSpell = 0;
        uint32 PhaseSpell = 0;
        Milliseconds Elapsed = 0ms;
        uint32 CreaturesLeft = 0;
        GuidVector Summons;
    };

    void Reset() override
    {
        _Reset();

        me->setActive(true);
        me->SetReactState(REACT_DEFENSIVE);
        me->ModifyAuraState(AURA_STATE_RAID_ENCOUNTER, true);

        _purifyingLights.fill(ObjectGuid::Empty);
        _frayedCount = 0;
        _despawning = false;
        _firstBlindHatred = true;
        _lastBlindHatredPoint = 0;
        _lastBlindHatredPos.Relocate(BlindHatredPos[0]);

        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_CORRUPTION);
    }

    // Spawned hidden by Norushen; he extracts the corruption and then activates it.
    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        me->SetDisplayId(DISPLAY_ID_INVISIBLE);
        me->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
        me->SetUninteractible(true);
        me->SetImmuneToPC(true);
    }

    void DoAction(int32 action) override
    {
        if (action != ACTION_ACTIVATE_AMALGAM)
            return;

        me->RestoreDisplayId();
        me->RemoveUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
        me->SetUninteractible(false);
        me->SetImmuneToPC(false);
        me->SetBoundingRadius(AMALGAM_COMBAT_REACH);
        me->SetCombatReach(AMALGAM_COMBAT_REACH);
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        instance->SetBossState(DATA_NORUSHEN, IN_PROGRESS);

        events.ScheduleEvent(EVENT_BERSERK, 7min);
        events.ScheduleEvent(EVENT_UNCHECKED_CORRUPTION, 5s);
        events.ScheduleEvent(EVENT_UNLEASHED_ANGER, 11s);
        events.ScheduleEvent(EVENT_SELF_DOUBT, 15s, 30s);
        events.ScheduleEvent(EVENT_BLIND_HATRED, 25s);
        events.ScheduleEvent(EVENT_PURIFYING_LIGHT, 1s, 3s);

        me->AddAura(SPELL_ICY_FEAR_PERIODIC, me);
        AddCorruptionToPlayers();
        DoZoneInCombat();
    }

    void EnterEvadeMode(EvadeReason /*why*/) override
    {
        if (_despawning)
            return;

        _despawning = true;

        if (Creature* norushen = GetNorushen())
            norushen->AI()->DoAction(ACTION_NORUSHEN_EVADE);

        RemoveAllPlayerTests();
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_CORRUPTION);
        instance->SetBossState(DATA_NORUSHEN, NOT_STARTED);

        summons.DespawnAll();
        events.Reset();

        me->DespawnOrUnsummon(1s);
    }

    void JustDied(Unit* /*killer*/) override
    {
        RemoveAllPlayerTests();
        _JustDied();

        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_CORRUPTION);

        if (Creature* norushen = GetNorushen())
            norushen->AI()->DoAction(ACTION_NORUSHEN_COMPLETE);
    }

    void SetData(uint32 type, uint32 data) override
    {
        if (type == DATA_PURIFYING_LIGHT_ID && data < MAX_PURIFYING_LIGHT_POINTS)
            _purifyingLights[data].Clear();
    }

    void SetGUID(ObjectGuid const& guid, int32 type) override
    {
        switch (type)
        {
            case DATA_PLAYER_TEST_ADD:
                if (Player* player = ObjectAccessor::GetPlayer(*me, guid))
                    AddPlayerTest(player);
                break;
            case DATA_PLAYER_TEST_REMOVED:
                CompletePlayerTest(guid, false);
                break;
            case DATA_PLAYER_TEST_DIED:
                if (CompletePlayerTest(guid, false))
                    SpawnCreaturesAfterFailedTest();
                break;
            case DATA_PLAYER_TEST_PASSED:
                CompletePlayerTest(guid, true);
                break;
            case DATA_PLAYER_TEST_KILLED_CREATURE:
            {
                auto itr = _tests.find(guid);
                if (itr == _tests.end())
                    break;

                if (itr->second.CreaturesLeft)
                    --itr->second.CreaturesLeft;

                if (!itr->second.CreaturesLeft)
                    CompletePlayerTest(guid, true);
                break;
            }
            default:
                break;
        }
    }

    void JustSummoned(Creature* summon) override
    {
        switch (summon->GetEntry())
        {
            // triggers and helpers must not be put into combat with the raid
            case NPC_BLIND_HATRED:
            case NPC_PURIFYING_LIGHT:
            case NPC_RESIDUAL_CORRUPTION:
                summons.Summon(summon);
                break;
            default:
                BossAI::JustSummoned(summon);
                break;
        }
    }

    void SummonedCreatureDespawn(Creature* summon) override
    {
        if (summon->GetEntry() == NPC_BLIND_HATRED)
        {
            _lastBlindHatredPos.Relocate(summon->GetPosition());
            _lastBlindHatredPoint = summon->AI()->GetData(DATA_BLIND_HATRED_POINT);
        }

        BossAI::SummonedCreatureDespawn(summon);
    }

    void UpdateAI(uint32 diff) override
    {
        // while every attacker is inside a test, nobody is visible to us; do not evade then
        if (!IsAllPlayersTesting() && !UpdateVictim())
            return;

        events.Update(diff);

        UpdatePlayerTests(diff);
        UpdateFrayed();
        _combatAuraHelper.UpdateCombatAuras(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = events.ExecuteEvent())
        {
            ExecuteEvent(eventId);
            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

    void ExecuteEvent(uint32 eventId) override
    {
        switch (eventId)
        {
            case EVENT_BERSERK:
                for (MapReference const& ref : me->GetMap()->GetPlayers())
                {
                    Player* player = ref.GetSource();
                    if (player && player->IsAlive() && !player->IsGameMaster() && me->GetExactDist2d(player) <= 200.0f)
                        Unit::Kill(me, player);
                }
                break;
            case EVENT_UNCHECKED_CORRUPTION:
            {
                Unit* victim = me->GetVictim();
                if (!victim || !me->IsWithinMeleeRange(victim))
                    DoCastAOE(SPELL_UNCHECKED_CORRUPTION);
                events.Repeat(2s);
                break;
            }
            case EVENT_UNLEASHED_ANGER:
                DoCastVictim(SPELL_UNLEASHED_ANGER);
                events.Repeat(11s);
                break;
            case EVENT_SELF_DOUBT:
                DoCastVictim(SPELL_SELF_DOUBT, true);
                events.Repeat(20s);
                break;
            case EVENT_BLIND_HATRED:
                DoBlindHatred();
                events.Repeat(1min);
                break;
            case EVENT_PURIFYING_LIGHT:
                SpawnPurifyingLights();
                events.Repeat(15s, 30s);
                break;
            default:
                break;
        }
    }

private:
    Creature* GetNorushen() const
    {
        ObjectGuid norushenGuid;
        if (TempSummon const* summon = me->ToTempSummon())
            norushenGuid = summon->GetSummonerGUID();
        if (norushenGuid.IsEmpty())
            norushenGuid = instance->GetGuidData(DATA_NORUSHEN);

        Creature* norushen = ObjectAccessor::GetCreature(*me, norushenGuid);
        if (!norushen || norushen->GetEntry() != NPC_NORUSHEN)
            return nullptr;

        return norushen;
    }

    void AddCorruptionToPlayers()
    {
        for (MapReference const& ref : me->GetMap()->GetPlayers())
        {
            Player* player = ref.GetSource();
            if (player && player->IsAlive() && !player->IsGameMaster() && !player->HasAura(SPELL_CORRUPTION))
                player->AddAura(SPELL_CORRUPTION, player);
        }
    }

    bool IsAllPlayersTesting() const
    {
        if (_tests.empty())
            return false;

        return _tests.size() >= me->GetThreatManager().GetThreatListSize();
    }

    void DoBlindHatred()
    {
        Position spawnPos;
        uint32 pointId = 0;

        if (_firstBlindHatred || _lastBlindHatredPoint >= MAX_BLIND_HATRED_POINTS || !_lastBlindHatredPos.IsPositionValid())
        {
            pointId = urand(0, MAX_BLIND_HATRED_POINTS - 1);
            spawnPos.Relocate(BlindHatredPos[pointId]);
        }
        else
        {
            // the next beam starts where the previous one stopped
            pointId = _lastBlindHatredPoint;
            spawnPos.Relocate(_lastBlindHatredPos);
        }

        _firstBlindHatred = false;

        Creature* trigger = me->SummonCreature(NPC_BLIND_HATRED, spawnPos, TEMPSUMMON_TIMED_DESPAWN, 30s);
        if (!trigger)
            return;

        trigger->AI()->SetData(DATA_BLIND_HATRED_POINT, pointId);

        me->AddAura(SPELL_BLIND_HATRED_PERIODIC, me);
        DoCast(trigger, SPELL_BLIND_HATRED, true);

        // the beam must not block the other abilities
        me->ClearUnitState(UNIT_STATE_CASTING);
    }

    void SpawnPurifyingLights()
    {
        for (uint32 i = 0; i < PURIFYING_LIGHTS_PER_WAVE; ++i)
        {
            if (!_purifyingLights[i].IsEmpty())
            {
                Creature* light = ObjectAccessor::GetCreature(*me, _purifyingLights[i]);
                if (light && light->IsAlive())
                    continue;
            }

            if (Creature* light = me->SummonCreature(NPC_PURIFYING_LIGHT, PurifyingLightPos[i], TEMPSUMMON_MANUAL_DESPAWN))
            {
                _purifyingLights[i] = light->GetGUID();
                light->AI()->SetData(DATA_PURIFYING_LIGHT_ID, i);
            }
        }
    }

    void SpawnCreaturesAfterFailedTest()
    {
        DoCastSelf(SPELL_UNLEASH_CORRUPTION_MANIFESTATION, true);
        for (uint32 i = 0; i < MAX_ESSENCES; ++i)
            DoCastSelf(SPELL_UNLEASH_CORRUPTION_ESSENCE, true);
    }

    void UpdateFrayed()
    {
        if (_frayedCount >= MAX_FRAYED_STEPS || me->GetHealthPct() > FrayedHealthSteps[_frayedCount])
            return;

        if (!_frayedCount)
            me->AddAura(SPELL_FRAYED, me);

        ++_frayedCount;
        DoCastSelf(SPELL_UNLEASH_CORRUPTION_MANIFESTATION, true);
    }

    // Look Within: one test per player, each in its own phase
    uint32 GetFreePhaseSpell() const
    {
        for (uint32 spellId : LookWithinPhaseSpells)
        {
            bool used = false;
            for (auto const& pair : _tests)
            {
                if (pair.second.PhaseSpell == spellId)
                {
                    used = true;
                    break;
                }
            }

            if (!used)
                return spellId;
        }

        return 0;
    }

    void AddPlayerTest(Player* player)
    {
        if (!player->IsAlive() || _tests.count(player->GetGUID()) || HasAnyTestAura(player))
            return;

        ChrSpecializationEntry const* spec = player->GetPrimarySpecializationEntry();
        if (!spec)
            return;

        uint32 phaseSpell = GetFreePhaseSpell();
        if (!phaseSpell)
            return;

        PlayerTest test;
        switch (spec->GetRole())
        {
            case ChrSpecializationRole::Dps:
                test.Type = NorushenTestType::Serenity;
                test.TestSpell = SPELL_TEST_OF_SERENITY;
                break;
            case ChrSpecializationRole::Healer:
                test.Type = NorushenTestType::Reliance;
                test.TestSpell = SPELL_TEST_OF_RELIANCE;
                break;
            case ChrSpecializationRole::Tank:
                test.Type = NorushenTestType::Confidence;
                test.TestSpell = SPELL_TEST_OF_CONFIDENCE;
                break;
            default:
                return;
        }
        test.PhaseSpell = phaseSpell;

        // the phase must be applied first: the test creatures inherit the summoner's phase
        player->AddAura(test.PhaseSpell, player);
        player->AddAura(test.TestSpell, player);

        auto summonTestCreature = [&](uint32 entry, Position const& pos)
        {
            if (Creature* creature = player->SummonCreature(entry, pos, TEMPSUMMON_TIMED_DESPAWN, TEST_SUMMON_DURATION))
            {
                test.Summons.push_back(creature->GetGUID());
                ++test.CreaturesLeft;
            }
        };

        switch (test.Type)
        {
            case NorushenTestType::Serenity:
                summonTestCreature(NPC_MANIFESTATION_OF_CORRUPTION_TEST, TestCorruptionPos);
                for (Position const& pos : TestEssencePos)
                    summonTestCreature(NPC_ESSENCE_OF_CORRUPTION_TEST, pos);
                break;
            case NorushenTestType::Reliance:
                summonTestCreature(NPC_GREATER_CORRUPTION, TestCorruptionPos);
                break;
            case NorushenTestType::Confidence:
                summonTestCreature(NPC_TITANIC_CORRUPTION, TestCorruptionPos);
                break;
            default:
                break;
        }

        _tests[player->GetGUID()] = std::move(test);
    }

    // Returns false when the player had no running test.
    bool CompletePlayerTest(ObjectGuid const& playerGuid, bool passed)
    {
        auto itr = _tests.find(playerGuid);
        if (itr == _tests.end())
            return false;

        // erase first: removing the test aura below calls back into SetGUID
        PlayerTest test = std::move(itr->second);
        _tests.erase(itr);

        // the Test of Serenity is only passed by killing every corruption
        if (test.Type == NorushenTestType::Serenity && test.CreaturesLeft)
            passed = false;

        for (ObjectGuid const& summonGuid : test.Summons)
            if (Creature* summon = ObjectAccessor::GetCreature(*me, summonGuid))
                if (summon->IsAlive())
                    summon->DespawnOrUnsummon();

        if (Player* player = ObjectAccessor::GetPlayer(*me, playerGuid))
        {
            player->RemoveAurasDueToSpell(test.TestSpell);
            player->RemoveAurasDueToSpell(test.PhaseSpell);

            if (passed && player->IsAlive())
            {
                player->SetPower(POWER_ALTERNATE_POWER, 0);
                player->AddAura(SPELL_PURIFIED_IMMUNE, player);
            }
        }

        return true;
    }

    void RemoveAllPlayerTests()
    {
        GuidVector players;
        for (auto const& pair : _tests)
            players.push_back(pair.first);

        for (ObjectGuid const& playerGuid : players)
            CompletePlayerTest(playerGuid, false);
    }

    void UpdatePlayerTests(uint32 diff)
    {
        if (_tests.empty())
            return;

        GuidVector expired;
        for (auto& pair : _tests)
        {
            pair.second.Elapsed += Milliseconds(diff);
            if (pair.second.Elapsed >= TEST_TIMEOUT)
                expired.push_back(pair.first);
        }

        for (ObjectGuid const& playerGuid : expired)
            CompletePlayerTest(playerGuid, false);
    }

    SiegeOfOrgrimmar::CombatAuraHelper _combatAuraHelper;
    std::array<ObjectGuid, MAX_PURIFYING_LIGHT_POINTS> _purifyingLights;
    std::map<ObjectGuid, PlayerTest> _tests;
    uint32 _frayedCount;
    bool _despawning;
    bool _firstBlindHatred;
    Position _lastBlindHatredPos;
    uint32 _lastBlindHatredPoint;
};

// 71967 - Norushen
struct npc_norushen : public ScriptedAI
{
    npc_norushen(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript()), _eventStarted(false) { }

    void Reset() override
    {
        me->setActive(true);
        _events.Reset();
        _eventStarted = false;

        if (_instance->GetBossState(DATA_NORUSHEN) == DONE)
        {
            me->RemoveNpcFlag(UNIT_NPC_FLAG_GOSSIP);
            // Reset runs before the creature is in the world, so move it on the first update
            _events.ScheduleEvent(EVENT_TELEPORT_TO_EXIT, 1s);
        }
        else
            me->SetNpcFlag(UNIT_NPC_FLAG_GOSSIP);

        SetLightContainments(false);
    }

    bool OnGossipHello(Player* player) override
    {
        if (!CanStartEncounter())
            return true;

        ClearGossipMenuFor(player);
        AddGossipItemFor(player, GossipOptionNpc::None, "We are ready, Keeper.", GOSSIP_SENDER_MAIN, GOSSIP_ACTION_START_ENCOUNTER);
        SendGossipMenuFor(player, player->GetGossipTextId(me), me->GetGUID());
        return true;
    }

    bool OnGossipSelect(Player* player, uint32 /*menuId*/, uint32 gossipListId) override
    {
        uint32 const action = GetGossipActionFor(player, gossipListId);
        CloseGossipMenuFor(player);

        if (action == GOSSIP_ACTION_START_ENCOUNTER)
            DoAction(ACTION_NORUSHEN_START_EVENT);

        return true;
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_NORUSHEN_START_EVENT:
                if (!CanStartEncounter())
                    return;

                _eventStarted = true;
                me->RemoveNpcFlag(UNIT_NPC_FLAG_GOSSIP);
                Talk(SAY_NORUSHEN_START_1);
                _events.ScheduleEvent(EVENT_NORUSHEN_TALK_1, 6s);
                break;
            case ACTION_NORUSHEN_EVADE:
                ResetEncounter();
                break;
            case ACTION_NORUSHEN_COMPLETE:
                _events.Reset();
                Talk(SAY_NORUSHEN_WIN);
                me->RemoveNpcFlag(UNIT_NPC_FLAG_GOSSIP);
                SetLightContainments(false);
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
                case EVENT_NORUSHEN_TALK_1:
                    Talk(SAY_NORUSHEN_START_2);
                    _events.ScheduleEvent(EVENT_NORUSHEN_TALK_2, 7s);
                    break;
                case EVENT_NORUSHEN_TALK_2:
                {
                    Talk(SAY_NORUSHEN_AGGRO);
                    SetLightContainments(true);

                    Creature* amalgam = me->SummonCreature(NPC_AMALGAM_OF_CORRUPTION, AmalgamSpawnPos, TEMPSUMMON_MANUAL_DESPAWN);
                    if (!amalgam)
                    {
                        ResetEncounter();
                        break;
                    }

                    _amalgamGuid = amalgam->GetGUID();
                    DoCast(amalgam, SPELL_EXTRACT_CORRUPTION);
                    _events.ScheduleEvent(EVENT_ACTIVATE_AMALGAM, 10s);
                    _events.ScheduleEvent(EVENT_TELEPORT_TO_EXIT, 10s);
                    break;
                }
                case EVENT_ACTIVATE_AMALGAM:
                    if (Creature* amalgam = ObjectAccessor::GetCreature(*me, _amalgamGuid))
                        amalgam->AI()->DoAction(ACTION_ACTIVATE_AMALGAM);
                    break;
                case EVENT_TELEPORT_TO_EXIT:
                    me->NearTeleportTo(NorushenExitPos);
                    break;
                default:
                    break;
            }
        }
    }

private:
    bool CanStartEncounter() const
    {
        if (_eventStarted)
            return false;

        EncounterState state = _instance->GetBossState(DATA_NORUSHEN);
        if (state == IN_PROGRESS || state == DONE)
            return false;

        Creature* amalgam = ObjectAccessor::GetCreature(*me, _amalgamGuid);
        return !amalgam || !amalgam->IsAlive();
    }

    void ResetEncounter()
    {
        _events.Reset();
        _eventStarted = false;
        _amalgamGuid.Clear();

        Talk(SAY_NORUSHEN_WIPE);
        me->SetNpcFlag(UNIT_NPC_FLAG_GOSSIP);
        _instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_CORRUPTION);
        SetLightContainments(false);
        me->NearTeleportTo(NorushenStartPos);
    }

    void SetLightContainments(bool apply)
    {
        for (uint32 data : LightContainmentData)
        {
            if (GameObject* containment = me->GetMap()->GetGameObject(_instance->GetGuidData(data)))
            {
                containment->SetGoState(apply ? GO_STATE_READY : GO_STATE_ACTIVE);
                containment->EnableCollision(apply);
            }
        }
    }

    InstanceScript* _instance;
    EventMap _events;
    ObjectGuid _amalgamGuid;
    bool _eventStarted;
};

// 72565 - Blind Hatred
struct npc_norushen_blind_hatred : public ScriptedAI
{
    npc_norushen_blind_hatred(Creature* creature) : ScriptedAI(creature), _moving(false), _moveTimer(5s), _pointToMove(0)
    {
        me->SetReactState(REACT_PASSIVE);
    }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        me->setActive(true);
        me->SetCanFly(true);
        me->SetDisableGravity(true);
        me->SetSpeedRate(MOVE_RUN, 2.0f);
    }

    void Reset() override
    {
        _events.Reset();
    }

    void SetData(uint32 type, uint32 data) override
    {
        if (type == DATA_BLIND_HATRED_POINT && data < MAX_BLIND_HATRED_POINTS)
            _pointToMove = data;
    }

    uint32 GetData(uint32 type) const override
    {
        if (type == DATA_BLIND_HATRED_POINT)
            return _pointToMove;
        if (type == DATA_BLIND_HATRED_MOVING)
            return _moving ? 1 : 0;
        return 0;
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type != POINT_MOTION_TYPE || id != POINT_BLIND_HATRED)
            return;

        _pointToMove = (_pointToMove + 1) % MAX_BLIND_HATRED_POINTS;
        _events.ScheduleEvent(EVENT_BLIND_HATRED_MOVE, 1ms);
    }

    void UpdateAI(uint32 diff) override
    {
        // the beam is cast for 3 seconds, then it starts sweeping along the room's corners
        if (!_moving)
        {
            if (_moveTimer <= Milliseconds(diff))
            {
                _moving = true;
                MoveToPoint();
            }
            else
                _moveTimer -= Milliseconds(diff);
        }

        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
            if (eventId == EVENT_BLIND_HATRED_MOVE)
                MoveToPoint();
    }

private:
    void MoveToPoint()
    {
        me->GetMotionMaster()->MovePoint(POINT_BLIND_HATRED, BlindHatredPos[_pointToMove], false);
    }

    EventMap _events;
    bool _moving;
    Milliseconds _moveTimer;
    uint32 _pointToMove;
};

// 72065 - Purifying Light
struct npc_norushen_purifying_light : public ScriptedAI
{
    npc_norushen_purifying_light(Creature* creature) : ScriptedAI(creature), _id(0)
    {
        SetCombatMovement(false);
        me->SetReactState(REACT_PASSIVE);
    }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        me->setActive(true);
        me->RemoveUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
        me->SetUninteractible(false);
        me->SetImmuneToPC(false);
        me->AddAura(SPELL_LOOK_WITHIN_VISUAL, me);
        me->SetNpcFlag(UNIT_NPC_FLAG_SPELLCLICK);
    }

    void SetData(uint32 type, uint32 data) override
    {
        if (type == DATA_PURIFYING_LIGHT_ID && data < MAX_PURIFYING_LIGHT_POINTS)
            _id = data;
    }

    uint32 GetData(uint32 type) const override
    {
        return type == DATA_PURIFYING_LIGHT_ID ? _id : 0;
    }

    void OnSpellClick(Unit* clicker, bool /*spellClickHandled*/) override
    {
        if (!me->HasNpcFlag(UNIT_NPC_FLAG_SPELLCLICK))
            return;

        Player* player = clicker->ToPlayer();
        if (!player || !player->IsAlive() || player->HasAura(SPELL_PURIFIED) || HasAnyTestAura(player))
            return;

        // the spell click handler does not check the distance
        if (!me->IsWithinDistInMap(player, 10.0f))
            return;

        Creature* amalgam = GetAmalgam(me);
        if (!amalgam || !amalgam->IsAlive() || !amalgam->IsEngaged())
            return;

        amalgam->AI()->SetGUID(player->GetGUID(), DATA_PLAYER_TEST_ADD);

        // keep the light when no test could be started for this player
        if (!HasAnyTestAura(player))
            return;

        amalgam->AI()->SetData(DATA_PURIFYING_LIGHT_ID, _id);

        me->RemoveNpcFlag(UNIT_NPC_FLAG_SPELLCLICK);
        me->DespawnOrUnsummon();
    }

    void UpdateAI(uint32 /*diff*/) override { }

private:
    uint32 _id;
};

// 71977 - Manifestation of Corruption (Test of Serenity)
struct npc_norushen_manifestation_of_corruption_1 : public ScriptedAI
{
    npc_norushen_manifestation_of_corruption_1(Creature* creature) : ScriptedAI(creature)
    {
        me->SetReactState(REACT_PASSIVE);
    }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        me->setActive(true);

        if (InstanceScript* instance = me->GetInstanceScript())
            if (instance->GetBossState(DATA_NORUSHEN) == IN_PROGRESS)
                DoZoneInCombat();
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_ADD_ACTIVATE, 3s);
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        ShareDamageWithAmalgam(me, damage);
    }

    void EnterEvadeMode(EvadeReason /*why*/) override
    {
        me->DespawnOrUnsummon(1s);
    }

    void JustDied(Unit* /*killer*/) override
    {
        DoCastAOE(SPELL_CLEANSE_40, true);

        ReportTestCreatureDeath(me);
        if (Creature* amalgam = GetAmalgam(me))
            amalgam->CastSpell(amalgam, SPELL_UNLEASH_CORRUPTION_MANIFESTATION, true);

        me->DespawnOrUnsummon(2s);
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
                case EVENT_ADD_ACTIVATE:
                    me->SetReactState(REACT_AGGRESSIVE);
                    _events.ScheduleEvent(EVENT_TEAR_REALITY, 1s, 3s);
                    break;
                case EVENT_TEAR_REALITY:
                    // aimed at the target's position when the cast starts, so it can be side-stepped
                    if (Unit* victim = me->GetVictim())
                        if (Creature* trigger = me->SummonCreature(WORLD_TRIGGER, *victim, TEMPSUMMON_TIMED_DESPAWN, 5s))
                            DoCast(trigger, SPELL_TEAR_REALITY);
                    _events.Repeat(3s, 5s);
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

// 71976 - Essence of Corruption (Test of Serenity)
struct npc_norushen_essence_of_corruption_1 : public ScriptedAI
{
    npc_norushen_essence_of_corruption_1(Creature* creature) : ScriptedAI(creature)
    {
        SetCombatMovement(false);
        me->SetReactState(REACT_PASSIVE);
    }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        me->setActive(true);
        DoCastSelf(SPELL_ESSENCE_OF_CORRUPTION, true);

        if (InstanceScript* instance = me->GetInstanceScript())
            if (instance->GetBossState(DATA_NORUSHEN) == IN_PROGRESS)
                DoZoneInCombat();
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_ADD_ACTIVATE, 3s);
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        ShareDamageWithAmalgam(me, damage);
    }

    void EnterEvadeMode(EvadeReason /*why*/) override
    {
        me->DespawnOrUnsummon(1s);
    }

    void JustDied(Unit* /*killer*/) override
    {
        DoCastAOE(SPELL_CLEANSE_15, true);

        ReportTestCreatureDeath(me);
        if (Creature* amalgam = GetAmalgam(me))
            amalgam->CastSpell(amalgam, SPELL_UNLEASH_CORRUPTION_ESSENCE, true);

        me->DespawnOrUnsummon(2s);
    }

    ObjectGuid GetGUID(int32 type) const override
    {
        return type == DATA_EXPEL_CORRUPTION_TARGET ? _expelCorruptionTargetGuid : ObjectGuid::Empty;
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
                case EVENT_ADD_ACTIVATE:
                    _events.ScheduleEvent(EVENT_EXPEL_CORRUPTION, 1s, 3s);
                    break;
                case EVENT_EXPEL_CORRUPTION:
                {
                    Position pos = me->GetNearPosition(frand(40.0f, 50.0f), 0.0f);
                    if (Creature* trigger = me->SummonCreature(WORLD_TRIGGER, pos, TEMPSUMMON_TIMED_DESPAWN, 5s))
                    {
                        _expelCorruptionTargetGuid = trigger->GetGUID();
                        DoCast(trigger, SPELL_EXPEL_CORRUPTION_TEST);
                    }
                    _events.Repeat(6s, 9s);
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
    ObjectGuid _expelCorruptionTargetGuid;
};

// 72264 - Manifestation of Corruption (real world)
struct npc_norushen_manifestation_of_corruption_2 : public ScriptedAI
{
    npc_norushen_manifestation_of_corruption_2(Creature* creature) : ScriptedAI(creature)
    {
        me->SetReactState(REACT_PASSIVE);
    }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        me->setActive(true);
        // Foul Link: the damage it takes is shared with the Amalgam
        DoCastSelf(SPELL_UNLEASHED_MANIFESTATION, true);
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_ADD_ACTIVATE, 3s);
    }

    void JustDied(Unit* /*killer*/) override
    {
        if (Creature* amalgam = GetAmalgam(me))
            amalgam->SummonCreature(NPC_RESIDUAL_CORRUPTION, me->GetPosition());

        me->DespawnOrUnsummon(2s);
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
                case EVENT_ADD_ACTIVATE:
                    me->SetReactState(REACT_AGGRESSIVE);
                    _events.ScheduleEvent(EVENT_BURST_OF_ANGER, 2s);
                    break;
                case EVENT_BURST_OF_ANGER:
                    DoCastAOE(SPELL_BURST_OF_ANGER);
                    _events.Repeat(15s);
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

// 72263 - Essence of Corruption (real world)
struct npc_norushen_essence_of_corruption_2 : public ScriptedAI
{
    npc_norushen_essence_of_corruption_2(Creature* creature) : ScriptedAI(creature)
    {
        SetCombatMovement(false);
        me->SetReactState(REACT_PASSIVE);
    }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        me->setActive(true);
        // Foul Link: the damage it takes is shared with the Amalgam
        DoCastSelf(SPELL_UNLEASHED_ESSENCE, true);
    }

    ObjectGuid GetGUID(int32 type) const override
    {
        if (type == DATA_EXPEL_CORRUPTION_TARGET)
            if (Creature* amalgam = GetAmalgam(me))
                return amalgam->GetGUID();

        return ObjectGuid::Empty;
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_ADD_ACTIVATE, 3s);
    }

    void JustDied(Unit* /*killer*/) override
    {
        me->DespawnOrUnsummon(2s);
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
                case EVENT_ADD_ACTIVATE:
                    _events.ScheduleEvent(EVENT_EXPEL_CORRUPTION, 1s, 3s);
                    break;
                case EVENT_EXPEL_CORRUPTION:
                    if (Creature* amalgam = GetAmalgam(me))
                        DoCast(amalgam, SPELL_EXPEL_CORRUPTION);
                    _events.Repeat(9s, 15s);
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

// 72001 - Greater Corruption (Test of Reliance)
struct npc_norushen_greater_corruption : public ScriptedAI
{
    npc_norushen_greater_corruption(Creature* creature) : ScriptedAI(creature)
    {
        SetCombatMovement(false);
        me->SetReactState(REACT_PASSIVE);
    }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        me->setActive(true);

        if (InstanceScript* instance = me->GetInstanceScript())
            if (instance->GetBossState(DATA_NORUSHEN) == IN_PROGRESS)
                DoZoneInCombat();
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_ADD_ACTIVATE, 3s);
    }

    void EnterEvadeMode(EvadeReason /*why*/) override
    {
        me->DespawnOrUnsummon(1s);
    }

    void JustDied(Unit* /*killer*/) override
    {
        DoCastAOE(SPELL_CLEANSE_100, true);
        ReportTestCreatureDeath(me);
        me->DespawnOrUnsummon(2s);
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
                case EVENT_ADD_ACTIVATE:
                    _events.ScheduleEvent(EVENT_DISHEARTENING_LAUGH, 5s, 12s);
                    _events.ScheduleEvent(EVENT_LINGERING_CORRUPTION, 3s, 10s);
                    break;
                case EVENT_DISHEARTENING_LAUGH:
                    DoCastAOE(SPELL_DISHEARTENING_LAUGH);
                    _events.Repeat(12s, 13s);
                    break;
                case EVENT_LINGERING_CORRUPTION:
                    DoCastAOE(SPELL_LINGERING_CORRUPTION);
                    _events.Repeat(15500ms, 17s);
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

// 72051 - Titanic Corruption (Test of Confidence)
struct npc_norushen_titanic_corruption : public ScriptedAI
{
    npc_norushen_titanic_corruption(Creature* creature) : ScriptedAI(creature)
    {
        me->SetReactState(REACT_PASSIVE);
    }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        me->setActive(true);

        if (InstanceScript* instance = me->GetInstanceScript())
            if (instance->GetBossState(DATA_NORUSHEN) == IN_PROGRESS)
                DoZoneInCombat();
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_ADD_ACTIVATE, 3s);
    }

    void EnterEvadeMode(EvadeReason /*why*/) override
    {
        me->DespawnOrUnsummon(1s);
    }

    void JustDied(Unit* /*killer*/) override
    {
        DoCastAOE(SPELL_CLEANSE_100, true);
        ReportTestCreatureDeath(me);
        me->DespawnOrUnsummon(2s);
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
                case EVENT_ADD_ACTIVATE:
                    me->SetReactState(REACT_AGGRESSIVE);
                    _events.ScheduleEvent(EVENT_TITANIC_SMASH, 10s, 14s);
                    _events.ScheduleEvent(EVENT_HURL_CORRUPTION, 12s, 20s);
                    _events.ScheduleEvent(EVENT_PIERCING_CORRUPTION, 7s, 20s);
                    _events.ScheduleEvent(EVENT_BURST_OF_CORRUPTION, 15s, 20s);
                    break;
                case EVENT_TITANIC_SMASH:
                    // aimed at the target's position when the cast starts, so it can be side-stepped
                    if (Unit* victim = me->GetVictim())
                        if (Creature* trigger = me->SummonCreature(WORLD_TRIGGER, *victim, TEMPSUMMON_TIMED_DESPAWN, 5s))
                            DoCast(trigger, SPELL_TITANIC_SMASH);
                    _events.Repeat(14s, 17s);
                    break;
                case EVENT_HURL_CORRUPTION:
                    DoCastVictim(SPELL_HURL_CORRUPTION);
                    _events.Repeat(20s, 21s);
                    break;
                case EVENT_PIERCING_CORRUPTION:
                    DoCastVictim(SPELL_PIERCING_CORRUPTION);
                    _events.Repeat(14s, 17s);
                    break;
                case EVENT_BURST_OF_CORRUPTION:
                    DoCastAOE(SPELL_BURST_OF_CORRUPTION);
                    _events.Repeat(20s, 30s);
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

// 72550 - Residual Corruption
struct npc_norushen_residual_corruption : public ScriptedAI
{
    npc_norushen_residual_corruption(Creature* creature) : ScriptedAI(creature)
    {
        SetCombatMovement(false);
        me->SetReactState(REACT_PASSIVE);
    }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        me->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
        me->SetUninteractible(true);
        me->SetImmuneToPC(true);
        DoCastSelf(SPELL_RESIDUAL_CORRUPTION, true);
    }

    void UpdateAI(uint32 /*diff*/) override { }
};

// 145214 - Unleashed Anger
class spell_norushen_unleashed_anger : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_UNLEASHED_ANGER_DUMMY, SPELL_UNLEASHED_ANGER_DAMAGE });
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;

        caster->CastSpell(GetTarget(), SPELL_UNLEASHED_ANGER_DUMMY, true);
        caster->CastSpell(GetTarget(), SPELL_UNLEASHED_ANGER_DAMAGE, true);
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_norushen_unleashed_anger::HandleRemove, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 144849 - Test of Serenity
// 144850 - Test of Reliance
// 144851 - Test of Confidence
class spell_norushen_test : public AuraScript
{
    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        Creature* amalgam = GetAmalgam(GetTarget());
        if (!amalgam)
            return;

        int32 type = DATA_PLAYER_TEST_REMOVED;
        switch (GetTargetApplication()->GetRemoveMode())
        {
            case AURA_REMOVE_BY_DEATH:
                type = DATA_PLAYER_TEST_DIED;
                break;
            case AURA_REMOVE_BY_EXPIRE:
                type = DATA_PLAYER_TEST_PASSED;
                break;
            default:
                break;
        }

        amalgam->AI()->SetGUID(GetTarget()->GetGUID(), type);
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_norushen_test::HandleRemove, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 145573 - Blind Hatred
class spell_norushen_blind_hatred_periodic : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_BLIND_HATRED_DAMAGE });
    }

    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        Unit* target = GetTarget();

        // no damage while the beam is still being channeled in place
        Creature* trigger = target->FindNearestCreature(NPC_BLIND_HATRED, 200.0f);
        if (!trigger || !trigger->AI()->GetData(DATA_BLIND_HATRED_MOVING))
            return;

        target->CastSpell(target, SPELL_BLIND_HATRED_DAMAGE, true);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_norushen_blind_hatred_periodic::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 145227 - Blind Hatred
class spell_norushen_blind_hatred_damage : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        Unit* caster = GetCaster();
        Creature* trigger = caster->FindNearestCreature(NPC_BLIND_HATRED, 200.0f);
        if (!trigger)
        {
            targets.clear();
            return;
        }

        // keep the players standing inside the beam between the Amalgam and the trigger
        Position source = caster->GetPosition();
        source.SetOrientation(caster->GetAbsoluteAngle(trigger));
        float const beamLength = caster->GetExactDist2d(trigger);

        targets.remove_if([&](WorldObject* target)
        {
            if (target->GetTypeId() != TYPEID_PLAYER)
                return true;

            if (!source.HasInArc(float(M_PI), target))
                return true;

            float const dist = source.GetExactDist2d(target);
            if (dist >= beamLength)
                return true;

            return std::abs(std::sin(source.GetRelativeAngle(target))) * dist >= BLIND_HATRED_BEAM_HALF_WIDTH;
        });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_norushen_blind_hatred_damage::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENTRY);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_norushen_blind_hatred_damage::FilterTargets, EFFECT_1, TARGET_UNIT_SRC_AREA_ENTRY);
    }
};

// 144421 - Corruption
class spell_norushen_corruption : public AuraScript
{
    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        Unit* target = GetTarget();

        int32 power = 0;
        if (Player* player = target->ToPlayer())
        {
            power = player->GetPower(POWER_ALTERNATE_POWER);

            if (power > 0)
                player->RemoveAurasDueToSpell(SPELL_PURIFIED);
            else if (!player->HasAura(SPELL_PURIFIED))
                player->AddAura(SPELL_PURIFIED, player);
        }
        else if (Player* owner = target->GetCharmerOrOwnerPlayerOrPlayerItself())
            power = owner->GetPower(POWER_ALTERNATE_POWER);

        // corruption above 25 lowers the damage done to the Amalgam by the same amount
        int32 amount = power > 25 ? power - 25 : 0;
        if (AuraEffect* damageEffect = GetEffect(EFFECT_1))
            damageEffect->SetAmount(-amount);
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        Unit* target = GetTarget();
        target->RemoveAurasDueToSpell(SPELL_PURIFIED);

        if (Player* player = target->ToPlayer())
            if (Pet* pet = player->GetPet())
                pet->RemoveAurasDueToSpell(SPELL_CORRUPTION);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_norushen_corruption::HandlePeriodic, EFFECT_2, SPELL_AURA_PERIODIC_DUMMY);
        AfterEffectRemove += AuraEffectRemoveFn(spell_norushen_corruption::HandleRemove, EFFECT_2, SPELL_AURA_PERIODIC_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 145735 - Icy Fear
class spell_norushen_icy_fear_damage : public SpellScript
{
    void CalculateDamage(SpellEffIndex /*effIndex*/)
    {
        // the lower the Amalgam's health, the more Icy Fear hits (up to twice the damage)
        float multiplier = 1.0f + (100.0f - GetCaster()->GetHealthPct()) / 100.0f;
        SetHitDamage(int32(GetHitDamage() * multiplier));
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_norushen_icy_fear_damage::CalculateDamage, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 145765 - Fusion
class spell_norushen_fusion : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_FUSION_AURA });
    }

    void HandleHitTarget(SpellEffIndex /*effIndex*/)
    {
        Unit* target = GetHitUnit();
        target->CastSpell(target, SPELL_FUSION_AURA, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_norushen_fusion::HandleHitTarget, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 146173 - Unleashed (Manifestation of Corruption)
// 146174 - Unleashed (Essence of Corruption)
class spell_norushen_unleashed : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_FOUL_LINK });
    }

    void HandleHitTarget(SpellEffIndex /*effIndex*/)
    {
        // Foul Link is channeled by the Amalgam; added as an aura so it does not interrupt the Amalgam's own channels
        GetHitUnit()->AddAura(SPELL_FOUL_LINK, GetCaster());
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_norushen_unleashed::HandleHitTarget, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 144452 - Purified
class spell_norushen_purified : public AuraScript
{
    static bool HasRole(Unit const* unit, ChrSpecializationRole role)
    {
        Player const* player = unit->ToPlayer();
        if (!player)
            return false;

        ChrSpecializationEntry const* spec = player->GetPrimarySpecializationEntry();
        return spec && spec->GetRole() == role;
    }

    void CalcHealingDone(AuraEffect const* /*aurEff*/, int32& amount, bool& /*canBeRecalculated*/)
    {
        if (HasRole(GetUnitOwner(), ChrSpecializationRole::Healer))
            amount = 25;
    }

    void CalcDamageTaken(AuraEffect const* /*aurEff*/, int32& amount, bool& /*canBeRecalculated*/)
    {
        if (HasRole(GetUnitOwner(), ChrSpecializationRole::Tank))
            amount = -25;
    }

    void CalcDamageDone(AuraEffect const* /*aurEff*/, int32& amount, bool& /*canBeRecalculated*/)
    {
        if (HasRole(GetUnitOwner(), ChrSpecializationRole::Dps))
            amount = 25;
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_norushen_purified::CalcHealingDone, EFFECT_0, SPELL_AURA_MOD_HEALING_DONE_PERCENT);
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_norushen_purified::CalcDamageTaken, EFFECT_1, SPELL_AURA_MOD_DAMAGE_PERCENT_TAKEN);
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_norushen_purified::CalcDamageDone, EFFECT_3, SPELL_AURA_MOD_DAMAGE_PERCENT_DONE);
    }
};

// 144479 - Expel Corruption (Test of Serenity): moves away from the Essence towards its target
struct at_norushen_expel_corruption : AreaTriggerAI
{
    at_norushen_expel_corruption(AreaTrigger* areatrigger) : AreaTriggerAI(areatrigger) { }

    void OnCreate(Spell const* /*creatingSpell*/) override
    {
        Unit* caster = at->GetCaster();
        if (!caster || !caster->IsCreature())
            return;

        Unit* target = ObjectAccessor::GetUnit(*at, caster->ToCreature()->AI()->GetGUID(DATA_EXPEL_CORRUPTION_TARGET));
        if (!target)
            return;

        std::vector<G3D::Vector3> path;
        path.emplace_back(at->GetPositionX(), at->GetPositionY(), at->GetPositionZ());
        path.emplace_back(target->GetPositionX(), target->GetPositionY(), target->GetPositionZ());
        at->InitSplines(path);
    }

    void OnUnitEnter(Unit* unit) override
    {
        // harmless for the first two seconds
        if (at->GetTimeSinceCreated() < 2000)
            return;

        Unit* caster = at->GetCaster();
        if (!caster || !caster->IsValidAttackTarget(unit))
            return;

        caster->AddAura(SPELL_EXPELLED_CORRUPTION_TEST, unit);
    }

    void OnUnitExit(Unit* unit) override
    {
        unit->RemoveAurasDueToSpell(SPELL_EXPELLED_CORRUPTION_TEST, at->GetCasterGuid());
    }
};

// 145064 - Expel Corruption: moves towards the Amalgam, hits the first player on its way or fuses with the Amalgam
struct at_norushen_expel_corruption_amalgam : AreaTriggerAI
{
    at_norushen_expel_corruption_amalgam(AreaTrigger* areatrigger) : AreaTriggerAI(areatrigger), _done(false) { }

    void OnCreate(Spell const* /*creatingSpell*/) override
    {
        Unit* caster = at->GetCaster();
        if (!caster || !caster->IsCreature())
            return;

        Unit* target = ObjectAccessor::GetUnit(*at, caster->ToCreature()->AI()->GetGUID(DATA_EXPEL_CORRUPTION_TARGET));
        if (!target)
            return;

        std::vector<G3D::Vector3> path;
        path.emplace_back(at->GetPositionX(), at->GetPositionY(), at->GetPositionZ());
        path.emplace_back(target->GetPositionX(), target->GetPositionY(), target->GetPositionZ());
        at->InitSplines(path);
    }

    void OnUnitEnter(Unit* unit) override
    {
        if (_done || at->GetTimeSinceCreated() < 2000)
            return;

        Unit* caster = at->GetCaster();
        if (!caster)
            return;

        if (unit->GetTypeId() == TYPEID_PLAYER && unit->IsAlive())
        {
            _done = true;
            caster->CastSpell(unit, SPELL_EXPELLED_CORRUPTION, true);
            at->SetDuration(0);
        }
        else if (unit->GetEntry() == NPC_AMALGAM_OF_CORRUPTION)
        {
            _done = true;
            unit->CastSpell(unit, SPELL_FUSION, true);
            at->SetDuration(0);
        }
    }

private:
    bool _done;
};

// 145074 - Residual Corruption: the first player who still has room for it absorbs 25 corruption
struct at_norushen_residual_corruption : AreaTriggerAI
{
    at_norushen_residual_corruption(AreaTrigger* areatrigger) : AreaTriggerAI(areatrigger), _done(false) { }

    void OnUnitEnter(Unit* unit) override
    {
        if (_done)
            return;

        Unit* caster = at->GetCaster();
        if (!caster || !caster->IsCreature())
            return;

        Player* player = unit->ToPlayer();
        if (!player || !player->IsAlive() || player->GetPower(POWER_ALTERNATE_POWER) > 75)
            return;

        _done = true;
        caster->CastSpell(player, SPELL_CORRUPT, CastSpellExtraArgs(true).AddSpellBP0(25));
        at->SetDuration(0);
        caster->ToCreature()->DespawnOrUnsummon(100ms);
    }

private:
    bool _done;
};

void AddSC_boss_norushen()
{
    RegisterSiegeOfOrgrimmarCreatureAI(boss_norushen_amalgam_of_corruption);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_norushen);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_norushen_blind_hatred);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_norushen_purifying_light);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_norushen_manifestation_of_corruption_1);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_norushen_essence_of_corruption_1);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_norushen_manifestation_of_corruption_2);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_norushen_essence_of_corruption_2);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_norushen_greater_corruption);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_norushen_titanic_corruption);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_norushen_residual_corruption);

    RegisterSpellScript(spell_norushen_unleashed_anger);
    RegisterSpellScript(spell_norushen_test);
    RegisterSpellScript(spell_norushen_blind_hatred_periodic);
    RegisterSpellScript(spell_norushen_blind_hatred_damage);
    RegisterSpellScript(spell_norushen_corruption);
    RegisterSpellScript(spell_norushen_icy_fear_damage);
    RegisterSpellScript(spell_norushen_fusion);
    RegisterSpellScript(spell_norushen_unleashed);
    RegisterSpellScript(spell_norushen_purified);

    RegisterAreaTriggerAI(at_norushen_expel_corruption);
    RegisterAreaTriggerAI(at_norushen_expel_corruption_amalgam);
    RegisterAreaTriggerAI(at_norushen_residual_corruption);
}
