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
 * Trial of the King: Xin's image announces the trial, then the three clan leaders Ming the Cunning,
 * Kuai the Brute (with his pet Mu'Shiba) and Haiyan the Unstoppable fight the group one after the
 * other. A beaten leader does not die: he yields, walks back to his clan and the next one comes in.
 * The instance script drives the order, the crowd and the wipe reset.
 */

#include "ScriptMgr.h"
#include "mogu_shan_palace.h"
#include "Containers.h"
#include "InstanceScript.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "TemporarySummon.h"

enum TrialSpells
{
    // Ming the Cunning
    SPELL_LIGHTNING_BOLT            = 123654,
    SPELL_WHIRLING_DERVISH          = 119981,
    SPELL_MAGNETIC_FIELD            = 120100,

    // Whirling Dervish
    SPELL_WHIRLING_DERVISH_AURA     = 119982,
    SPELL_DERVISH_THROW             = 120087,

    // Kuai the Brute
    SPELL_SHOCKWAVE                 = 119922,

    // Mu'Shiba
    SPELL_RAVAGE                    = 119948,

    // Haiyan the Unstoppable
    SPELL_TRAUMATIC_BLOW            = 123655,
    SPELL_CONFLAGRATE               = 120160,
    SPELL_CONFLAGRATE_DOT           = 120201,
    SPELL_METEOR                    = 120195,

    // Xin's image
    SPELL_MOGU_JUMP                 = 120444,

    // Crowd
    SPELL_CROWD_THROW               = 120035,
    SPELL_REPLACE_STAND_APPLAUD     = 120867,
    SPELL_REPLACE_STAND_CRY         = 121569
};

enum TrialEvents
{
    // Ming
    EVENT_LIGHTNING_BOLT            = 1,
    EVENT_WHIRLING_DERVISH,
    EVENT_MAGNETIC_FIELD,

    // Kuai
    EVENT_SHOCKWAVE,

    // Mu'Shiba
    EVENT_RAVAGE,

    // Haiyan
    EVENT_TRAUMATIC_BLOW,
    EVENT_CONFLAGRATE,
    EVENT_CONFLAGRATE_DOT,
    EVENT_METEOR,

    // Xin's image
    EVENT_XIN_INTRO_1,
    EVENT_XIN_INTRO_2,
    EVENT_XIN_JUMP,
    EVENT_XIN_DISAPPEAR,

    // Whirling Dervish
    EVENT_DERVISH_THROW
};

enum TrialTexts
{
    // Ming the Cunning
    SAY_MING_INTRO                  = 0,
    SAY_MING_AGGRO                  = 1,
    SAY_MING_DEFEATED               = 2,
    SAY_MING_KILL                   = 3,
    SAY_MING_OUTRO_1                = 4,
    SAY_MING_OUTRO_2                = 5,

    // Kuai the Brute and Haiyan the Unstoppable share the layout
    SAY_CHAMPION_AGGRO              = 0,
    SAY_CHAMPION_DEFEATED           = 1,
    SAY_CHAMPION_KILL               = 2,
    SAY_CHAMPION_OUTRO_1            = 3,
    SAY_CHAMPION_OUTRO_2            = 4,

    // Xin's image
    SAY_XIN_INTRO_1                 = 0,
    SAY_XIN_INTRO_2                 = 1
};

enum TrialMisc
{
    POINT_ARENA                     = 1,
    POINT_CROWD_FORWARD             = 2,

    ACTION_PET_ATTACK               = 100,
    ACTION_PET_STOP                 = 101,

    AREA_CRIMSON_ASSEMBLY_HALL      = 6471
};

Position const MingArenaPos     = { -4237.658f, -2613.860f, 16.48f, 0.0f };
Position const KuaiArenaPos     = { -4215.359f, -2601.283f, 16.48f, 0.0f };
Position const HaiyanArenaPos   = { -4215.772f, -2627.216f, 16.48f, 0.0f };
Position const XinIntroPos1     = { -4220.277f, -2600.117f, 16.47f, 0.0f };
Position const XinIntroPos2     = { -4229.333f, -2624.051f, 16.47f, 0.0f };
Position const XinJumpPos       = { -4296.391f, -2613.577f, 22.325f, 0.0f };

struct TrialChampionTexts
{
    int8 Intro;
    uint8 Aggro;
    uint8 Defeated;
    uint8 Kill;
    uint8 Outro1;
    uint8 Outro2;
};

// Shared behaviour of the three clan leaders
struct mogushan_trial_championAI : public ScriptedAI
{
    mogushan_trial_championAI(Creature* creature, uint8 stage, Position const& arenaPos, TrialChampionTexts const& texts) : ScriptedAI(creature),
        _instance(creature->GetInstanceScript()), _stage(stage), _arenaPos(arenaPos), _texts(texts), _active(false), _retired(false), _retirePending(false) { }

    void Reset() override
    {
        events.Reset();
        _retirePending = false;
        me->SetReactState(REACT_PASSIVE);
        me->SetImmuneToPC(true);

        // An active leader that evades means the group wiped or left the arena
        if (_active)
        {
            _active = false;
            _instance->SetData(DATA_TRIAL_WIPE, 0);
        }
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        Talk(_texts.Aggro);
        ScheduleCombatEvents();
    }

    void KilledUnit(Unit* victim) override
    {
        if (victim->GetTypeId() == TYPEID_PLAYER)
            Talk(_texts.Kill);
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        if (_retired || _retirePending)
        {
            damage = 0;
            return;
        }

        // The leaders yield instead of dying
        if (damage >= me->GetHealth())
        {
            damage = me->GetHealth() - 1;
            _retirePending = true;
        }
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type == POINT_MOTION_TYPE && id == POINT_ARENA && _active && !me->IsEngaged())
            DoZoneInCombat();
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_TRIAL_INTRO:
                if (_texts.Intro >= 0)
                    Talk(uint8(_texts.Intro));
                break;
            case ACTION_TRIAL_ATTACK:
                if (_retired || _active)
                    break;
                _active = true;
                me->SetImmuneToPC(false);
                me->SetReactState(REACT_AGGRESSIVE);
                me->GetMotionMaster()->MovePoint(POINT_ARENA, _arenaPos);
                OnSentIntoArena();
                break;
            case ACTION_TRIAL_RESET:
                _active = false;
                _retired = false;
                _retirePending = false;
                events.Reset();
                me->SetFullHealth();
                if (me->IsEngaged())
                    EnterEvadeMode(EvadeReason::Other);
                else
                {
                    me->SetReactState(REACT_PASSIVE);
                    me->SetImmuneToPC(true);
                    me->GetMotionMaster()->MoveTargetedHome();
                }
                OnTrialReset();
                break;
            case ACTION_TRIAL_OUTRO_1:
                Talk(_texts.Outro1);
                break;
            case ACTION_TRIAL_OUTRO_2:
                Talk(_texts.Outro2);
                break;
            default:
                break;
        }
    }

    void UpdateAI(uint32 diff) override
    {
        if (_retirePending)
        {
            Retire();
            return;
        }

        if (!UpdateVictim())
            return;

        events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = events.ExecuteEvent())
        {
            ExecuteEvent(eventId);
            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

protected:
    virtual void ScheduleCombatEvents() = 0;
    virtual void ExecuteEvent(uint32 eventId) = 0;
    virtual void OnSentIntoArena() { }
    virtual void OnRetire() { }
    virtual void OnTrialReset() { }

    InstanceScript* _instance;
    EventMap events;

private:
    void Retire()
    {
        _retirePending = false;
        _retired = true;
        _active = false;
        events.Reset();
        me->InterruptNonMeleeSpells(false);
        me->SetReactState(REACT_PASSIVE);
        me->SetImmuneToPC(true);
        Talk(_texts.Defeated);
        OnRetire();
        _instance->SetData(DATA_TRIAL_CHAMPION_DEFEATED, _stage);
        EnterEvadeMode(EvadeReason::Other);
    }

    uint8 _stage;
    Position const _arenaPos;
    TrialChampionTexts const _texts;
    bool _active;
    bool _retired;
    bool _retirePending;
};

// 61444 - Ming the Cunning
struct boss_ming_the_cunning : public mogushan_trial_championAI
{
    boss_ming_the_cunning(Creature* creature) : mogushan_trial_championAI(creature, TRIAL_STAGE_MING, MingArenaPos,
        { SAY_MING_INTRO, SAY_MING_AGGRO, SAY_MING_DEFEATED, SAY_MING_KILL, SAY_MING_OUTRO_1, SAY_MING_OUTRO_2 }) { }

    void JustSummoned(Creature* summon) override
    {
        if (summon->GetEntry() == NPC_WHIRLING_DERVISH)
            summon->SetFaction(me->GetFaction());
    }

protected:
    void ScheduleCombatEvents() override
    {
        events.ScheduleEvent(EVENT_LIGHTNING_BOLT, 3s);
        events.ScheduleEvent(EVENT_WHIRLING_DERVISH, 10s);
        events.ScheduleEvent(EVENT_MAGNETIC_FIELD, 30s);
    }

    void ExecuteEvent(uint32 eventId) override
    {
        switch (eventId)
        {
            case EVENT_LIGHTNING_BOLT:
                if (!me->HasAura(SPELL_MAGNETIC_FIELD))
                    DoCastVictim(SPELL_LIGHTNING_BOLT);
                events.ScheduleEvent(EVENT_LIGHTNING_BOLT, 6s);
                break;
            case EVENT_WHIRLING_DERVISH:
                if (!me->HasAura(SPELL_MAGNETIC_FIELD))
                    DoCastSelf(SPELL_WHIRLING_DERVISH);
                events.ScheduleEvent(EVENT_WHIRLING_DERVISH, 10s);
                break;
            case EVENT_MAGNETIC_FIELD:
                DoCastSelf(SPELL_MAGNETIC_FIELD);
                events.ScheduleEvent(EVENT_MAGNETIC_FIELD, 30s);
                break;
            default:
                break;
        }
    }
};

// 61626 - Whirling Dervish
struct npc_mogushan_whirling_dervish : public ScriptedAI
{
    npc_mogushan_whirling_dervish(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        me->SetReactState(REACT_PASSIVE);
        DoCastSelf(SPELL_WHIRLING_DERVISH_AURA, true);
        me->DespawnOrUnsummon(10s);
        _events.ScheduleEvent(EVENT_DERVISH_THROW, 2s);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            if (eventId != EVENT_DERVISH_THROW)
                continue;

            // The dervish hurls whoever gets caught in it
            std::vector<Player*> targets;
            me->GetMap()->DoOnPlayers([&](Player* player)
            {
                if (player->IsAlive() && !player->IsGameMaster() && me->IsWithinDist2d(player, 5.0f))
                    targets.push_back(player);
            });

            if (!targets.empty())
            {
                Player* target = Trinity::Containers::SelectRandomContainerElement(targets);
                DoCast(target, SPELL_DERVISH_THROW, true);
                DoCast(target, SPELL_CROWD_THROW, true);
            }

            _events.ScheduleEvent(EVENT_DERVISH_THROW, 3s);
        }
    }

private:
    EventMap _events;
};

// 61442 - Kuai the Brute
struct boss_kuai_the_brute : public mogushan_trial_championAI
{
    boss_kuai_the_brute(Creature* creature) : mogushan_trial_championAI(creature, TRIAL_STAGE_KUAI, KuaiArenaPos,
        { -1, SAY_CHAMPION_AGGRO, SAY_CHAMPION_DEFEATED, SAY_CHAMPION_KILL, SAY_CHAMPION_OUTRO_1, SAY_CHAMPION_OUTRO_2 }) { }

    void JustAppeared() override
    {
        mogushan_trial_championAI::JustAppeared();
        SummonMuShiba();
    }

    void JustEngagedWith(Unit* who) override
    {
        mogushan_trial_championAI::JustEngagedWith(who);
        PetAction(ACTION_PET_ATTACK);
    }

protected:
    void ScheduleCombatEvents() override
    {
        events.ScheduleEvent(EVENT_SHOCKWAVE, 3s);
    }

    void ExecuteEvent(uint32 eventId) override
    {
        if (eventId != EVENT_SHOCKWAVE)
            return;

        DoCastVictim(SPELL_SHOCKWAVE);
        events.ScheduleEvent(EVENT_SHOCKWAVE, 15s);
    }

    void OnRetire() override
    {
        PetAction(ACTION_PET_STOP);
    }

    void OnTrialReset() override
    {
        SummonMuShiba();
        PetAction(ACTION_PET_STOP);
    }

private:
    void SummonMuShiba()
    {
        if (Creature* pet = ObjectAccessor::GetCreature(*me, _petGUID))
        {
            if (pet->IsAlive())
                return;
            pet->DespawnOrUnsummon();
        }

        Position pos = me->GetPosition();
        pos.RelocateOffset({ 3.0f * std::cos(float(M_PI) / 4.0f), 3.0f * std::sin(float(M_PI) / 4.0f), 0.0f, 0.0f });
        if (TempSummon* pet = me->SummonCreature(NPC_MU_SHIBA, pos))
            _petGUID = pet->GetGUID();
    }

    void PetAction(int32 action)
    {
        if (Creature* pet = ObjectAccessor::GetCreature(*me, _petGUID))
            if (pet->IsAlive() && pet->IsAIEnabled())
                pet->AI()->DoAction(action);
    }

    ObjectGuid _petGUID;
};

// 61453 - Mu'Shiba
struct npc_mu_shiba : public ScriptedAI
{
    npc_mu_shiba(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        _events.Reset();
        me->SetReactState(REACT_PASSIVE);
        me->SetImmuneToPC(true);
    }

    void IsSummonedBy(WorldObject* summoner) override
    {
        if (Creature* kuai = summoner->ToCreature())
            me->SetFaction(kuai->GetFaction());
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_RAVAGE, 2s);
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_PET_ATTACK:
                me->SetImmuneToPC(false);
                me->SetReactState(REACT_AGGRESSIVE);
                DoZoneInCombat();
                break;
            case ACTION_PET_STOP:
                if (me->IsEngaged())
                    EnterEvadeMode(EvadeReason::Other);
                else
                    Reset();
                if (Unit* kuai = me->ToTempSummon() ? me->ToTempSummon()->GetSummonerUnit() : nullptr)
                    me->GetMotionMaster()->MoveFollow(kuai, 2.0f, ChaseAngle(float(M_PI) / 4.0f));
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
            if (eventId != EVENT_RAVAGE)
                continue;

            DoCastVictim(SPELL_RAVAGE);
            // Mu'Shiba jumps on another victim after each Ravage
            if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true))
                AttackStart(target);
            _events.ScheduleEvent(EVENT_RAVAGE, 25s);
        }
    }

private:
    EventMap _events;
};

// 61445 - Haiyan the Unstoppable
struct boss_haiyan_the_unstoppable : public mogushan_trial_championAI
{
    boss_haiyan_the_unstoppable(Creature* creature) : mogushan_trial_championAI(creature, TRIAL_STAGE_HAIYAN, HaiyanArenaPos,
        { -1, SAY_CHAMPION_AGGRO, SAY_CHAMPION_DEFEATED, SAY_CHAMPION_KILL, SAY_CHAMPION_OUTRO_1, SAY_CHAMPION_OUTRO_2 }) { }

protected:
    void ScheduleCombatEvents() override
    {
        events.ScheduleEvent(EVENT_TRAUMATIC_BLOW, 3s);
        events.ScheduleEvent(EVENT_CONFLAGRATE, 10s);
        events.ScheduleEvent(EVENT_METEOR, 30s);
    }

    void ExecuteEvent(uint32 eventId) override
    {
        switch (eventId)
        {
            case EVENT_TRAUMATIC_BLOW:
                DoCastVictim(SPELL_TRAUMATIC_BLOW);
                events.ScheduleEvent(EVENT_TRAUMATIC_BLOW, 6s);
                break;
            case EVENT_CONFLAGRATE:
                DoCastVictim(SPELL_CONFLAGRATE);
                events.ScheduleEvent(EVENT_CONFLAGRATE_DOT, 2s);
                events.ScheduleEvent(EVENT_CONFLAGRATE, 10s);
                break;
            case EVENT_CONFLAGRATE_DOT:
                DoCastVictim(SPELL_CONFLAGRATE_DOT);
                break;
            case EVENT_METEOR:
                if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true))
                    DoCast(target, SPELL_METEOR);
                events.ScheduleEvent(EVENT_METEOR, 30s);
                break;
            default:
                break;
        }
    }
};

// 61884 - Xin the Weaponmaster (the image that opens the trial)
struct npc_xin_the_weaponmaster_trigger : public ScriptedAI
{
    npc_xin_the_weaponmaster_trigger(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript()), _started(false) { }

    void Reset() override
    {
        me->SetReactState(REACT_PASSIVE);
    }

    void MoveInLineOfSight(Unit* who) override
    {
        if (_started || !me->IsVisible())
            return;

        Player* player = who->ToPlayer();
        if (!player || player->IsGameMaster() || player->GetAreaId() != AREA_CRIMSON_ASSEMBLY_HALL)
            return;

        EncounterState state = _instance->GetBossState(BOSS_TRIAL_OF_THE_KING);
        if (state == DONE || state == IN_PROGRESS)
            return;

        _started = true;
        _instance->SetData(DATA_TRIAL_START, 0);
        _events.ScheduleEvent(EVENT_XIN_INTRO_1, 3s);
    }

    void DoAction(int32 action) override
    {
        if (action != ACTION_XIN_TRIGGER_RESET)
            return;

        _events.Reset();
        _started = false;
        me->SetVisible(true);
        me->NearTeleportTo(me->GetHomePosition());
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_XIN_INTRO_1:
                    Talk(SAY_XIN_INTRO_1);
                    me->GetMotionMaster()->MovePoint(0, XinIntroPos1);
                    _events.ScheduleEvent(EVENT_XIN_INTRO_2, 4s);
                    break;
                case EVENT_XIN_INTRO_2:
                    me->GetMotionMaster()->MovePoint(0, XinIntroPos2);
                    _events.ScheduleEvent(EVENT_XIN_JUMP, 7s);
                    break;
                case EVENT_XIN_JUMP:
                    Talk(SAY_XIN_INTRO_2);
                    me->GetMotionMaster()->MoveJump(XinJumpPos, 30.0f, 20.0f);
                    _events.ScheduleEvent(EVENT_XIN_DISAPPEAR, 5s);
                    break;
                case EVENT_XIN_DISAPPEAR:
                    DoCastSelf(SPELL_MOGU_JUMP);
                    me->SetVisible(false);
                    _instance->SetData(DATA_TRIAL_NEXT_CHAMPION, 0);
                    break;
                default:
                    break;
            }
        }
    }

private:
    InstanceScript* _instance;
    EventMap _events;
    bool _started;
};

// 61447 - Gurthan Scrapper, 61449 - Harthak Adept, 61450 - Kargesh Grunt
// The clans watching the trial: they cheer their leader and cry when he yields.
struct npc_mogushan_trial_crowd : public ScriptedAI
{
    npc_mogushan_trial_crowd(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript()), _throwCooldown(0) { }

    void Reset() override
    {
        me->SetReactState(REACT_PASSIVE);
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_CROWD_ENCOURAGE:
            {
                me->RemoveAurasDueToSpell(SPELL_REPLACE_STAND_CRY);
                Position pos = me->GetPosition();
                me->MovePosition(pos, 5.0f, 0.0f);
                me->GetMotionMaster()->MovePoint(POINT_CROWD_FORWARD, pos);
                DoCastSelf(SPELL_REPLACE_STAND_APPLAUD, true);
                break;
            }
            case ACTION_CROWD_RETIRE:
                me->RemoveAurasDueToSpell(SPELL_REPLACE_STAND_APPLAUD);
                DoCastSelf(SPELL_REPLACE_STAND_CRY, true);
                me->GetMotionMaster()->MoveTargetedHome();
                break;
            case ACTION_CROWD_RESET:
                me->RemoveAurasDueToSpell(SPELL_REPLACE_STAND_APPLAUD);
                me->RemoveAurasDueToSpell(SPELL_REPLACE_STAND_CRY);
                me->GetMotionMaster()->MoveTargetedHome();
                break;
            default:
                break;
        }
    }

    void MoveInLineOfSight(Unit* who) override
    {
        // Players who walk into the crowd during the trial are shoved back into the arena
        if (_throwCooldown || _instance->GetBossState(BOSS_TRIAL_OF_THE_KING) != IN_PROGRESS)
            return;

        Player* player = who->ToPlayer();
        if (!player || player->IsGameMaster() || player->GetAreaId() != AREA_CRIMSON_ASSEMBLY_HALL)
            return;

        if (me->GetDistance2d(player) < 2.0f && me->isInFront(player))
        {
            DoCast(player, SPELL_CROWD_THROW, true);
            _throwCooldown = 3000;
        }
    }

    void UpdateAI(uint32 diff) override
    {
        if (_throwCooldown)
            _throwCooldown = _throwCooldown > diff ? _throwCooldown - diff : 0;
    }

private:
    InstanceScript* _instance;
    uint32 _throwCooldown;
};

void AddSC_boss_trial_of_the_king()
{
    RegisterMogushanPalaceCreatureAI(boss_ming_the_cunning);
    RegisterMogushanPalaceCreatureAI(npc_mogushan_whirling_dervish);
    RegisterMogushanPalaceCreatureAI(boss_kuai_the_brute);
    RegisterMogushanPalaceCreatureAI(npc_mu_shiba);
    RegisterMogushanPalaceCreatureAI(boss_haiyan_the_unstoppable);
    RegisterMogushanPalaceCreatureAI(npc_xin_the_weaponmaster_trigger);
    RegisterMogushanPalaceCreatureAI(npc_mogushan_trial_crowd);
}
