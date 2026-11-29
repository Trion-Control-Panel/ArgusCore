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
#include "bastion_of_twilight.h"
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

enum SinestraTexts
{
    // Sinestra
    SAY_AGGRO               = 0,
    SAY_SLAY                = 1,
    SAY_SUMMON_WHELPS       = 2,
    SAY_DEATH               = 3,

    // Calen
    SAY_CALEN_ARRIVAL       = 0,
    SAY_CALEN_LAST_POWER    = 1,
    SAY_CALEN_DEFEATED      = 2
};

enum SinestraSpells
{
    // Sinestra
    SPELL_WRACK                 = 89421,
    SPELL_WRACK_JUMP            = 89435,
    SPELL_FLAME_BREATH          = 90125,
    SPELL_DRAINED               = 89350,
    SPELL_SIN_TWILIGHT_BLAST    = 89280,
    SPELL_TWILIGHT_POWER        = 87220,
    SPELL_MANA_BARRIER          = 87299,
    SPELL_TWILIGHT_CARAPACE     = 87654,

    // Shadow Orbs
    SPELL_TWILIGHT_SLICER       = 92851,
    SPELL_TWILIGHT_PULSE        = 92957,
    SPELL_ORB_TARGET_BEAM       = 88518,

    // Calen
    SPELL_FIERY_RESOLVE         = 87221,
    SPELL_PYRRHIC_FOCUS         = 87323,
    SPELL_ESSENCE_OF_THE_RED    = 87946,

    // Twilight Whelp and Twilight Essence
    SPELL_TWILIGHT_SPIT         = 89299,
    SPELL_TWILIGHT_ESSENCE      = 89284,
    SPELL_TWILIGHT_ESSENCE_SIZE = 89288,
    SPELL_ABSORB_ESSENCE        = 90107,

    // Twilight Drake and Twilight Spitecaller
    SPELL_TWILIGHT_BREATH       = 110212,
    SPELL_UNLEASH_ESSENCE       = 90028
};

enum SinestraEvents
{
    // Sinestra
    EVENT_WRACK = 1,
    EVENT_FLAME_BREATH,
    EVENT_TWILIGHT_SLICER,
    EVENT_RESET_ORBS,
    EVENT_ORB_START_CHANNEL,
    EVENT_CHECK_MELEE,
    EVENT_WHELP,
    EVENT_START_MAGIC_FIGHT,
    EVENT_TWILIGHT_DRAKE,
    EVENT_SPITECALLER,

    // Twilight Whelp
    EVENT_SPIT,

    // Twilight Drake and Twilight Spitecaller
    EVENT_TWILIGHT_BREATH,
    EVENT_UNLEASH_ESSENCE
};

enum SinestraPhases
{
    PHASE_NONE  = 0,
    PHASE_ONE   = 1,
    PHASE_TWO   = 2,
    PHASE_THREE = 3
};

enum SinestraActions
{
    ACTION_SET_AS_RESPAWNED = 1
};

enum SinestraData
{
    DATA_SHADOW_ORB_1 = 1,
    DATA_SHADOW_ORB_2 = 2
};

Position const SinestraEggPositions[] =
{
    { -993.72f, -669.54f, 440.20f, 4.57f },
    { -901.25f, -768.70f, 441.35f, 3.33f }
};

Position const SinestraAddSpawnPositions[] =
{
    {  -985.92f, -819.84f, 438.59f, 0.87f },
    {  -975.81f, -815.15f, 438.59f, 1.02f },
    {  -962.71f, -805.22f, 438.59f, 1.77f },
    {  -948.02f, -799.14f, 438.59f, 2.09f },
    {  -943.09f, -787.05f, 438.59f, 2.59f },
    {  -994.34f, -739.91f, 438.59f, 5.39f },
    { -1005.45f, -746.29f, 438.59f, 5.51f },
    { -1018.57f, -760.42f, 438.59f, 5.71f },
    { -1029.42f, -774.76f, 438.59f, 0.22f }
};

Position const CalenSpawnPosition       = { -1009.35f, -801.97f, 438.59f, 0.81f };
Position const LaserTargetSpawnPosition = { -988.828f, -787.879f, 449.618f, 0.49f };

static Position const& RandomAddSpawnPosition()
{
    return SinestraAddSpawnPositions[urand(0, std::size(SinestraAddSpawnPositions) - 1)];
}

// 45213 - Sinestra
struct boss_sinestra : public BossAI
{
    boss_sinestra(Creature* creature) : BossAI(creature, BOSS_SINESTRA), _phase(PHASE_NONE) { }

    void Reset() override
    {
        _Reset();
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_ESSENCE_OF_THE_RED);
        _phase = PHASE_NONE;
        _eggGUIDs.clear();
        _orbGUIDs[0].Clear();
        _orbGUIDs[1].Clear();
        _orbTargetGUIDs[0].Clear();
        _orbTargetGUIDs[1].Clear();
        _calenGUID.Clear();
        _killedEggs = 0;

        // Twilight Essences are summoned by the whelps, not by Sinestra
        for (uint32 entry : { uint32(NPC_TWILIGHT_WHELP), uint32(NPC_TWILIGHT_ESSENCE) })
        {
            std::list<Creature*> creatures;
            me->GetCreatureListWithEntryInGrid(creatures, entry, 250.0f);
            for (Creature* creature : creatures)
                creature->DespawnOrUnsummon();
        }
    }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);
        Talk(SAY_AGGRO);

        // Sinestra starts the fight at 60% health and drained of 40% of her damage
        _phase = PHASE_ONE;
        me->SetHealth(me->CountPctFromMaxHealth(60));
        me->AddAura(SPELL_DRAINED, me);

        for (Position const& eggPosition : SinestraEggPositions)
        {
            if (Creature* egg = me->SummonCreature(NPC_PULSING_TWILIGHT_EGG, eggPosition, TEMPSUMMON_CORPSE_DESPAWN))
            {
                egg->SetReactState(REACT_PASSIVE);
                egg->AttackStop();
                egg->SetControlled(true, UNIT_STATE_ROOT);
                me->AddAura(SPELL_TWILIGHT_CARAPACE, egg);
                _eggGUIDs.push_back(egg->GetGUID());
            }
        }

        SchedulePhaseOneAndThreeEvents(PHASE_ONE, 20s, 25s);
    }

    void JustSummoned(Creature* summon) override
    {
        summons.Summon(summon);

        // The Shadow Orbs only follow their own target
        if (summon->GetEntry() != NPC_SHADOW_ORB && summon->GetEntry() != NPC_LASER_TARGET)
            DoZoneInCombat(summon);
    }

    void SummonedCreatureDies(Creature* summon, Unit* /*killer*/) override
    {
        if (summon->GetEntry() != NPC_PULSING_TWILIGHT_EGG)
            return;

        // Both eggs dead: Calen gives the raid the last of his power and phase three starts
        if (++_killedEggs < 2 || _phase != PHASE_TWO)
            return;

        _phase = PHASE_THREE;
        events.CancelEventGroup(PHASE_TWO);
        me->CastStop();
        me->RemoveAurasDueToSpell(SPELL_MANA_BARRIER);

        if (Creature* calen = ObjectAccessor::GetCreature(*me, _calenGUID))
        {
            calen->CastStop();
            if (calen->IsAIEnabled())
                calen->AI()->Talk(SAY_CALEN_LAST_POWER);
            if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0))
                calen->CastSpell(target, SPELL_ESSENCE_OF_THE_RED, true);
            calen->DisappearAndDie();
        }

        SchedulePhaseOneAndThreeEvents(PHASE_THREE, 15s, 25s);
    }

    void JustDied(Unit* /*killer*/) override
    {
        _JustDied();
        Talk(SAY_DEATH);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_ESSENCE_OF_THE_RED);
    }

    void EnterEvadeMode(EvadeReason /*why*/) override
    {
        _EnterEvadeMode();
        summons.DespawnAll();
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_ESSENCE_OF_THE_RED);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_ORB_TARGET_BEAM);
        _DespawnAtEvade();
    }

    void KilledUnit(Unit* victim) override
    {
        if (victim->IsPlayer())
            Talk(SAY_SLAY);
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo = nullptr*/) override
    {
        if (_phase != PHASE_ONE || !me->HealthBelowPctDamaged(30, damage))
            return;

        // Phase two: Sinestra shields herself and Calen arrives while the eggs become vulnerable
        _phase = PHASE_TWO;
        events.CancelEventGroup(PHASE_ONE);
        me->RemoveAurasDueToSpell(SPELL_DRAINED);
        DoCastSelf(SPELL_MANA_BARRIER);
        events.ScheduleEvent(EVENT_START_MAGIC_FIGHT, 2s, PHASE_TWO);
        events.ScheduleEvent(EVENT_TWILIGHT_DRAKE, 18s, 30s, PHASE_TWO);
        events.ScheduleEvent(EVENT_SPITECALLER, 18s, 35s, PHASE_TWO);
    }

    ObjectGuid GetGUID(int32 type) const override
    {
        switch (type)
        {
            case DATA_SHADOW_ORB_1:
                return _orbGUIDs[0];
            case DATA_SHADOW_ORB_2:
                return _orbGUIDs[1];
            default:
                return ObjectGuid::Empty;
        }
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        events.Update(diff);

        // Sinestra keeps channelling Twilight Power on Calen during phase two
        if (me->HasUnitState(UNIT_STATE_CASTING) && _phase != PHASE_TWO)
            return;

        while (uint32 eventId = events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_WRACK:
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 100.0f, true))
                        DoCast(target, SPELL_WRACK, true);
                    events.ScheduleEvent(EVENT_WRACK, 75s, 80s, _phase);
                    break;
                case EVENT_FLAME_BREATH:
                    DoCastAOE(SPELL_FLAME_BREATH);
                    events.ScheduleEvent(EVENT_FLAME_BREATH, 20s, _phase);
                    break;
                case EVENT_TWILIGHT_SLICER:
                    SummonShadowOrbs();
                    events.ScheduleEvent(EVENT_RESET_ORBS, 18s, _phase);
                    events.ScheduleEvent(EVENT_TWILIGHT_SLICER, 28s, _phase);
                    events.ScheduleEvent(EVENT_ORB_START_CHANNEL, 3500ms, _phase);
                    break;
                case EVENT_ORB_START_CHANNEL:
                {
                    // The beam between both orbs cuts everyone standing in its way
                    Creature* orb1 = ObjectAccessor::GetCreature(*me, _orbGUIDs[0]);
                    Creature* orb2 = ObjectAccessor::GetCreature(*me, _orbGUIDs[1]);
                    if (!orb1 || !orb2)
                        break;

                    orb2->CastSpell(orb1, SPELL_TWILIGHT_SLICER, true);
                    for (uint8 i = 0; i < 2; ++i)
                    {
                        Creature* orb = i == 0 ? orb1 : orb2;
                        orb->RemoveUnitFlag(UNIT_FLAG_REMOVE_CLIENT_CONTROL);
                        if (Unit* target = ObjectAccessor::GetUnit(*me, _orbTargetGUIDs[i]))
                            orb->GetMotionMaster()->MoveFollow(target, 0.0f);
                    }
                    break;
                }
                case EVENT_RESET_ORBS:
                    _orbGUIDs[0].Clear();
                    _orbGUIDs[1].Clear();
                    _orbTargetGUIDs[0].Clear();
                    _orbTargetGUIDs[1].Clear();
                    instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_ORB_TARGET_BEAM);
                    break;
                case EVENT_CHECK_MELEE:
                    // Nobody in melee range: Twilight Blast on a random player
                    if (Unit* victim = me->GetVictim())
                        if (me->GetDistance2d(victim) >= 5.0f)
                            if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 100.0f, true))
                                me->CastSpell(target, SPELL_SIN_TWILIGHT_BLAST, false);
                    events.ScheduleEvent(EVENT_CHECK_MELEE, 2s, _phase);
                    break;
                case EVENT_WHELP:
                    for (uint8 i = 0; i < 5; ++i)
                        me->SummonCreature(NPC_TWILIGHT_WHELP, RandomAddSpawnPosition());
                    Talk(SAY_SUMMON_WHELPS);
                    events.ScheduleEvent(EVENT_WHELP, 50s, 60s, _phase);
                    break;
                case EVENT_TWILIGHT_DRAKE:
                    me->SummonCreature(NPC_TWILIGHT_DRAKE, RandomAddSpawnPosition());
                    events.ScheduleEvent(EVENT_TWILIGHT_DRAKE, 18s, 30s, PHASE_TWO);
                    break;
                case EVENT_SPITECALLER:
                    me->SummonCreature(NPC_TWILIGHT_SPITECALLER, RandomAddSpawnPosition());
                    events.ScheduleEvent(EVENT_SPITECALLER, 18s, 35s, PHASE_TWO);
                    break;
                case EVENT_START_MAGIC_FIGHT:
                    StartMagicFight();
                    break;
                default:
                    break;
            }
        }
    }

private:
    void SchedulePhaseOneAndThreeEvents(uint32 phase, Milliseconds whelpMin, Milliseconds whelpMax)
    {
        events.ScheduleEvent(EVENT_WRACK, 15s, phase);
        events.ScheduleEvent(EVENT_FLAME_BREATH, 20s, phase);
        events.ScheduleEvent(EVENT_TWILIGHT_SLICER, 28s, phase);
        events.ScheduleEvent(EVENT_CHECK_MELEE, 2s, phase);
        events.ScheduleEvent(EVENT_WHELP, whelpMin, whelpMax, phase);
    }

    void SummonShadowOrbs()
    {
        for (uint8 i = 0; i < 2; ++i)
        {
            // Each orb picks a player that is not targeted by the other orb yet
            Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 100.0f, true, true, -SPELL_ORB_TARGET_BEAM);
            if (!target)
                continue;

            Position pos = target->GetPosition();
            float dist = frand(5.0f, 20.0f);
            float angle = frand(0.0f, float(M_PI * 2));
            pos.Relocate(pos.GetPositionX() + std::cos(angle) * dist, pos.GetPositionY() + std::sin(angle) * dist);

            Creature* orb = me->SummonCreature(NPC_SHADOW_ORB, pos, TEMPSUMMON_TIMED_DESPAWN, 15s);
            if (!orb)
                continue;

            uint8 slot = _orbGUIDs[0].IsEmpty() ? 0 : 1;
            _orbGUIDs[slot] = orb->GetGUID();
            _orbTargetGUIDs[slot] = target->GetGUID();

            orb->SetReactState(REACT_PASSIVE);
            orb->SetUnitFlag(UnitFlags(UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_REMOVE_CLIENT_CONTROL));
            orb->SetUninteractible(true);
            orb->CastSpell(orb, SPELL_TWILIGHT_PULSE, true);
            if (Aura* beam = orb->AddAura(SPELL_ORB_TARGET_BEAM, target))
                beam->SetDuration(60 * IN_MILLISECONDS);
        }
    }

    void StartMagicFight()
    {
        if (Creature* calen = me->SummonCreature(NPC_CALEN, CalenSpawnPosition))
        {
            _calenGUID = calen->GetGUID();
            calen->CastSpell(calen, SPELL_PYRRHIC_FOCUS, true);
            calen->SetRegenerateHealth(false);
            if (calen->IsAIEnabled())
                calen->AI()->Talk(SAY_CALEN_ARRIVAL);

            if (Creature* laserTarget = me->SummonCreature(NPC_LASER_TARGET, LaserTargetSpawnPosition))
            {
                laserTarget->SetHover(true);
                laserTarget->SetDisableGravity(true);
                laserTarget->SetCanFly(true);
                laserTarget->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
                laserTarget->SetUninteractible(true);
                laserTarget->GetMotionMaster()->MoveTakeoff(0, laserTarget->GetHomePosition());

                // Calen and Sinestra fight over the same point above the room
                calen->CastSpell(laserTarget, SPELL_FIERY_RESOLVE, false);
                me->CastSpell(laserTarget, SPELL_TWILIGHT_POWER, false);
            }
        }

        // The eggs lose their carapace and can be killed now
        for (ObjectGuid eggGUID : _eggGUIDs)
            if (Creature* egg = ObjectAccessor::GetCreature(*me, eggGUID))
                egg->RemoveAurasDueToSpell(SPELL_TWILIGHT_CARAPACE);
    }

    uint32 _phase;
    uint8 _killedEggs = 0;
    GuidVector _eggGUIDs;
    std::array<ObjectGuid, 2> _orbGUIDs;
    std::array<ObjectGuid, 2> _orbTargetGUIDs;
    ObjectGuid _calenGUID;
};

// 48050 - Twilight Whelp
struct npc_sinestra_twilight_whelp : public ScriptedAI
{
    npc_sinestra_twilight_whelp(Creature* creature) : ScriptedAI(creature), _respawned(false) { }

    void Reset() override
    {
        _events.Reset();
        _events.ScheduleEvent(EVENT_SPIT, 10s, 35s);
    }

    void DoAction(int32 action) override
    {
        if (action == ACTION_SET_AS_RESPAWNED)
            _respawned = true;
    }

    void JustDied(Unit* /*killer*/) override
    {
        // A whelp that already rose once from its essence leaves nothing behind the second time
        if (_respawned)
            return;

        if (Creature* essence = me->SummonCreature(NPC_TWILIGHT_ESSENCE, me->GetPosition(), TEMPSUMMON_MANUAL_DESPAWN))
        {
            DoZoneInCombat(essence);
            essence->SetUnitFlag(UnitFlags(UNIT_FLAG_REMOVE_CLIENT_CONTROL | UNIT_FLAG_NON_ATTACKABLE));
            essence->SetUninteractible(true);
            essence->SetReactState(REACT_PASSIVE);
            essence->AttackStop();
            essence->StopMoving();
            essence->CastSpell(essence, SPELL_TWILIGHT_ESSENCE, true);
        }
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            if (eventId == EVENT_SPIT)
            {
                DoCastVictim(SPELL_TWILIGHT_SPIT);
                _events.Repeat(35s, 50s);
            }
        }
    }

private:
    EventMap _events;
    bool _respawned;
};

// 48415 - Twilight Spitecaller, 55636 - Twilight Drake
struct npc_sinestra_add : public ScriptedAI
{
    npc_sinestra_add(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        _events.Reset();
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        if (me->GetEntry() == NPC_TWILIGHT_DRAKE)
            _events.ScheduleEvent(EVENT_TWILIGHT_BREATH, 7s, 10s);
        else
            _events.ScheduleEvent(EVENT_UNLEASH_ESSENCE, 22s, 30s);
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
                case EVENT_TWILIGHT_BREATH:
                    DoCastVictim(SPELL_TWILIGHT_BREATH);
                    _events.Repeat(15s, 20s);
                    break;
                case EVENT_UNLEASH_ESSENCE:
                    DoCastAOE(SPELL_UNLEASH_ESSENCE);
                    _events.Repeat(22s, 30s);
                    break;
                default:
                    break;
            }
        }
    }

private:
    EventMap _events;
};

// 89421 - Wrack: dispelling it makes it jump to two more players with its remaining duration
class spell_sinestra_wreck : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WRACK_JUMP });
    }

    void AfterRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (GetTargetApplication()->GetRemoveMode() != AURA_REMOVE_BY_ENEMY_SPELL)
            return;

        GetTarget()->CastSpell(nullptr, SPELL_WRACK_JUMP, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetOriginalCaster(GetCasterGUID())
            .AddSpellMod(SPELLVALUE_MAX_TARGETS, 2).AddSpellMod(SPELLVALUE_BASE_POINT1, GetDuration()));
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_sinestra_wreck::AfterRemove, EFFECT_0, SPELL_AURA_PERIODIC_DAMAGE, AURA_EFFECT_HANDLE_REAL);
    }
};

// 89435 - Wrack
class spell_sinestra_wrack_jump : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WRACK });
    }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        Unit* caster = GetCaster();
        targets.remove(caster);
        targets.sort(Trinity::ObjectDistanceOrderPred(caster));
        if (targets.size() > 2)
            targets.resize(2);
    }

    void HandleHit(SpellMissInfo /*missInfo*/)
    {
        Unit* target = GetHitUnit();
        Unit* originalCaster = GetOriginalCaster();
        if (!target || !originalCaster)
            return;

        // The jumped Wrack keeps the duration the dispelled one had left
        if (Aura* wrack = originalCaster->AddAura(SPELL_WRACK, target))
            wrack->SetDuration(GetSpellValue()->EffectBasePoints[EFFECT_1], false);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_sinestra_wrack_jump::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENTRY);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_sinestra_wrack_jump::FilterTargets, EFFECT_1, TARGET_UNIT_SRC_AREA_ENTRY);
        BeforeHit += BeforeSpellHitFn(spell_sinestra_wrack_jump::HandleHit);
    }
};

// 92852 - Twilight Slicer: only players standing between the two Shadow Orbs are hit
class spell_sinestra_twilight_slicer : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        InstanceScript* instance = GetCaster()->GetInstanceScript();
        Creature* sinestra = instance ? instance->GetCreature(BOSS_SINESTRA) : nullptr;
        if (!sinestra || !sinestra->IsAIEnabled())
        {
            targets.clear();
            return;
        }

        Unit* orb1 = ObjectAccessor::GetUnit(*sinestra, sinestra->AI()->GetGUID(DATA_SHADOW_ORB_1));
        Unit* orb2 = ObjectAccessor::GetUnit(*sinestra, sinestra->AI()->GetGUID(DATA_SHADOW_ORB_2));
        if (!orb1 || !orb2)
        {
            targets.clear();
            return;
        }

        targets.remove_if([orb1, orb2](WorldObject const* target) { return !target->IsInBetween(orb1, orb2, 2.0f); });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_sinestra_twilight_slicer::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

// 88146 - Twilight Essence
class spell_sinestra_twilight_essence : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_TWILIGHT_ESSENCE_SIZE, SPELL_ABSORB_ESSENCE });
    }

    float EssenceRadius() const
    {
        return 5.0f * GetCaster()->GetObjectScale();
    }

    void FilterCreatures(std::list<WorldObject*>& targets)
    {
        Unit* caster = GetCaster();
        float radius = EssenceRadius();
        targets.remove_if([caster, radius](WorldObject const* target) { return caster->GetExactDist2d(target) > radius; });

        // The whelp the essence came from is not revived by its own essence
        if (TempSummon const* summon = caster->ToTempSummon())
            if (WorldObject* summoner = summon->GetSummoner())
                targets.remove(summoner);
    }

    void FilterPlayers(std::list<WorldObject*>& targets)
    {
        Unit* caster = GetCaster();
        float radius = EssenceRadius();
        targets.remove_if([caster, radius](WorldObject const* target) { return caster->GetExactDist2d(target) > radius; });
    }

    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        Creature* target = GetHitCreature();
        if (!target)
            return;

        switch (target->GetEntry())
        {
            case NPC_TWILIGHT_WHELP:
            {
                // A dead whelp in the essence rises again
                if (target->IsAlive())
                    return;

                InstanceScript* instance = target->GetInstanceScript();
                Creature* sinestra = instance ? instance->GetCreature(BOSS_SINESTRA) : nullptr;
                if (!sinestra)
                    return;

                target->Respawn();
                if (sinestra->IsAIEnabled())
                    sinestra->AI()->DoZoneInCombat(target);
                if (target->IsAIEnabled())
                    target->AI()->DoAction(ACTION_SET_AS_RESPAWNED);
                break;
            }
            case NPC_TWILIGHT_DRAKE:
            {
                // A drake absorbs three stacks of the essence and is empowered by it
                Creature* caster = GetCaster()->ToCreature();
                if (!caster)
                    return;

                if (Aura* essence = caster->GetAura(SPELL_TWILIGHT_ESSENCE_SIZE, caster->GetGUID()))
                {
                    uint8 stacks = essence->GetStackAmount();
                    if (stacks <= 3)
                    {
                        caster->DisappearAndDie();
                        return;
                    }

                    essence->SetStackAmount(stacks - 3);
                }

                target->AddAura(SPELL_ABSORB_ESSENCE, target);
                break;
            }
            default:
                break;
        }
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_sinestra_twilight_essence::FilterCreatures, EFFECT_0, TARGET_UNIT_SRC_AREA_ENTRY);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_sinestra_twilight_essence::FilterPlayers, EFFECT_1, TARGET_UNIT_SRC_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_sinestra_twilight_essence::HandleHit, EFFECT_0, SPELL_EFFECT_APPLY_AURA);
    }
};

// 87323 - Pyrrhic Focus: Calen burns 1% of his health every second
class spell_sinestra_phyrric_focus : public AuraScript
{
    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        PreventDefaultAction();

        Unit* caster = GetCaster();
        if (!caster)
            return;

        if (caster->GetHealthPct() <= 1.0f)
        {
            if (Creature* calen = caster->ToCreature())
                if (calen->IsAIEnabled())
                    calen->AI()->Talk(SAY_CALEN_DEFEATED);

            caster->KillSelf();
            return;
        }

        Unit::DealDamage(caster, caster, uint32(caster->CountPctFromMaxHealth(1)));
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_sinestra_phyrric_focus::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    }
};

void AddSC_boss_sinestra()
{
    RegisterBastionOfTwilightCreatureAI(boss_sinestra);
    RegisterBastionOfTwilightCreatureAI(npc_sinestra_twilight_whelp);
    RegisterBastionOfTwilightCreatureAI(npc_sinestra_add);
    RegisterSpellScript(spell_sinestra_wreck);
    RegisterSpellScript(spell_sinestra_wrack_jump);
    RegisterSpellScript(spell_sinestra_twilight_slicer);
    RegisterSpellScript(spell_sinestra_twilight_essence);
    RegisterSpellScript(spell_sinestra_phyrric_focus);
}
