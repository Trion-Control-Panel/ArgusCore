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
#include "InstanceScript.h"
#include "Map.h"
#include "MotionMaster.h"
#include "MoveSplineInit.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "SpellAuras.h"
#include "SpellScript.h"

enum ZonozzTexts
{
    // Shath'Yar yells, each with a whispered translation
    SAY_AGGRO           = 0,
    SAY_DEATH           = 1,
    SAY_INTRO           = 2,
    SAY_KILL            = 3,
    SAY_SHADOWS         = 4,
    SAY_BLOOD           = 5,
    SAY_VOID            = 6,
    WHISPER_AGGRO       = 7,
    WHISPER_DEATH       = 8,
    WHISPER_INTRO       = 9,
    WHISPER_KILL        = 10,
    WHISPER_SHADOWS     = 11,
    WHISPER_BLOOD       = 12,
    WHISPER_VOID        = 13
};

enum ZonozzSpells
{
    SPELL_BERSERK                           = 26662,
    SPELL_FOCUSED_ANGER                     = 104543,
    SPELL_PSYCHIC_DRAIN                     = 104323,
    SPELL_DISRUPTING_SHADOWS                = 103434,
    SPELL_DISRUPTING_SHADOWS_DMG            = 103948,
    SPELL_VOID_OF_THE_UNMAKING_VISUAL       = 109187,
    SPELL_VOID_OF_THE_UNMAKING_SUMMON       = 103571,
    SPELL_VOID_OF_THE_UNMAKING_PREVENT      = 103627,
    SPELL_VOID_OF_THE_UNMAKING_BEAM         = 103946,
    SPELL_VOID_DIFFUSION_DMG                = 103527,
    SPELL_VOID_DIFFUSION_BUFF               = 106836,
    SPELL_VOID_DIFFUSION_DEBUFF             = 104031,
    SPELL_BLACK_BLOOD_ERUPTION              = 108799,
    SPELL_TANTRUM                           = 103953,
    SPELL_DARKNESS                          = 109413,
    SPELL_BLACK_BLOOD_OF_GORATH             = 104377,   // one stack per living tentacle (heroic)
    SPELL_BLACK_BLOOD_OF_GORATH_SELF        = 104378,

    // Tentacles
    SPELL_SLUDGE_SPEW                       = 110297,
    SPELL_WILD_FLAIL                        = 109199,
    SPELL_OOZE_SPIT                         = 109396,
    SPELL_SHADOW_GAZE                       = 104347
};

enum ZonozzCreatures
{
    NPC_VOID_OF_THE_UNMAKING    = 55334,
    NPC_EYE_OF_GORATH_ZONOZZ    = 55416,
    NPC_FLAIL_OF_GORATH_ZONOZZ  = 55417,
    NPC_CLAW_OF_GORATH_ZONOZZ   = 55418
};

enum ZonozzEvents
{
    EVENT_BERSERK               = 1,
    EVENT_FOCUSED_ANGER,
    EVENT_PSYCHIC_DRAIN,
    EVENT_DISRUPTING_SHADOWS,
    EVENT_VOID_OF_THE_UNMAKING,
    EVENT_TANTRUM_1,
    EVENT_TANTRUM_2,
    EVENT_END_TANTRUM_1,
    EVENT_END_TANTRUM_2,

    // Void of the Unmaking
    EVENT_VOID_START,
    EVENT_VOID_CHECK,

    // Tentacles
    EVENT_SLUDGE_SPEW,
    EVENT_WILD_FLAIL,
    EVENT_OOZE_SPIT,
    EVENT_SHADOW_GAZE
};

enum ZonozzMisc
{
    DATA_VOID                   = 1,
    DATA_PING_PONG              = 2,
    POINT_VOID                  = 1
};

Position const ZonozzCenterPos = { -1769.329956f, -1916.869995f, -226.28f, 0.0f };

Position const ZonozzTentaclePos[14] =
{
    // Eyes of Go'rath
    { -1702.57f, -1884.71f, -221.513f, 3.63029f },
    { -1801.84f, -1851.69f, -221.436f, 5.2709f  },
    { -1792.2f,  -1988.63f, -221.373f, 1.41372f },
    { -1834.55f, -1952.28f, -221.38f,  0.628318f },
    { -1734.35f, -1983.18f, -221.445f, 2.14675f },
    { -1745.46f, -1847.31f, -221.437f, 4.43314f },
    { -1839.37f, -1895.09f, -221.381f, 5.98648f },
    { -1696.95f, -1941.09f, -221.292f, 1.90241f },
    // Flails of Go'rath
    { -1739.246826f, -1885.623047f, -226.28f, 4.44f },
    { -1791.315552f, -1885.340820f, -226.06f, 4.94f },
    { -1801.412476f, -1939.772217f, -226.13f, 0.84f },
    { -1759.518921f, -1957.948853f, -226.00f, 1.67f },
    // Claws of Go'rath
    { -1774.998413f, -1937.956299f, -226.35f, 1.30f },
    { -1748.312256f, -1901.348877f, -226.17f, 3.87f }
};

namespace
{
// Zon'ozz speaks Shath'Yar: every player also gets the translation whispered
void TalkWithTranslation(Creature* me, uint8 yell, uint8 whisper)
{
    me->AI()->Talk(yell);
    for (MapReference const& ref : me->GetMap()->GetPlayers())
        if (Player* player = ref.GetSource())
            me->AI()->Talk(whisper, player);
}
}

// 55308 - Warlord Zon'ozz
struct boss_warlord_zonozz : public BossAI
{
    boss_warlord_zonozz(Creature* creature) : BossAI(creature, BOSS_WARLORD_ZONOZZ), _introDone(false), _pingPong(false)
    {
        me->setActive(true);
    }

    void Reset() override
    {
        _Reset();
        _pingPong = false;
        me->SetReactState(REACT_AGGRESSIVE);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_BLACK_BLOOD_OF_GORATH);
    }

    void MoveInLineOfSight(Unit* who) override
    {
        if (!_introDone && who->GetTypeId() == TYPEID_PLAYER && me->IsWithinDistInMap(who, 70.0f))
        {
            _introDone = true;
            TalkWithTranslation(me, SAY_INTRO, WHISPER_INTRO);
        }

        BossAI::MoveInLineOfSight(who);
    }

    void JustEngagedWith(Unit* who) override
    {
        if (instance->GetBossState(BOSS_MORCHOK) != DONE)
        {
            EnterEvadeMode();
            DSTeleportAllPlayers(me->GetMap(), DSTeleportPos[0]);
            return;
        }

        _JustEngagedWith(who);
        TalkWithTranslation(me, SAY_AGGRO, WHISPER_AGGRO);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_BLACK_BLOOD_OF_GORATH);

        events.ScheduleEvent(EVENT_BERSERK, 6min);
        events.ScheduleEvent(EVENT_PSYCHIC_DRAIN, 13s);
        events.ScheduleEvent(EVENT_FOCUSED_ANGER, 10500ms);
        events.ScheduleEvent(EVENT_DISRUPTING_SHADOWS, 25s, 30s);
        events.ScheduleEvent(EVENT_VOID_OF_THE_UNMAKING, 5500ms);
    }

    void JustDied(Unit* /*killer*/) override
    {
        _JustDied();
        TalkWithTranslation(me, SAY_DEATH, WHISPER_DEATH);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_BLACK_BLOOD_OF_GORATH);
    }

    void KilledUnit(Unit* victim) override
    {
        if (victim->GetTypeId() == TYPEID_PLAYER)
            TalkWithTranslation(me, SAY_KILL, WHISPER_KILL);
    }

    void JustSummoned(Creature* summon) override
    {
        BossAI::JustSummoned(summon);

        switch (summon->GetEntry())
        {
            case NPC_VOID_OF_THE_UNMAKING:
                // the void travels away in the direction Zon'ozz faces
                summon->SetFacingTo(me->GetOrientation());
                DoCast(summon, SPELL_VOID_OF_THE_UNMAKING_BEAM);
                break;
            case NPC_EYE_OF_GORATH_ZONOZZ:
                if (!IsHeroic())
                    summon->SetUninteractible(true);
                [[fallthrough]];
            case NPC_FLAIL_OF_GORATH_ZONOZZ:
            case NPC_CLAW_OF_GORATH_ZONOZZ:
                if (IsHeroic())
                    DoCastAOE(SPELL_BLACK_BLOOD_OF_GORATH, true);
                break;
            default:
                break;
        }
    }

    void SummonedCreatureDies(Creature* summon, Unit* killer) override
    {
        BossAI::SummonedCreatureDies(summon, killer);

        switch (summon->GetEntry())
        {
            case NPC_EYE_OF_GORATH_ZONOZZ:
            case NPC_CLAW_OF_GORATH_ZONOZZ:
            case NPC_FLAIL_OF_GORATH_ZONOZZ:
                // each dead tentacle removes one stack of Black Blood of Go'rath
                if (IsHeroic())
                    for (MapReference const& ref : me->GetMap()->GetPlayers())
                        if (Player* player = ref.GetSource())
                            if (Aura* aura = player->GetAura(SPELL_BLACK_BLOOD_OF_GORATH))
                                aura->ModStackAmount(-1);
                break;
            default:
                break;
        }
    }

    void SetData(uint32 type, uint32 data) override
    {
        if (type != DATA_VOID || events.IsInPhase(1))
            return;

        // Ping Pong Champion: the void bounced ten times before reaching Zon'ozz
        if (data >= 10)
            _pingPong = true;

        // the void reached Zon'ozz: he is weakened and throws a tantrum
        me->CastSpell(me, SPELL_VOID_DIFFUSION_DEBUFF, CastSpellExtraArgs(TRIGGERED_FULL_MASK).AddSpellMod(SPELLVALUE_AURA_STACK,
            int32(std::max<uint32>(data, 1))));
        me->RemoveAurasDueToSpell(SPELL_FOCUSED_ANGER);
        events.CancelEvent(EVENT_DISRUPTING_SHADOWS);
        events.CancelEvent(EVENT_PSYCHIC_DRAIN);
        events.CancelEvent(EVENT_FOCUSED_ANGER);
        events.CancelEvent(EVENT_VOID_OF_THE_UNMAKING);
        events.SetPhase(1);
        events.ScheduleEvent(EVENT_TANTRUM_1, 1500ms);
    }

    uint32 GetData(uint32 type) const override
    {
        return type == DATA_PING_PONG && _pingPong ? 1 : 0;
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        if (me->GetDistance(me->GetHomePosition()) > 150.0f)
        {
            EnterEvadeMode(EvadeReason::Boundary);
            return;
        }

        events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_BERSERK:
                    DoCastSelf(SPELL_BERSERK, true);
                    break;
                case EVENT_FOCUSED_ANGER:
                    DoCastSelf(SPELL_FOCUSED_ANGER);
                    events.Repeat(6500ms);
                    break;
                case EVENT_PSYCHIC_DRAIN:
                    DoCastVictim(SPELL_PSYCHIC_DRAIN);
                    events.Repeat(20s, 25s);
                    break;
                case EVENT_DISRUPTING_SHADOWS:
                    TalkWithTranslation(me, SAY_SHADOWS, WHISPER_SHADOWS);
                    DoCastAOE(SPELL_DISRUPTING_SHADOWS);
                    events.Repeat(25s, 30s);
                    break;
                case EVENT_VOID_OF_THE_UNMAKING:
                    summons.DespawnEntry(NPC_VOID_OF_THE_UNMAKING);
                    TalkWithTranslation(me, SAY_VOID, WHISPER_VOID);
                    // face a random player so the void heads into the raid
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 120.0f, true))
                        me->SetFacingToObject(target);
                    DoCastSelf(SPELL_VOID_OF_THE_UNMAKING_SUMMON);
                    events.Repeat(90300ms);
                    break;
                case EVENT_TANTRUM_1:
                    me->SetReactState(REACT_PASSIVE);
                    me->AttackStop();
                    me->NearTeleportTo(ZonozzCenterPos);
                    events.ScheduleEvent(EVENT_TANTRUM_2, 3s);
                    break;
                case EVENT_TANTRUM_2:
                    TalkWithTranslation(me, SAY_BLOOD, WHISPER_BLOOD);
                    DoCastSelf(SPELL_DARKNESS, true);
                    if (!IsHeroic())
                        DoCastSelf(SPELL_BLACK_BLOOD_OF_GORATH_SELF, true);
                    DoCastSelf(SPELL_TANTRUM);
                    if (IsHeroic())
                        SpawnTentacles(me->GetMap()->Is25ManRaid() ? 8 : 4, me->GetMap()->Is25ManRaid() ? 4 : 2, me->GetMap()->Is25ManRaid() ? 2 : 1);
                    else
                        SpawnTentacles(me->GetMap()->Is25ManRaid() ? 8 : 4, 0, 0);
                    events.ScheduleEvent(EVENT_END_TANTRUM_1, 11s);
                    events.ScheduleEvent(EVENT_END_TANTRUM_2, 30s);
                    break;
                case EVENT_END_TANTRUM_1:
                    me->SetReactState(REACT_AGGRESSIVE);
                    if (Unit* victim = me->GetVictim())
                        AttackStart(victim);
                    break;
                case EVENT_END_TANTRUM_2:
                    if (!IsHeroic())
                        summons.DespawnEntry(NPC_EYE_OF_GORATH_ZONOZZ);
                    me->RemoveAurasDueToSpell(SPELL_VOID_OF_THE_UNMAKING_PREVENT);
                    events.SetPhase(0);
                    events.ScheduleEvent(EVENT_VOID_OF_THE_UNMAKING, 13s, 14s);
                    events.ScheduleEvent(EVENT_FOCUSED_ANGER, 6s);
                    events.ScheduleEvent(EVENT_DISRUPTING_SHADOWS, 6s);
                    events.ScheduleEvent(EVENT_PSYCHIC_DRAIN, 21s);
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    void SpawnTentacles(uint32 eyes, uint32 flails, uint32 claws)
    {
        for (uint32 i = 0; i < std::min<uint32>(eyes, 8); ++i)
            me->SummonCreature(NPC_EYE_OF_GORATH_ZONOZZ, ZonozzTentaclePos[i], TEMPSUMMON_CORPSE_TIMED_DESPAWN, 3s);
        for (uint32 i = 0; i < std::min<uint32>(flails, 4); ++i)
            me->SummonCreature(NPC_FLAIL_OF_GORATH_ZONOZZ, ZonozzTentaclePos[8 + i], TEMPSUMMON_CORPSE_TIMED_DESPAWN, 3s);
        for (uint32 i = 0; i < std::min<uint32>(claws, 2); ++i)
            me->SummonCreature(NPC_CLAW_OF_GORATH_ZONOZZ, ZonozzTentaclePos[12 + i], TEMPSUMMON_CORPSE_TIMED_DESPAWN, 3s);
    }

    bool _introDone;
    bool _pingPong;
};

// 55334 - Void of the Unmaking
struct npc_warlord_zonozz_void_of_the_unmaking : public ScriptedAI
{
    npc_warlord_zonozz_void_of_the_unmaking(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript()),
        _direction(0.0f), _bounces(0), _done(false)
    {
        me->SetUninteractible(true);
        me->SetReactState(REACT_PASSIVE);
        SetCombatMovement(false);
    }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        me->SetDisableGravity(true);
        me->SetSpeedRate(MOVE_RUN, 0.6f);
        me->SetSpeedRate(MOVE_FLIGHT, 0.6f);
        _direction = me->GetOrientation();
        _events.ScheduleEvent(EVENT_VOID_START, 5s);
    }

    void UpdateAI(uint32 diff) override
    {
        _hitCooldown = _hitCooldown > diff ? _hitCooldown - diff : 0;
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_VOID_START:
                    DoCastSelf(SPELL_VOID_OF_THE_UNMAKING_VISUAL, true);
                    MoveInDirection();
                    _events.ScheduleEvent(EVENT_VOID_CHECK, 200ms);
                    break;
                case EVENT_VOID_CHECK:
                    CheckCollisions();
                    if (!_done)
                        _events.Repeat(200ms);
                    break;
                default:
                    break;
            }
        }
    }

private:
    void CheckCollisions()
    {
        // left the bowl: the void erupts
        if (ZonozzCenterPos.GetExactDist2d(me) > 95.0f)
        {
            Finish();
            DoCastAOE(SPELL_BLACK_BLOOD_ERUPTION);
            return;
        }

        // Zon'ozz absorbs the void and is weakened by its stacks
        if (_bounces)
        {
            if (Creature* zonozz = _instance ? _instance->GetCreature(BOSS_WARLORD_ZONOZZ) : nullptr)
            {
                if (me->IsWithinDist2d(zonozz, zonozz->GetCombatReach() + 3.0f))
                {
                    uint8 stacks = 1;
                    if (Aura const* aura = me->GetAura(SPELL_VOID_DIFFUSION_BUFF))
                        stacks = aura->GetStackAmount();
                    Finish();
                    zonozz->AI()->SetData(DATA_VOID, stacks);
                    return;
                }
            }
        }

        // a player intercepts the void: diffusion damage, a stack and the void bounces back
        if (_hitCooldown)
            return;

        if (Player* player = me->SelectNearestPlayer(3.0f))
        {
            if (player->IsAlive())
            {
                _hitCooldown = 2000;
                ++_bounces;
                DoCastAOE(SPELL_VOID_DIFFUSION_DMG, true);
                _direction = Position::NormalizeOrientation(_direction + float(M_PI));
                MoveInDirection();
            }
        }
    }

    void Finish()
    {
        _done = true;
        _events.Reset();
        me->StopMoving();
        me->RemoveAurasDueToSpell(SPELL_VOID_OF_THE_UNMAKING_VISUAL);
        me->DespawnOrUnsummon(500ms);
    }

    // straight line across the bowl, following its slope
    void MoveInDirection()
    {
        Movement::PointsArray path;
        path.emplace_back(me->GetPositionX(), me->GetPositionY(), me->GetPositionZ());
        for (float dist = 5.0f; dist <= 200.0f; dist += 5.0f)
        {
            float x = me->GetPositionX() + dist * std::cos(_direction);
            float y = me->GetPositionY() + dist * std::sin(_direction);
            float centerDist = ZonozzCenterPos.GetExactDist2d(x, y);
            if (centerDist > 100.0f)
                break;
            float z = centerDist > 40.0f ? -225.0f + (centerDist - 40.0f) * 0.1333f : -225.0f;
            path.emplace_back(x, y, z);
        }

        if (path.size() < 2)
            return;

        me->GetMotionMaster()->Clear();
        me->GetMotionMaster()->LaunchMoveSpline([&path](Movement::MoveSplineInit& init)
        {
            init.MovebyPath(path);
            init.SetFly();
            init.SetWalk(false);
        }, POINT_VOID);
    }

    InstanceScript* _instance;
    EventMap _events;
    float _direction;
    uint32 _bounces;
    uint32 _hitCooldown = 0;
    bool _done;
};

// 55416 - Eye of Go'rath, 55417 - Flail of Go'rath, 55418 - Claw of Go'rath
struct npc_warlord_zonozz_tentacle : public ScriptedAI
{
    npc_warlord_zonozz_tentacle(Creature* creature) : ScriptedAI(creature)
    {
        SetCombatMovement(false);
    }

    void Reset() override
    {
        _events.Reset();
        me->SetImmuneToNPC(true);
    }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        DoZoneInCombat();
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        switch (me->GetEntry())
        {
            case NPC_FLAIL_OF_GORATH_ZONOZZ:
                _events.ScheduleEvent(EVENT_SLUDGE_SPEW, 5s, 10s);
                _events.ScheduleEvent(EVENT_WILD_FLAIL, 1500ms, 15s);
                break;
            case NPC_CLAW_OF_GORATH_ZONOZZ:
                _events.ScheduleEvent(EVENT_OOZE_SPIT, 8s);
                break;
            case NPC_EYE_OF_GORATH_ZONOZZ:
                _events.ScheduleEvent(EVENT_SHADOW_GAZE, 1s, 3s);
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
                case EVENT_SLUDGE_SPEW:
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true))
                        DoCast(target, SPELL_SLUDGE_SPEW);
                    _events.Repeat(12s, 20s);
                    break;
                case EVENT_WILD_FLAIL:
                    DoCastAOE(SPELL_WILD_FLAIL);
                    _events.Repeat(7s, 10s);
                    break;
                case EVENT_OOZE_SPIT:
                    if (!me->IsWithinMeleeRange(me->GetVictim()))
                        if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true))
                            DoCast(target, SPELL_OOZE_SPIT);
                    _events.Repeat(6s);
                    break;
                case EVENT_SHADOW_GAZE:
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true))
                        DoCast(target, SPELL_SHADOW_GAZE);
                    _events.Repeat(3100ms);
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

// 103434 - Disrupting Shadows
class spell_warlord_zonozz_disrupting_shadows : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        // never the tank, 3 players (8 in 25 player raids)
        if (Creature* zonozz = GetCaster()->ToCreature())
            if (Unit* tank = zonozz->GetVictim())
                targets.remove(tank);

        Trinity::Containers::RandomResize(targets, GetCaster()->GetMap()->Is25ManRaid() ? 8 : 3);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_warlord_zonozz_disrupting_shadows::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

// 103434 - Disrupting Shadows
class spell_warlord_zonozz_disrupting_shadows_aura : public AuraScript
{
    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        // dispelling it knocks the player back
        if (GetTargetApplication()->GetRemoveMode() == AURA_REMOVE_BY_ENEMY_SPELL)
            GetTarget()->CastSpell(GetTarget(), SPELL_DISRUPTING_SHADOWS_DMG, true);
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_warlord_zonozz_disrupting_shadows_aura::HandleRemove, EFFECT_0, SPELL_AURA_PERIODIC_DAMAGE,
            AURA_EFFECT_HANDLE_REAL);
    }
};

// 103527 - Void Diffusion
class spell_warlord_zonozz_void_diffusion_dmg : public SpellScript
{
    void CountTargets(std::list<WorldObject*>& targets)
    {
        _targetCount = uint32(targets.size());
    }

    void HandleDamage(SpellEffIndex /*effIndex*/)
    {
        // the damage is split between everyone hit
        if (_targetCount > 1)
            SetHitDamage(GetHitDamage() / int32(_targetCount));
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_warlord_zonozz_void_diffusion_dmg::CountTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_warlord_zonozz_void_diffusion_dmg::HandleDamage, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }

    uint32 _targetCount = 0;
};

// Ping Pong Champion
class achievement_ping_pong_champion : public AchievementCriteriaScript
{
public:
    achievement_ping_pong_champion() : AchievementCriteriaScript("achievement_ping_pong_champion") { }

    bool OnCheck(Player* /*source*/, Unit* target) override
    {
        if (!target || !target->IsAIEnabled())
            return false;

        return target->GetAI()->GetData(DATA_PING_PONG) != 0;
    }
};

void AddSC_boss_warlord_zonozz()
{
    RegisterDragonSoulCreatureAI(boss_warlord_zonozz);
    RegisterDragonSoulCreatureAI(npc_warlord_zonozz_void_of_the_unmaking);
    RegisterDragonSoulCreatureAI(npc_warlord_zonozz_tentacle);
    RegisterSpellAndAuraScriptPair(spell_warlord_zonozz_disrupting_shadows, spell_warlord_zonozz_disrupting_shadows_aura);
    RegisterSpellScript(spell_warlord_zonozz_void_diffusion_dmg);
    new achievement_ping_pong_champion();
}
