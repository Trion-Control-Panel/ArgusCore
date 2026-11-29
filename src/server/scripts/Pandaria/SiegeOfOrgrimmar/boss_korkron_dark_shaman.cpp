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
#include "siege_of_orgrimmar.h"
#include "GameObject.h"
#include "InstanceScript.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "SpellScript.h"
#include "TemporarySummon.h"

#include <cmath>
#include <list>

enum DarkShamansSpells
{
    // Both shamans
    SPELL_SPIRIT_LINK_HAROMM        = 144227, // dummy marker aura, the shared health is done by the script
    SPELL_SPIRIT_LINK_KARDRIS       = 144226,
    SPELL_BLOODLUST                 = 144302, // TARGET_UNIT_SRC_AREA_ENTRY: conditions limit it to the shamans and their wolves
    SPELL_BERSERK                   = 26662,

    SPELL_POISONMIST_TOTEM          = 144288, // 85%
    SPELL_FOULSTREAM_TOTEM          = 144289, // 65%
    SPELL_ASHFLARE_TOTEM            = 144290, // 50%
    SPELL_RUSTEDIRON_TOTEM          = 144291, // 95%, heroic and above

    // Darkfang and Bloodclaw
    SPELL_SWIPE                     = 144303,
    SPELL_REND                      = 144304,

    // Earthbreaker Haromm
    SPELL_FROSTSTORM_STRIKE         = 144215,
    SPELL_TOXIC_MIST                = 144089, // periodic damage + periodic trigger of Toxicity
    SPELL_TOXICITY                  = 144107,
    SPELL_FOUL_STREAM               = 144090, // 70 x 10 yard rectangle in front of the caster
    SPELL_ASHEN_WALL                = 144070, // script effect on the target
    SPELL_ASHEN_WALL_SUMMON         = 144071, // summons an Ash Elemental at the destination
    SPELL_ASH_ELEMENTAL_SPAWN       = 144222,
    SPELL_IRON_TOMB_AOE             = 144328, // script effect, cast 144329 on the hit target
    SPELL_IRON_TOMB_SUMMON          = 144329, // summons the Iron Tomb npc
    SPELL_IRON_TOMB_DMG             = 144334, // Iron Tomb npc: spawns the tomb gameobject, damage + knockback around it

    // Wavebinder Kardris
    SPELL_FROSTSTORM_BOLT           = 144214,
    SPELL_TOXIC_STORM_SUMMON        = 144005, // summons a Toxic Storm at the target
    SPELL_TOXIC_STORM_AURA          = 144006, // periodic 144017 damage around the storm
    SPELL_TOXIC_STORM_TORNADO       = 144019, // summons a Toxic Tornado near the storm
    SPELL_TOXIC_TORNADO_AURA        = 144029, // periodic 144030 damage + knockback around the tornado
    SPELL_FOUL_GEYSER               = 143990, // dummy on the target, periodic trigger of 143992 on the caster
    SPELL_FOUL_GEYSER_MISSILE       = 143992, // -> 143993 damage + summons a Foul Slime
    SPELL_FOULNESS                  = 144064, // Foul Slime: periodic 144066 damage around it
    SPELL_FALLING_ASH_SUMMON        = 143973, // summons a Falling Ash
    SPELL_FALLING_ASH_COSMETIC      = 143986,
    SPELL_FALLING_ASH_DMG           = 143987,
    SPELL_IRON_PRISON               = 144330  // two random enemies (SpellTargetRestrictions)
};

enum DarkShamansCreatures
{
    NPC_DARKFANG                    = 71921, // Haromm's wolf
    NPC_BLOODCLAW                   = 71923, // Kardris' wolf

    NPC_ASH_ELEMENTAL               = 71827,
    NPC_IRON_TOMB                   = 71941,
    NPC_TOXIC_STORM                 = 71801,
    NPC_TOXIC_TORNADO               = 71817,
    NPC_FOUL_SLIME                  = 71825,
    NPC_FALLING_ASH                 = 71789
};

enum DarkShamansGameObjects
{
    GO_IRON_TOMB                    = 220864
};

enum DarkShamansEvents
{
    // Darkfang and Bloodclaw
    EVENT_SWIPE                     = 1,
    EVENT_REND,

    // Both shamans
    EVENT_BERSERK,

    // Earthbreaker Haromm
    EVENT_FROSTSTORM_STRIKE,
    EVENT_TOXIC_MIST,
    EVENT_FOUL_STREAM,
    EVENT_ASHEN_WALL,
    EVENT_IRON_TOMB,

    // Wavebinder Kardris
    EVENT_FROSTSTORM_BOLT,
    EVENT_TOXIC_STORM,
    EVENT_FOUL_GEYSER,
    EVENT_FALLING_ASH,
    EVENT_IRON_PRISON,

    // Toxic Storm
    EVENT_SUMMON_TORNADO,

    // Foul Slime
    EVENT_FOUL_SLIME_MOVE,

    // Ash Elemental
    EVENT_ASH_ELEMENTAL_TARGET
};

enum DarkShamansMisc
{
    ACTION_CLEANUP_SUMMONS          = 1,
    POINT_FALLING_ASH               = 1
};

enum DarkShamansTotems : uint8
{
    TOTEM_POISONMIST                = 0,
    TOTEM_FOULSTREAM,
    TOTEM_ASHFLARE,
    TOTEM_RUSTEDIRON,

    MAX_TOTEM_TYPES
};

constexpr float DARK_SHAMANS_EVADE_DISTANCE = 115.0f;
constexpr Milliseconds DARK_SHAMANS_EVADE_CHECK = 5s;
constexpr Milliseconds DARK_SHAMANS_HEALTH_CHECK = 1s;
constexpr Milliseconds DARK_SHAMANS_BERSERK = 9min;
constexpr float DARK_SHAMANS_CLEANUP_RANGE = 200.0f;

constexpr float FALLING_ASH_HEIGHT = 30.0f;
constexpr float FALLING_ASH_SPEED_RATE = 0.3f;
constexpr uint8 ASHEN_WALL_ELEMENTAL_COUNT = 8;
constexpr float ASHEN_WALL_SPACING = 5.0f;
constexpr float ASH_ELEMENTAL_SEARCH_RANGE = 5.0f;

// On the pull both shamans jump off their wolves and fight in the room below their spawn; a wipe brings them back there
Position const DarkShamansHomePos[2] =
{
    { 1602.82f, -4381.28f, 20.71f, 3.68f }, // Earthbreaker Haromm
    { 1600.19f, -4376.89f, 20.95f, 3.68f }  // Wavebinder Kardris
};

// Earthbreaker Haromm and Wavebinder Kardris share one encounter. Their health is kept equal (Spirit Link): every second the
// healthier one is lowered to the other's health. Both summon a totem at 85%, 65% and 50% health (and 95% in heroic) that
// unlocks one ability for each of them, and Bloodlust at 25%.
struct korkron_dark_shamanAI : public BossAI
{
    explicit korkron_dark_shamanAI(Creature* creature) : BossAI(creature, DATA_KORKRON_DARK_SHAMANS),
        _healthCheckTimer(DARK_SHAMANS_HEALTH_CHECK), _evadeCheckTimer(DARK_SHAMANS_EVADE_CHECK), _spawnedTotems(), _bloodlustDone(false) { }

    void JustAppeared() override
    {
        BossAI::JustAppeared();
        SummonMount();
    }

    void Reset() override
    {
        _Reset();
        DespawnEncounterObjects();

        me->SetReactState(REACT_DEFENSIVE);
        // the Spirit Link health sync is not player damage: do not let it cost the loot
        me->LowerPlayerDamageReq(me->GetMaxHealth());
        me->AddAura(GetSpiritLinkSpell(), me);

        _healthCheckTimer = DARK_SHAMANS_HEALTH_CHECK;
        _evadeCheckTimer = DARK_SHAMANS_EVADE_CHECK;
        for (bool& spawned : _spawnedTotems)
            spawned = false;
        _bloodlustDone = false;
    }

    void JustEngagedWith(Unit* who) override
    {
        _JustEngagedWith(who);
        if (!me->IsEngaged()) // sequence break: already evading
            return;

        me->SetHomePosition(DarkShamansHomePos[IsHaromm() ? 0 : 1]);

        if (me->GetVehicle())
            me->ExitVehicle();

        if (Creature* mount = GetMount())
            if (mount->IsAlive() && !mount->IsInCombat())
                DoZoneInCombat(mount);

        if (Creature* other = GetOtherShaman())
            if (other->IsAlive() && !other->IsInCombat())
                DoZoneInCombat(other);

        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);
        DoZoneInCombat();

        events.ScheduleEvent(EVENT_BERSERK, DARK_SHAMANS_BERSERK);
        ScheduleFirstAbility();
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        BossAI::EnterEvadeMode(why);

        // a wipe after one shaman died: bring it back, the encounter starts over with both
        if (Creature* other = GetOtherShaman())
            if (!other->IsAlive())
                other->Respawn(true);
    }

    void JustReachedHome() override
    {
        _JustReachedHome();
        SummonMount();
    }

    void DoAction(int32 action) override
    {
        if (action == ACTION_CLEANUP_SUMMONS)
        {
            summons.DespawnAll();
            DespawnEncounterObjects();
        }
    }

    void JustDied(Unit* /*killer*/) override
    {
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);

        // the encounter is done only when both shamans are dead
        Creature* other = GetOtherShaman();
        if (other && other->IsAlive())
        {
            events.Reset();
            return;
        }

        _JustDied();
        DespawnEncounterObjects();

        if (other && other->IsAIEnabled())
            other->AI()->DoAction(ACTION_CLEANUP_SUMMONS);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        if (_evadeCheckTimer <= Milliseconds(diff))
        {
            _evadeCheckTimer = DARK_SHAMANS_EVADE_CHECK;
            if (me->GetExactDist(&me->GetHomePosition()) >= DARK_SHAMANS_EVADE_DISTANCE)
            {
                if (Creature* other = GetOtherShaman())
                    if (other->IsAlive() && other->IsAIEnabled() && other->IsEngaged())
                        other->AI()->EnterEvadeMode(EvadeReason::Boundary);

                EnterEvadeMode(EvadeReason::Boundary);
                return;
            }
        }
        else
            _evadeCheckTimer -= Milliseconds(diff);

        if (_healthCheckTimer <= Milliseconds(diff))
        {
            _healthCheckTimer = DARK_SHAMANS_HEALTH_CHECK;
            SyncHealth();
            CheckTotems();
            CheckBloodlust();
        }
        else
            _healthCheckTimer -= Milliseconds(diff);

        events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = events.ExecuteEvent())
        {
            if (eventId == EVENT_BERSERK)
                DoCastSelf(SPELL_BERSERK, true);
            else
                ExecuteShamanEvent(eventId);

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

protected:
    virtual uint32 GetSpiritLinkSpell() const = 0;
    virtual uint32 GetMountEntry() const = 0;
    virtual void ScheduleFirstAbility() = 0;
    virtual void ExecuteShamanEvent(uint32 eventId) = 0;
    virtual void OnTotemSpawned(DarkShamansTotems totem) = 0;
    virtual void DoBloodlust() { }

    bool IsHaromm() const { return me->GetEntry() == NPC_EARTHBREAKER_HAROMM; }

    Creature* GetOtherShaman() const
    {
        return instance->GetCreature(IsHaromm() ? DATA_WAVEBINDER_KARDRIS : DATA_EARTHBREAKER_HAROMM);
    }

    Creature* GetMount() const
    {
        return ObjectAccessor::GetCreature(*me, _mountGUID);
    }

private:
    void SummonMount()
    {
        if (!me->IsAlive() || me->IsEngaged())
            return;

        if (Creature* mount = GetMount())
            if (mount->IsAlive())
                return;

        Creature* mount = me->SummonCreature(GetMountEntry(), me->GetPosition());
        if (!mount)
            return;

        _mountGUID = mount->GetGUID();

        // the 7.3.5 data has no vehicle kit on the wolves: the shamans then stand beside them
        if (mount->IsVehicle())
            me->EnterVehicle(mount);
    }

    // Toxic Tornadoes belong to the Toxic Storms and the Iron Tomb gameobjects have no owner: they are not in the summon list
    void DespawnEncounterObjects()
    {
        std::list<Creature*> tornadoes;
        me->GetCreatureListWithEntryInGrid(tornadoes, NPC_TOXIC_TORNADO, DARK_SHAMANS_CLEANUP_RANGE);
        for (Creature* tornado : tornadoes)
            tornado->DespawnOrUnsummon();

        std::list<GameObject*> tombs;
        me->GetGameObjectListWithEntryInGrid(tombs, GO_IRON_TOMB, DARK_SHAMANS_CLEANUP_RANGE);
        for (GameObject* tomb : tombs)
            tomb->DespawnOrUnsummon();
    }

    void SyncHealth()
    {
        Creature* other = GetOtherShaman();
        if (!other || !other->IsAlive())
            return;

        if (me->GetHealth() > other->GetHealth())
            me->SetHealth(other->GetHealth());
    }

    void CheckTotems()
    {
        static constexpr float TotemHealthPct[MAX_TOTEM_TYPES] = { 85.0f, 65.0f, 50.0f, 95.0f };

        for (uint8 i = 0; i < MAX_TOTEM_TYPES; ++i)
        {
            if (_spawnedTotems[i] || me->GetHealthPct() > TotemHealthPct[i])
                continue;

            if (i == TOTEM_RUSTEDIRON && !me->GetMap()->IsHeroicOrHigher())
                continue;

            // one totem per check, as the totems drop one after another
            _spawnedTotems[i] = true;
            OnTotemSpawned(DarkShamansTotems(i));
            return;
        }
    }

    void CheckBloodlust()
    {
        if (_bloodlustDone || me->GetHealthPct() > 25.0f)
            return;

        _bloodlustDone = true;
        DoBloodlust();
    }

    ObjectGuid _mountGUID;
    Milliseconds _healthCheckTimer;
    Milliseconds _evadeCheckTimer;
    bool _spawnedTotems[MAX_TOTEM_TYPES];
    bool _bloodlustDone;
};

// 71859 - Earthbreaker Haromm
struct boss_earthbreaker_haromm : public korkron_dark_shamanAI
{
    explicit boss_earthbreaker_haromm(Creature* creature) : korkron_dark_shamanAI(creature) { }

protected:
    uint32 GetSpiritLinkSpell() const override { return SPELL_SPIRIT_LINK_HAROMM; }
    uint32 GetMountEntry() const override { return NPC_DARKFANG; }

    void ScheduleFirstAbility() override
    {
        events.ScheduleEvent(EVENT_FROSTSTORM_STRIKE, 10s);
    }

    void ExecuteShamanEvent(uint32 eventId) override
    {
        switch (eventId)
        {
            case EVENT_FROSTSTORM_STRIKE:
                DoCastVictim(SPELL_FROSTSTORM_STRIKE);
                events.ScheduleEvent(EVENT_FROSTSTORM_STRIKE, 9s);
                break;
            case EVENT_TOXIC_MIST:
                DoCastSelf(SPELL_TOXIC_MIST);
                events.ScheduleEvent(EVENT_TOXIC_MIST, 32s);
                break;
            case EVENT_FOUL_STREAM:
            {
                // a ranged player without Toxic Mist first
                Unit* target = SelectTarget(SelectTargetMethod::Random, 0, -20.0f, true, true, -int32(SPELL_TOXIC_MIST));
                if (!target)
                    target = SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true, true, -int32(SPELL_TOXIC_MIST));
                if (!target)
                    target = SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true);
                if (target)
                    DoCast(target, SPELL_FOUL_STREAM);
                events.ScheduleEvent(EVENT_FOUL_STREAM, 32500ms);
                break;
            }
            case EVENT_ASHEN_WALL:
                DoCastVictim(SPELL_ASHEN_WALL);
                events.ScheduleEvent(EVENT_ASHEN_WALL, 32500ms);
                break;
            case EVENT_IRON_TOMB:
                DoCastAOE(SPELL_IRON_TOMB_AOE);
                events.ScheduleEvent(EVENT_IRON_TOMB, 31500ms);
                break;
            default:
                break;
        }
    }

    void OnTotemSpawned(DarkShamansTotems totem) override
    {
        switch (totem)
        {
            case TOTEM_POISONMIST:
                DoCastSelf(SPELL_POISONMIST_TOTEM, true);
                events.ScheduleEvent(EVENT_TOXIC_MIST, 10s);
                break;
            case TOTEM_FOULSTREAM:
                DoCastSelf(SPELL_FOULSTREAM_TOTEM, true);
                events.ScheduleEvent(EVENT_FOUL_STREAM, 10s);
                break;
            case TOTEM_ASHFLARE:
                DoCastSelf(SPELL_ASHFLARE_TOTEM, true);
                events.ScheduleEvent(EVENT_ASHEN_WALL, 10s);
                break;
            case TOTEM_RUSTEDIRON:
                DoCastSelf(SPELL_RUSTEDIRON_TOTEM, true);
                events.ScheduleEvent(EVENT_IRON_TOMB, 31500ms);
                break;
            default:
                break;
        }
    }

    void DoBloodlust() override
    {
        DoCastSelf(SPELL_BLOODLUST, true);
    }
};

// 71858 - Wavebinder Kardris
struct boss_wavebinder_kardris : public korkron_dark_shamanAI
{
    explicit boss_wavebinder_kardris(Creature* creature) : korkron_dark_shamanAI(creature) { }

    void SummonedCreatureDespawn(Creature* summon) override
    {
        korkron_dark_shamanAI::SummonedCreatureDespawn(summon);

        // the tornadoes of a Toxic Storm go with it
        if (summon->GetEntry() != NPC_TOXIC_STORM)
            return;

        std::list<Creature*> tornadoes;
        summon->GetCreatureListWithEntryInGrid(tornadoes, NPC_TOXIC_TORNADO, DARK_SHAMANS_CLEANUP_RANGE);
        for (Creature* tornado : tornadoes)
            if (TempSummon* tempSummon = tornado->ToTempSummon())
                if (tempSummon->GetSummonerGUID() == summon->GetGUID())
                    tornado->DespawnOrUnsummon();
    }

protected:
    uint32 GetSpiritLinkSpell() const override { return SPELL_SPIRIT_LINK_KARDRIS; }
    uint32 GetMountEntry() const override { return NPC_BLOODCLAW; }

    void ScheduleFirstAbility() override
    {
        events.ScheduleEvent(EVENT_FROSTSTORM_BOLT, 7s);
    }

    void ExecuteShamanEvent(uint32 eventId) override
    {
        switch (eventId)
        {
            case EVENT_FROSTSTORM_BOLT:
                DoCastVictim(SPELL_FROSTSTORM_BOLT);
                events.ScheduleEvent(EVENT_FROSTSTORM_BOLT, 10s);
                break;
            case EVENT_TOXIC_STORM:
            {
                Unit* target = SelectTarget(SelectTargetMethod::Random, 0, -20.0f, true);
                if (!target)
                    target = SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true);
                if (target)
                    DoCast(target, SPELL_TOXIC_STORM_SUMMON);
                events.ScheduleEvent(EVENT_TOXIC_STORM, 32s);
                break;
            }
            case EVENT_FOUL_GEYSER:
                DoCastVictim(SPELL_FOUL_GEYSER);
                events.ScheduleEvent(EVENT_FOUL_GEYSER, 32500ms);
                break;
            case EVENT_FALLING_ASH:
                // the destination (a player) is chosen by spell_korkron_dark_shaman_falling_ash
                DoCastSelf(SPELL_FALLING_ASH_SUMMON);
                events.ScheduleEvent(EVENT_FALLING_ASH, 32500ms);
                break;
            case EVENT_IRON_PRISON:
                DoCastSelf(SPELL_IRON_PRISON);
                events.ScheduleEvent(EVENT_IRON_PRISON, 31500ms);
                break;
            default:
                break;
        }
    }

    void OnTotemSpawned(DarkShamansTotems totem) override
    {
        switch (totem)
        {
            case TOTEM_POISONMIST:
                DoCastSelf(SPELL_POISONMIST_TOTEM, true);
                events.ScheduleEvent(EVENT_TOXIC_STORM, 10s);
                break;
            case TOTEM_FOULSTREAM:
                DoCastSelf(SPELL_FOULSTREAM_TOTEM, true);
                events.ScheduleEvent(EVENT_FOUL_GEYSER, 10s);
                break;
            case TOTEM_ASHFLARE:
                DoCastSelf(SPELL_ASHFLARE_TOTEM, true);
                events.ScheduleEvent(EVENT_FALLING_ASH, 10s);
                break;
            case TOTEM_RUSTEDIRON:
                DoCastSelf(SPELL_RUSTEDIRON_TOTEM, true);
                events.ScheduleEvent(EVENT_IRON_PRISON, 31500ms);
                break;
            default:
                break;
        }
    }
};

// 71921 - Darkfang, 71923 - Bloodclaw
struct npc_korkron_dark_shaman_wolf : public ScriptedAI
{
    explicit npc_korkron_dark_shaman_wolf(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        _events.Reset();
        me->SetReactState(REACT_DEFENSIVE);
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        // timers of the 7.3.5 SmartAI rows this script replaces
        _events.ScheduleEvent(EVENT_REND, 5s, 8s);
        _events.ScheduleEvent(EVENT_SWIPE, 10s, 12s);

        // pulling a wolf pulls its shaman, who pulls the other shaman
        if (TempSummon* summon = me->ToTempSummon())
            if (Unit* shaman = summon->GetSummonerUnit())
                if (Creature* shamanCreature = shaman->ToCreature())
                    if (shamanCreature->IsAlive() && !shamanCreature->IsInCombat())
                        DoZoneInCombat(shamanCreature);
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
                case EVENT_REND:
                    DoCastVictim(SPELL_REND);
                    _events.Repeat(12s, 15s);
                    break;
                case EVENT_SWIPE:
                    DoCastSelf(SPELL_SWIPE);
                    _events.Repeat(16s, 24s);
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

// The shamans' summoned triggers are faction 35 in the 7.3.5 data and their summon properties do not pass the summoner's
// faction: without it their damage spells find no enemy
static void TakeSummonerFaction(Creature* me, WorldObject* summoner)
{
    if (Unit* unitSummoner = summoner ? summoner->ToUnit() : nullptr)
        me->SetFaction(unitSummoner->GetFaction());
}

// 71827 - Ash Elemental (Ashen Wall)
struct npc_korkron_dark_shaman_ash_elemental : public ScriptedAI
{
    explicit npc_korkron_dark_shaman_ash_elemental(Creature* creature) : ScriptedAI(creature)
    {
        SetCombatMovement(false);
        me->SetReactState(REACT_PASSIVE);
    }

    void IsSummonedBy(WorldObject* summoner) override
    {
        TakeSummonerFaction(me, summoner);
        me->SetUninteractible(true);
        me->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
        DoCastSelf(SPELL_ASH_ELEMENTAL_SPAWN, true);

        _events.ScheduleEvent(EVENT_ASH_ELEMENTAL_TARGET, 1s);
    }

    // the wall does not move nor chase: it strikes whoever stands next to it
    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        if (_events.ExecuteEvent() != EVENT_ASH_ELEMENTAL_TARGET)
            return;

        Player* target = me->SelectNearestPlayer(ASH_ELEMENTAL_SEARCH_RANGE);
        if (target && me->IsWithinMeleeRange(target) && me->IsValidAttackTarget(target))
        {
            if (me->GetVictim() != target)
                me->Attack(target, true);
        }
        else if (me->GetVictim())
            me->AttackStop();

        _events.ScheduleEvent(EVENT_ASH_ELEMENTAL_TARGET, 1s);
    }

private:
    EventMap _events;
};

// 71801 - Toxic Storm
struct npc_korkron_dark_shaman_toxic_storm : public ScriptedAI
{
    explicit npc_korkron_dark_shaman_toxic_storm(Creature* creature) : ScriptedAI(creature)
    {
        SetCombatMovement(false);
        me->SetReactState(REACT_PASSIVE);
    }

    void IsSummonedBy(WorldObject* summoner) override
    {
        TakeSummonerFaction(me, summoner);
        me->SetUninteractible(true);
        me->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
        me->AddAura(SPELL_TOXIC_STORM_AURA, me);

        _events.ScheduleEvent(EVENT_SUMMON_TORNADO, 10s);
    }

    // Kardris despawns the tornadoes together with the storm (boss_wavebinder_kardris::SummonedCreatureDespawn)
    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        if (_events.ExecuteEvent() == EVENT_SUMMON_TORNADO)
        {
            DoCastSelf(SPELL_TOXIC_STORM_TORNADO, true);
            _events.ScheduleEvent(EVENT_SUMMON_TORNADO, 10s);
        }
    }

private:
    EventMap _events;
};

// 71817 - Toxic Tornado
struct npc_korkron_dark_shaman_toxic_tornado : public ScriptedAI
{
    explicit npc_korkron_dark_shaman_toxic_tornado(Creature* creature) : ScriptedAI(creature)
    {
        me->SetReactState(REACT_PASSIVE);
    }

    void IsSummonedBy(WorldObject* summoner) override
    {
        TakeSummonerFaction(me, summoner);
        me->SetUninteractible(true);
        me->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
        me->SetSpeedRate(MOVE_WALK, 0.5f);
        me->SetSpeedRate(MOVE_RUN, 0.5f);
        me->AddAura(SPELL_TOXIC_TORNADO_AURA, me);
        me->GetMotionMaster()->MoveRandom(40.0f);
    }

    void UpdateAI(uint32 /*diff*/) override { }
};

// 71825 - Foul Slime (Foul Geyser)
struct npc_korkron_dark_shaman_foul_slime : public ScriptedAI
{
    explicit npc_korkron_dark_shaman_foul_slime(Creature* creature) : ScriptedAI(creature)
    {
        me->SetReactState(REACT_PASSIVE);
    }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        me->SetSpeedRate(MOVE_RUN, 0.3f);

        // a slime waits two seconds before it starts to creep towards the raid
        _events.ScheduleEvent(EVENT_FOUL_SLIME_MOVE, 2s);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        if (_events.ExecuteEvent() == EVENT_FOUL_SLIME_MOVE)
        {
            me->SetReactState(REACT_AGGRESSIVE);
            me->AddAura(SPELL_FOULNESS, me);
            DoZoneInCombat();
        }

        UpdateVictim();
    }

private:
    EventMap _events;
};

// 71789 - Falling Ash
struct npc_korkron_dark_shaman_falling_ash : public ScriptedAI
{
    explicit npc_korkron_dark_shaman_falling_ash(Creature* creature) : ScriptedAI(creature)
    {
        me->SetReactState(REACT_PASSIVE);
    }

    // spell_korkron_dark_shaman_falling_ash summons it high above the target: it sinks to the ground and explodes
    void IsSummonedBy(WorldObject* summoner) override
    {
        TakeSummonerFaction(me, summoner);
        me->SetUninteractible(true);
        me->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
        me->SetCanFly(true);
        me->SetDisableGravity(true);
        me->SetSpeedRate(MOVE_RUN, FALLING_ASH_SPEED_RATE);
        me->SetSpeedRate(MOVE_FLIGHT, FALLING_ASH_SPEED_RATE);
        me->AddAura(SPELL_FALLING_ASH_COSMETIC, me);

        Position ground = me->GetPosition();
        ground.m_positionZ -= FALLING_ASH_HEIGHT;
        me->GetMotionMaster()->MovePoint(POINT_FALLING_ASH, ground, false);
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type != POINT_MOTION_TYPE || id != POINT_FALLING_ASH)
            return;

        DoCastAOE(SPELL_FALLING_ASH_DMG, true);
        me->DespawnOrUnsummon(100ms);
    }

    void UpdateAI(uint32 /*diff*/) override { }
};

// 71941 - Iron Tomb
struct npc_korkron_dark_shaman_iron_tomb : public ScriptedAI
{
    explicit npc_korkron_dark_shaman_iron_tomb(Creature* creature) : ScriptedAI(creature)
    {
        SetCombatMovement(false);
        me->SetReactState(REACT_PASSIVE);
    }

    void IsSummonedBy(WorldObject* summoner) override
    {
        TakeSummonerFaction(me, summoner);
        me->SetUninteractible(true);
        me->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
        DoCastSelf(SPELL_IRON_TOMB_DMG);
    }

    void UpdateAI(uint32 /*diff*/) override { }
};

// 144089 - Toxic Mist
class spell_korkron_dark_shaman_toxic_mist : public SpellScript
{
    // players only; the two targets (SpellTargetRestrictions) are picked after this filter
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        std::list<WorldObject*> players = targets;
        players.remove_if([](WorldObject* target) { return !target->IsPlayer(); });
        if (!players.empty())
            targets.swap(players);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_korkron_dark_shaman_toxic_mist::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_korkron_dark_shaman_toxic_mist::FilterTargets, EFFECT_1, TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

class spell_korkron_dark_shaman_toxic_mist_aura : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_TOXICITY });
    }

    void HandleAfterRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        GetTarget()->RemoveAurasDueToSpell(SPELL_TOXICITY);
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_korkron_dark_shaman_toxic_mist_aura::HandleAfterRemove, EFFECT_1, SPELL_AURA_PERIODIC_DAMAGE,
            AURA_EFFECT_HANDLE_REAL);
    }
};

// 144070 - Ashen Wall
class spell_korkron_dark_shaman_ashen_wall : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_ASHEN_WALL_SUMMON });
    }

    // a line of Ash Elementals through the target, across the line between the target and Haromm
    void HandleScript(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (!target)
            return;

        float wallAngle = target->GetAbsoluteAngle(caster) + float(M_PI) / 2.0f;
        for (uint8 i = 0; i < ASHEN_WALL_ELEMENTAL_COUNT; ++i)
        {
            float offset = ASHEN_WALL_SPACING * (float(i) - float(ASHEN_WALL_ELEMENTAL_COUNT - 1) / 2.0f);
            Position pos(target->GetPositionX() + offset * std::cos(wallAngle), target->GetPositionY() + offset * std::sin(wallAngle),
                target->GetPositionZ(), caster->GetOrientation());
            caster->CastSpell(pos, SPELL_ASHEN_WALL_SUMMON, CastSpellExtraArgs(TRIGGERED_FULL_MASK));
        }
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_korkron_dark_shaman_ashen_wall::HandleScript, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 143973 - Falling Ash
class spell_korkron_dark_shaman_falling_ash : public SpellScript
{
    // the spell data drops it at a random point near Kardris: drop it high above a random player instead, a distant one first
    void SetDest(SpellDestination& dest)
    {
        Creature* caster = GetCaster()->ToCreature();
        if (caster && caster->IsAIEnabled())
        {
            Unit* target = caster->AI()->SelectTarget(SelectTargetMethod::Random, 0, -20.0f, true);
            if (!target)
                target = caster->AI()->SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true);
            if (target)
                dest.Relocate(target->GetPosition());
        }

        Position const offset = { 0.0f, 0.0f, FALLING_ASH_HEIGHT, 0.0f };
        dest.RelocateOffset(offset);
    }

    void Register() override
    {
        OnDestinationTargetSelect += SpellDestinationTargetSelectFn(spell_korkron_dark_shaman_falling_ash::SetDest, EFFECT_0, TARGET_DEST_CASTER_RANDOM);
    }
};

// 143990 - Foul Geyser
class spell_korkron_dark_shaman_foul_geyser : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_FOUL_GEYSER_MISSILE });
    }

    // the periodic trigger sits on Kardris, the missile needs an enemy target
    void HandlePeriodic(AuraEffect const* aurEff)
    {
        PreventDefaultAction();

        Unit* owner = GetUnitOwner();
        if (Unit* victim = owner->GetVictim())
            owner->CastSpell(victim, SPELL_FOUL_GEYSER_MISSILE, CastSpellExtraArgs(aurEff));
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_korkron_dark_shaman_foul_geyser::HandlePeriodic, EFFECT_1, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    }
};

// 144328 - Iron Tomb
class spell_korkron_dark_shaman_iron_tomb : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_IRON_TOMB_SUMMON });
    }

    // one random player, a distant one first
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        Creature* caster = GetCaster()->ToCreature();
        if (!caster || !caster->IsAIEnabled())
            return;

        targets.clear();

        Unit* target = caster->AI()->SelectTarget(SelectTargetMethod::Random, 0, -15.0f, true);
        if (!target)
            target = caster->AI()->SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true);
        if (target)
            targets.push_back(target);
    }

    void HandleScript(SpellEffIndex /*effIndex*/)
    {
        if (Unit* target = GetHitUnit())
            GetCaster()->CastSpell(target, SPELL_IRON_TOMB_SUMMON, CastSpellExtraArgs(TRIGGERED_FULL_MASK));
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_korkron_dark_shaman_iron_tomb::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_korkron_dark_shaman_iron_tomb::HandleScript, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

void AddSC_boss_korkron_dark_shaman()
{
    RegisterSiegeOfOrgrimmarCreatureAI(boss_earthbreaker_haromm);
    RegisterSiegeOfOrgrimmarCreatureAI(boss_wavebinder_kardris);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_korkron_dark_shaman_wolf);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_korkron_dark_shaman_ash_elemental);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_korkron_dark_shaman_toxic_storm);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_korkron_dark_shaman_toxic_tornado);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_korkron_dark_shaman_foul_slime);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_korkron_dark_shaman_falling_ash);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_korkron_dark_shaman_iron_tomb);

    RegisterSpellAndAuraScriptPair(spell_korkron_dark_shaman_toxic_mist, spell_korkron_dark_shaman_toxic_mist_aura);
    RegisterSpellScript(spell_korkron_dark_shaman_ashen_wall);
    RegisterSpellScript(spell_korkron_dark_shaman_falling_ash);
    RegisterSpellScript(spell_korkron_dark_shaman_foul_geyser);
    RegisterSpellScript(spell_korkron_dark_shaman_iron_tomb);
}
