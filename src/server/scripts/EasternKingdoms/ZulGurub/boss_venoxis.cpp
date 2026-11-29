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

#include "zulgurub.h"
#include "Containers.h"
#include "GridNotifiers.h"
#include "InstanceScript.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "ScriptedCreature.h"
#include "ScriptMgr.h"
#include "SpellAuraEffects.h"
#include "SpellScript.h"
#include "TemporarySummon.h"
#include "WaypointDefines.h"

enum Yells
{
    SAY_AGGRO                       = 0,
    SAY_TOXIC_LINK                  = 1,
    SAY_BLESSING_OF_THE_SNAKE_GOD   = 2,
    SAY_BLOODVENOM                  = 3,
    SAY_ANNOUNCE_BLOODVENOM         = 4,
    SAY_ANNOUNCE_EXHAUSTED          = 5,
    SAY_PLAYER_KILL                 = 6,
    SAY_DEATH                       = 7
};

enum Spells
{
    // High Priest Venoxis
    SPELL_WORD_OF_HETHISS               = 96560,
    SPELL_WHISPERS_OF_HETHISS           = 96466,
    SPELL_WHISPERS_OF_HETHISS_DAMAGE    = 96469,
    SPELL_TOXIC_LINK                    = 96475,
    SPELL_TOXIC_LINK_AURA               = 96477,
    SPELL_TOXIC_EXPLOSION               = 96489,
    SPELL_POOL_OF_ACRID_TEARS           = 96515,
    SPELL_BREATH_OF_HETHISS             = 96509,
    SPELL_BLESSING_OF_THE_SNAKE_GOD     = 96512,
    SPELL_TRANSFORM_REMOVAL_PRIMER      = 96617,
    SPELL_BLOODVENOM                    = 96842,
    SPELL_BLOODVENOM_SUMMON             = 96637,
    SPELL_VENOM_TOTEM_BEAM_CENTER       = 97098,
    SPELL_VENOM_WITHDRAWAL              = 96653,

    // General Purpose Bunny JMF
    SPELL_TOTEM_BEAM_LEFT               = 96536,
    SPELL_TOTEM_BEAM_RIGHT              = 96537,
    SPELL_VENOM_TOTEM                   = 96534,
    SPELL_SNAKE_EYES                    = 96533,

    // Pool of Acrid Tears
    SPELL_POOL_OF_ACRID_TEARS_AURA      = 96520,
    SPELL_VENOXIS_ULT_COSMETIC_MISSILE  = 96634,

    // Venomous Effusion
    SPELL_VENOMOUS_EFFUSION_AURA        = 96681,

    // Bloodvenom
    SPELL_BLOODVENOM_VISUAL             = 97110,
    SPELL_BLOODVENOM_PERIODIC_AURA      = 97099
};

enum Events
{
    EVENT_VENOMOUS_EFFUSION = 1,
    EVENT_WHISPERS_OF_HETHISS,
    EVENT_TOXIC_LINK,
    EVENT_BLESSING_OF_THE_SNAKE_GOD,
    EVENT_POOL_OF_ACRID_TEARS,
    EVENT_BREATH_OF_HETHISS,
    EVENT_PREPARE_BLOODVENOM,
    EVENT_TALK_BLOODVENOM,
    EVENT_BLOODVENOM,
    EVENT_VENOM_WITHDRAWAL
};

enum Misc
{
    POINT_ALTAR                     = 1,
    GAME_EVENT_ENABLE_ACHIEVEMENT   = 28223, // criteria start event of the Venoxis achievement criteria
    PATH_EFFUSION_LEFT              = 1,
    PATH_EFFUSION_RIGHT             = 2
};

Position const PoisonCloudPositions[] =
{
    { -12019.1f, -1724.89f, 39.6277f, 0.0f },
    { -12031.1f, -1717.54f, 39.782f,  0.0f },
    { -12013.6f, -1723.38f, 39.3954f, 0.0f },
    { -12021.6f, -1718.47f, 39.3401f, 0.0f },
    { -12037.2f, -1705.58f, 40.3635f, 0.0f },
    { -12026.2f, -1712.12f, 39.3988f, 0.0f },
    { -12015.8f, -1713.22f, 39.3736f, 0.0f },
    { -12027.9f, -1705.49f, 39.3986f, 0.0f },
    { -12032.1f, -1700.49f, 39.4003f, 0.0f },
    { -12037.2f, -1694.58f, 39.3539f, 0.0f },
    { -12019.0f, -1707.24f, 39.456f,  0.0f },
    { -12022.3f, -1700.57f, 39.5043f, 0.0f },
    { -12037.0f, -1686.64f, 39.3952f, 0.0f },
    { -12027.5f, -1693.6f,  39.4573f, 0.0f },
    { -12031.2f, -1686.85f, 39.4894f, 0.0f },
    { -12017.0f, -1697.56f, 37.9073f, 0.0f },
    { -12036.9f, -1678.58f, 39.3986f, 0.0f },
    { -12013.7f, -1695.36f, 34.7955f, 0.0f },
    { -12010.5f, -1693.47f, 32.3669f, 0.0f },
    { -12034.4f, -1671.43f, 39.7001f, 0.0f },
    { -12000.8f, -1727.63f, 39.4153f, 0.0f },
    { -12005.5f, -1722.99f, 39.437f,  0.0f }
};

Position const SnakeEyesPositions[] =
{
    { -12024.7f, -1720.48f, 47.7639f, 0.925025f  },
    { -12038.1f, -1698.08f, 47.8078f, 0.0872665f },
    { -11983.2f, -1719.93f, 42.8957f, 1.88496f   },
    { -12025.1f, -1666.8f,  41.4725f, 5.044f     }
};

Position const TotemBeamLeftDummyPos            = { -12011.01f, -1705.972f, 43.47624f, 0.5235988f };
Position const TotemBeamRightDummyPos           = { -12021.83f, -1688.281f, 43.45235f, 0.5585054f };
Position const VenomousEffusionStalkerLeftPos   = { -12003.96f, -1698.644f, 32.36689f, 4.712389f  };
Position const VenomousEffusionStalkerRightPos  = { -12013.51f, -1684.175f, 32.36689f, 1.606759f  };
Position const AltarPos                         = { -12020.56f, -1699.814f, 39.55114f, 0.5585054f };
Position const VenomWithdrawalKnockbackPos      = { -12004.07f, -1689.513f, 32.40856f, 0.0f };

// The waypoint ids 523020/523021 used by the 4.3.4 reference are taken by another creature in the 7.3.5 world database,
// so the two effusion stalker paths are kept here.
WaypointPath const VenomousEffusionLeftPath =
{
    PATH_EFFUSION_LEFT,
    {
        { 1,  -11998.4f, -1710.42f, 32.3013f },
        { 2,  -12001.8f, -1713.52f, 32.5653f },
        { 3,  -11991.3f, -1723.13f, 32.7645f },
        { 4,  -11983.5f, -1714.76f, 32.6751f },
        { 5,  -11978.0f, -1719.53f, 33.1229f },
        { 6,  -11971.8f, -1713.59f, 32.7444f },
        { 7,  -11977.0f, -1708.42f, 32.6221f },
        { 8,  -11970.0f, -1700.3f,  32.8834f },
        { 9,  -11974.5f, -1695.62f, 32.5659f },
        { 10, -11969.7f, -1690.43f, 32.6909f },
        { 11, -11975.9f, -1684.45f, 32.822f  },
        { 12, -11985.8f, -1694.7f,  32.3159f },
        { 13, -11980.3f, -1700.08f, 32.3013f },
        { 14, -11986.7f, -1706.91f, 32.3013f },
        { 15, -11996.8f, -1697.58f, 32.3159f },
        { 16, -11993.9f, -1694.17f, 32.3159f },
        { 17, -11999.0f, -1689.17f, 32.3159f }
    }
};

WaypointPath const VenomousEffusionRightPath =
{
    PATH_EFFUSION_RIGHT,
    {
        { 1,  -12026.6f, -1670.94f, 33.5924f },
        { 2,  -12017.6f, -1661.31f, 34.088f  },
        { 3,  -12009.1f, -1668.43f, 32.6005f },
        { 4,  -12006.2f, -1665.15f, 32.8387f },
        { 5,  -12000.4f, -1670.09f, 32.4086f },
        { 6,  -11994.2f, -1663.37f, 32.4445f },
        { 7,  -11978.9f, -1677.67f, 32.7841f },
        { 8,  -11989.2f, -1688.75f, 32.3159f },
        { 9,  -11994.4f, -1684.13f, 32.3159f },
        { 10, -11990.2f, -1679.26f, 32.3159f },
        { 11, -11994.8f, -1675.16f, 32.3159f },
        { 12, -11999.0f, -1679.78f, 32.3159f },
        { 13, -12005.0f, -1674.78f, 32.4086f },
        { 14, -12009.2f, -1679.03f, 32.4086f },
        { 15, -12017.3f, -1671.65f, 32.4086f }
    }
};

struct boss_venoxis : public BossAI
{
    boss_venoxis(Creature* creature) : BossAI(creature, DATA_VENOXIS), _initialOrientation(0.0f), _weaponItemId(0) { }

    void Reset() override
    {
        _Reset();
        // Remember the stave before Blessing of the Snake God hides it for the first time
        if (!_weaponItemId)
            _weaponItemId = me->GetVirtualItemId(0);
        _initialOrientation = 0.0f;
        _leftTotemGUID.Clear();
        _rightTotemGUID.Clear();
        me->SetReactState(REACT_AGGRESSIVE);
        me->SetEmoteState(EMOTE_ONESHOT_NONE);
        me->SetVirtualItem(0, _weaponItemId);

        if (Creature* leftBeamDummy = DoSummon(NPC_GENERAL_PURPOSE_DUMMY_JMF, TotemBeamLeftDummyPos, 0s, TEMPSUMMON_MANUAL_DESPAWN))
        {
            leftBeamDummy->CastSpell(me, SPELL_TOTEM_BEAM_LEFT);
            leftBeamDummy->CastSpell(leftBeamDummy, SPELL_VENOM_TOTEM, true);
            _leftTotemGUID = leftBeamDummy->GetGUID();
        }

        if (Creature* rightBeamDummy = DoSummon(NPC_GENERAL_PURPOSE_DUMMY_JMF, TotemBeamRightDummyPos, 0s, TEMPSUMMON_MANUAL_DESPAWN))
        {
            rightBeamDummy->CastSpell(me, SPELL_TOTEM_BEAM_RIGHT);
            rightBeamDummy->CastSpell(rightBeamDummy, SPELL_VENOM_TOTEM, true);
            _rightTotemGUID = rightBeamDummy->GetGUID();
        }

        for (Position const& pos : PoisonCloudPositions)
            if (Creature* cloud = DoSummon(NPC_GENERAL_PURPOSE_DUMMY_JMF, pos, 0s, TEMPSUMMON_MANUAL_DESPAWN))
                cloud->CastSpell(cloud, SPELL_POISON_CLOUD, true);

        for (Position const& pos : SnakeEyesPositions)
            if (Creature* eyes = DoSummon(NPC_GENERAL_PURPOSE_DUMMY_JMF, pos, 0s, TEMPSUMMON_MANUAL_DESPAWN))
                eyes->CastSpell(eyes, SPELL_SNAKE_EYES, true);
    }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);
        instance->TriggerGameEvent(GAME_EVENT_ENABLE_ACHIEVEMENT);
        Talk(SAY_AGGRO);
        me->RemoveAurasDueToSpell(SPELL_TOTEM_BEAM_LEFT);
        me->RemoveAurasDueToSpell(SPELL_TOTEM_BEAM_RIGHT);
        DoCastAOE(SPELL_WORD_OF_HETHISS);

        events.ScheduleEvent(EVENT_VENOMOUS_EFFUSION, 2s + 200ms);
        events.ScheduleEvent(EVENT_WHISPERS_OF_HETHISS, 6s);
        events.ScheduleEvent(EVENT_TOXIC_LINK, 14s + 400ms);
        events.ScheduleEvent(EVENT_BLESSING_OF_THE_SNAKE_GOD, 34s);
    }

    void JustDied(Unit* /*killer*/) override
    {
        _JustDied();
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        Talk(SAY_DEATH);
    }

    void EnterEvadeMode(EvadeReason /*why*/) override
    {
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        summons.DespawnAll();
        _EnterEvadeMode();
        _DespawnAtEvade();
    }

    void KilledUnit(Unit* victim) override
    {
        if (victim->GetTypeId() == TYPEID_PLAYER)
            Talk(SAY_PLAYER_KILL);
    }

    void JustSummoned(Creature* summon) override
    {
        summons.Summon(summon);

        switch (summon->GetEntry())
        {
            case NPC_POOL_OF_ACRID_TEARS:
                summon->CastSpell(summon, SPELL_POOL_OF_ACRID_TEARS_AURA, true);
                break;
            case NPC_VENOMOUS_EFFUSION:
                summon->CastSpell(summon, SPELL_VENOMOUS_EFFUSION_AURA, true);
                break;
            case NPC_BLOODVENOM:
            {
                summon->SetReactState(REACT_PASSIVE);
                summon->CastSpell(summon, SPELL_BLOODVENOM_VISUAL, true);
                summon->CastSpell(me, SPELL_VENOM_TOTEM_BEAM_CENTER);
                ObjectGuid summonerGuid;
                if (TempSummon* tempSummon = summon->ToTempSummon())
                    summonerGuid = tempSummon->GetSummonerGUID();
                summon->m_Events.AddEventAtOffset([summon, summonerGuid]()
                {
                    if (Unit* target = ObjectAccessor::GetUnit(*summon, summonerGuid))
                        summon->GetMotionMaster()->MoveFollow(target, 0.0f);
                }, 1s);
                summon->m_Events.AddEventAtOffset([summon]()
                {
                    summon->CastSpell(summon, SPELL_BLOODVENOM_PERIODIC_AURA, true);
                }, 2s);
                break;
            }
            default:
                break;
        }
    }

    void OnSpellCast(SpellInfo const* spell) override
    {
        switch (spell->Id)
        {
            case SPELL_TOXIC_LINK:
                Talk(SAY_TOXIC_LINK);
                break;
            case SPELL_BLESSING_OF_THE_SNAKE_GOD:
                me->SetVirtualItem(0, 0);
                break;
            default:
                break;
        }
    }

    void OnChannelFinished(SpellInfo const* spell) override
    {
        // Restore the facing the channel started with
        if (spell->Id == SPELL_BREATH_OF_HETHISS)
            me->SetFacingTo(_initialOrientation);
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type != POINT_MOTION_TYPE || id != POINT_ALTAR)
            return;

        me->SetFacingTo(AltarPos.GetOrientation());
        me->SetEmoteState(EMOTE_STATE_SPELL_CHANNEL_OMNI);
        events.ScheduleEvent(EVENT_TALK_BLOODVENOM, 2s + 500ms);
        events.ScheduleEvent(EVENT_BLOODVENOM, 4s + 500ms);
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
                case EVENT_VENOMOUS_EFFUSION:
                    if (Creature* stalkerLeft = DoSummon(NPC_VENOMOUS_EFFUSION_STALKER, VenomousEffusionStalkerLeftPos, 43s, TEMPSUMMON_TIMED_DESPAWN))
                    {
                        stalkerLeft->SetSpeedRate(MOVE_WALK, 1.5f);
                        stalkerLeft->GetMotionMaster()->MovePath(VenomousEffusionLeftPath, false);
                        if (Creature* totemLeft = ObjectAccessor::GetCreature(*me, _leftTotemGUID))
                            totemLeft->CastSpell(stalkerLeft, SPELL_TOTEM_BEAM_RIGHT);
                    }

                    if (Creature* stalkerRight = DoSummon(NPC_VENOMOUS_EFFUSION_STALKER, VenomousEffusionStalkerRightPos, 42s, TEMPSUMMON_TIMED_DESPAWN))
                    {
                        stalkerRight->SetSpeedRate(MOVE_WALK, 1.5f);
                        stalkerRight->GetMotionMaster()->MovePath(VenomousEffusionRightPath, false);
                        if (Creature* totemRight = ObjectAccessor::GetCreature(*me, _rightTotemGUID))
                            totemRight->CastSpell(stalkerRight, SPELL_TOTEM_BEAM_RIGHT);
                    }
                    break;
                case EVENT_WHISPERS_OF_HETHISS:
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 50.0f, true))
                    {
                        me->StopMoving();
                        DoCast(target, SPELL_WHISPERS_OF_HETHISS);
                    }

                    // Avoid overlapping with the snake form transition
                    if (events.GetTimeUntilEvent(EVENT_BLESSING_OF_THE_SNAKE_GOD) > 8s)
                        events.Repeat(8s + 500ms, 9s);
                    break;
                case EVENT_TOXIC_LINK:
                    DoCastAOE(SPELL_TOXIC_LINK);
                    break;
                case EVENT_BLESSING_OF_THE_SNAKE_GOD:
                    events.Reset();
                    Talk(SAY_BLESSING_OF_THE_SNAKE_GOD);
                    DoCastSelf(SPELL_BLESSING_OF_THE_SNAKE_GOD);
                    events.ScheduleEvent(EVENT_POOL_OF_ACRID_TEARS, 3s + 500ms);
                    events.ScheduleEvent(EVENT_BREATH_OF_HETHISS, 8s + 500ms);
                    events.ScheduleEvent(EVENT_PREPARE_BLOODVENOM, 24s);
                    break;
                case EVENT_POOL_OF_ACRID_TEARS:
                    if (Unit* target = SelectTarget(SelectTargetMethod::MaxDistance, 0, 50.0f, true))
                        DoCast(target, SPELL_POOL_OF_ACRID_TEARS);
                    events.Repeat(3s + 500ms);
                    break;
                case EVENT_BREATH_OF_HETHISS:
                    _initialOrientation = me->GetOrientation();
                    DoCastAOE(SPELL_BREATH_OF_HETHISS);
                    events.Repeat(13s);
                    break;
                case EVENT_PREPARE_BLOODVENOM:
                    events.CancelEvent(EVENT_POOL_OF_ACRID_TEARS);
                    events.CancelEvent(EVENT_BREATH_OF_HETHISS);
                    DoCastSelf(SPELL_TRANSFORM_REMOVAL_PRIMER, true);
                    me->AttackStop();
                    me->SetReactState(REACT_PASSIVE);
                    me->GetMotionMaster()->MovePoint(POINT_ALTAR, AltarPos);
                    break;
                case EVENT_TALK_BLOODVENOM:
                    Talk(SAY_BLOODVENOM);
                    for (ObjectGuid const& guid : summons)
                    {
                        if (Creature* pool = ObjectAccessor::GetCreature(*me, guid))
                        {
                            if (pool->GetEntry() != NPC_POOL_OF_ACRID_TEARS)
                                continue;

                            pool->RemoveAllAuras();
                            pool->CastSpell(pool, SPELL_VENOXIS_ULT_COSMETIC_MISSILE, true);
                            pool->DespawnOrUnsummon(6s);
                        }
                    }
                    break;
                case EVENT_BLOODVENOM:
                    Talk(SAY_ANNOUNCE_BLOODVENOM);
                    DoCastAOE(SPELL_BLOODVENOM);
                    events.ScheduleEvent(EVENT_VENOM_WITHDRAWAL, 17s);
                    break;
                case EVENT_VENOM_WITHDRAWAL:
                    Talk(SAY_ANNOUNCE_EXHAUSTED);
                    DoCastSelf(SPELL_VENOM_WITHDRAWAL);
                    me->RemoveAurasDueToSpell(SPELL_BLESSING_OF_THE_SNAKE_GOD);
                    me->SetVirtualItem(0, _weaponItemId);
                    me->SetEmoteState(EMOTE_ONESHOT_NONE);
                    me->SetReactState(REACT_AGGRESSIVE);

                    events.ScheduleEvent(EVENT_VENOMOUS_EFFUSION, 12s);
                    events.ScheduleEvent(EVENT_TOXIC_LINK, 12s);
                    events.ScheduleEvent(EVENT_WHISPERS_OF_HETHISS, 14s, 15s);
                    events.ScheduleEvent(EVENT_BLESSING_OF_THE_SNAKE_GOD, 31s, 32s);

                    for (ObjectGuid const& guid : summons)
                    {
                        if (Creature* effusion = ObjectAccessor::GetCreature(*me, guid))
                        {
                            if (effusion->GetEntry() != NPC_VENOMOUS_EFFUSION && effusion->GetEntry() != NPC_BLOODVENOM)
                                continue;

                            effusion->RemoveAllAuras();
                            effusion->DespawnOrUnsummon(3s + 500ms);
                        }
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
    ObjectGuid _leftTotemGUID;
    ObjectGuid _rightTotemGUID;
    float _initialOrientation;
    uint32 _weaponItemId;
};

// 96680 - Venomous Effusion
class spell_venoxis_venomous_effusion : public SpellScript
{
    void SetDest(SpellDestination& dest)
    {
        Unit* caster = GetCaster();
        Position pos = caster->GetPosition();
        pos.m_positionZ = caster->GetMapHeight(pos.GetPositionX(), pos.GetPositionY(), pos.GetPositionZ() + 5.0f) + 1.0f;
        dest.Relocate(pos);
    }

    void Register() override
    {
        OnDestinationTargetSelect += SpellDestinationTargetSelectFn(spell_venoxis_venomous_effusion::SetDest, EFFECT_1, TARGET_DEST_CASTER);
    }
};

// 96466 - Whispers of Hethiss
class spell_venoxis_whispers_of_hethiss : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WHISPERS_OF_HETHISS_DAMAGE });
    }

    void HandleTick(AuraEffect const* aurEff)
    {
        PreventDefaultAction();
        Unit* caster = GetCaster();
        if (!caster)
            return;

        DynamicFieldStructuredView<ObjectGuid> channelObjects = caster->GetChannelObjects();
        if (channelObjects.size() != 1)
            return;

        if (Unit* target = ObjectAccessor::GetUnit(*caster, *channelObjects.begin()))
            caster->CastSpell(target, SPELL_WHISPERS_OF_HETHISS_DAMAGE, aurEff);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_venoxis_whispers_of_hethiss::HandleTick, EFFECT_1, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    }
};

// 96475 - Toxic Link
class spell_venoxis_toxic_link_targeting : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_TOXIC_LINK_AURA });
    }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        if (targets.size() > 2)
            Trinity::Containers::RandomResize(targets, 2);
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        GetCaster()->CastSpell(GetHitUnit(), SPELL_TOXIC_LINK_AURA, true);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_venoxis_toxic_link_targeting::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_venoxis_toxic_link_targeting::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 96477 - Toxic Link
class spell_venoxis_toxic_link : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_TOXIC_EXPLOSION });
    }

    void AfterRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        GetTarget()->CastSpell(GetTarget(), SPELL_TOXIC_EXPLOSION, true);
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_venoxis_toxic_link::AfterRemove, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL, AURA_EFFECT_HANDLE_REAL);
    }
};

// 96476 - Toxic Link
class spell_venoxis_toxic_link_ally : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_TOXIC_LINK_AURA });
    }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        // The link breaks (and explodes) as soon as no other linked player is within range
        targets.remove(GetCaster());
        targets.remove_if(Trinity::UnitAuraCheck(false, SPELL_TOXIC_LINK_AURA));

        if (targets.empty())
            GetCaster()->RemoveAurasDueToSpell(SPELL_TOXIC_LINK_AURA);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_venoxis_toxic_link_ally::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ALLY);
    }
};

// 96842 - Bloodvenom
class spell_venoxis_blood_venom_forcecast : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_BLOODVENOM_SUMMON });
    }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        if (targets.size() > 3)
            Trinity::Containers::RandomResize(targets, 3);
    }

    void HandleForceCast(SpellEffIndex effIndex)
    {
        PreventHitDefaultEffect(effIndex);
        GetHitUnit()->CastSpell(GetHitUnit(), SPELL_BLOODVENOM_SUMMON, true);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_venoxis_blood_venom_forcecast::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_venoxis_blood_venom_forcecast::HandleForceCast, EFFECT_0, SPELL_EFFECT_FORCE_CAST);
    }
};

// 96653 - Venom Withdrawal
class spell_venoxis_venom_withdrawal : public SpellScript
{
    void HandleLeapBack(SpellEffIndex effIndex)
    {
        // Leap back to the sniffed spot in front of the altar instead of a relative knockback
        PreventHitDefaultEffect(effIndex);
        GetHitUnit()->GetMotionMaster()->MoveJump(VenomWithdrawalKnockbackPos, 25.0f, 15.0f);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_venoxis_venom_withdrawal::HandleLeapBack, EFFECT_2, SPELL_EFFECT_LEAP_BACK);
    }
};

void AddSC_boss_venoxis()
{
    RegisterZulGurubCreatureAI(boss_venoxis);
    RegisterSpellScript(spell_venoxis_venomous_effusion);
    RegisterSpellScript(spell_venoxis_whispers_of_hethiss);
    RegisterSpellScript(spell_venoxis_toxic_link_targeting);
    RegisterSpellScript(spell_venoxis_toxic_link);
    RegisterSpellScript(spell_venoxis_toxic_link_ally);
    RegisterSpellScript(spell_venoxis_blood_venom_forcecast);
    RegisterSpellScript(spell_venoxis_venom_withdrawal);
}
