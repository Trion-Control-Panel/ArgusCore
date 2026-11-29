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
#include "heart_of_fear.h"
#include "AreaTrigger.h"
#include "AreaTriggerAI.h"
#include "Containers.h"
#include "GameObject.h"
#include "InstanceScript.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "Spell.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "SpellInfo.h"
#include "SpellScript.h"
#include "TemporarySummon.h"
#include <array>

enum ZorlokSpells
{
    SPELL_MANTID_WINGS              = 126316,
    SPELL_ATTENUATION               = 122440,
    SPELL_CONVERT                   = 122740,
    SPELL_INHALE                    = 122852,
    SPELL_EXHALE                    = 122761,
    SPELL_EXHALE_DAMAGE             = 122760,
    SPELL_PHEROMONES_OF_ZEAL        = 123812,   // Periodic damage on the players standing on the Oratorium floor in phase 1
    SPELL_FORCE_AND_VERVE           = 122713,   // Triggers SPELL_FORCE_AND_VERVE_DAMAGE every second
    SPELL_FORCE_AND_VERVE_DAMAGE    = 122718,
    SPELL_NOISE_CANCELLING          = 122706,   // Effect 0: % less Sonic Ring / Pulse damage, effect 1: % less Force and Verve damage
    SPELL_NOISE_CANCELLING_MISSILE  = 122707,   // Triggers SPELL_NOISE_CANCELLING_AT at the destination
    SPELL_NOISE_CANCELLING_AT       = 122731,
    SPELL_SONG_OF_THE_EMPRESS       = 123791,
    SPELL_SONIC_RING_VISUAL         = 122334,   // Triggers SPELL_SONIC_RING every 0.5 sec
    SPELL_SONIC_RING                = 122336,
    SPELL_SONIC_PULSE_VISUAL        = 124668,   // Triggers SPELL_SONIC_PULSE every 0.5 sec
    SPELL_SONIC_PULSE               = 124673,
    SPELL_INHALE_PHEROMONES         = 124018,
    SPELL_ZORLOK_BERSERK            = 120207,
    SPELL_MAGNETIC_PULSE            = 147379,   // Jump to the boss
    SPELL_ECHO_OF_ZORLOK            = 127496,
    SPELL_VIZIER_ZORLOK_BONUS       = 132194
};

enum ZorlokEvents
{
    EVENT_ZORLOK_INHALE             = 1,
    EVENT_ZORLOK_BERSERK,
    EVENT_ZORLOK_ATTENUATION,
    EVENT_ZORLOK_SONIC_RINGS,
    EVENT_ZORLOK_SONIC_PULSES,
    EVENT_ZORLOK_PHEROMONES,
    EVENT_ZORLOK_FORCE_AND_VERVE,
    EVENT_ZORLOK_CONVERT,
    EVENT_ZORLOK_PHASE_TWO_LAND,
    EVENT_ZORLOK_SUMMON_LAST_ECHO,

    // Sonic Ring / Sonic Pulse
    EVENT_ZORLOK_WAVE_MOVE
};

enum ZorlokActions
{
    ACTION_ZORLOK_ECHO_HOLD_POSITION    = 1
};

enum ZorlokData
{
    DATA_EXHALE_TARGET              = 1
};

enum ZorlokCreatures
{
    NPC_SONIC_RING                  = 62689,
    NPC_SONIC_PULSE                 = 63837,
    NPC_ECHO_OF_ATTENUATION         = 65173,
    NPC_ECHO_OF_FORCE_AND_VERVE     = 65174
};

enum ZorlokPhases
{
    PHASE_ZORLOK_NONE               = 0,
    PHASE_ZORLOK_PLATFORMS          = 1,
    PHASE_ZORLOK_ORATORIUM          = 2
};

// Movement point ids; a platform id is also its index + 1 in the position tables below
enum ZorlokPoints
{
    POINT_PLATFORM_FORCE_AND_VERVE  = 1,
    POINT_PLATFORM_ATTENUATION      = 2,
    POINT_PLATFORM_CONVERT          = 3,
    POINT_ORATORIUM_CENTER          = 4,
    POINT_LANDING_OFFSET            = 10,

    POINT_WAVE_END                  = 1
};

Position const ZorlokPlatformGround[3] =
{
    { -2317.21f, 300.67f, 409.90f, 0.0f },  // Force and Verve platform
    { -2234.36f, 216.88f, 409.90f, 0.0f },  // Attenuation platform
    { -2315.77f, 218.20f, 409.90f, 0.0f }   // Convert platform
};

Position const ZorlokPlatformAir[3] =
{
    { -2317.21f, 300.67f, 420.0f, 0.0f },
    { -2234.36f, 216.88f, 420.0f, 0.0f },
    { -2315.77f, 218.20f, 420.0f, 0.0f }
};

Position const OratoriumCenterAir    = { -2274.80f, 259.19f, 420.0f, 0.318021f };
Position const OratoriumCenterGround = { -2274.80f, 259.19f, 406.5f, 0.318021f };

// 212943 - Final Phase Doors
Position const FinalPhaseWallPositions[3] =
{
    { -2299.195f, 282.5938f, 408.5445f, 2.383867f  },
    { -2250.401f, 234.0122f, 408.5445f, 2.333440f  },
    { -2299.63f,  233.3889f, 408.5445f, 0.7598741f }
};

// 212916 - Arena Walls
Position const ArenaWallPositions[3] =
{
    { -2255.168f, 308.7326f, 406.0f,   0.7853968f },
    { -2240.0f,   294.0f,    406.0f,   0.7853968f },
    { -2225.753f, 280.1424f, 406.381f, 0.7853968f }
};

// The Oratorium trash that has to be dead before Zor'lok can be engaged
std::array<uint32, 7> const ZorlokTrashEntries =
{
    NPC_SRATHIK_SHIELD_MASTER, NPC_ZARTHIK_ZEALOT, NPC_SETTHIK_FANATIC, NPC_ENSLAVED_BONESMASHER,
    NPC_ZARTHIK_SUPPLICANT, NPC_ZARTHIK_SUPPLICANT_2, NPC_ZARTHIK_SUPPLICANT_3
};

constexpr float OratoriumFloorMaxZ              = 408.5f;   // Below: on the Oratorium floor, above: on a platform
constexpr float ZorlokTrashSearchRange          = 200.0f;
constexpr float NoiseCancellingFallbackRadius   = 2.0f;     // Used when the area trigger has no shape in the DB
constexpr uint8 SonicRingLastWave               = 10;       // 11 waves of 4 rings, 1 sec apart
constexpr uint8 SonicPulseLastWave              = 8;        // 9 waves of 3 pulses, 1.5 sec apart (heroic)

// Attenuation: waves of Sonic Rings (and Sonic Pulses in heroic) spreading from where the caster stood, each wave
// turned by 30 degrees in the same direction
class ZorlokSonicWaves
{
public:
    void Start(Creature* caster, EventMap& events, bool withPulses)
    {
        _origin = caster->GetPosition();
        _clockwise = urand(0, 1) != 0;
        _ringWave = 0;
        _pulseWave = 0;

        SummonWave(caster, NPC_SONIC_RING, 4, _ringWave);
        events.ScheduleEvent(EVENT_ZORLOK_SONIC_RINGS, 1s);

        if (withPulses)
        {
            SummonWave(caster, NPC_SONIC_PULSE, 3, _pulseWave);
            events.ScheduleEvent(EVENT_ZORLOK_SONIC_PULSES, 1500ms);
        }
    }

    // Returns false once the last ring wave is out
    bool NextRingWave(Creature* caster, EventMap& events)
    {
        SummonWave(caster, NPC_SONIC_RING, 4, ++_ringWave);
        if (_ringWave >= SonicRingLastWave)
            return false;

        events.ScheduleEvent(EVENT_ZORLOK_SONIC_RINGS, 1s);
        return true;
    }

    void NextPulseWave(Creature* caster, EventMap& events)
    {
        SummonWave(caster, NPC_SONIC_PULSE, 3, ++_pulseWave);
        if (_pulseWave < SonicPulseLastWave)
            events.ScheduleEvent(EVENT_ZORLOK_SONIC_PULSES, 1500ms);
    }

    static void Cancel(EventMap& events)
    {
        events.CancelEvent(EVENT_ZORLOK_SONIC_RINGS);
        events.CancelEvent(EVENT_ZORLOK_SONIC_PULSES);
    }

private:
    void SummonWave(Creature* caster, uint32 entry, uint8 branches, uint8 wave) const
    {
        float const step = float(M_PI) / 6.0f;
        float const baseAngle = _origin.GetOrientation() + (_clockwise ? -step : step) * wave;

        for (uint8 i = 0; i < branches; ++i)
        {
            Position pos = _origin;
            pos.SetOrientation(baseAngle + 2.0f * float(M_PI) * i / branches);
            caster->SummonCreature(entry, pos, TEMPSUMMON_TIMED_DESPAWN, 10s);
        }
    }

    Position _origin;
    bool _clockwise = true;
    uint8 _ringWave = 0;
    uint8 _pulseWave = 0;
};

// Noise Cancelling zones: missiles landing within 20 yards of the caster
static void CastNoiseCancellingZones(Unit* caster, uint8 count)
{
    for (uint8 i = 0; i < count; ++i)
    {
        Position dest = caster->GetPosition();
        dest.m_positionX += frand(-20.0f, 20.0f);
        dest.m_positionY += frand(-20.0f, 20.0f);
        caster->CastSpell(dest, SPELL_NOISE_CANCELLING_MISSILE, true);
    }
}

// 62980 - Imperial Vizier Zor'lok
struct boss_zorlok : public BossAI
{
    boss_zorlok(Creature* creature) : BossAI(creature, DATA_ZORLOK)
    {
        Initialize();
    }

    void Initialize()
    {
        _phase = PHASE_ZORLOK_NONE;
        _platformCount = 0;
        _remainingPlatforms = { POINT_PLATFORM_FORCE_AND_VERVE, POINT_PLATFORM_ATTENUATION, POINT_PLATFORM_CONVERT };
        _isFlying = true;
        _attenuating = false;
        _lastEchoScheduled = false;
        _exhaleTargetGUID.Clear();
        _trashCheckTimer = 0;
    }

    void Reset() override
    {
        _Reset();
        Initialize();
        RemoveWalls();

        // Zor'lok waits, flying, above the center of the Oratorium
        me->SetReactState(REACT_PASSIVE);
        me->SetCanFly(true);
        me->SetDisableGravity(true);
        DoCastSelf(SPELL_MANTID_WINGS, true);
    }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);

        _phase = PHASE_ZORLOK_PLATFORMS;
        SummonWalls(GOB_ARENA_WALLS, ArenaWallPositions);

        events.ScheduleEvent(EVENT_ZORLOK_BERSERK, 10min);
        events.ScheduleEvent(EVENT_ZORLOK_PHEROMONES, 1s);

        FlyToNextPlatform();
    }

    void EnterEvadeMode(EvadeReason /*why*/) override
    {
        CleanUpEncounter();
        summons.DespawnAll();
        _DespawnAtEvade();
    }

    void JustDied(Unit* /*killer*/) override
    {
        _JustDied();
        CleanUpEncounter();

        me->GetMap()->DoOnPlayers([this](Player* player)
        {
            DoCast(player, SPELL_VIZIER_ZORLOK_BONUS, true);
        });
    }

    void JustSummoned(Creature* summon) override
    {
        switch (summon->GetEntry())
        {
            case NPC_SONIC_RING:
            case NPC_SONIC_PULSE:
                // Passive moving visuals: tracked for the despawn, but kept out of combat
                summons.Summon(summon);
                break;
            case NPC_ECHO_OF_ATTENUATION:
            case NPC_ECHO_OF_FORCE_AND_VERVE:
                BossAI::JustSummoned(summon);
                if (_phase == PHASE_ZORLOK_ORATORIUM)
                    summon->AI()->DoAction(ACTION_ZORLOK_ECHO_HOLD_POSITION);
                break;
            default:
                BossAI::JustSummoned(summon);
                break;
        }
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        // Out of reach while flying between his platforms
        if (_isFlying)
        {
            damage = 0;
            return;
        }

        // Platforms at 100%, 80% and 60% health, the Oratorium floor from 40%
        if (_phase != PHASE_ZORLOK_PLATFORMS || !me->HealthBelowPctDamaged(100 - 20 * _platformCount, damage))
            return;

        if (_platformCount < 3)
        {
            // Heroic: the abilities of the platform he leaves stay behind with an Echo
            if (IsHeroic())
            {
                if (_platformCount == 1)
                    me->SummonCreature(NPC_ECHO_OF_FORCE_AND_VERVE, me->GetPosition());
                else if (_platformCount == 2)
                    me->SummonCreature(NPC_ECHO_OF_ATTENUATION, me->GetPosition());
            }

            FlyToNextPlatform();
            return;
        }

        _phase = PHASE_ZORLOK_ORATORIUM;
        TakeOff(POINT_ORATORIUM_CENTER, OratoriumCenterAir);
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type != EFFECT_MOTION_TYPE)
            return;

        switch (id)
        {
            case POINT_PLATFORM_FORCE_AND_VERVE:
            case POINT_PLATFORM_ATTENUATION:
            case POINT_PLATFORM_CONVERT:
                me->GetMotionMaster()->MoveLand(id + POINT_LANDING_OFFSET, ZorlokPlatformGround[id - 1]);
                break;
            case POINT_ORATORIUM_CENTER:
                // He breathes in the pheromones filling the Oratorium: the floor is safe from now on
                DoCastSelf(SPELL_INHALE_PHEROMONES, true);
                instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_PHEROMONES_OF_ZEAL);
                events.ScheduleEvent(EVENT_ZORLOK_PHASE_TWO_LAND, 7s);
                break;
            case POINT_PLATFORM_FORCE_AND_VERVE + POINT_LANDING_OFFSET:
            case POINT_PLATFORM_ATTENUATION + POINT_LANDING_OFFSET:
            case POINT_PLATFORM_CONVERT + POINT_LANDING_OFFSET:
            case POINT_ORATORIUM_CENTER + POINT_LANDING_OFFSET:
                Land(id - POINT_LANDING_OFFSET);
                break;
            default:
                break;
        }
    }

    void SetGUID(ObjectGuid const& guid, int32 id) override
    {
        if (id == DATA_EXHALE_TARGET)
            _exhaleTargetGUID = guid;
    }

    ObjectGuid GetGUID(int32 id) const override
    {
        if (id == DATA_EXHALE_TARGET)
            return _exhaleTargetGUID;

        return ObjectGuid::Empty;
    }

    void UpdateAI(uint32 diff) override
    {
        if (!me->IsEngaged())
        {
            UpdateTrashCheck(diff);
            return;
        }

        if (!UpdateVictim())
            return;

        events.Update(diff);

        UpdateSongOfTheEmpress();

        while (uint32 eventId = events.ExecuteEvent())
            ExecuteEvent(eventId);
    }

    void ExecuteEvent(uint32 eventId) override
    {
        switch (eventId)
        {
            case EVENT_ZORLOK_PHEROMONES:
                if (_phase == PHASE_ZORLOK_PLATFORMS)
                {
                    UpdatePheromonesOfZeal();
                    events.Repeat(1s);
                }
                break;
            case EVENT_ZORLOK_INHALE:
            {
                if (me->HasUnitState(UNIT_STATE_CASTING))
                {
                    events.Repeat(5s);
                    break;
                }

                // Inhales up to 3-4 times, then exhales at a random player
                Aura const* inhale = me->GetAura(SPELL_INHALE);
                uint8 stacks = inhale ? inhale->GetStackAmount() : 0;
                if (stacks < 3 || (stacks == 3 && urand(0, 1)))
                    DoCastSelf(SPELL_INHALE);
                else if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 60.0f, true))
                {
                    _exhaleTargetGUID = target->GetGUID();
                    DoCast(target, SPELL_EXHALE, true);
                }
                events.Repeat(25s, 50s);
                break;
            }
            case EVENT_ZORLOK_ATTENUATION:
                if (me->HasUnitState(UNIT_STATE_CASTING))
                {
                    events.Repeat(10s);
                    break;
                }

                DoCastSelf(SPELL_ATTENUATION, true);
                // He stands still while the rings spread
                _attenuating = true;
                me->SetReactState(REACT_PASSIVE);
                me->AttackStop();
                me->StopMoving();
                _sonicWaves.Start(me, events, IsHeroic());
                ScheduleNextAbility(EVENT_ZORLOK_ATTENUATION);
                break;
            case EVENT_ZORLOK_SONIC_RINGS:
                if (!_sonicWaves.NextRingWave(me, events))
                {
                    _attenuating = false;
                    if (!_isFlying)
                        me->SetReactState(REACT_AGGRESSIVE);
                }
                break;
            case EVENT_ZORLOK_SONIC_PULSES:
                _sonicWaves.NextPulseWave(me, events);
                break;
            case EVENT_ZORLOK_CONVERT:
                if (me->HasUnitState(UNIT_STATE_CASTING))
                {
                    events.Repeat(10s);
                    break;
                }

                DoCastSelf(SPELL_CONVERT);
                ScheduleNextAbility(EVENT_ZORLOK_CONVERT);
                break;
            case EVENT_ZORLOK_FORCE_AND_VERVE:
                if (me->HasUnitState(UNIT_STATE_CASTING))
                {
                    events.Repeat(10s);
                    break;
                }

                // 3 Noise Cancelling zones (4 in heroic), then the 2 sec cast lets the raid reach them
                CastNoiseCancellingZones(me, IsHeroic() ? 4 : 3);
                DoCastSelf(SPELL_FORCE_AND_VERVE);

                // Heroic: once his first Force and Verve on the floor is over, a last Echo joins the fight
                if (IsHeroic() && _phase == PHASE_ZORLOK_ORATORIUM && !_lastEchoScheduled)
                {
                    _lastEchoScheduled = true;
                    events.ScheduleEvent(EVENT_ZORLOK_SUMMON_LAST_ECHO, 12s);
                }
                ScheduleNextAbility(EVENT_ZORLOK_FORCE_AND_VERVE);
                break;
            case EVENT_ZORLOK_SUMMON_LAST_ECHO:
                me->SummonCreature(NPC_ECHO_OF_ATTENUATION, me->GetPosition());
                break;
            case EVENT_ZORLOK_BERSERK:
                DoCastSelf(SPELL_ZORLOK_BERSERK, true);
                break;
            case EVENT_ZORLOK_PHASE_TWO_LAND:
            {
                me->GetMotionMaster()->MoveLand(POINT_ORATORIUM_CENTER + POINT_LANDING_OFFSET, OratoriumCenterGround);

                // Players left on the platforms would be shut out by the final walls: pull them down
                me->GetMap()->DoOnPlayers([this](Player* player)
                {
                    if (player->IsAlive() && player->IsInCombatWith(me) && player->GetPositionZ() > OratoriumFloorMaxZ)
                        player->CastSpell(me, SPELL_MAGNETIC_PULSE, true);
                });

                SummonWalls(GOB_FINAL_PHASE_WALLS, FinalPhaseWallPositions);
                break;
            }
            default:
                break;
        }
    }

private:
    void FlyToNextPlatform()
    {
        uint8 platform = 0;
        if (IsHeroic())
            platform = _platformCount + 1;  // Fixed order in heroic: Force and Verve, Attenuation, Convert
        else
        {
            auto itr = _remainingPlatforms.begin();
            std::advance(itr, urand(0, uint32(_remainingPlatforms.size()) - 1));
            platform = *itr;
            _remainingPlatforms.erase(itr);
        }

        ++_platformCount;
        TakeOff(platform, ZorlokPlatformAir[platform - 1]);
    }

    void TakeOff(uint32 pointId, Position const& dest)
    {
        events.CancelEvent(EVENT_ZORLOK_INHALE);
        events.CancelEvent(EVENT_ZORLOK_ATTENUATION);
        events.CancelEvent(EVENT_ZORLOK_CONVERT);
        events.CancelEvent(EVENT_ZORLOK_FORCE_AND_VERVE);
        ZorlokSonicWaves::Cancel(events);

        _isFlying = true;
        _attenuating = false;
        me->InterruptNonMeleeSpells(false);
        me->RemoveAurasDueToSpell(SPELL_SONG_OF_THE_EMPRESS);
        me->SetReactState(REACT_PASSIVE);
        me->AttackStop();
        me->SetCanFly(true);
        me->SetDisableGravity(true);
        me->GetMotionMaster()->MoveTakeoff(pointId, dest);
    }

    void Land(uint32 pointId)
    {
        _isFlying = false;
        me->SetDisableGravity(false);
        me->SetCanFly(false);
        me->SetReactState(REACT_AGGRESSIVE);

        events.ScheduleEvent(EVENT_ZORLOK_INHALE, 15s);
        switch (pointId)
        {
            case POINT_PLATFORM_FORCE_AND_VERVE:
                events.ScheduleEvent(EVENT_ZORLOK_FORCE_AND_VERVE, 10s, 20s);
                break;
            case POINT_PLATFORM_ATTENUATION:
                events.ScheduleEvent(EVENT_ZORLOK_ATTENUATION, 10s, 20s);
                break;
            case POINT_PLATFORM_CONVERT:
                events.ScheduleEvent(EVENT_ZORLOK_CONVERT, 10s, 20s);
                break;
            case POINT_ORATORIUM_CENTER:
                events.ScheduleEvent(ChooseOratoriumAbility(), 25s, 35s);
                break;
            default:
                break;
        }
    }

    // On a platform he repeats its ability, on the floor he picks any of the three
    void ScheduleNextAbility(uint32 usedEvent)
    {
        events.ScheduleEvent(_phase == PHASE_ZORLOK_ORATORIUM ? ChooseOratoriumAbility() : usedEvent, 40s);
    }

    static uint32 ChooseOratoriumAbility()
    {
        static std::array<uint32, 3> const abilities = { EVENT_ZORLOK_ATTENUATION, EVENT_ZORLOK_CONVERT, EVENT_ZORLOK_FORCE_AND_VERVE };
        return Trinity::Containers::SelectRandomContainerElement(abilities);
    }

    // Song of the Empress while nobody is in melee range
    void UpdateSongOfTheEmpress()
    {
        if (_isFlying || _attenuating)
            return;

        Unit* victim = me->GetVictim();
        if (victim && me->IsWithinMeleeRange(victim))
        {
            if (Spell const* spell = me->GetCurrentSpell(CURRENT_CHANNELED_SPELL))
                if (spell->GetSpellInfo()->Id == SPELL_SONG_OF_THE_EMPRESS)
                    me->InterruptSpell(CURRENT_CHANNELED_SPELL);

            me->RemoveAurasDueToSpell(SPELL_SONG_OF_THE_EMPRESS);
        }
        else if (!me->HasUnitState(UNIT_STATE_CASTING) && !me->HasAura(SPELL_SONG_OF_THE_EMPRESS))
            DoCastSelf(SPELL_SONG_OF_THE_EMPRESS, true);
    }

    // Phase 1: the pheromones hurt everybody fighting him from the Oratorium floor
    void UpdatePheromonesOfZeal()
    {
        me->GetMap()->DoOnPlayers([this](Player* player)
        {
            bool const onFloor = player->IsAlive() && player->IsInCombatWith(me) && player->GetPositionZ() < OratoriumFloorMaxZ;
            bool const hasAura = player->HasAura(SPELL_PHEROMONES_OF_ZEAL);
            if (onFloor && !hasAura)
                me->AddAura(SPELL_PHEROMONES_OF_ZEAL, player);
            else if (!onFloor && hasAura)
                player->RemoveAurasDueToSpell(SPELL_PHEROMONES_OF_ZEAL);
        });
    }

    // Out of combat: Zor'lok cannot be attacked while the Oratorium trash is alive
    void UpdateTrashCheck(uint32 diff)
    {
        if (_trashCheckTimer > diff)
        {
            _trashCheckTimer -= diff;
            return;
        }

        _trashCheckTimer = 2 * IN_MILLISECONDS;

        bool trashAlive = false;
        for (uint32 entry : ZorlokTrashEntries)
        {
            if (me->FindNearestCreature(entry, ZorlokTrashSearchRange, true))
            {
                trashAlive = true;
                break;
            }
        }

        if (me->IsImmuneToPC() != trashAlive)
            me->SetImmuneToPC(trashAlive);
    }

    void SummonWalls(uint32 entry, Position const (&positions)[3])
    {
        for (Position const& pos : positions)
            if (GameObject* wall = me->SummonGameObject(entry, pos, QuaternionData::fromEulerAnglesZYX(pos.GetOrientation(), 0.0f, 0.0f), 2h))
                _wallGUIDs.push_back(wall->GetGUID());
    }

    void RemoveWalls()
    {
        for (ObjectGuid const& guid : _wallGUIDs)
            if (GameObject* wall = ObjectAccessor::GetGameObject(*me, guid))
                wall->Delete();

        _wallGUIDs.clear();
    }

    void CleanUpEncounter()
    {
        RemoveWalls();
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_PHEROMONES_OF_ZEAL);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_CONVERT);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_NOISE_CANCELLING);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_EXHALE);
    }

    ZorlokSonicWaves _sonicWaves;
    std::vector<uint8> _remainingPlatforms;
    GuidVector _wallGUIDs;
    ObjectGuid _exhaleTargetGUID;
    uint32 _trashCheckTimer;
    uint8 _phase;
    uint8 _platformCount;
    bool _isFlying;
    bool _attenuating;
    bool _lastEchoScheduled;
};

// 65173 - Echo of Attenuation
// 65174 - Echo of Force and Verve
struct npc_zorlok_echo : public ScriptedAI
{
    npc_zorlok_echo(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript()) { }

    void Reset() override
    {
        _events.Reset();
        DoCastSelf(SPELL_ECHO_OF_ZORLOK, true);
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.ScheduleEvent(me->GetEntry() == NPC_ECHO_OF_ATTENUATION ? EVENT_ZORLOK_ATTENUATION : EVENT_ZORLOK_FORCE_AND_VERVE, 15s);
    }

    void DoAction(int32 action) override
    {
        // The echo left in the middle of the Oratorium keeps its place
        if (action == ACTION_ZORLOK_ECHO_HOLD_POSITION)
            SetCombatMovement(false);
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
                case EVENT_ZORLOK_ATTENUATION:
                    if (me->HasUnitState(UNIT_STATE_CASTING))
                    {
                        _events.Repeat(10s);
                        break;
                    }

                    DoCastSelf(SPELL_ATTENUATION, true);
                    me->SetReactState(REACT_PASSIVE);
                    me->AttackStop();
                    me->StopMoving();
                    _sonicWaves.Start(me, _events, IsHeroic());
                    _events.Repeat(40s);
                    break;
                case EVENT_ZORLOK_SONIC_RINGS:
                    if (!_sonicWaves.NextRingWave(me, _events))
                        me->SetReactState(REACT_AGGRESSIVE);
                    break;
                case EVENT_ZORLOK_SONIC_PULSES:
                    _sonicWaves.NextPulseWave(me, _events);
                    break;
                case EVENT_ZORLOK_FORCE_AND_VERVE:
                    if (me->HasUnitState(UNIT_STATE_CASTING))
                    {
                        _events.Repeat(10s);
                        break;
                    }

                    // Two Noise Cancelling zones next to the echo, two next to Zor'lok
                    CastNoiseCancellingZones(me, 2);
                    if (Creature* zorlok = _instance ? _instance->GetCreature(DATA_ZORLOK) : nullptr)
                        CastNoiseCancellingZones(zorlok, 2);

                    DoCastSelf(SPELL_FORCE_AND_VERVE);
                    _events.Repeat(40s);
                    break;
                default:
                    break;
            }
        }
    }

private:
    InstanceScript* _instance;
    EventMap _events;
    ZorlokSonicWaves _sonicWaves;
};

// 62689 - Sonic Ring
// 63837 - Sonic Pulse
struct npc_zorlok_sonic_wave : public ScriptedAI
{
    npc_zorlok_sonic_wave(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        me->SetReactState(REACT_PASSIVE);
        me->SetUninteractible(true);
    }

    void JustAppeared() override
    {
        bool const pulse = me->GetEntry() == NPC_SONIC_PULSE;
        DoCastSelf(pulse ? SPELL_SONIC_PULSE_VISUAL : SPELL_SONIC_RING_VISUAL, true);

        float const speedRate = pulse ? 0.3f : 0.5f;
        me->SetSpeedRate(MOVE_WALK, speedRate);
        me->SetSpeedRate(MOVE_RUN, speedRate);

        _events.ScheduleEvent(EVENT_ZORLOK_WAVE_MOVE, 500ms);
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type == POINT_MOTION_TYPE && id == POINT_WAVE_END)
            me->DespawnOrUnsummon();
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        if (_events.ExecuteEvent() == EVENT_ZORLOK_WAVE_MOVE)
        {
            // Straight ahead for 50 yards (the summon despawns after 10 sec anyway)
            Position dest = me->GetPosition();
            dest.m_positionX += 50.0f * std::cos(me->GetOrientation());
            dest.m_positionY += 50.0f * std::sin(me->GetOrientation());
            me->GetMotionMaster()->MovePoint(POINT_WAVE_END, dest, false);
        }
    }

private:
    EventMap _events;
};

// Noise Cancelling reduces the damage of the matching effect amount
static void ApplyNoiseCancelling(Unit const* victim, SpellEffIndex noiseEffect, float& pctMod)
{
    if (AuraEffect const* noise = victim->GetAuraEffect(SPELL_NOISE_CANCELLING, noiseEffect))
        pctMod *= float(std::max(0, 100 - noise->GetAmount())) / 100.0f;
}

// 122761 - Exhale: stuns the chosen target and breathes at it for 6 sec
class spell_zorlok_exhale : public SpellScript
{
    PrepareSpellScript(spell_zorlok_exhale);

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_INHALE });
    }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        Unit* caster = GetCaster();
        UnitAI* ai = caster->GetAI();
        if (!ai)
        {
            targets.clear();
            return;
        }

        Player* target = ObjectAccessor::GetPlayer(*caster, ai->GetGUID(DATA_EXHALE_TARGET));
        if (!target || !target->IsAlive())
        {
            // The chosen target is gone: any player of the area
            targets.remove_if([](WorldObject* object)
            {
                return !object->IsPlayer() || !object->ToPlayer()->IsAlive();
            });

            target = targets.empty() ? nullptr : Trinity::Containers::SelectRandomContainerElement(targets)->ToPlayer();
            if (target)
                ai->SetGUID(target->GetGUID(), DATA_EXHALE_TARGET);
        }

        targets.clear();
        if (target)
            targets.push_back(target);
    }

    void RemoveInhaleStacks()
    {
        GetCaster()->RemoveAurasDueToSpell(SPELL_INHALE);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_zorlok_exhale::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_zorlok_exhale::FilterTargets, EFFECT_2, TARGET_UNIT_SRC_AREA_ENEMY);
        AfterCast += SpellCastFn(spell_zorlok_exhale::RemoveInhaleStacks);
    }
};

// 122761 - Exhale: the breath (122760) always comes from Zor'lok, not from the stunned player
class spell_zorlok_exhale_aura : public AuraScript
{
    PrepareAuraScript(spell_zorlok_exhale_aura);

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_EXHALE_DAMAGE });
    }

    void HandlePeriodic(AuraEffect const* aurEff)
    {
        PreventDefaultAction();

        if (Unit* caster = GetCaster())
            if (caster->IsAlive())
                caster->CastSpell(GetTarget(), SPELL_EXHALE_DAMAGE, aurEff);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_zorlok_exhale_aura::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    }
};

// 122760 - Exhale: hits the first player standing between Zor'lok and his target, who then becomes the target
class spell_zorlok_exhale_damage : public SpellScript
{
    PrepareSpellScript(spell_zorlok_exhale_damage);

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        targets.clear();

        Unit* caster = GetCaster();
        UnitAI* ai = caster->GetAI();
        if (!ai)
            return;

        Player* exhaleTarget = ObjectAccessor::GetPlayer(*caster, ai->GetGUID(DATA_EXHALE_TARGET));
        if (!exhaleTarget || !exhaleTarget->IsAlive())
            return;

        Player* firstInLine = exhaleTarget;
        float distance = caster->GetExactDist2d(exhaleTarget);
        caster->GetMap()->DoOnPlayers([&](Player* player)
        {
            if (player == exhaleTarget || !player->IsAlive() || !player->IsInBetween(caster, exhaleTarget, 3.0f))
                return;

            float const playerDistance = caster->GetExactDist2d(player);
            if (playerDistance < distance)
            {
                firstInLine = player;
                distance = playerDistance;
            }
        });

        if (firstInLine != exhaleTarget)
            ai->SetGUID(firstInLine->GetGUID(), DATA_EXHALE_TARGET);

        targets.push_back(firstInLine);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_zorlok_exhale_damage::FilterTargets, EFFECT_0, TARGET_UNIT_RECT_CASTER_ENEMY);
    }
};

// 122740 - Convert: 2 players (5 in 25-player raids) who are not converted yet
class spell_zorlok_convert : public SpellScript
{
    PrepareSpellScript(spell_zorlok_convert);

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        targets.remove_if([](WorldObject* object)
        {
            Player const* player = object->ToPlayer();
            return !player || !player->IsAlive() || player->HasAura(SPELL_CONVERT);
        });

        Trinity::Containers::RandomResize(targets, GetCaster()->GetMap()->Is25ManRaid() ? 5 : 2);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_zorlok_convert::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

// 122740 - Convert: broken once the converted player drops to half health
class spell_zorlok_convert_aura : public AuraScript
{
    PrepareAuraScript(spell_zorlok_convert_aura);

    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        if (GetTarget()->HealthBelowPct(51))
            Remove();
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_zorlok_convert_aura::HandlePeriodic, EFFECT_1, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 122718 - Force and Verve
class spell_zorlok_force_and_verve : public SpellScript
{
    PrepareSpellScript(spell_zorlok_force_and_verve);

    void CalculateDamage(SpellEffectInfo const& /*spellEffectInfo*/, Unit* victim, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        ApplyNoiseCancelling(victim, EFFECT_1, pctMod);
    }

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_zorlok_force_and_verve::CalculateDamage);
    }
};

// 122336 - Sonic Ring
class spell_zorlok_sonic_ring : public SpellScript
{
    PrepareSpellScript(spell_zorlok_sonic_ring);

    void CalculateDamage(SpellEffectInfo const& /*spellEffectInfo*/, Unit* victim, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        ApplyNoiseCancelling(victim, EFFECT_0, pctMod);
    }

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_zorlok_sonic_ring::CalculateDamage);
    }
};

// 124673 - Sonic Pulse
class spell_zorlok_sonic_pulse : public SpellScript
{
    PrepareSpellScript(spell_zorlok_sonic_pulse);

    void CalculateDamage(SpellEffectInfo const& /*spellEffectInfo*/, Unit* victim, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        ApplyNoiseCancelling(victim, EFFECT_0, pctMod);
    }

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_zorlok_sonic_pulse::CalculateDamage);
    }
};

// 122731 - Create Noise Cancelling Area Trigger: players inside get Noise Cancelling
struct at_zorlok_noise_cancelling : public AreaTriggerAI
{
    at_zorlok_noise_cancelling(AreaTrigger* areatrigger) : AreaTriggerAI(areatrigger), _checkTimer(0) { }

    void OnUpdate(uint32 diff) override
    {
        if (_checkTimer > diff)
        {
            _checkTimer -= diff;
            return;
        }

        _checkTimer = 250;

        float radius = at->GetMaxSearchRadius();
        if (radius <= 0.0f)
            radius = NoiseCancellingFallbackRadius;

        Unit* caster = at->GetCaster();
        at->GetMap()->DoOnPlayers([&](Player* player)
        {
            bool const inside = player->IsAlive() && at->GetExactDist2d(player) <= radius && std::abs(at->GetPositionZ() - player->GetPositionZ()) < 5.0f;
            if (inside)
            {
                _players.insert(player->GetGUID());
                // Also restores it when an overlapping zone took it away
                if (!player->HasAura(SPELL_NOISE_CANCELLING))
                    (caster ? caster : player)->AddAura(SPELL_NOISE_CANCELLING, player);
            }
            else if (_players.erase(player->GetGUID()))
                player->RemoveAurasDueToSpell(SPELL_NOISE_CANCELLING);
        });
    }

    void OnRemove() override
    {
        for (ObjectGuid const& guid : _players)
            if (Player* player = ObjectAccessor::GetPlayer(*at, guid))
                player->RemoveAurasDueToSpell(SPELL_NOISE_CANCELLING);

        _players.clear();
    }

private:
    GuidUnorderedSet _players;
    uint32 _checkTimer;
};

void AddSC_boss_zorlok()
{
    RegisterHeartOfFearCreatureAI(boss_zorlok);
    RegisterHeartOfFearCreatureAI(npc_zorlok_echo);
    RegisterHeartOfFearCreatureAI(npc_zorlok_sonic_wave);
    RegisterSpellAndAuraScriptPair(spell_zorlok_exhale, spell_zorlok_exhale_aura);
    RegisterSpellScript(spell_zorlok_exhale_damage);
    RegisterSpellAndAuraScriptPair(spell_zorlok_convert, spell_zorlok_convert_aura);
    RegisterSpellScript(spell_zorlok_force_and_verve);
    RegisterSpellScript(spell_zorlok_sonic_ring);
    RegisterSpellScript(spell_zorlok_sonic_pulse);
    RegisterAreaTriggerAI(at_zorlok_noise_cancelling);
}
