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
 * Sha of Fear, terrace phase (normal mode). The heroic second phase (Dread Expanse: Submerge/Emerge, Waterspout,
 * Huddle in Terror, Naked and Afraid, Implacable Strike, Dread Spawns, Transfer Light) is not scripted: it was
 * disabled and incomplete in the reference, so heroic plays the terrace phase until the Sha dies.
 */

#include "ScriptMgr.h"
#include "terrace_of_endless_spring.h"
#include "Containers.h"
#include "InstanceScript.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "SpellAuraEffects.h"
#include "SpellInfo.h"
#include "SpellScript.h"
#include "ThreatManager.h"
#include <array>

enum ShaOfFearSpells
{
    // Sha of Fear
    SPELL_REACHING_ATTACK               = 119775,
    SPELL_EERIE_SKULL                   = 119519,
    SPELL_BREATH_OF_FEAR                = 119414,
    SPELL_BREATH_OF_FEAR_FEAR           = 125786,
    SPELL_THRASH_AURA                   = 131996,
    SPELL_THRASH_EXTRA_ATTACKS          = 131994,
    SPELL_CONJURE_TERROR_SPAWNS         = 119108,
    SPELL_ZERO_ENERGY_CUSTOM_REGEN      = 119417,
    SPELL_ZERO_ENERGY_ZERO_REGEN        = 72242,
    SPELL_GOREFIENDS_GRASP              = 108199,

    // Ominous Cackle (one per platform) and the shadow form it gives the players
    SPELL_OMINOUS_CACKLE_YANG           = 119593,
    SPELL_OMINOUS_CACKLE_CHENG          = 119693,
    SPELL_OMINOUS_CACKLE_JINLUN         = 119692,
    SPELL_OMINOUS_CACKLE_TRANSFORM      = 129147,

    // Pure Light / Champion of the Light / Wall of Light
    SPELL_LIGHT_WALL                    = 117865,
    SPELL_CHAMPION_OF_THE_LIGHT         = 117866,
    SPELL_LIGHT_WALL_READY              = 117770,
    SPELL_LIGHT_WALL_ACTIVE             = 107141,
    SPELL_WALL_OF_LIGHT                 = 117999,

    // Terror Spawn
    SPELL_DARK_BULWARK                  = 119083,
    SPELL_PENETRATING_BOLT              = 129075,
    SPELL_PENETRATING_BOLT_MISSILE      = 129077,

    // Bowmen
    SPELL_SELF_ROOT                     = 42716,
    SPELL_SHOOT                         = 119862,
    SPELL_DREAD_SPRAY                   = 120047,
    SPELL_DREAD_SPRAY_DIRECTION         = 119958,
    SPELL_DEATH_BLOSSOM                 = 119888,
    SPELL_SHA_GLOBE                     = 129178,

    // Sha Globe
    SPELL_SHA_GLOBE_VISUAL              = 129187,
    SPELL_SHA_GLOBE_PRE_VISUAL          = 132214,
    SPELL_SHA_GLOBE_DAMAGE              = 129189,
    SPELL_SHA_GLOBE_HEAL                = 129190,

    // Return to the Terrace
    SPELL_PURE_LIGHT_VISUAL             = 120216,
    SPELL_FEARLESS                      = 118977
};

enum ShaOfFearEvents
{
    // Sha of Fear
    EVENT_CHECK_MELEE                   = 1,
    EVENT_CHECK_PLAYERS,
    EVENT_EERIE_SKULL,
    EVENT_CHECK_ENERGY,
    EVENT_FIRST_TERRORS,
    EVENT_OMINOUS_CACKLE,
    EVENT_BERSERK,

    // Terror Spawn
    EVENT_PENETRATING_BOLT,

    // Bowmen
    EVENT_SHOOT,
    EVENT_DREAD_SPRAY,
    EVENT_DEATH_BLOSSOM,

    // Sha Globe
    EVENT_GLOBE_PRE_VISUAL,
    EVENT_GLOBE_HEAL
};

// Values kept clear of the ACTION_ ids of terrace_of_endless_spring.h
enum ShaOfFearActions
{
    ACTION_ACTIVATE_WALL_OF_LIGHT       = 101,
    ACTION_DEACTIVATE_WALL_OF_LIGHT     = 102,
    ACTION_SPAWN_TERROR                 = 103,
    ACTION_BOWMAN_AGGRESSIVE            = 104,
    ACTION_ACTIVATE_RETURN              = 105,
    ACTION_DEACTIVATE_RETURN            = 106
};

enum ShaOfFearCreatures
{
    NPC_YANG_GUOSHI                     = 61038,
    NPC_CHENG_KANG                      = 61042,
    NPC_JINLUN_KUN                      = 61046
};

struct ShaOfFearBowmanData
{
    uint32 Entry;
    uint32 CackleSpellId;
    Position Pos;
};

// One bowman per outer platform, each platform has its own Ominous Cackle spell
std::array<ShaOfFearBowmanData, 3> const ShaOfFearBowmen =
{ {
    { NPC_YANG_GUOSHI,  SPELL_OMINOUS_CACKLE_YANG,   { -1214.795f, -2824.823f, 41.24303f, 3.506719f } },
    { NPC_CHENG_KANG,   SPELL_OMINOUS_CACKLE_CHENG,  { -1075.198f, -2577.711f, 15.828019f, 1.725f } },
    { NPC_JINLUN_KUN,   SPELL_OMINOUS_CACKLE_JINLUN, { -832.0764f, -2745.405f, 31.67757f, 0.1583484f } }
} };

Position const ShaOfFearTerraceCenter = { -1017.52f, -2772.47f, 38.57f, 0.0f };
// Where the Pure Light stands, facing away from the Sha: the Wall of Light is the cone behind the Champion
Position const ShaOfFearLightPos = { -1017.835f, -2771.984f, 38.65444f, 4.718282f };
Position const ShaOfFearReturnPos = { -1017.94f, -2812.59f, 38.26f, 1.54f };

std::array<Position, 4> const ShaOfFearTerrorSpawnPos =
{ {
    { -1052.588f, -2788.164f, 38.268f, 0.0f },
    { -983.4550f, -2787.942f, 38.269f, 0.0f },
    { -989.6860f, -2772.245f, 38.303f, 0.0f },
    { -1046.274f, -2772.215f, 38.303f, 0.0f }
} };

float const SHA_OF_FEAR_RANGE_CHECK         = 75.0f;   // the Sha resets when no living player is this close
float const SHA_OF_FEAR_STRANDED_DIST       = 85.0f;   // players further than this from the terrace centre are on a platform
float const SHA_OF_FEAR_BREATH_RANGE        = 60.0f;
float const SHA_OF_FEAR_CACKLE_RANGE        = 70.0f;
uint32 const SHA_OF_FEAR_CACKLE_TARGETS     = 3;

static bool IsProtectedFromBreathOfFear(Unit const* caster, WorldObject const* target)
{
    if (!caster)
        return true;

    if (Unit const* unit = target->ToUnit())
        if (unit->HasAura(SPELL_WALL_OF_LIGHT) || unit->HasAura(SPELL_CHAMPION_OF_THE_LIGHT))
            return true;

    return !target->IsWithinDist2d(caster, SHA_OF_FEAR_BREATH_RANGE);
}

// 60999 - Sha of Fear
struct boss_sha_of_fear : public BossAI
{
    boss_sha_of_fear(Creature* creature) : BossAI(creature, DATA_SHA_OF_FEAR), _attackCount(0), _thrashHitsToSkip(0)
    {
        me->ApplySpellImmune(0, IMMUNITY_ID, SPELL_GOREFIENDS_GRASP, true);
    }

    void Reset() override
    {
        _Reset();
        me->SetReactState(REACT_DEFENSIVE);
        SetCombatMovement(false);
        me->SetPower(POWER_ENERGY, 0);
        DoCastSelf(SPELL_ZERO_ENERGY_ZERO_REGEN, true);

        _attackCount = 0;
        _thrashHitsToSkip = 0;
        _bowmen.fill(ObjectGuid::Empty);

        ReturnNpcsAction(ACTION_DEACTIVATE_RETURN);
        UpdateEngageable();
    }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);

        me->RemoveAurasDueToSpell(SPELL_ZERO_ENERGY_ZERO_REGEN);
        me->SetPower(POWER_ENERGY, 0);
        DoCastSelf(SPELL_ZERO_ENERGY_CUSTOM_REGEN, true);

        events.ScheduleEvent(EVENT_CHECK_MELEE, 1s);
        events.ScheduleEvent(EVENT_CHECK_PLAYERS, 2s);
        events.ScheduleEvent(EVENT_EERIE_SKULL, 6500ms);
        events.ScheduleEvent(EVENT_CHECK_ENERGY, 1s);
        events.ScheduleEvent(EVENT_FIRST_TERRORS, 30s);
        events.ScheduleEvent(EVENT_OMINOUS_CACKLE, 20s);
        events.ScheduleEvent(EVENT_BERSERK, 15min);
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        events.Reset();

        // Players sent to a platform cannot come back on their own once the encounter is over
        me->GetMap()->DoOnPlayers([this](Player* player)
        {
            if (player->IsAlive() && !player->IsGameMaster() && player->IsInCombat()
                && player->GetExactDist2d(&ShaOfFearTerraceCenter) > SHA_OF_FEAR_STRANDED_DIST)
                Unit::Kill(me, player, false);

            player->RemoveAurasDueToSpell(SPELL_CHAMPION_OF_THE_LIGHT);
            player->RemoveAurasDueToSpell(SPELL_FEARLESS);
            player->RemoveAurasDueToSpell(SPELL_OMINOUS_CACKLE_TRANSFORM);
        });

        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        BossAI::EnterEvadeMode(why);
    }

    void JustDied(Unit* /*killer*/) override
    {
        _JustDied();
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);

        me->GetMap()->DoOnPlayers([](Player* player)
        {
            player->RemoveAurasDueToSpell(SPELL_OMINOUS_CACKLE_TRANSFORM);
        });

        // Players still on a platform need a way back
        ReturnNpcsAction(ACTION_ACTIVATE_RETURN);
    }

    void JustSummoned(Creature* summon) override
    {
        summons.Summon(summon);

        // The bowmen wait on their platform for the players sent there
        switch (summon->GetEntry())
        {
            case NPC_YANG_GUOSHI:
            case NPC_CHENG_KANG:
            case NPC_JINLUN_KUN:
                break;
            default:
                if (me->IsEngaged())
                    DoZoneInCombat(summon);
                break;
        }
    }

    void SummonedCreatureDies(Creature* summon, Unit* /*killer*/) override
    {
        for (size_t i = 0; i < ShaOfFearBowmen.size(); ++i)
        {
            if (_bowmen[i] != summon->GetGUID())
                continue;

            _bowmen[i].Clear();
            if (events.GetTimeUntilEvent(EVENT_OMINOUS_CACKLE) > 30s)
                events.RescheduleEvent(EVENT_OMINOUS_CACKLE, 30s);
            break;
        }
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_SPAWN_TERROR:
            {
                // Two Terror Spawns at a time, alternating between the outer and the inner pair of positions
                size_t const first = summons.HasEntry(NPC_TERROR_SPAWN) ? 2 : 0;
                for (size_t i = first; i < first + 2; ++i)
                    me->SummonCreature(NPC_TERROR_SPAWN, ShaOfFearTerrorSpawnPos[i].GetPositionX(), ShaOfFearTerrorSpawnPos[i].GetPositionY(),
                        ShaOfFearTerrorSpawnPos[i].GetPositionZ(), me->GetOrientation(), TEMPSUMMON_CORPSE_DESPAWN);
                break;
            }
            case ACTION_SHA_INTRO:  // sent by Lei Shi on her defeat and by the instance after a reload; may arrive twice
                if (me->IsImmuneToPC())
                    me->SetImmuneToPC(false);
                break;
            default:
                break;
        }
    }

    // Thrash: every third melee swing, the Sha attacks twice more
    void DamageDealt(Unit* /*victim*/, uint32& /*damage*/, DamageEffectType damageType) override
    {
        if (damageType != DIRECT_DAMAGE)
            return;

        if (_thrashHitsToSkip)
        {
            --_thrashHitsToSkip;
            return;
        }

        ++_attackCount;
        if (_attackCount == 2)
            DoCastSelf(SPELL_THRASH_AURA, true);
        else if (_attackCount >= 3)
        {
            me->RemoveAurasDueToSpell(SPELL_THRASH_AURA);
            DoCastSelf(SPELL_THRASH_EXTRA_ATTACKS, true);
            _thrashHitsToSkip = 2;
            _attackCount = 0;
        }
    }

    void ExecuteEvent(uint32 eventId) override
    {
        switch (eventId)
        {
            case EVENT_CHECK_MELEE:
            {
                // The Sha always attacks the Champion of the Light
                ThreatManager& threat = me->GetThreatManager();
                if (Player* champion = GetChampionOfTheLight())
                {
                    if (threat.GetFixateTarget() != champion)
                        threat.FixateTarget(champion);
                }
                else if (threat.GetFixateTarget())
                    threat.ClearFixate();

                if (Unit* victim = me->GetVictim())
                    if (!me->IsWithinMeleeRange(victim))
                        if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 80.0f, true))
                            DoCast(target, SPELL_REACHING_ATTACK);

                events.Repeat(1s);
                break;
            }
            case EVENT_CHECK_PLAYERS:
            {
                bool playerInRange = false;
                me->GetMap()->DoOnPlayers([this, &playerInRange](Player* player)
                {
                    if (player->IsAlive() && !player->IsGameMaster() && player->GetDistance(me) < SHA_OF_FEAR_RANGE_CHECK)
                        playerInRange = true;
                });

                if (!playerInRange)
                {
                    EnterEvadeMode(EvadeReason::NoHostiles);
                    return;
                }

                events.Repeat(2s);
                break;
            }
            case EVENT_EERIE_SKULL:
                if (Unit* target = SelectTarget(SelectTargetMethod::Random, 1, 80.0f, true))
                    DoCast(target, SPELL_EERIE_SKULL, true);
                events.Repeat(6500ms);
                break;
            case EVENT_CHECK_ENERGY:
                if (me->GetPower(POWER_ENERGY) >= me->GetMaxPower(POWER_ENERGY))
                {
                    if (Creature* pureLight = ObjectAccessor::GetCreature(*me, instance->GetGuidData(NPC_PURE_LIGHT_TERRACE)))
                        DoCast(pureLight, SPELL_BREATH_OF_FEAR);
                    else
                        DoCastSelf(SPELL_BREATH_OF_FEAR);
                    me->SetPower(POWER_ENERGY, 0);
                }
                events.Repeat(1s);
                break;
            case EVENT_FIRST_TERRORS:
                DoCastSelf(SPELL_CONJURE_TERROR_SPAWNS, true);
                break;
            case EVENT_OMINOUS_CACKLE:
                DoOminousCackle();
                events.Repeat(me->GetMap()->Is25ManRaid() ? 45s : 90s);
                break;
            case EVENT_BERSERK:
                DoCastSelf(SPELL_TOES_BERSERK, true);
                break;
            default:
                break;
        }
    }

private:
    // The Sha cannot be engaged before Lei Shi is defeated
    void UpdateEngageable()
    {
        bool const engageable = instance->GetBossState(DATA_LEI_SHI) == DONE;
        if (me->IsImmuneToPC() == engageable)
            me->SetImmuneToPC(!engageable);
    }

    Player* GetChampionOfTheLight() const
    {
        Player* champion = nullptr;
        me->GetMap()->DoOnPlayers([&champion](Player* player)
        {
            if (!champion && player->IsAlive() && player->HasAura(SPELL_CHAMPION_OF_THE_LIGHT))
                champion = player;
        });
        return champion;
    }

    bool IsBowmanActive(size_t index) const
    {
        Creature* bowman = ObjectAccessor::GetCreature(*me, _bowmen[index]);
        return bowman && bowman->IsAlive();
    }

    // Wakes the bowman of a free platform (or picks any platform if all three are taken) and sends players to it
    void DoOminousCackle()
    {
        std::vector<size_t> freePlatforms;
        for (size_t i = 0; i < ShaOfFearBowmen.size(); ++i)
            if (!IsBowmanActive(i))
                freePlatforms.push_back(i);

        size_t index = 0;
        if (!freePlatforms.empty())
        {
            index = Trinity::Containers::SelectRandomContainerElement(freePlatforms);
            ShaOfFearBowmanData const& data = ShaOfFearBowmen[index];
            if (Creature* bowman = me->SummonCreature(data.Entry, data.Pos, TEMPSUMMON_MANUAL_DESPAWN))
            {
                _bowmen[index] = bowman->GetGUID();
                if (bowman->IsAIEnabled())
                    bowman->AI()->DoAction(ACTION_BOWMAN_AGGRESSIVE);
            }
        }
        else
            index = urand(0, ShaOfFearBowmen.size() - 1);

        DoCastSelf(ShaOfFearBowmen[index].CackleSpellId);
    }

    void ReturnNpcsAction(int32 action)
    {
        std::list<Creature*> returnNpcs;
        me->GetCreatureListWithEntryInGrid(returnNpcs, NPC_RETURN_TO_TERRACE, 300.0f);
        for (Creature* returnNpc : returnNpcs)
            if (returnNpc->IsAIEnabled())
                returnNpc->AI()->DoAction(action);
    }

    std::array<ObjectGuid, 3> _bowmen;
    uint8 _attackCount;
    uint8 _thrashHitsToSkip;
};

// 60788 - Pure Light Terrace
struct npc_sha_of_fear_pure_light : public ScriptedAI
{
    npc_sha_of_fear_pure_light(Creature* creature) : ScriptedAI(creature), _wallActive(false), _checkTimer(200) { }

    void Reset() override
    {
        me->SetFaction(FACTION_FRIENDLY);
        DoCastSelf(SPELL_LIGHT_WALL, true);
        if (!_wallActive)
            DoCastSelf(SPELL_LIGHT_WALL_READY, true);
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_ACTIVATE_WALL_OF_LIGHT:
                if (_wallActive)
                    break;
                _wallActive = true;
                DoCastSelf(SPELL_LIGHT_WALL_ACTIVE, true);
                me->RemoveAurasDueToSpell(SPELL_LIGHT_WALL_READY);
                break;
            case ACTION_DEACTIVATE_WALL_OF_LIGHT:
                if (!_wallActive)
                    break;
                _wallActive = false;
                DoCastSelf(SPELL_LIGHT_WALL_READY, true);
                me->RemoveAurasDueToSpell(SPELL_LIGHT_WALL_ACTIVE);
                break;
            default:
                break;
        }
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        damage = 0;
    }

    void UpdateAI(uint32 diff) override
    {
        if (_checkTimer > diff)
        {
            _checkTimer -= diff;
            return;
        }

        _checkTimer = 100;

        // Players in the 60 degree cone behind the Champion are inside the Wall of Light
        bool const wallActive = _wallActive;
        me->GetMap()->DoOnPlayers([wallActive](Player* player)
        {
            if (wallActive && ShaOfFearLightPos.HasInArc(float(M_PI) / 3.0f, player))
            {
                if (!player->HasAura(SPELL_WALL_OF_LIGHT) && !player->HasAura(SPELL_CHAMPION_OF_THE_LIGHT))
                    player->CastSpell(player, SPELL_WALL_OF_LIGHT, true);
            }
            else
                player->RemoveAurasDueToSpell(SPELL_WALL_OF_LIGHT);
        });
    }

private:
    bool _wallActive;
    uint32 _checkTimer;
};

// 61034 - Terror Spawn
struct npc_sha_of_fear_terror_spawn : public ScriptedAI
{
    npc_sha_of_fear_terror_spawn(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        me->SetControlled(true, UNIT_STATE_ROOT);
        DoCastSelf(SPELL_DARK_BULWARK, true);

        _events.Reset();
        _events.ScheduleEvent(EVENT_PENETRATING_BOLT, 5s);
    }

    // Dark Bulwark: the shield takes every hit from the front (its block-in-front auras are not implemented in the core)
    void DamageTaken(Unit* attacker, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        if (attacker && attacker != me && me->isInFront(attacker))
            damage = 0;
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
                case EVENT_PENETRATING_BOLT:
                    DoCastSelf(SPELL_PENETRATING_BOLT);
                    _events.Repeat(5s);
                    break;
                default:
                    break;
            }
        }
    }

private:
    EventMap _events;
};

// 61038 - Yang Guoshi, 61042 - Cheng Kang, 61046 - Jinlun Kun
struct npc_sha_of_fear_bowman : public ScriptedAI
{
    npc_sha_of_fear_bowman(Creature* creature) : ScriptedAI(creature), _nextGlobePct(95), _cackleCheckTimer(1000) { }

    void Reset() override
    {
        DoCastSelf(SPELL_SELF_ROOT, true);
        _events.Reset();
        _nextGlobePct = 95;
        _cackleCheckTimer = 1000;
    }

    void DoAction(int32 action) override
    {
        if (action != ACTION_BOWMAN_AGGRESSIVE)
            return;

        me->SetReactState(REACT_AGGRESSIVE);
        me->RemoveUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
        me->setActive(true);

        if (Creature* returnNpc = me->FindNearestCreature(NPC_RETURN_TO_TERRACE, 30.0f))
            if (returnNpc->IsAIEnabled())
                returnNpc->AI()->DoAction(ACTION_DEACTIVATE_RETURN);
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        RemoveOminousCackleNearby();
        _events.ScheduleEvent(EVENT_SHOOT, 500ms);
        _events.ScheduleEvent(EVENT_DREAD_SPRAY, 8s);
    }

    void JustDied(Unit* /*killer*/) override
    {
        if (Creature* returnNpc = me->FindNearestCreature(NPC_RETURN_TO_TERRACE, 30.0f))
            if (returnNpc->IsAIEnabled())
                returnNpc->AI()->DoAction(ACTION_ACTIVATE_RETURN);
    }

    // A Sha Globe for every 5% of health lost; Death Blossom at 25%
    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        while (_nextGlobePct >= 10 && me->HealthBelowPctDamaged(_nextGlobePct, damage))
        {
            DoCastSelf(SPELL_SHA_GLOBE, true);
            if (_nextGlobePct == 25)
                _events.ScheduleEvent(EVENT_DEATH_BLOSSOM, 1s);
            _nextGlobePct -= 5;
        }
    }

    void UpdateAI(uint32 diff) override
    {
        // Players arriving on the platform lose the shadow form of Ominous Cackle
        if (_cackleCheckTimer <= diff)
        {
            RemoveOminousCackleNearby();
            _cackleCheckTimer = 1000;
        }
        else
            _cackleCheckTimer -= diff;

        if (!UpdateVictim())
            return;

        _events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_SHOOT:
                    DoCastVictim(SPELL_SHOOT);
                    _events.Repeat(3s);
                    break;
                case EVENT_DREAD_SPRAY:
                    DoCastSelf(SPELL_DREAD_SPRAY);
                    _events.DelayEvents(8500ms);
                    _events.ScheduleEvent(EVENT_DREAD_SPRAY, 20s);
                    break;
                case EVENT_DEATH_BLOSSOM:
                    DoCastSelf(SPELL_DEATH_BLOSSOM);
                    _events.DelayEvents(8s);
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    void RemoveOminousCackleNearby()
    {
        me->GetMap()->DoOnPlayers([this](Player* player)
        {
            if (player->GetDistance(me) < 30.0f)
                player->RemoveAurasDueToSpell(SPELL_OMINOUS_CACKLE_TRANSFORM);
        });
    }

    EventMap _events;
    int32 _nextGlobePct;
    uint32 _cackleCheckTimer;
};

// 65691 - Sha Globe
struct npc_sha_of_fear_sha_globe : public ScriptedAI
{
    npc_sha_of_fear_sha_globe(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        me->SetReactState(REACT_PASSIVE);
        DoCastSelf(SPELL_SELF_ROOT, true);
        DoCastSelf(SPELL_SHA_GLOBE_VISUAL, true);
        _events.ScheduleEvent(EVENT_GLOBE_PRE_VISUAL, 5s);
        _events.ScheduleEvent(EVENT_GLOBE_HEAL, 13s);
    }

    // A player intercepted the globe: it does not heal the bowman
    void SpellHitTarget(WorldObject* /*target*/, SpellInfo const* spellInfo) override
    {
        if (spellInfo->Id != SPELL_SHA_GLOBE_DAMAGE)
            return;

        _events.Reset();
        me->RemoveAllAuras();
        me->DespawnOrUnsummon(500ms);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_GLOBE_PRE_VISUAL:
                    DoCastSelf(SPELL_SHA_GLOBE_PRE_VISUAL);
                    break;
                case EVENT_GLOBE_HEAL:
                    DoCastSelf(SPELL_SHA_GLOBE_HEAL, true);
                    me->RemoveAllAuras();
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

// 65736 - Return to the Terrace
struct npc_sha_of_fear_return_to_terrace : public ScriptedAI
{
    npc_sha_of_fear_return_to_terrace(Creature* creature) : ScriptedAI(creature), _active(false) { }

    void JustAppeared() override
    {
        ScriptedAI::JustAppeared();
        Deactivate();
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_ACTIVATE_RETURN:
                _active = true;
                me->SetUninteractible(false);
                me->SetNpcFlag(UNIT_NPC_FLAG_GOSSIP);
                DoCastSelf(SPELL_PURE_LIGHT_VISUAL, true);
                break;
            case ACTION_DEACTIVATE_RETURN:
                Deactivate();
                break;
            default:
                break;
        }
    }

    bool OnGossipHello(Player* player) override
    {
        CloseGossipMenuFor(player);
        if (!_active)
            return true;

        // Fearless only, without its teleport effects
        player->AddAura(SPELL_FEARLESS, player);
        player->NearTeleportTo(ShaOfFearReturnPos);
        return true;
    }

    void UpdateAI(uint32 /*diff*/) override { }

private:
    void Deactivate()
    {
        _active = false;
        me->SetUninteractible(true);
        me->RemoveNpcFlag(UNIT_NPC_FLAG_GOSSIP);
        me->RemoveAurasDueToSpell(SPELL_PURE_LIGHT_VISUAL);
    }

    bool _active;
};

// 117866 - Champion of the Light
class spell_sha_of_fear_champion_of_the_light : public SpellScript
{
    PrepareSpellScript(spell_sha_of_fear_champion_of_the_light);

    // Only one Champion, standing in the Pure Light
    void SelectChampion(std::list<WorldObject*>& targets)
    {
        for (auto itr = targets.begin(); itr != targets.end();)
        {
            Player* player = (*itr)->ToPlayer();
            if (!player || !player->IsAlive())
            {
                itr = targets.erase(itr);
                continue;
            }

            if (!player->IsWithinDist2d(&ShaOfFearLightPos, 3.0f))
            {
                player->RemoveAurasDueToSpell(SPELL_CHAMPION_OF_THE_LIGHT);
                itr = targets.erase(itr);
            }
            else if (player->HasAura(SPELL_CHAMPION_OF_THE_LIGHT))
            {
                targets.clear();
                return;
            }
            else
                ++itr;
        }

        Trinity::Containers::RandomResize(targets, 1);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_sha_of_fear_champion_of_the_light::SelectChampion,
            EFFECT_0, TARGET_UNIT_SRC_AREA_ENTRY);
    }
};

class spell_sha_of_fear_champion_of_the_light_aura : public AuraScript
{
    PrepareAuraScript(spell_sha_of_fear_champion_of_the_light_aura);

    void NotifyPureLight(int32 action)
    {
        if (Creature* pureLight = Object::ToCreature(GetCaster()))
            if (pureLight->IsAIEnabled())
                pureLight->AI()->DoAction(action);
    }

    void AfterApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        NotifyPureLight(ACTION_ACTIVATE_WALL_OF_LIGHT);
    }

    void AfterRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        NotifyPureLight(ACTION_DEACTIVATE_WALL_OF_LIGHT);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_sha_of_fear_champion_of_the_light_aura::AfterApply,
            EFFECT_0, SPELL_AURA_MOD_SCALE, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_sha_of_fear_champion_of_the_light_aura::AfterRemove,
            EFFECT_0, SPELL_AURA_MOD_SCALE, AURA_EFFECT_HANDLE_REAL);
    }
};

// 119414 - Breath of Fear
class spell_sha_of_fear_breath_of_fear : public SpellScript
{
    PrepareSpellScript(spell_sha_of_fear_breath_of_fear);

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        Unit* caster = GetCaster();
        targets.remove_if([caster](WorldObject* target) { return IsProtectedFromBreathOfFear(caster, target); });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_sha_of_fear_breath_of_fear::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

class spell_sha_of_fear_breath_of_fear_aura : public AuraScript
{
    PrepareAuraScript(spell_sha_of_fear_breath_of_fear_aura);

    // Reaching the Wall of Light stops the damage
    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        if (IsProtectedFromBreathOfFear(GetCaster(), GetTarget()))
            PreventDefaultAction();
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_sha_of_fear_breath_of_fear_aura::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DAMAGE);
    }
};

// 125786 - Breath of Fear (fear)
class spell_sha_of_fear_breath_of_fear_fear : public SpellScript
{
    PrepareSpellScript(spell_sha_of_fear_breath_of_fear_fear);

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        Unit* caster = GetCaster();
        targets.remove_if([caster](WorldObject* target) { return IsProtectedFromBreathOfFear(caster, target); });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_sha_of_fear_breath_of_fear_fear::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_sha_of_fear_breath_of_fear_fear::FilterTargets, EFFECT_1, TARGET_UNIT_SRC_AREA_ENEMY);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_sha_of_fear_breath_of_fear_fear::FilterTargets, EFFECT_2, TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

// 119108 - Conjure Terror Spawns
class spell_sha_of_fear_conjure_terror_spawns : public AuraScript
{
    PrepareAuraScript(spell_sha_of_fear_conjure_terror_spawns);

    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        if (Creature* sha = GetTarget()->ToCreature())
            if (sha->IsAIEnabled())
                sha->AI()->DoAction(ACTION_SPAWN_TERROR);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_sha_of_fear_conjure_terror_spawns::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 129075 - Penetrating Bolt
class spell_sha_of_fear_penetrating_bolt : public SpellScript
{
    PrepareSpellScript(spell_sha_of_fear_penetrating_bolt);

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PENETRATING_BOLT_MISSILE });
    }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        Trinity::Containers::RandomResize(targets, 1);
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        if (Unit* target = GetHitUnit())
            GetCaster()->CastSpell(target, SPELL_PENETRATING_BOLT_MISSILE, true);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_sha_of_fear_penetrating_bolt::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_sha_of_fear_penetrating_bolt::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 119593, 119692, 119693 - Ominous Cackle
class spell_sha_of_fear_ominous_cackle : public SpellScript
{
    PrepareSpellScript(spell_sha_of_fear_ominous_cackle);

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        Unit* caster = GetCaster();
        targets.remove_if([caster](WorldObject* target)
        {
            Player* player = target->ToPlayer();
            return !player || player->IsGameMaster() || player->HasAura(SPELL_OMINOUS_CACKLE_TRANSFORM)
                || player->GetExactDist2d(caster) > SHA_OF_FEAR_CACKLE_RANGE;
        });

        Trinity::Containers::RandomResize(targets, SHA_OF_FEAR_CACKLE_TARGETS);
    }

    // The player is carried in shadow form to the platform of this spell's bowman
    void HandleScript(SpellEffIndex /*effIndex*/)
    {
        Player* player = GetHitPlayer();
        if (!player)
            return;

        for (ShaOfFearBowmanData const& data : ShaOfFearBowmen)
        {
            if (data.CackleSpellId != GetSpellInfo()->Id)
                continue;

            player->CastSpell(player, SPELL_OMINOUS_CACKLE_TRANSFORM, true);

            // Land a few yards in front of the bowman, on the terrace side
            float const angle = data.Pos.GetAbsoluteAngle(&ShaOfFearTerraceCenter);
            Position dest(data.Pos.GetPositionX() + 5.0f * std::cos(angle), data.Pos.GetPositionY() + 5.0f * std::sin(angle), data.Pos.GetPositionZ());
            player->GetMotionMaster()->MoveJump(dest, 40.0f, 20.0f);
            break;
        }
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_sha_of_fear_ominous_cackle::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_sha_of_fear_ominous_cackle::HandleScript, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 129147 - Ominous Cackle (shadow form)
class spell_sha_of_fear_ominous_cackle_transform : public AuraScript
{
    PrepareAuraScript(spell_sha_of_fear_ominous_cackle_transform);

    void HandleApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (Player* player = GetTarget()->ToPlayer())
        {
            player->ApplySpellImmune(GetId(), IMMUNITY_EFFECT, SPELL_EFFECT_LEAP, true);
            player->UnsummonPetTemporaryIfAny();
        }
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (Player* player = GetTarget()->ToPlayer())
        {
            player->ApplySpellImmune(GetId(), IMMUNITY_EFFECT, SPELL_EFFECT_LEAP, false);
            player->ResummonPetTemporaryUnSummonedIfAny();
        }
    }

    void Register() override
    {
        OnEffectApply += AuraEffectApplyFn(spell_sha_of_fear_ominous_cackle_transform::HandleApply, EFFECT_0, SPELL_AURA_TRANSFORM, AURA_EFFECT_HANDLE_REAL);
        OnEffectRemove += AuraEffectRemoveFn(spell_sha_of_fear_ominous_cackle_transform::HandleRemove, EFFECT_0, SPELL_AURA_TRANSFORM, AURA_EFFECT_HANDLE_REAL);
    }
};

// 120047 - Dread Spray
class spell_sha_of_fear_dread_spray : public AuraScript
{
    PrepareAuraScript(spell_sha_of_fear_dread_spray);

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DREAD_SPRAY_DIRECTION });
    }

    // Every tick the bowman turns to a random direction and sprays it
    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        Unit* bowman = GetTarget();
        float const orientation = frand(0.0f, 2.0f * float(M_PI));
        bowman->SetOrientation(orientation);
        bowman->SetFacingTo(orientation);

        Position dest(bowman->GetPositionX() + 20.0f * std::cos(orientation), bowman->GetPositionY() + 20.0f * std::sin(orientation),
            bowman->GetPositionZ(), orientation);
        bowman->CastSpell(dest, SPELL_DREAD_SPRAY_DIRECTION, true);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_sha_of_fear_dread_spray::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 119983 - Dread Spray (damage)
class spell_sha_of_fear_dread_spray_damage : public SpellScript
{
    PrepareSpellScript(spell_sha_of_fear_dread_spray_damage);

    // The client data gives a 40 yard circle; the spray only hits what is in front of the bowman
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        Unit* caster = GetCaster();
        targets.remove_if([caster](WorldObject* target) { return !caster->isInFront(target, float(M_PI) / 2.0f); });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_sha_of_fear_dread_spray_damage::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_sha_of_fear_dread_spray_damage::FilterTargets, EFFECT_1, TARGET_UNIT_SRC_AREA_ENEMY);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_sha_of_fear_dread_spray_damage::FilterTargets, EFFECT_2, TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

// 119887 - Death Blossom
class spell_sha_of_fear_death_blossom : public SpellScript
{
    PrepareSpellScript(spell_sha_of_fear_death_blossom);

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        Unit* caster = GetCaster();
        targets.remove_if([caster](WorldObject* target) { return !target->IsWithinLOSInMap(caster); });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_sha_of_fear_death_blossom::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

// 118977 - Fearless
class spell_sha_of_fear_fearless : public AuraScript
{
    PrepareAuraScript(spell_sha_of_fear_fearless);

    void HandleApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        GetTarget()->ApplySpellImmune(GetId(), IMMUNITY_ID, SPELL_BREATH_OF_FEAR, true);
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        GetTarget()->ApplySpellImmune(GetId(), IMMUNITY_ID, SPELL_BREATH_OF_FEAR, false);
    }

    void Register() override
    {
        OnEffectApply += AuraEffectApplyFn(spell_sha_of_fear_fearless::HandleApply, EFFECT_0, SPELL_AURA_MOD_DAMAGE_PERCENT_DONE, AURA_EFFECT_HANDLE_REAL);
        OnEffectRemove += AuraEffectRemoveFn(spell_sha_of_fear_fearless::HandleRemove, EFFECT_0, SPELL_AURA_MOD_DAMAGE_PERCENT_DONE, AURA_EFFECT_HANDLE_REAL);
    }
};

void AddSC_boss_sha_of_fear()
{
    RegisterTerraceOfEndlessSpringCreatureAI(boss_sha_of_fear);
    RegisterTerraceOfEndlessSpringCreatureAI(npc_sha_of_fear_pure_light);
    RegisterTerraceOfEndlessSpringCreatureAI(npc_sha_of_fear_terror_spawn);
    RegisterTerraceOfEndlessSpringCreatureAI(npc_sha_of_fear_bowman);
    RegisterTerraceOfEndlessSpringCreatureAI(npc_sha_of_fear_sha_globe);
    RegisterTerraceOfEndlessSpringCreatureAI(npc_sha_of_fear_return_to_terrace);

    RegisterSpellAndAuraScriptPair(spell_sha_of_fear_champion_of_the_light, spell_sha_of_fear_champion_of_the_light_aura);
    RegisterSpellAndAuraScriptPair(spell_sha_of_fear_breath_of_fear, spell_sha_of_fear_breath_of_fear_aura);
    RegisterSpellScript(spell_sha_of_fear_breath_of_fear_fear);
    RegisterSpellScript(spell_sha_of_fear_conjure_terror_spawns);
    RegisterSpellScript(spell_sha_of_fear_penetrating_bolt);
    RegisterSpellScript(spell_sha_of_fear_ominous_cackle);
    RegisterSpellScript(spell_sha_of_fear_ominous_cackle_transform);
    RegisterSpellScript(spell_sha_of_fear_dread_spray);
    RegisterSpellScript(spell_sha_of_fear_dread_spray_damage);
    RegisterSpellScript(spell_sha_of_fear_death_blossom);
    RegisterSpellScript(spell_sha_of_fear_fearless);
}
