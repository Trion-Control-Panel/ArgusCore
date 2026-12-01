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
#include "CellImpl.h"
#include "Containers.h"
#include "DB2Stores.h"
#include "firelands.h"
#include "GameObject.h"
#include "GridNotifiersImpl.h"
#include "InstanceScript.h"
#include "MotionMaster.h"
#include "MoveSplineInit.h"
#include "ObjectAccessor.h"
#include "PassiveAI.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "SpellAuras.h"
#include "SpellInfo.h"
#include "SpellScript.h"
#include "TemporarySummon.h"

enum Texts
{
    // Egg Pile
    EMOTE_CRACKING_EGGS         = 0,    // The Molten Eggs begin to crack and splinter!
};

enum Spells
{
    // Harbinger of Flame
    SPELL_FIRE_IT_UP                            = 100093,
    SPELL_FIEROBLAST_TRASH                      = 100094,
    SPELL_FIEROCLAST_BARRAGE                    = 100095,
    SPELL_FIRE_CHANNELING                       = 100109,

    // Blazing Monstrosity
    SPELL_RIDE_MONSTROSITY                      = 93970,
    SPELL_SHARE_HEALTH_LEFT                     = 101502,
    SPELL_SHARE_HEALTH_RIGHT                    = 101503,
    SPELL_SLEEP_ULTRA_HIGH_PRIORITY             = 99480,
    SPELL_GENERIC_DUMMY_CAST                    = 100088,
    SPELL_LEFT_SIDE_SMACK_L                     = 100076,
    SPELL_RIGHT_SIDE_SMACK_L                    = 100078,
    SPELL_HEAD_BONK_L                           = 100080,
    SPELL_TICKLE_L                              = 100082,
    SPELL_KNOCKBACK_RIGHT                       = 100084,
    SPELL_KNOCKBACK_LEFT                        = 100085,
    SPELL_KNOCKBACK_FORWARD                     = 100086,
    SPELL_KNOCKBACK_BACK                        = 100087,
    SPELL_HEAD_BONK_R                           = 100089,
    SPELL_LEFT_SIDE_SMACK_R                     = 100090,
    SPELL_RIGHT_SIDE_SMACK_R                    = 100091,
    SPELL_TICKLE_R                              = 100092,
    SPELL_MOLTEN_BARRAGE_EFFECT_L               = 100071,
    SPELL_MOLTEN_BARRAGE_LEFT                   = 100072,
    SPELL_MOLTEN_BARRAGE_RIGHT                  = 100073,
    SPELL_MOLTEN_BARRAGE_EFFECT_R               = 100074,
    SPELL_MOLTEN_BARRAGE_VISUAL                 = 100075,
    SPELL_AGGRO_CLOSEST                         = 100462,
    SPELL_INVISIBILITY_AND_STEALTH_DETECTION    = 18950,

    // Egg Pile
    SPELL_SUMMON_SMOULDERING_HATCHLING          = 100096,
    SPELL_MOLTEN_EGG_TRASH_CALL_L               = 100097,
    SPELL_MOLTEN_EGG_TRASH_CALL_R               = 100098,
    SPELL_ALYSRAZOR_COSMETIC_EGG_XPLOSION       = 100099,
};

#define SPELL_SHARE_HEALTH          (me->GetEntry() == NPC_BLAZING_MONSTROSITY_LEFT ? SPELL_SHARE_HEALTH_LEFT : SPELL_SHARE_HEALTH_RIGHT)
#define SPELL_MOLTEN_BARRAGE        (me->GetEntry() == NPC_BLAZING_MONSTROSITY_LEFT ? SPELL_MOLTEN_BARRAGE_LEFT : SPELL_MOLTEN_BARRAGE_RIGHT)
#define SPELL_MOLTEN_BARRAGE_EFFECT (me->GetEntry() == NPC_BLAZING_MONSTROSITY_LEFT ? SPELL_MOLTEN_BARRAGE_EFFECT_L : SPELL_MOLTEN_BARRAGE_EFFECT_R)

enum Events
{
    // Blazing Monstrosity
    EVENT_START_SPITTING                = 1,
    EVENT_CONTINUE_SPITTING             = 2,

    // Harbinger of Flame
    EVENT_FIEROBLAST                    = 1,
    EVENT_FIEROCLAST_BARRAGE            = 2,

    // Egg Pile
    EVENT_SUMMON_SMOULDERING_HATCHLING  = 1,
};

enum MiscData
{
    MODEL_INVISIBLE_STALKER     = 11686,
    ANIM_KIT_BIRD_WAKE          = 1469,
    ANIM_KIT_BIRD_TURN          = 1473,
};

class RespawnEggEvent : public BasicEvent
{
    public:
        explicit RespawnEggEvent(Creature* egg) : _egg(egg) { }

        bool Execute(uint64 /*time*/, uint32 /*diff*/) override
        {
            _egg->RestoreDisplayId();
            return true;
        }

    private:
        Creature* _egg;
};

class MoltenEggCheck
{
    public:
        explicit MoltenEggCheck(Creature* pile) : _eggPile(pile) { }

        bool operator()(Unit* object) const
        {
            if (object->GetEntry() != NPC_MOLTEN_EGG_TRASH)
                return false;

            if (object->GetDisplayId() != object->GetNativeDisplayId())
                return false;

            if (_eggPile->GetDistance2d(object) > 20.0f)
                return false;

            return true;
        }

    private:
        Creature* _eggPile;
};

class TrashRespawnWorker
{
    public:
        void operator()(Creature* creature) const
        {
            switch (creature->GetEntry())
            {
                case NPC_BLAZING_MONSTROSITY_LEFT:
                case NPC_BLAZING_MONSTROSITY_RIGHT:
                case NPC_EGG_PILE:
                case NPC_HARBINGER_OF_FLAME:
                case NPC_MOLTEN_EGG_TRASH:
                    if (!creature->IsAlive())
                        creature->Respawn(true);
                    break;
                case NPC_SMOULDERING_HATCHLING:
                    creature->DespawnOrUnsummon();
                    break;
            }
        }
};

static void AlysrazorTrashEvaded(Creature* creature)
{
    TrashRespawnWorker check;
    Trinity::CreatureWorker<TrashRespawnWorker> worker(creature, check);
    Cell::VisitGridObjects(creature, worker, SIZE_OF_GRIDS);
}

class npc_harbinger_of_flame : public CreatureScript
{
    public:
        npc_harbinger_of_flame() : CreatureScript("npc_harbinger_of_flame") { }

        struct npc_harbinger_of_flameAI : public ScriptedAI
        {
            npc_harbinger_of_flameAI(Creature* creature) : ScriptedAI(creature)
            {
            }

            void JustEngagedWith(Unit* /*target*/) override
            {
                for (ObjectGuid const& birdGuid : me->GetChannelObjects())
                    if (Creature* bird = ObjectAccessor::GetCreature(*me, birdGuid))
                        DoZoneInCombat(bird);

                me->InterruptSpell(CURRENT_CHANNELED_SPELL);
                _events.Reset();
                _events.ScheduleEvent(EVENT_FIEROBLAST, 1ms);
                _events.ScheduleEvent(EVENT_FIEROCLAST_BARRAGE, 6s);
            }

            void JustReachedHome() override
            {
                AlysrazorTrashEvaded(me);
            }

            void MoveInLineOfSight(Unit* unit) override
            {
                if (me->IsInCombat())
                    return;

                if (!unit->IsCharmedOwnedByPlayerOrPlayer())
                    return;

                ScriptedAI::MoveInLineOfSight(unit);
            }

            void UpdateAI(uint32 diff) override
            {
                if (!me->IsInCombat())
                    if (!me->GetCurrentSpell(CURRENT_CHANNELED_SPELL))
                        if (Creature* fireBird = me->FindNearestCreature((me->GetHomePosition().GetPositionY() > -275.0f ? NPC_BLAZING_MONSTROSITY_LEFT : NPC_BLAZING_MONSTROSITY_RIGHT), 100.0f))
                            DoCast(fireBird, SPELL_FIRE_CHANNELING);

                if (!UpdateVictim())
                    return;

                _events.Update(diff);

                if (me->HasUnitState(UNIT_STATE_CASTING))
                    return;

                while (uint32 eventId = _events.ExecuteEvent())
                {
                    switch (eventId)
                    {
                        case EVENT_FIEROBLAST:
                            if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 0.0f, false, true, -SPELL_RIDE_MONSTROSITY))
                                DoCast(target, SPELL_FIEROBLAST_TRASH);
                            _events.RescheduleEvent(EVENT_FIEROBLAST, 500ms);  // cast time is longer, but thanks to UNIT_STATE_CASTING check it won't trigger more often (need this because this creature gets a stacking haste aura)
                            break;
                        case EVENT_FIEROCLAST_BARRAGE:
                            DoCastAOE(SPELL_FIEROCLAST_BARRAGE);
                            _events.ScheduleEvent(EVENT_FIEROCLAST_BARRAGE, 9s, 12s);
                            break;
                    }
                }
            }

        private:
            EventMap _events;
        };

        CreatureAI* GetAI(Creature* creature) const override
        {
            return GetFirelandsAI<npc_harbinger_of_flameAI>(creature);
        }
};

class npc_blazing_monstrosity : public CreatureScript
{
    public:
        npc_blazing_monstrosity() : CreatureScript("npc_blazing_monstrosity") { }

        struct npc_blazing_monstrosityAI : public PassiveAI
        {
            npc_blazing_monstrosityAI(Creature* creature) : PassiveAI(creature), _summons(creature)
            {
            }

            void EnterEvadeMode(EvadeReason why) override
            {
                _summons.DespawnAll();
                _events.Reset();
                PassiveAI::EnterEvadeMode(why);
            }

            void JustDied(Unit* /*killer*/) override
            {
                _summons.DespawnAll();
                _events.Reset();
            }

            void JustReachedHome() override
            {
                AlysrazorTrashEvaded(me);
            }

            void JustEngagedWith(Unit* /*target*/) override
            {
                DoZoneInCombat();
                me->RemoveAurasDueToSpell(SPELL_SLEEP_ULTRA_HIGH_PRIORITY);
                me->PlayOneShotAnimKitId(ANIM_KIT_BIRD_WAKE);
                _events.Reset();
                _events.ScheduleEvent(EVENT_START_SPITTING, 6s);
                _events.ScheduleEvent(EVENT_CONTINUE_SPITTING, 9s);
            }

            void PassengerBoarded(Unit* passenger, int8 /*seat*/, bool apply) override
            {
                if (!apply)
                    return;

                // Our passenger is another vehicle (boardable by players)
                DoCast(passenger, SPELL_SHARE_HEALTH, true);
                passenger->SetFaction(35);
                passenger->SetUninteractible(false);

                // Hack to relocate vehicle on vehicle so exiting players are not moved under map
                Movement::MoveSplineInit init(passenger);
                init.DisableTransportPathTransformations();
                init.MoveTo(0.6654003f, 0.0f, 1.9815f);
                init.SetFacing(0.0f);
                init.Launch();
            }

            void JustSummoned(Creature* summon) override
            {
                _summons.Summon(summon);
            }

            void SummonedCreatureDespawn(Creature* summon) override
            {
                _summons.Despawn(summon);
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
                        case EVENT_START_SPITTING:
                            if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 0.0f, false, true, -SPELL_RIDE_MONSTROSITY))
                                DoCast(target, SPELL_MOLTEN_BARRAGE);
                            break;
                        case EVENT_CONTINUE_SPITTING:
                            DoCastAOE(SPELL_MOLTEN_BARRAGE_EFFECT);
                            if (Creature* egg = me->FindNearestCreature(NPC_EGG_PILE, 100.0f))
                                egg->AI()->DoAction(me->GetEntry());
                            break;
                    }
                }
            }

        private:
            SummonList _summons;
            EventMap _events;
        };

        CreatureAI* GetAI(Creature* creature) const override
        {
            return GetFirelandsAI<npc_blazing_monstrosityAI>(creature);
        }
};

class npc_molten_barrage : public CreatureScript
{
    public:
        npc_molten_barrage() : CreatureScript("npc_molten_barrage") { }

        struct npc_molten_barrageAI : public NullCreatureAI
        {
            npc_molten_barrageAI(Creature* creature) : NullCreatureAI(creature)
            {
            }

            void AttackStart(Unit* target) override
            {
                if (target)
                    me->GetMotionMaster()->MoveFollow(target, 0.0f, 0.0f, {}, MOTION_SLOT_DEFAULT);
            }

            void IsSummonedBy(WorldObject* /*summoner*/) override
            {
                DoCastAOE(SPELL_AGGRO_CLOSEST, true);
                DoCast(me, SPELL_MOLTEN_BARRAGE_VISUAL);
                DoCast(me, SPELL_INVISIBILITY_AND_STEALTH_DETECTION, true);
            }

            void MovementInform(uint32 movementType, uint32 /*pointId*/) override
            {
                if (movementType != EFFECT_MOTION_TYPE)
                    return;

                DoCastAOE(SPELL_AGGRO_CLOSEST);
                me->ClearUnitState(UNIT_STATE_CANNOT_TURN);
            }
        };

        CreatureAI* GetAI(Creature* creature) const override
        {
            return GetFirelandsAI<npc_molten_barrageAI>(creature);
        }
};

class npc_egg_pile : public CreatureScript
{
    public:
        npc_egg_pile() : CreatureScript("npc_egg_pile") { }

        struct npc_egg_pileAI : public CreatureAI
        {
            npc_egg_pileAI(Creature* creature) : CreatureAI(creature)
            {
            }

            void AttackStart(Unit* /*target*/) override { }

            void Reset() override
            {
                me->SetReactState(REACT_PASSIVE);
                _events.Reset();
                _callHatchlingSpell = 0;
            }

            void JustDied(Unit* /*killer*/) override
            {
                _events.Reset();
                std::list<Creature*> eggs;
                GetCreatureListWithEntryInGrid(eggs, me, NPC_MOLTEN_EGG_TRASH, 20.0f);
                for (std::list<Creature*>::const_iterator itr = eggs.begin(); itr != eggs.end(); ++itr)
                    (*itr)->CastSpell(*itr, SPELL_ALYSRAZOR_COSMETIC_EGG_XPLOSION, TRIGGERED_FULL_MASK);

                DoCast(me, SPELL_ALYSRAZOR_COSMETIC_EGG_XPLOSION, true);
            }

            void JustReachedHome() override
            {
                AlysrazorTrashEvaded(me);
            }

            void DoAction(int32 action) override
            {
                if (action != NPC_BLAZING_MONSTROSITY_LEFT &&
                    action != NPC_BLAZING_MONSTROSITY_RIGHT)
                    return;

                if (action == NPC_BLAZING_MONSTROSITY_LEFT)
                    Talk(EMOTE_CRACKING_EGGS);

                _callHatchlingSpell = (action == NPC_BLAZING_MONSTROSITY_LEFT) ? SPELL_MOLTEN_EGG_TRASH_CALL_L : SPELL_MOLTEN_EGG_TRASH_CALL_R;
                DoZoneInCombat();
                _events.Reset();
                _events.ScheduleEvent(EVENT_SUMMON_SMOULDERING_HATCHLING, 1ms);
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
                        case EVENT_SUMMON_SMOULDERING_HATCHLING:
                        {
                            std::list<Creature*> eggs;
                            MoltenEggCheck check(me);
                            Trinity::CreatureListSearcher<MoltenEggCheck> searcher(me, eggs, check);
                            Cell::VisitGridObjects(me, searcher, 20.0f);
                            if (!eggs.empty())
                            {
                                Creature* egg = Trinity::Containers::SelectRandomContainerElement(eggs);
                                egg->CastSpell(egg, SPELL_SUMMON_SMOULDERING_HATCHLING, TRIGGERED_FULL_MASK);
                                egg->SetDisplayId(MODEL_INVISIBLE_STALKER);
                                egg->m_Events.AddEventAtOffset(new RespawnEggEvent(egg), 5s);
                            }

                            if (_callHatchlingSpell)
                                DoCastAOE(_callHatchlingSpell, true);
                            _events.ScheduleEvent(EVENT_SUMMON_SMOULDERING_HATCHLING, 6s, 10s);
                            break;
                        }
                        default:
                            break;
                    }
                }
            }

        private:
            EventMap _events;
            uint32 _callHatchlingSpell = 0;
        };

        CreatureAI* GetAI(Creature* creature) const override
        {
            return GetFirelandsAI<npc_egg_pileAI>(creature);
        }
};

class spell_alysrazor_cosmetic_egg_xplosion : public SpellScriptLoader
{
    public:
        spell_alysrazor_cosmetic_egg_xplosion() : SpellScriptLoader("spell_alysrazor_cosmetic_egg_xplosion") { }

        class spell_alysrazor_cosmetic_egg_xplosion_SpellScript : public SpellScript
        {
            bool Validate(SpellInfo const* /*spellInfo*/) override
            {
                if (!sCreatureDisplayInfoStore.LookupEntry(MODEL_INVISIBLE_STALKER))
                    return false;
                return true;
            }

            void HandleExplosion(SpellEffIndex effIndex)
            {
                PreventHitDefaultEffect(effIndex);
                GetHitUnit()->SetDisplayId(MODEL_INVISIBLE_STALKER);
                if (Creature* creature = GetHitCreature())
                    creature->DespawnOrUnsummon(4s);
            }

            void Register() override
            {
                OnEffectHitTarget += SpellEffectFn(spell_alysrazor_cosmetic_egg_xplosion_SpellScript::HandleExplosion, EFFECT_0, SPELL_EFFECT_DUMMY);
            }
        };

        SpellScript* GetSpellScript() const override
        {
            return new spell_alysrazor_cosmetic_egg_xplosion_SpellScript();
        }
};

class spell_alysrazor_turn_monstrosity : public SpellScriptLoader
{
    public:
        spell_alysrazor_turn_monstrosity() : SpellScriptLoader("spell_alysrazor_turn_monstrosity") { }

        class spell_alysrazor_turn_monstrosity_SpellScript : public SpellScript
        {
            bool Validate(SpellInfo const* /*spellInfo*/) override
            {
                return ValidateSpellInfo(
                {
                    SPELL_GENERIC_DUMMY_CAST,
                    SPELL_KNOCKBACK_RIGHT,
                    SPELL_KNOCKBACK_LEFT,
                    SPELL_KNOCKBACK_FORWARD,
                    SPELL_KNOCKBACK_BACK
                });
            }

            void KnockBarrage(SpellEffIndex effIndex)
            {
                PreventHitDefaultEffect(effIndex);
                GetHitUnit()->GetMotionMaster()->MoveIdle();
                if (TempSummon* summ = GetHitUnit()->ToTempSummon())
                    if (WorldObject* summoner = summ->GetSummoner())
                        GetHitUnit()->CastSpell(summoner, SPELL_GENERIC_DUMMY_CAST, TRIGGERED_FULL_MASK);

                float angle = 0.0f;
                if (Unit* bird = GetCaster()->GetVehicleBase())
                {
                    bird->SetInFront(GetHitUnit());
                    angle = bird->GetOrientation();
                }

                uint32 spellId = 0;
                switch (GetSpellInfo()->Id)
                {
                    case SPELL_RIGHT_SIDE_SMACK_R:
                    case SPELL_RIGHT_SIDE_SMACK_L:
                        spellId = SPELL_KNOCKBACK_RIGHT;
                        angle -= float(M_PI) * 0.5f;
                        break;
                    case SPELL_LEFT_SIDE_SMACK_R:
                    case SPELL_LEFT_SIDE_SMACK_L:
                        spellId = SPELL_KNOCKBACK_LEFT;
                        angle += float(M_PI) * 0.5f;
                        break;
                    case SPELL_HEAD_BONK_R:
                    case SPELL_HEAD_BONK_L:
                        spellId = SPELL_KNOCKBACK_FORWARD;
                        break;
                    case SPELL_TICKLE_R:
                    case SPELL_TICKLE_L:
                        spellId = SPELL_KNOCKBACK_BACK;
                        angle -= float(M_PI);
                        break;
                }

                // Cannot wait for object update to process facing spline, it's needed in next spell cast
                GetHitUnit()->SetOrientation(angle);
                GetHitUnit()->SetFacingTo(angle);
                GetHitUnit()->AddUnitState(UNIT_STATE_CANNOT_TURN);
                GetHitUnit()->CastSpell(GetHitUnit(), spellId, TRIGGERED_FULL_MASK);
            }

            void TurnBird(SpellEffIndex effIndex)
            {
                PreventHitDefaultEffect(effIndex);
                GetHitUnit()->PlayOneShotAnimKitId(ANIM_KIT_BIRD_TURN);
            }

            void Register() override
            {
                OnEffectHitTarget += SpellEffectFn(spell_alysrazor_turn_monstrosity_SpellScript::KnockBarrage, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
                OnEffectHitTarget += SpellEffectFn(spell_alysrazor_turn_monstrosity_SpellScript::TurnBird, EFFECT_1, SPELL_EFFECT_SCRIPT_EFFECT);
            }
        };

        SpellScript* GetSpellScript() const override
        {
            return new spell_alysrazor_turn_monstrosity_SpellScript();
        }
};

class spell_alysrazor_aggro_closest : public SpellScriptLoader
{
    public:
        spell_alysrazor_aggro_closest() : SpellScriptLoader("spell_alysrazor_aggro_closest") { }

        class spell_alysrazor_aggro_closest_SpellScript : public SpellScript
        {
            bool Load() override
            {
                return GetCaster()->GetTypeId() == TYPEID_UNIT;
            }

            void HandleEffect(SpellEffIndex effIndex)
            {
                PreventHitDefaultEffect(effIndex);
                float curThreat = GetCaster()->GetThreatManager().GetThreat(GetHitUnit(), true);
                GetCaster()->GetThreatManager().AddThreat(GetHitUnit(), -curThreat + 50000.0f / std::min(1.0f, GetCaster()->GetDistance(GetHitUnit())));
            }

            void UpdateThreat()
            {
                GetCaster()->ClearUnitState(UNIT_STATE_CASTING);
                GetCaster()->GetAI()->AttackStart(GetCaster()->ToCreature()->SelectVictim());
            }

            void Register() override
            {
                OnEffectHitTarget += SpellEffectFn(spell_alysrazor_aggro_closest_SpellScript::HandleEffect, EFFECT_0, SPELL_EFFECT_DUMMY);
                AfterCast += SpellCastFn(spell_alysrazor_aggro_closest_SpellScript::UpdateThreat);
            }
        };

        SpellScript* GetSpellScript() const override
        {
            return new spell_alysrazor_aggro_closest_SpellScript();
        }
};

class spell_alysrazor_fieroblast : public SpellScriptLoader
{
    public:
        spell_alysrazor_fieroblast() : SpellScriptLoader("spell_alysrazor_fieroblast") { }

        class spell_alysrazor_fieroblast_SpellScript : public SpellScript
        {
            bool Validate(SpellInfo const* /*spellInfo*/) override
            {
                return ValidateSpellInfo({ SPELL_FIRE_IT_UP });
            }

            void FireItUp()
            {
                GetCaster()->CastSpell(GetCaster(), SPELL_FIRE_IT_UP, TRIGGERED_FULL_MASK);
            }

            void Register() override
            {
                AfterCast += SpellCastFn(spell_alysrazor_fieroblast_SpellScript::FireItUp);
            }
        };

        SpellScript* GetSpellScript() const override
        {
            return new spell_alysrazor_fieroblast_SpellScript();
        }
};

/*######
## Alysrazor encounter
######*/

namespace AlysrazorEncounter
{
enum Spells
{
    SPELL_FIRESTORM                 = 99605,  // on start
    SPELL_FIRESTORM_H               = 100744, // in heroic mode instead of molting
    SPELL_BLAZING_CLAW              = 99843,  // while molting or after third phase
    SPELL_FIERY_VORTEX              = 99793,  // big vortex in center of room
    SPELL_HARSH_WINDS               = 100640, // damage all enemies that further that 60m from fiery votrex
    SPELL_FIERY_TORNADO             = 99817,  // tornados
    SPELL_MOLTING_1                 = 99464,  // 1 sec periodic
    SPELL_MOLTING_2                 = 99504,  // 200 ms periodic, after burn out
    SPELL_MOLTEN_FEATHER_BAR        = 101410, // unit power bar for feathers
    SPELL_MOLTEN_FEATHER_DUMMY      = 99507,  // visual?
    SPELL_MOLTEN_FEATHER_SHAM       = 98770,
    SPELL_MOLTEN_FEATHER_PAL        = 98769,
    SPELL_MOLTEN_FEATHER_HUN        = 98768,
    SPELL_MOLTEN_FEATHER_ROG        = 98767,
    SPELL_MOLTEN_FEATHER_DRU        = 98766,
    SPELL_MOLTEN_FEATHER_PRI        = 98765,
    SPELL_MOLTEN_FEATHER_WARL       = 98764,
    SPELL_MOLTEN_FEATHER_WARR       = 98762,
    SPELL_MOLTEN_FEATHER_MAG        = 98761,
    SPELL_MOLTEN_FEATHER_SCRIPT     = 98734, // triggered by molten feather, apply buff (above)
    SPELL_MOLTEN_FEATHER            = 97128, // general buff from molten feather
    SPELL_WINGS_OF_FLAME            = 98624, //
    SPELL_WINGS_OF_FLAME_AURA       = 98619,
    SPELL_BLAZING_POWER_SUM         = 99528,
    SPELL_BLAZING_POWER             = 99462,
    SPELL_BLAZING_POWER_AURA        = 99461,
    SPELL_ALYSRAS_RAZOR             = 100029,
    SPELL_ALYSRAS_RAZOR_DUMMY       = 100038,
    SPELL_INCINDIARY_CLOUD_SUM      = 99529,
    SPELL_INCINDIARY_CLOUD          = 99426,
    SPELL_BURNOUT                   = 99432,
    SPELL_BURNOUT_1                 = 100399,
    SPELL_BURNOUT_2                 = 100412,
    SPELL_SPARK                     = 99921,
    SPELL_IGNITED                   = 99922,
    SPELL_FULL_POWER                = 99925,

    // Blazing Talon Initiate
    SPELL_BRASHFIRE                 = 98868,
    SPELL_BRASHFIRE_AURA            = 98884,
    SPELL_FIEROBLAST                = 101223,
    SPELL_FIRE_IT_UP                = 100093,
    SPELL_BLAZING_SHIELD            = 101484,

    // Voracious Hatchling
    SPELL_IMPRINTED                 = 99389,
    SPELL_IMPRINTED_TAUNT           = 99390,
    SPELL_SETIATED                  = 99359,
    SPELL_HUNGRY                    = 99361,
    SPELL_TANTRUM                   = 99362,
    SPELL_GUSHING_WOUND             = 99308,

    // Molten Egg
    SPELL_EGG_EXPLOSION             = 99943,
    SPELL_SUMMON_HATCHLING          = 99723,

    // Plumb Lava Worm
    SPELL_LAVA_SPEW                 = 99335,

    // Blazing Talon Clawshaper
    SPELL_IGNITION                  = 99919,

    // Herald of the Burning End
    SPELL_RITUAL_OF_THE_FLAME       = 99199,
    SPELL_CATACLYSM_1               = 102111,
    SPELL_CATACLYSM_2               = 100761,

    // Molten Meteor
    SPELL_METEORIC_IMPACT           = 99558,
    SPELL_MOLTEN_METEOR_AURA_1      = 99215,
    SPELL_MOLTEN_METEOR_MISSILE     = 99553,
    SPELL_MOLTEN_METEOR_SUMMON      = 99554,
    SPELL_MOLTEN_METEOR_DEATH       = 100055,
    SPELL_MOLTER_METEOR_AURA_2      = 100059,

    // Misc
    SPELL_ZERO_POWER                = 99905,
    SPELL_FIREHAWK_SMOKE            = 100712,
    SPELL_BROODMOTHER_COSMETIC      = 99734,
    SPELL_FIREHAWK_TRANSFORM_M      = 99550,
    SPELL_FIREHAWK_TRANSFORM_F      = 100350,
    SPELL_FIREHAWK_CLAWSHAPPER      = 99923,
    SPELL_FIREHAWK_REMOVE_FORM      = 99924,
    SPELL_VOLCANO_FIRE              = 98462,

    //spell to unaura on player at the begin of the encounter
    SPELL_SMOULDERING_ROOTS         = 100556,
};
enum Adds
{
    NPC_VOLCANO_FIRE_BUNNY          = 53158, // 98462 aura
    NPC_FIRESTORM                   = 53986,
    NPC_MOLTEN_FEATHER              = 53089,
    NPC_BLAZING_TALON_INITIATE      = 53896,
    NPC_BLAZING_POWER               = 53554,
    NPC_INCINDIARY_CLOUD            = 53541,
    NPC_PLUMP_LAVA_WORM             = 53520,
    NPC_HERALD_OF_THE_BURNING_END   = 53375,
    NPC_BLAZING_TALON_CLAWSHAPER    = 53734,
    NPC_FIERY_VORTEX                = 53693,
    NPC_FIERY_TORNADO               = 53698,
    NPC_BRUSHFIRE                   = 53372,
    NPC_VORACIOUS_HATCHLING         = 53898,
    NPC_MOLTEN_EGG                  = 53681,
    NPC_MOLTEN_METEOR_1             = 53489,
    NPC_MOLTEN_METEOR_2             = 53784, // 100059 (after death)
    NPC_METEOR_CALLER               = 53487, // 99564
    NPC_BLAZING_BROODMOTHER_1       = 53900,
    NPC_BLAZING_BROODMOTHER_2       = 53680,

    NPC_ALYSRAZOR_TIMING_BUNNY      = 53723,

    NPC_CAPTIVE_DRUID_OF_THE_TALON  = 54019, // spawnmask 0
    NPC_FANDRAL                     = 54015, // spawnmask 0
};

enum Events
{
    EVENT_BERSERK           = 1,
    EVENT_INCINDIARY_CLOUD  = 2,
    EVENT_BLAZING_POWER     = 3,
    EVENT_ROTATE            = 4,
    EVENT_FLIGHT            = 5,
    EVENT_IGNITION          = 6,
    EVENT_BURN              = 7,
    EVENT_HARSH_WIND        = 8,
    EVENT_CLAWSHAPER        = 9,
    EVENT_INITIATE          = 10,
    EVENT_EGGS              = 11,
    EVENT_BROODMOTHER       = 12,
    EVENT_MOVE_TORNADO      = 13,
    EVENT_START_COMBAT      = 14,
    EVENT_CHECK_ENERGY      = 15,
    EVENT_FIEROBLAST        = 16,
    EVENT_BRASHFIRE         = 17,
    EVENT_FLY_OUT           = 18,
    EVENT_EGG_EXPLOSION     = 19,
    EVENT_SUMMON_HATCHLING  = 20,
    EVENT_REMOVE_WINGS      = 21,
    EVENT_GUSHING_WOUND     = 22,
    EVENT_HUNGRY            = 23,
    EVENT_EAT_WORM          = 24,
    EVENT_SUMMON_WORMS      = 25,
    EVENT_HERALD            = 26,
    EVENT_CATACLYSM         = 27,
    EVENT_FIRESTORM         = 28,
    EVENT_FIRESTORM_1       = 29,
    EVENT_FIRESTORM_END     = 30,
    EVENT_VORTEX            = 31,
    EVENT_VOLCANO           = 32,
    EVENT_BRUSHFIRE_JUMP    = 33,
    EVENT_BRUSHFIRE_ROLL    = 34,
    EVENT_BRUSHFIRE_DESPAWN = 35
};

enum Misc
{
    POINT_TORNADO_1     = 1,
    POINT_TORNADO_2     = 2,
    POINT_CLAWSHAPER_1  = 3,
    POINT_CLAWSHAPER_2  = 4,
    POINT_INITIATE_1    = 5,
    POINT_BROODMOTHER_1 = 6,
    POINT_BROODMOTHER_2 = 7,
    POINT_METEOR        = 8,
    DATA_INITIATE       = 9,
    ACTION_SHIELD       = 10,
};

const Position volcanofirePos[11] =
{
    { 5.375f, -336.376f, 51.629f, 2.304f },
    { 9.478f, -331.562f, 51.387f, 2.304f },
    { 16.252f, -323.355f, 51.448f, 2.304f },
    { 19.871f, -320.852f, 51.960f, 2.304f },
    { 22.058f, -315.533f, 51.959f, 2.304f },
    { 28.059f, -307.899f, 51.958f, 2.304f },
    { 32.530f, -300.595f, 51.965f, 2.304f },

    { -103.034f, -294.838f, 56.158f, 2.304f },
    { -103.872f, -286.840f, 56.507f, 2.304f },
    { -103.593f, -280.863f, 56.531f, 2.304f },
    { -104.593f, -274.393f, 56.534f, 2.304f },
};

const Position featherPos[8] =
{
    {-19.28f, -270.51f, 54.63f, 0.0f},
    {-27.45f, -277.81f, 54.89f, 0.0f},
    {-26.10f, -271.55f, 54.93f, 0.0f},
    {-21.96f, -279.92f, 54.89f, 0.0f},
    {-24.49f, -277.04f, 54.7f, 0.0f},
    {-27.56f, -279.74f, 54.7f, 0.0f},
    {-28.73f, -275.69f, 54.97f, 0.0f},
    {-27.19f, -272.30f, 54.98f, 0.0f}
};

const Position flyPos[13] =
{
    {9.61f, -310.33f, 132.0f, 4.2f},
    {9.61f, -310.33f, 88.6f, 2.96f},
    {-81.54f, -284.82f, 100.0f, 3.12f},
    {-81.54f, -284.82f, 132.0f, 3.12f},
    {-61.69f, -216.61f, 132.0f, 0.1f},
    {18.92f, -230.78f, 132.0f, 5.43f},
    {9.61f, -310.33f, 132.0f, 4.2f},
    {-47.56f, -352.11f, 132.0f, 2.68f},
    {-90.88f, -318.46f, 132.0f, 2.08f},
    {-81.54f, -284.82f, 132.0f, 3.12f},
    {-61.69f, -216.61f, 132.0f, 0.1f},
    {18.92f, -230.78f, 132.0f, 5.43f},
    {9.61f, -310.33f, 132.0f, 4.2f}
};

const Position centerPos = {-42.06f, -276.10f, 55.71f, 3.22f};  // center

Position const initiatePlanePos[8] =
{
    {11.34f, -239.26f, 73.21f, 3.8f},
    {-39.70f, -351.33f, 69.51f, 1.67f},
    {-86.34f, -330.48f, 71.04f, 0.89f},
    {-90.80f, -237.90f, 73.95f, 5.72f},

    {-17.45f, -260.86f, 54.76f, 3.7f},
    {-38.51f, -320.45f, 55.75f, 1.67f},
    {-67.34f, -304.72f, 56.9f,  0.94f},
    {-71.76f, -256.38f, 56.9f, 5.72f}
};
Position const initiateCurvePos[8] =
{
    { 11.34f, -239.26f, 73.21f, 3.8f },
    { -39.70f, -351.33f, 69.51f, 1.67f },
    { -86.34f, -330.48f, 71.04f, 0.89f },
    { -90.80f, -237.90f, 73.95f, 5.72f },

    { -17.45f, -260.86f, 53.94f, 3.7f },
    {-38.51f, -320.45f, 54.473f, 1.67f},
    {-67.34f, -304.72f, 55.53f, 0.94f},
    {-71.76f, -256.38f, 55.653f, 5.72f}
};
Position const wormPos[4] =
{
    {-24.179f, -311.185f, 56.000f, 1.0f},
    {-75.952f, -296.170f, 58.000f, 4.0f},
    {-71.017f, -255.195f, 58.000f, 0.2f},
    {-17.180f, -257.636f, 56.000f, 2.0f},
};

const Position broodmotherPos[6] =
{
    {46.930f, -207.560f, 105.000f, 3.951f}, // left summon
    {-28.813f, -378.088f, 107.371f, 1.697f}, // right summon

    {-32.901f, -272.019f, 105.0f, 0.0f}, //left egg pos z+5
    {46.930f, -207.560f, 90.000f, 0.0f}, //right egg pos z+5

    {-44.463f, -285.802f, 105.0f, 0.0f}, //left bird point to despawn
    {-28.813f, -378.088f, 90.371f, 0.0f} //right bird point to despawn
};

const Position eggCurvePos[2] =
{
    {-28.71f, -280.05f, 48.6f, 5.52f},
    {-48.13f, -307.21f, 51.0f, 5.76f}
};

const Position eggPlanePos[2] =
{
    { -28.709f, -280.05f, 55.0f, 5.52f },
    { -48.13f, -307.20f, 55.9f, 5.76f }
};

const Position meteorPos[8] =
{
    {11.45f, -278.35f, 53.f, 0.0f},
    {11.41f, -230.67f, 58.f, 0.0f},
    {-32.60f, -217.37f, 57.f, 0.0f},
    {-72.04f, -231.57f, 56.5f, 0.0f},
    {-82.40f, -321.66f, 58.5f, 0.0f},
    {-63.90f, -332.92f, 56.5f, 0.0f},
    {-35.87f, -337.06f, 54.f, 0.0f}
};

enum MiscData
{
    MODEL_INVISIBLE_STALKER = 11686,
    ANIM_KIT_BIRD_WAKE = 1469,
    ANIM_KIT_BIRD_TURN = 1473,
};

struct boss_alysrazor : public BossAI
{
    boss_alysrazor(Creature* creature) : BossAI(creature, DATA_ALYSRAZOR)
    {
        me->ApplySpellImmune(0, IMMUNITY_EFFECT, SPELL_EFFECT_KNOCK_BACK, true);
        me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_GRIP, true);
        me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_STUN, true);
        me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_FEAR, true);
        me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_ROOT, true);
        me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_FREEZE, true);
        me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_POLYMORPH, true);
        me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_HORROR, true);
        me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_SAPPED, true);
        me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_CHARM, true);
        me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_DISORIENTED, true);
        me->ApplySpellImmune(0, IMMUNITY_STATE, SPELL_AURA_MOD_CONFUSE, true);
        me->setActive(true);
        me->SetSpeedRate(MOVE_RUN, 2.0f);
        me->SetSpeedRate(MOVE_FLIGHT, 2.0f);
    }

    int8 phase;
    uint8 circle;
    uint8 curPoint;
    bool bFireStorm;
    bool bMolting;
    bool bSpawnCloud;
    bool bVortex;

    void Reset() override
    {
        _Reset();
        DespawnGameObjects();
        DespawnCreatures(NPC_MOLTEN_METEOR_2);
        DespawnCreatures(NPC_VOLCANO_FIRE_BUNNY);
        me->SetCanFly(false);
        me->SetDisableGravity(false);
        me->SetReactState(REACT_PASSIVE);
        curPoint = 0;
        phase = 0;
        circle = 0;
        bFireStorm = false;
        bMolting = false;
        bSpawnCloud = false;
        bVortex = false;
        me->SetMaxPower(POWER_MANA, 100);
        me->SetPower(POWER_MANA, 100);
        RemoveEncounterAuras();
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);

        if (GameObject* molten_ground = me->FindNearestGameObject(GO_MOLTEN_GROUND, 300))
            molten_ground->SetDestructibleState(GO_DESTRUCTIBLE_INTACT);
    }

    void DoAction(int32 const param) override
    {
        switch (param)
        {
            case ACTION_LAUNCH_EVENT_ALYSRAZOR:
                me->SetHomePosition(10.62f, -317.29f, 52.95f, 0);
                DoZoneInCombat();
                break;
        }
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        RemoveEncounterAuras();
        me->SetCanFly(false);
        me->SetDisableGravity(false);
        BossAI::EnterEvadeMode(why);
    }

    void MovementInform(uint32 type, uint32 data) override
    {
        if (type != POINT_MOTION_TYPE || !data || bFireStorm || bVortex)
            return;

        if (!IsHeroic())
        {
            switch (data)
            {
                case 1:
                    bMolting = true;
                    events.CancelEvent(EVENT_BLAZING_POWER);
                    events.CancelEvent(EVENT_INCINDIARY_CLOUD);
                    break;
                case 2:
                    DoCast(me, SPELL_BLAZING_CLAW, true);
                    DoCast(me, SPELL_MOLTING_1, true);
                    break;
                case 3:
                    me->RemoveAura(SPELL_BLAZING_CLAW);
                    break;
                case 4:
                    bMolting = false;
                    events.RescheduleEvent(EVENT_BLAZING_POWER, 2s, 5s);
                    events.RescheduleEvent(EVENT_INCINDIARY_CLOUD, 3s, 5s);
                    break;
                default:
                    break;
            }
        }
        else
        {
            if (data == 1)
            {
                curPoint = 7;
                //DoCast(me, SPELL_MOLTING_2, true);
            }
        }

        curPoint++;

        if (curPoint >= 13)
            curPoint = 1;

        events.ScheduleEvent(EVENT_FLIGHT, 1ms);
    }

    void JustReachedHome() override
    {
        BossAI::JustReachedHome();
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        me->UpdateOrientation(0.0f);
    }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);
        DespawnCreatures(NPC_EGG_PILE);
        DespawnCreatures(NPC_MOLTEN_EGG_TRASH);
        DespawnCreatures(NPC_BLAZING_MONSTROSITY_LEFT);
        DespawnCreatures(NPC_BLAZING_MONSTROSITY_RIGHT);
        DespawnCreatures(NPC_HARBINGER_OF_FLAME);
        DespawnCreatures(NPC_SMOULDERING_HATCHLING);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_SMOULDERING_ROOTS);
        events.ScheduleEvent(EVENT_VOLCANO, 1ms);
        RemoveEncounterAuras();
        events.ScheduleEvent(EVENT_BERSERK, Milliseconds(6 * MINUTE * IN_MILLISECONDS));
        phase = 1;
        curPoint = 1;

        bFireStorm = false;
        bMolting = false;
        bSpawnCloud = false;
        bVortex = false;

        me->SetCanFly(true);

        DoCastAOE(SPELL_FIRESTORM, true);

        events.ScheduleEvent(EVENT_FLIGHT, 1ms);
        events.ScheduleEvent(EVENT_INITIATE, 10s, 15s);
        if (IsHeroic())
        {
            events.ScheduleEvent(EVENT_BLAZING_POWER, 10s);
            events.ScheduleEvent(EVENT_INCINDIARY_CLOUD, 10s);
            events.ScheduleEvent(EVENT_SUMMON_WORMS, 24s);
            events.ScheduleEvent(EVENT_BROODMOTHER, 20s);
            events.ScheduleEvent(EVENT_HERALD, 30s);
            events.ScheduleEvent(EVENT_FIRESTORM, 80s);
            events.ScheduleEvent(EVENT_VORTEX, 235s);
            for (uint8 i = 0; i < 8; ++i)
                me->SummonCreature(NPC_MOLTEN_FEATHER, featherPos[i], TEMPSUMMON_TIMED_DESPAWN, 35s);
        }
        else
        {
            events.ScheduleEvent(EVENT_SUMMON_WORMS, 60s);
            events.ScheduleEvent(EVENT_BROODMOTHER, 60s);
            events.ScheduleEvent(EVENT_VORTEX, 200s);
        }

        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);
    }

    void JustDied(Unit* /*killer*/) override
    {
        _JustDied();
        RemoveEncounterAuras();
        me->SetCanFly(false);
        me->SetDisableGravity(false);
        me->GetMotionMaster()->MoveFall();
        CastFirelandsSmouldering(me);
    }

    void KilledUnit(Unit* who) override
    {
        if (!who->IsPlayer())
            return;

        // Players dying on the broken floor are lifted back above it
        if (GameObject* molten_ground = me->FindNearestGameObject(GO_MOLTEN_GROUND, 300))
            if (molten_ground->GetDestructibleState() != GO_DESTRUCTIBLE_INTACT)
                who->NearTeleportTo(who->GetPositionX(), who->GetPositionY(), who->GetPositionZ() + 7.9, who->GetOrientation());
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        if (phase == 3 && me->GetPower(POWER_MANA) >= 50)
        {
            phase = 4;
            me->RemoveAura(SPELL_BURNOUT);
            me->RemoveAura(SPELL_SPARK);
            DoCast(me, SPELL_IGNITED, true);
            DoCast(me, SPELL_BLAZING_CLAW, true);
            me->SetReactState(REACT_AGGRESSIVE);
            me->GetMotionMaster()->MoveChase(me->GetVictim());
            return;
        }
        else if (phase == 4 && me->GetPower(POWER_MANA) >= 100)
        {
            phase = 0;
            summons.DespawnEntry(NPC_PLUMP_LAVA_WORM);
            me->RemoveAura(SPELL_BLAZING_CLAW);
            me->RemoveAura(SPELL_IGNITED);
            summons.DespawnEntry(NPC_PLUMP_LAVA_WORM);
            DoCast(me, SPELL_MOLTING_2, true);
            me->AttackStop();
            me->SetReactState(REACT_PASSIVE);
            DoCastAOE(SPELL_FULL_POWER, true);

            std::list<Creature*> creatureList;
            me->GetCreatureListWithEntryInGrid(creatureList, NPC_DULL_PYRESHELL_FOCUS, 300.0f);
            if (!creatureList.empty())
            {
                for (std::list<Creature*>::const_iterator itr = creatureList.begin(); itr != creatureList.end(); ++itr)
                {
                    if (Creature* pFocus = (*itr)->ToCreature())
                    {
                        pFocus->RemoveUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
                        pFocus->SetUninteractible(false);
                        pFocus->SetNpcFlag(UNIT_NPC_FLAG_GOSSIP);
                        pFocus->CastSpell(pFocus, SPELL_TRANSFORM_CHARGED_PYRESHELL_FOCUS, true);
                    }
                }
            }

            curPoint = 4;
            me->SetCanFly(true);
            events.ScheduleEvent(EVENT_FLIGHT, 2s);
            events.ScheduleEvent(EVENT_INITIATE, 5s);
            if (IsHeroic())
            {
                events.ScheduleEvent(EVENT_BLAZING_POWER, 10s);
                events.ScheduleEvent(EVENT_INCINDIARY_CLOUD, 10s);
                events.ScheduleEvent(EVENT_BROODMOTHER, 24s);
                events.ScheduleEvent(EVENT_SUMMON_WORMS, 20s);
                events.ScheduleEvent(EVENT_HERALD, 30s);
                events.ScheduleEvent(EVENT_FIRESTORM, 80s);
                events.ScheduleEvent(EVENT_VORTEX, 235s);
            }
            else
            {
                events.ScheduleEvent(EVENT_BROODMOTHER, 60s);
                events.ScheduleEvent(EVENT_SUMMON_WORMS, 60s);
                events.ScheduleEvent(EVENT_VORTEX, 200s);
            }
            return;
        }

        events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = events.ExecuteEvent())
        {
            switch (eventId)
            {
            case EVENT_VOLCANO:
                for (uint8 i = 0; i < 11; ++i)
                    me->SummonCreature(NPC_VOLCANO_FIRE_BUNNY, volcanofirePos[i]);
                me->SetCanFly(true);
                me->GetMotionMaster()->MovePoint(5, 75.339455f, -381.827572f, 133.884323f);

                break;
                case EVENT_FLIGHT:
                    me->GetMotionMaster()->Clear();
                    me->GetMotionMaster()->MovePoint(curPoint, flyPos[curPoint-1]);
                    break;
                case EVENT_BLAZING_POWER:
                {
                    Position pos = me->GetPosition();
                    int32 offset = (bSpawnCloud ? 8 : -8);
                    pos.m_positionX = pos.m_positionX + offset;
                    pos.m_positionY = pos.m_positionY + offset;
                    //DoCast(me, SPELL_BLAZING_POWER_SUM, true);
                    me->SummonCreature(NPC_BLAZING_POWER, pos, TEMPSUMMON_TIMED_DESPAWN, 5s);
                    bSpawnCloud = !bSpawnCloud;
                    events.ScheduleEvent(EVENT_BLAZING_POWER, 2s, 4s);
                    break;
                }
                case EVENT_INCINDIARY_CLOUD:
                {
                    Position pos = me->GetPosition();
                    int32 offset = (bSpawnCloud ? 8 : -8);
                    pos.m_positionX = pos.m_positionX + offset;
                    pos.m_positionY = pos.m_positionY + offset;
                    //DoCast(me, SPELL_INCINDIARY_CLOUD_SUM, true);
                    me->SummonCreature(NPC_INCINDIARY_CLOUD, pos, TEMPSUMMON_TIMED_DESPAWN, 5s);
                    bSpawnCloud = !bSpawnCloud;
                    events.ScheduleEvent(EVENT_INCINDIARY_CLOUD, 2s, 4s);
                    break;
                }
                case EVENT_SUMMON_WORMS:
                    summons.DespawnEntry(NPC_PLUMP_LAVA_WORM);
                    for (uint8 i = 0; i < 4; ++i)
                        me->SummonCreature(NPC_PLUMP_LAVA_WORM, wormPos[i]);
                    break;
                case EVENT_INITIATE:
                {
                    // The initiates land on the platform, or on the curved floor once the molten ground broke
                    if (GameObject* moltenGround = me->FindNearestGameObject(GO_MOLTEN_GROUND, 300.0f))
                    {
                        uint32 i = urand(0, 3);
                        Position const& pos = moltenGround->GetDestructibleState() == GO_DESTRUCTIBLE_INTACT ? initiatePlanePos[i] : initiateCurvePos[i];
                        if (Creature* initiate = me->SummonCreature(NPC_BLAZING_TALON_INITIATE, pos))
                            initiate->AI()->SetData(DATA_INITIATE, i);
                    }
                    events.ScheduleEvent(EVENT_INITIATE, 30s);
                    break;
                }
                case EVENT_BROODMOTHER:
                    //me->SummonCreature(NPC_BLAZING_BROODMOTHER_1, broodmotherPos[0]);
                    //me->SummonCreature(NPC_BLAZING_BROODMOTHER_2, broodmotherPos[1]);
                    if (GameObject* molten_ground = me->FindNearestGameObject(GO_MOLTEN_GROUND, 300))
                    {
                        if (molten_ground->GetDestructibleState() == GO_DESTRUCTIBLE_INTACT)
                        {
                            me->SummonCreature(NPC_MOLTEN_EGG, eggPlanePos[0]);
                            me->SummonCreature(NPC_MOLTEN_EGG, eggPlanePos[1]);
                        }
                        else
                        {
                            me->SummonCreature(NPC_MOLTEN_EGG, eggCurvePos[0]);
                            me->SummonCreature(NPC_MOLTEN_EGG, eggCurvePos[1]);
                        }
                    }
                    break;
                case EVENT_REMOVE_WINGS:
                    instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_WINGS_OF_FLAME);
                    break;
                case EVENT_BURN:
                    bVortex = false;
                    me->SetPower(POWER_MANA, 0);
                    phase = 3;
                    me->SetCanFly(false);
                    me->NearTeleportTo(centerPos.GetPositionX(), centerPos.GetPositionY(), centerPos.GetPositionZ(), centerPos.GetOrientation(), true);
                    me->UpdateObjectVisibility();
                    // AEGIR ==> Reset aggro
                    ResetThreatList();
                    summons.DespawnEntry(NPC_FIERY_VORTEX);
                    summons.DespawnEntry(NPC_FIERY_TORNADO);
                    DoCast(me, SPELL_BURNOUT, true);
                    DoCast(me, SPELL_SPARK, true);
                    events.ScheduleEvent(EVENT_CLAWSHAPER, 2s);
                    break;
                case EVENT_CLAWSHAPER:
                    if (GameObject* molten_ground = me->FindNearestGameObject(GO_MOLTEN_GROUND, 300))
                    {
                        if (molten_ground->GetDestructibleState() == GO_DESTRUCTIBLE_INTACT)
                        {
                            me->SummonCreature(NPC_BLAZING_TALON_CLAWSHAPER, initiatePlanePos[0]);
                            me->SummonCreature(NPC_BLAZING_TALON_CLAWSHAPER, initiatePlanePos[1]);
                        }
                        else
                        {
                            me->SummonCreature(NPC_BLAZING_TALON_CLAWSHAPER, initiateCurvePos[0]);
                            me->SummonCreature(NPC_BLAZING_TALON_CLAWSHAPER, initiateCurvePos[1]);
                        }
                    }
                    break;
                case EVENT_HERALD:
                    me->SummonCreature(NPC_HERALD_OF_THE_BURNING_END, centerPos);
                    events.ScheduleEvent(EVENT_HERALD, 30s);
                    break;
                case EVENT_FIRESTORM:
                {
                    bFireStorm = true;
                    events.CancelEvent(EVENT_FLIGHT);
                    events.CancelEvent(EVENT_INITIATE);
                    events.CancelEvent(EVENT_INCINDIARY_CLOUD);
                    events.CancelEvent(EVENT_BLAZING_POWER);
                    events.CancelEvent(EVENT_SUMMON_WORMS);
                    events.CancelEvent(EVENT_BROODMOTHER);
                    me->StopMoving();
                    me->SetFacingTo(me->GetAbsoluteAngle(centerPos.GetPositionX(), centerPos.GetPositionY()));
                    EntryCheckPredicate pred(NPC_BLAZING_TALON_INITIATE);
                    summons.DoAction(ACTION_SHIELD, pred);
                    events.ScheduleEvent(EVENT_FIRESTORM_1, 1s);
                    break;
                }
                case EVENT_FIRESTORM_1:
                    events.ScheduleEvent(EVENT_FIRESTORM_END, 11s);
                    if (Unit* pTarget = me->FindNearestCreature(NPC_ALYSRAZOR_TIMING_BUNNY, 300.0f, true))
                        DoCast(pTarget, SPELL_FIRESTORM_H);
                    break;
                case EVENT_FIRESTORM_END:
                    bFireStorm = false;
                    events.ScheduleEvent(EVENT_REMOVE_WINGS, 500ms);
                    //DoCast(me, SPELL_MOLTING_2, true);
                    for (uint8 i = 0; i < 8; ++i)
                        me->SummonCreature(NPC_MOLTEN_FEATHER, featherPos[i], TEMPSUMMON_TIMED_DESPAWN, 35s);
                    events.ScheduleEvent(EVENT_INITIATE, 1s, 15s);
                    events.RescheduleEvent(EVENT_BLAZING_POWER, 2s, 5s);
                    events.RescheduleEvent(EVENT_INCINDIARY_CLOUD, 3s, 5s);
                    events.ScheduleEvent(EVENT_BROODMOTHER, 20s);
                    events.ScheduleEvent(EVENT_SUMMON_WORMS, 24s);
                    events.ScheduleEvent(EVENT_FIRESTORM, 80s);
                    events.ScheduleEvent(EVENT_FLIGHT, 1ms);
                    break;
                case EVENT_VORTEX:
                    if (IsHeroic())
                    {
                        if (bFireStorm)
                            events.RescheduleEvent(EVENT_VORTEX, 5s);
                        else
                            DoVortex();
                    }
                    else
                    {
                        if (bMolting)
                            events.RescheduleEvent(EVENT_VORTEX, 5s);
                        else
                            DoVortex();
                    }
                    break;
            }
        }
    }

private:
    void RemoveEncounterAuras()
    {
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_BLAZING_POWER_AURA);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_MOLTEN_FEATHER);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_MOLTEN_FEATHER_BAR);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_IMPRINTED);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_WINGS_OF_FLAME_AURA);
    }

    void DoVortex()
    {
        bVortex = true;
        me->StopMoving();
        phase = 2;
        circle = 0;

        DespawnGameObjects();
        DespawnCreatures(NPC_MOLTEN_METEOR_2);

        if (Unit* pVortex = me->SummonCreature(NPC_FIERY_VORTEX, centerPos))
            pVortex->CastSpell(pVortex, SPELL_FIERY_VORTEX);
        me->SetFacingTo(me->GetAbsoluteAngle(centerPos.GetPositionX(), centerPos.GetPositionY()));
        events.CancelEvent(EVENT_FLIGHT);
        events.CancelEvent(EVENT_BLAZING_POWER);
        events.CancelEvent(EVENT_INCINDIARY_CLOUD);
        events.CancelEvent(EVENT_INITIATE);
        events.CancelEvent(EVENT_HERALD);
        events.CancelEvent(EVENT_BROODMOTHER);
        events.CancelEvent(EVENT_SUMMON_WORMS);
        events.CancelEvent(EVENT_FIRESTORM);
        events.ScheduleEvent(EVENT_BURN, 30s);
        events.ScheduleEvent(EVENT_REMOVE_WINGS, 2s);
    }

    void DespawnGameObjects()
    {
        std::list<GameObject*> blockList;
        me->GetGameObjectListWithEntryInGrid(blockList, GO_MOLTEN_METEOR, 100.0f);
        if (!blockList.empty())
        {
            for (std::list<GameObject*>::iterator itr = blockList.begin(); itr != blockList.end();)
            {
                (*itr)->SetRespawnTime(0);
                (*itr)->Delete();
                itr = blockList.erase(itr);
            }
        }
    }

    void DespawnCreatures(uint32 entry)
    {
        std::list<Creature*> creatures;
        me->GetCreatureListWithEntryInGrid(creatures, entry, 1000.0f);

        for (auto creature: creatures)
             creature->DespawnOrUnsummon();
    }
};

struct npc_alysrazor_blazing_power : public ScriptedAI
{
    npc_alysrazor_blazing_power(Creature* creature) : ScriptedAI(creature)
    {
        me->SetReactState(REACT_PASSIVE);
        me->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
        me->SetUninteractible(true);
        me->AddUnitState(UNIT_STATE_IGNORE_PATHFINDING);
    }

    void Reset() override
    {
        DoCast(me, SPELL_BLAZING_POWER, true);
        me->SetCanFly(true);
        me->SetDisableGravity(true);
    }
};

struct npc_alysrazor_incindiary_cloud : public ScriptedAI
{
    npc_alysrazor_incindiary_cloud(Creature* creature) : ScriptedAI(creature)
    {
        me->SetReactState(REACT_PASSIVE);
        me->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
        me->SetUninteractible(true);
        me->AddUnitState(UNIT_STATE_IGNORE_PATHFINDING);
    }

    void Reset() override
    {
        DoCast(me, SPELL_INCINDIARY_CLOUD, true);
        me->SetCanFly(true);
        me->SetDisableGravity(true);
    }
};

struct npc_alysrazor_fiery_vortex : public ScriptedAI
{
    npc_alysrazor_fiery_vortex(Creature* creature) : ScriptedAI(creature)
    {
        _instance = creature->GetInstanceScript();
        me->SetReactState(REACT_PASSIVE);
        me->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
        me->SetUninteractible(true);
    }

    InstanceScript* _instance;
    EventMap events;

    void Reset() override
    {
    }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        // Non attackable, so it never enters combat: start the harsh winds once it appears
        events.ScheduleEvent(EVENT_HARSH_WIND, 5s);
    }

    void UpdateAI(uint32 diff) override
    {
        events.Update(diff);

        while (uint32 eventId = events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_HARSH_WIND:
                {
                    if (Creature* pAlysrazor = me->FindNearestCreature(NPC_ALYSRAZOR, 200.0f))
                    {
                        bool bClock = false;
                        for (uint8 i = 1; i < 11; ++i)
                        {
                            if (Creature* pTornado = pAlysrazor->SummonCreature(NPC_FIERY_TORNADO, me->GetPositionX(), me->GetPositionY(), me->GetPositionZ()))
                            {
                                pTornado->CastSpell(pTornado, SPELL_FIERY_TORNADO);
                                pTornado->ClearUnitState(UNIT_STATE_CASTING);
                                Position pos = me->GetNearPosition(5.0f + 12.0f * i, (float(i) * M_PI / 2));
                                pTornado->SetSpeedRate(MOVE_RUN, 2.0f);
                                pTornado->GetMotionMaster()->MovePoint((bClock ? POINT_TORNADO_1 : POINT_TORNADO_2), pos);
                                bClock = !bClock;
                            }
                        }
                    }
                    DoCastAOE(SPELL_HARSH_WINDS, true);
                    if (GameObject* molten_ground = me->FindNearestGameObject(GO_MOLTEN_GROUND, 300))
                    {
                        molten_ground->SetDestructibleState(GO_DESTRUCTIBLE_DESTROYED);
                    }

                    break;
                }
            }
        }
    }
};

struct npc_alysrazor_fiery_tornado : public ScriptedAI
{
    npc_alysrazor_fiery_tornado(Creature* creature) : ScriptedAI(creature)
    {
        me->SetReactState(REACT_PASSIVE);
        me->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
        me->SetUninteractible(true);
    }

    void Reset() override
    {
        events.Reset();
        bClock = true;
    }

    void MovementInform(uint32 type, uint32 data) override
    {
        if (type == POINT_MOTION_TYPE)
        {
            if (data == POINT_TORNADO_1)
                events.ScheduleEvent(EVENT_BRUSHFIRE_ROLL, 1s);
            else
            {
                bClock = false;
                events.ScheduleEvent(EVENT_BRUSHFIRE_ROLL, 1s);
            }
        }
    }

    void UpdateAI(uint32 diff) override
    {
        events.Update(diff);

        while (uint32 eventId = events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_BRUSHFIRE_ROLL:
                {
                    me->SetSpeedRate(MOVE_RUN, 4.0f);
                    me->GetMotionMaster()->MoveCirclePath(centerPos.GetPositionX(), centerPos.GetPositionY(), me->GetPositionZ(),
                        me->GetDistance2d(centerPos.GetPositionX(), centerPos.GetPositionY()), bClock, 16);
                    break;
                }
            }
        }
    }
private:
    EventMap events;
    bool bClock;
};

struct npc_alysrazor_blazing_talon_initiate : public ScriptedAI
{
    npc_alysrazor_blazing_talon_initiate(Creature* creature) : ScriptedAI(creature)
    {
        waypoint = 0;
        me->SetReactState(REACT_PASSIVE);
    }

    uint8 waypoint;
    EventMap events;

    void Reset() override
    {
        events.Reset();
    }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        me->SetCanFly(true);
        me->SetDisableGravity(true);
    }

    void SetData(uint32 type, uint32 data) override
    {
        if (type == DATA_INITIATE)
        {
            waypoint = data;
            if (GameObject* molten_ground = me->FindNearestGameObject(GO_MOLTEN_GROUND, 300))
            {
                if (molten_ground->GetDestructibleState() == GO_DESTRUCTIBLE_INTACT)
                {
                    me->GetMotionMaster()->MovePoint(POINT_INITIATE_1, initiatePlanePos[4 + waypoint]);
                }
                else
                {
                    me->GetMotionMaster()->MovePoint(POINT_INITIATE_1, initiateCurvePos[4 + waypoint]);
                }
            }
        }
    }

    void DoAction(const int32 action) override
    {
        if (action == ACTION_SHIELD)
        {
            me->InterruptNonMeleeSpells(false);
            events.RescheduleEvent(EVENT_FIEROBLAST, 20s, 25s);
            DoCast(me, SPELL_BLAZING_SHIELD, true);
        }
    }

    void MovementInform(uint32 type, uint32 data) override
    {
        if (type != POINT_MOTION_TYPE)
            return;

        if (data == POINT_INITIATE_1)
        {
            me->SetReactState(REACT_AGGRESSIVE);
            DoCast(me, (urand(0, 1) ? SPELL_FIREHAWK_TRANSFORM_M : SPELL_FIREHAWK_TRANSFORM_F));
            me->GetMotionMaster()->MoveFall();

            events.ScheduleEvent(EVENT_START_COMBAT, 700ms);

            me->SetCanFly(false);
            me->SetDisableGravity(false);
        }
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        events.Update(diff);

        while (uint32 eventId = events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_START_COMBAT:
                    //events.ScheduleEvent((urand(0, 1) ? EVENT_FIEROBLAST : EVENT_BRASHFIRE), 500ms);
                    events.ScheduleEvent(EVENT_FIEROBLAST, 500ms);
                    break;
                case EVENT_FIEROBLAST:
                    if (Unit* pTarget = SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true))
                        DoCast(pTarget, SPELL_FIEROBLAST);
                    //events.ScheduleEvent(EVENT_BRASHFIRE, 3s);
                    events.ScheduleEvent(EVENT_FIEROBLAST, 10s);
                    break;
                case EVENT_BRASHFIRE:
                    if (Unit* pTarget = SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true))
                        DoCast(pTarget, SPELL_BRASHFIRE);
                    events.ScheduleEvent(EVENT_FIEROBLAST, 3s);
                    break;
            }
        }
    }
};

// 53372 - Brushfire
struct npc_alysrazor_brushfire : public ScriptedAI
{
    npc_alysrazor_brushfire(Creature* creature) : ScriptedAI(creature)
    {
        me->SetReactState(REACT_PASSIVE);
        me->SetDisplayId(MODEL_INVISIBLE_STALKER);
    }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        me->SetFacingTo(frand(0.0f, 2 * float(M_PI)));
        DoCast(me, SPELL_BRASHFIRE_AURA);
        me->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
        me->SetUninteractible(true);
        // The reference re-issued the move every tick once its timer ran out
        _events.ScheduleEvent(EVENT_BRUSHFIRE_JUMP, 500ms);
        _events.ScheduleEvent(EVENT_BRUSHFIRE_ROLL, 1s);
        _events.ScheduleEvent(EVENT_BRUSHFIRE_DESPAWN, 20s);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_BRUSHFIRE_JUMP:
                    me->GetMotionMaster()->MoveJump(me->GetPosition(), 60.0f, 200.0f, 8);
                    break;
                case EVENT_BRUSHFIRE_ROLL:
                    // Rolls straight ahead
                    me->GetMotionMaster()->MovePoint(0, me->GetPositionX() + std::cos(me->GetOrientation()) * 35.0f,
                        me->GetPositionY() + std::sin(me->GetOrientation()) * 35.0f, 58.0f);
                    break;
                case EVENT_BRUSHFIRE_DESPAWN:
                    me->DespawnOrUnsummon();
                    break;
                default:
                    break;
            }
        }
    }

private:
    EventMap _events;
};

struct npc_alysrazor_blazing_talon_clawshaper : public ScriptedAI
{
    npc_alysrazor_blazing_talon_clawshaper(Creature* creature) : ScriptedAI(creature)
    {
        _instance = creature->GetInstanceScript();
        me->SetReactState(REACT_PASSIVE);
    }

    InstanceScript* _instance;
    EventMap events;
    bool bLeft;

    void Reset() override
    {
        events.Reset();
    }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        me->SetCanFly(true);
        me->SetDisableGravity(true);
        bLeft = (me->GetPositionX() > -35.0f);
        if (GameObject* molten_ground = me->FindNearestGameObject(GO_MOLTEN_GROUND, 300))
        {
            if (molten_ground->GetDestructibleState() == GO_DESTRUCTIBLE_INTACT)
            {
                me->GetMotionMaster()->MovePoint(POINT_CLAWSHAPER_1, initiatePlanePos[(bLeft ? 4 : 5)]);
            }
            else
            {
                me->GetMotionMaster()->MovePoint(POINT_CLAWSHAPER_1, initiateCurvePos[(bLeft ? 4 : 5)]);
            }
        }
    }

    void MovementInform(uint32 type, uint32 data) override
    {
        if (type != POINT_MOTION_TYPE)
            return;

        if (data == POINT_CLAWSHAPER_1)
        {
            me->SetReactState(REACT_AGGRESSIVE);
            DoCast(me, SPELL_FIREHAWK_CLAWSHAPPER);
            me->GetMotionMaster()->MoveFall();
            events.ScheduleEvent(EVENT_START_COMBAT, 700ms);

            me->SetCanFly(false);
            me->SetDisableGravity(false);
        }
        else if (data == POINT_CLAWSHAPER_2)
        {
            me->DespawnOrUnsummon();
        }
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        events.Update(diff);

        while (uint32 eventId = events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_START_COMBAT:
                    me->SetReactState(REACT_AGGRESSIVE);
                    events.ScheduleEvent(EVENT_IGNITION, 3s);
                    events.ScheduleEvent(EVENT_CHECK_ENERGY, 1s);
                    break;
                case EVENT_IGNITION:
                    if (Unit* pAlysrazor = me->FindNearestCreature(NPC_ALYSRAZOR, 300.0f))
                        if (pAlysrazor->GetPower(POWER_MANA) < 50)
                            DoCast(pAlysrazor, SPELL_IGNITION);
                    break;
                case EVENT_CHECK_ENERGY:
                    if (Creature* pAlysrazor = me->FindNearestCreature(NPC_ALYSRAZOR, 5000.0f))
                    {
                        if (pAlysrazor->GetPower(POWER_MANA) >= 50)
                        {
                            events.CancelEvent(EVENT_IGNITION);
                            me->AttackStop();
                            me->InterruptNonMeleeSpells(false);
                            me->SetReactState(REACT_PASSIVE);
                            DoCast(me, SPELL_FIREHAWK_REMOVE_FORM);
                            me->SetCanFly(true);
                            me->SetDisableGravity(true);
                            if (GameObject* molten_ground = me->FindNearestGameObject(GO_MOLTEN_GROUND, 300))
                            {
                                if (molten_ground->GetDestructibleState() == GO_DESTRUCTIBLE_INTACT)
                                {
                                    me->GetMotionMaster()->MovePoint(POINT_CLAWSHAPER_2, initiatePlanePos[bLeft ? 0 : 1]);
                                }
                                else
                                {
                                    me->GetMotionMaster()->MovePoint(POINT_CLAWSHAPER_2, initiateCurvePos[bLeft ? 0 : 1]);
                                }
                            }
                        }
                        else
                            events.ScheduleEvent(EVENT_CHECK_ENERGY, 1s);
                    }
                    else
                        me->DespawnOrUnsummon();
                break;
            }
        }
    }
};

struct npc_alysrazor_molten_egg : public ScriptedAI
{
    npc_alysrazor_molten_egg(Creature* creature) : ScriptedAI(creature)
    {
        started = false;
    }

    EventMap events;
    bool started;

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        me->SetReactState(REACT_PASSIVE);
        me->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
        me->SetUninteractible(true);
        events.ScheduleEvent(EVENT_EGG_EXPLOSION, 3500ms);
        started = true;
    }

    void UpdateAI(uint32 diff) override
    {
        if (!started)
            return;

        events.Update(diff);

        while (uint32 eventId = events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_EGG_EXPLOSION:
                    DoCast(me, SPELL_EGG_EXPLOSION);
                    events.ScheduleEvent(EVENT_SUMMON_HATCHLING, 5s);
                    break;
                case EVENT_SUMMON_HATCHLING:
                    for (uint8 i = 0, count = urand(2, 3); i < count; ++i)
                        DoCast(me, SPELL_CREATE_PYRESHELL_FRAGMENT, true);
                    DoCast(me, SPELL_SUMMON_HATCHLING);
                    me->DespawnOrUnsummon(500ms);
                    break;
            }
        }
    }
};

// 53898 - Voracious Hatchling
struct npc_alysrazor_voracious_hatchling : public ScriptedAI
{
    npc_alysrazor_voracious_hatchling(Creature* creature) : ScriptedAI(creature)
    {
        me->ApplySpellImmune(0, IMMUNITY_EFFECT, SPELL_EFFECT_KNOCK_BACK, true);
        me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_GRIP, true);
        me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_STUN, true);
        me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_FEAR, true);
        me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_ROOT, true);
        me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_FREEZE, true);
        me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_POLYMORPH, true);
        me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_HORROR, true);
        me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_SAPPED, true);
        me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_CHARM, true);
        me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_DISORIENTED, true);
        me->ApplySpellImmune(0, IMMUNITY_STATE, SPELL_AURA_MOD_CONFUSE, true);
        me->ApplySpellImmune(0, IMMUNITY_STATE, SPELL_AURA_MOD_TAUNT, true);
        me->ApplySpellImmune(0, IMMUNITY_EFFECT, SPELL_EFFECT_ATTACK_ME, true);
        _instance = me->GetInstanceScript();
        bDespawn = false;
    }

    EventMap events;
    InstanceScript* _instance;
    bool bDespawn;

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        me->ModifyAuraState(AURA_STATE_RAID_ENCOUNTER, true);
        if (Unit* pTarget = me->SelectNearestPlayer(300.0f))
        {
            AttackStart(pTarget);
            DoCast(pTarget, SPELL_IMPRINTED);
            pTarget->CastSpell(me, SPELL_IMPRINTED_TAUNT, true);
            events.ScheduleEvent(EVENT_EAT_WORM, 1s);
            events.ScheduleEvent(EVENT_HUNGRY, 9s);
            events.ScheduleEvent(EVENT_GUSHING_WOUND, 15s);
        }
    }

    void UpdateAI(uint32 diff) override
    {
        if (bDespawn)
            return;

        if (!bDespawn)
        {
            if (_instance)
                if (_instance->GetBossState(DATA_ALYSRAZOR) != IN_PROGRESS)
                {
                    bDespawn = true;
                    me->DespawnOrUnsummon(500ms);
                    return;
                }
        }

        if (!UpdateVictim())
            return;

        events.Update(diff);

        while (uint32 eventId = events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_GUSHING_WOUND:
                    // The reference had the cast commented out and fell through into EVENT_EAT_WORM, scheduling it twice
                    DoCastVictim(SPELL_GUSHING_WOUND);
                    events.ScheduleEvent(EVENT_GUSHING_WOUND, 60s);
                    break;
                case EVENT_EAT_WORM:
                    if (Creature* pWorm = me->FindNearestCreature(NPC_PLUMP_LAVA_WORM, 5.0f, true))
                    {
                        pWorm->DespawnOrUnsummon();

                        DoCast(me, SPELL_SETIATED, true);

                        if (me->HasAura(SPELL_HUNGRY))
                            me->RemoveAura(SPELL_HUNGRY);
                        if (me->HasAura(SPELL_TANTRUM))
                            me->RemoveAura(SPELL_TANTRUM);
                    }
                    events.ScheduleEvent(EVENT_EAT_WORM, 1s);
                    break;
                case EVENT_HUNGRY:
                    if (!me->HasAura(SPELL_SETIATED))
                        if (!me->HasAura(SPELL_HUNGRY))
                            DoCast(me, SPELL_HUNGRY, true);
                    events.ScheduleEvent(EVENT_HUNGRY, 2s);
                    break;
            }
        }
    }
};

struct npc_alysrazor_plump_lava_worm : public ScriptedAI
{
    npc_alysrazor_plump_lava_worm(Creature* creature) : ScriptedAI(creature)
    {
        me->SetReactState(REACT_PASSIVE);
        me->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
        me->SetUninteractible(true);
    }

    EventMap events;

    void Reset() override
    {
        events.Reset();
    }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        DoCast(me, SPELL_LAVA_SPEW);
        events.ScheduleEvent(EVENT_ROTATE, 4s);
    }

    void UpdateAI(uint32 diff) override
    {
        events.Update(diff);

        while (uint32 eventId = events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_ROTATE:
                {
                    float curr_o = me->GetOrientation();
                    curr_o += 1.00f;
                    me->SetOrientation(curr_o);
                    me->UpdateOrientation(curr_o);
                    events.ScheduleEvent(EVENT_ROTATE, 200ms);
                    break;
                }
            }
        }
    }
};

// 53089 - Molten Feather
struct npc_alysrazor_molten_feather : public ScriptedAI
{
    npc_alysrazor_molten_feather(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript()) { }

    bool OnGossipHello(Player* player) override
    {
        CloseGossipMenuFor(player);
        if (!_instance || _instance->GetBossState(DATA_ALYSRAZOR) != IN_PROGRESS)
            return true;

        if (player->HasAura(SPELL_WINGS_OF_FLAME_AURA))
            return true;

        // Three feathers give Wings of Flame
        uint8 stacks = 0;
        if (Aura const* aura = player->GetAura(SPELL_MOLTEN_FEATHER))
            stacks = aura->GetStackAmount();

        if (stacks < 3)
            player->CastSpell(player, SPELL_MOLTEN_FEATHER, true);

        player->SetPower(POWER_ALTERNATE_POWER, stacks + 1);

        if (stacks >= 2)
            player->CastSpell(player, SPELL_WINGS_OF_FLAME, true);

        me->DespawnOrUnsummon();
        return true;
    }

    void UpdateAI(uint32 /*diff*/) override { }

private:
    InstanceScript* _instance;
};

struct npc_alysrazor_herald_of_the_burning_end : public ScriptedAI
{
    npc_alysrazor_herald_of_the_burning_end(Creature* creature) : ScriptedAI(creature)
    {
        me->SetReactState(REACT_PASSIVE);
        me->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
        me->SetUninteractible(true);
    }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        DoCast(me, SPELL_RITUAL_OF_THE_FLAME, true);
        DoCast(me, SPELL_CATACLYSM_1);
    }
};

struct npc_alysrazor_molten_meteor : public ScriptedAI
{
    npc_alysrazor_molten_meteor(Creature* creature) : ScriptedAI(creature)
    {
        me->ApplySpellImmune(0, IMMUNITY_EFFECT, SPELL_EFFECT_KNOCK_BACK, true);
        me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_GRIP, true);
        me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_STUN, true);
        me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_FEAR, true);
        me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_ROOT, true);
        me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_FREEZE, true);
        me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_POLYMORPH, true);
        me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_HORROR, true);
        me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_SAPPED, true);
        me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_CHARM, true);
        me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_DISORIENTED, true);
        me->ApplySpellImmune(0, IMMUNITY_STATE, SPELL_AURA_MOD_CONFUSE, true);
        _instance = me->GetInstanceScript();
        me->SetSpeedRate(MOVE_RUN, 0.3f);
        me->SetSpeedRate(MOVE_WALK, 0.3f);
        me->SetReactState(REACT_PASSIVE);
        if (me->GetEntry() == NPC_MOLTEN_METEOR_2)
        {
            me->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
            me->SetUninteractible(true);
        }
    }

    void IsSummonedBy(WorldObject* /*owner*/) override
    {
        if (me->GetEntry() == NPC_MOLTEN_METEOR_1)
        {
            DoCast(me, SPELL_METEORIC_IMPACT, true);
            me->GetMotionMaster()->MovePoint(POINT_METEOR, meteorPos[urand(0, 6)]);
        }
        /*if (me->GetEntry() == NPC_MOLTEN_METEOR_1)
        {
            DoCast(me, SPELL_METEORIC_IMPACT, true);
        }*/
    }

    void Reset() override
    {
        DoCast(me, ((me->GetEntry() == NPC_MOLTEN_METEOR_2) ? SPELL_MOLTER_METEOR_AURA_2 : SPELL_MOLTEN_METEOR_AURA_1), true);
    }

    void JustDied(Unit* /*killer*/) override
    {
        if (me->GetEntry() == NPC_MOLTEN_METEOR_1)
        {
            DoCast(me, SPELL_MOLTEN_METEOR_DEATH, true);
            me->DespawnOrUnsummon(500ms);
        }
    }

    void MovementInform(uint32 type, uint32 data) override
    {
        if (me->GetEntry() == NPC_MOLTEN_METEOR_1)
        {
            if (type == POINT_MOTION_TYPE)
                if (data == POINT_METEOR)
                    me->DespawnOrUnsummon(500ms);
        }
    }

    void UpdateAI(uint32 /*diff*/) override
    {
        if (_instance)
            if (_instance->GetBossState(DATA_ALYSRAZOR) != IN_PROGRESS)
                me->DespawnOrUnsummon();
    }

private:
    InstanceScript* _instance;
};

class spell_alysrazor_harsh_winds : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        if (!GetCaster())
            return;

        targets.remove_if(PositionCheck(GetCaster()));
    }

    void Register() override
    {
        // 100640 EFFECT_0 targets TARGET_SRC_CASTER / TARGET_UNIT_SRC_AREA_ENTRY (SpellEffect.db2, 7.3.5.26972)
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_alysrazor_harsh_winds::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENTRY);
    }

private:
    class PositionCheck
    {
        public:
            PositionCheck(Unit* caster) : _caster(caster) {}

            bool operator()(WorldObject* unit)
            {
               return (_caster->GetDistance2d(unit) <= 60.0f);
            }

            private:
                Unit* _caster;
        };
};

class spell_alysrazor_molten_feather : public AuraScript
{
    void OnRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        Unit* target = GetTarget();

        //target->SetPower(POWER_ALTERNATE_POWER, 0);

        target->RemoveAura(SPELL_MOLTEN_FEATHER_PRI);
        target->RemoveAura(SPELL_MOLTEN_FEATHER_MAG);
        target->RemoveAura(SPELL_MOLTEN_FEATHER_WARR);
        target->RemoveAura(SPELL_MOLTEN_FEATHER_WARL);
        target->RemoveAura(SPELL_MOLTEN_FEATHER_SHAM);
        target->RemoveAura(SPELL_MOLTEN_FEATHER_DRU);
        target->RemoveAura(SPELL_MOLTEN_FEATHER_HUN);
        target->RemoveAura(SPELL_MOLTEN_FEATHER_PAL);
        target->RemoveAura(SPELL_MOLTEN_FEATHER_ROG);
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_alysrazor_molten_feather::OnRemove, EFFECT_1, SPELL_AURA_MOD_INCREASE_SPEED, AURA_EFFECT_HANDLE_REAL);
    }
};

class spell_alysrazor_molten_feather_script : public SpellScript
{
    void HandleScript(SpellEffIndex /*effIndex*/)
    {
        if (!GetCaster() || !GetHitUnit())
            return;

        if (!GetHitUnit()->IsPlayer())
            return;

        uint32 auraId = 0;
        switch (GetHitUnit()->GetClass())
        {
            case CLASS_PRIEST:          auraId = SPELL_MOLTEN_FEATHER_PRI;      break;
            case CLASS_MAGE:            auraId = SPELL_MOLTEN_FEATHER_MAG;      break;
            case CLASS_WARRIOR:         auraId = SPELL_MOLTEN_FEATHER_WARR;     break;
            case CLASS_WARLOCK:         auraId = SPELL_MOLTEN_FEATHER_WARL;     break;
            case CLASS_SHAMAN:          auraId = SPELL_MOLTEN_FEATHER_SHAM;     break;
            case CLASS_DRUID:           auraId = SPELL_MOLTEN_FEATHER_DRU;      break;
            case CLASS_HUNTER:          auraId = SPELL_MOLTEN_FEATHER_HUN;      break;
            case CLASS_PALADIN:         auraId = SPELL_MOLTEN_FEATHER_PAL;      break;
            case CLASS_ROGUE:           auraId = SPELL_MOLTEN_FEATHER_ROG;      break;
        }

        if (auraId)
            GetHitUnit()->CastSpell(GetHitUnit(), auraId, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_alysrazor_molten_feather_script::HandleScript, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

class spell_alysrazor_cataclysm : public SpellScript
{
    void HandleScript()
    {
        if (!GetCaster())
            return;

        GetCaster()->CastSpell(GetCaster(), SPELL_MOLTEN_METEOR_MISSILE, true);
        //GetCaster()->CastSpell(GetCaster(), SPELL_MOLTEN_METEOR_DEATH, true);
        if (GetCaster()->ToCreature())
            GetCaster()->ToCreature()->DespawnOrUnsummon(1s);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_alysrazor_cataclysm::HandleScript);
    }
};

class spell_alysrazor_firestorm : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        if (!GetCaster())
            return;

        std::list<GameObject*> blockList;
        GetCaster()->GetGameObjectListWithEntryInGrid(blockList, GO_MOLTEN_METEOR, 100.0f);

        if (blockList.empty())
            return;

        targets.remove_if(PositionCheck(GetCaster(), blockList));
    }

    void Register() override
    {
        // 100745 EFFECT_0 targets TARGET_SRC_CASTER / TARGET_UNIT_SRC_AREA_ENTRY (SpellEffect.db2, 7.3.5.26972)
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_alysrazor_firestorm::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENTRY);
    }

private:
    class PositionCheck
    {
        public:
            PositionCheck(Unit* caster, std::list<GameObject*> blist) : _caster(caster), _blockList(blist) {}

            bool operator()(WorldObject* unit)
            {
                for (std::list<GameObject*>::const_iterator itr = _blockList.begin(); itr != _blockList.end(); ++itr)
                    if (!(*itr)->IsInvisibleDueToDespawn(unit))
                        if ((*itr)->IsInBetween(_caster, unit, 12.0f))
                            return true;

                return false;
            }

            private:
                Unit* _caster;
                std::list<GameObject*> _blockList;
    };
};

enum MajordomoIntro
{
    SPELL_VOLCANO_TREMBLING_GROUND      = 98402,
    SPELL_SACRIFICE_TO_FLAME            = 100558,

    DISPLAY_MAJORDOMO_HAWK              = 38012,
    DISPLAY_MAJORDOMO                   = 37953,

    EVENT_INTRO_ROOT_PLAYERS            = 1,
    EVENT_INTRO_SACRIFICE_DRUIDS,
    EVENT_INTRO_FLY_AWAY,
    EVENT_INTRO_SUMMON_ALYSRAZOR,
    EVENT_INTRO_BREAK_VOLCANO,

    POINT_INTRO_VOLCANO                 = 1,
    POINT_INTRO_RELEASE                 = 2
};

Position const MajordomoVolcanoPos = { 77.05f, -379.10f, 135.54f, 0.0f };
Position const MajordomoReleasePos = { 117.96f, -422.2151f, 184.279f, 0.0f };
Position const MajordomoFlyAwayHomePos = { 134.79f, -447.93f, 267.67f, 0.0f };
Position const AlysrazorSummonPos = { 108.0f, -408.306f, 21.55f, 0.0f };

// 54015 - Majordomo Staghelm (Alysrazor's volcano): engaging him starts the release of Alysrazor
struct npc_majordomo_staghelm : public ScriptedAI
{
    npc_majordomo_staghelm(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript()) { }

    void Reset() override
    {
        _events.Reset();
        if (_instance && (_instance->GetBossState(DATA_ALYSRAZOR) == DONE || _instance->GetData(DATA_MAJORDOMO_ALYSRAZOR) == DONE))
        {
            me->DespawnOrUnsummon();
            return;
        }

        if (GameObject* volcano = me->FindNearestGameObject(GO_VOLCANO, 300.0f))
            volcano->SetDestructibleState(GO_DESTRUCTIBLE_INTACT);
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.Reset();
        DoZoneInCombat();
        _events.ScheduleEvent(EVENT_INTRO_ROOT_PLAYERS, 2s);
        _events.ScheduleEvent(EVENT_INTRO_SACRIFICE_DRUIDS, 5s);
        _events.ScheduleEvent(EVENT_INTRO_FLY_AWAY, 15s);
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        if (damage >= me->GetHealth())
            damage = me->GetHealth() - 1;
    }

    void JustReachedHome() override
    {
        // Wiped during the speech: put the captive druids back
        me->SetDisplayId(DISPLAY_MAJORDOMO);
        me->SetCanFly(false);
        me->SetDisableGravity(false);

        std::list<Creature*> druids;
        me->GetCreatureListWithEntryInGrid(druids, NPC_CAPTIVE_DRUID_OF_THE_TALON, 200.0f);
        for (Creature* druid : druids)
            druid->Respawn();
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type != POINT_MOTION_TYPE)
            return;

        switch (id)
        {
            case POINT_INTRO_VOLCANO:
                _events.ScheduleEvent(EVENT_INTRO_SUMMON_ALYSRAZOR, 100ms);
                break;
            case POINT_INTRO_RELEASE:
                if (Creature* alysrazor = me->FindNearestCreature(NPC_ALYSRAZOR, 300.0f))
                    if (alysrazor->IsAIEnabled())
                        alysrazor->AI()->DoAction(ACTION_LAUNCH_EVENT_ALYSRAZOR);
                me->DespawnOrUnsummon(10s);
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
                case EVENT_INTRO_ROOT_PLAYERS:
                {
                    std::list<Player*> players;
                    me->GetPlayerListInGrid(players, 100.0f);
                    for (Player* player : players)
                        player->CastSpell(player, SPELL_SMOULDERING_ROOTS, true);
                    break;
                }
                case EVENT_INTRO_SACRIFICE_DRUIDS:
                {
                    std::list<Creature*> druids;
                    me->GetCreatureListWithEntryInGrid(druids, NPC_CAPTIVE_DRUID_OF_THE_TALON, 200.0f);
                    for (Creature* druid : druids)
                        me->CastSpell(druid, SPELL_SACRIFICE_TO_FLAME, true);
                    break;
                }
                case EVENT_INTRO_FLY_AWAY:
                    // He leaves the fight and flies to the volcano
                    me->CombatStop(true);
                    me->SetReactState(REACT_PASSIVE);
                    me->SetImmuneToPC(true);
                    me->SetDisplayId(DISPLAY_MAJORDOMO_HAWK);
                    me->SetCanFly(true);
                    me->SetDisableGravity(true);
                    me->AddUnitState(UNIT_STATE_IGNORE_PATHFINDING);
                    me->GetMotionMaster()->MovePoint(POINT_INTRO_VOLCANO, MajordomoVolcanoPos);
                    break;
                case EVENT_INTRO_SUMMON_ALYSRAZOR:
                {
                    // The world database may already spawn her; never add a second one
                    Creature* alysrazor = me->FindNearestCreature(NPC_ALYSRAZOR, 300.0f);
                    if (!alysrazor)
                        alysrazor = me->SummonCreature(NPC_ALYSRAZOR, AlysrazorSummonPos);
                    if (alysrazor)
                        alysrazor->CastSpell(alysrazor, SPELL_VOLCANO_TREMBLING_GROUND, true);
                    _events.ScheduleEvent(EVENT_INTRO_BREAK_VOLCANO, 100ms);
                    break;
                }
                case EVENT_INTRO_BREAK_VOLCANO:
                    if (_instance)
                        _instance->SetData(DATA_MAJORDOMO_ALYSRAZOR, DONE);
                    me->SetHomePosition(MajordomoFlyAwayHomePos);
                    if (GameObject* volcano = me->FindNearestGameObject(GO_VOLCANO, 300.0f))
                        volcano->SetDestructibleState(GO_DESTRUCTIBLE_DESTROYED);
                    me->SetSpeedRate(MOVE_RUN, 5.0f);
                    me->SetSpeedRate(MOVE_FLIGHT, 5.0f);
                    me->GetMotionMaster()->MovePoint(POINT_INTRO_RELEASE, MajordomoReleasePos);
                    break;
                default:
                    break;
            }
        }

        UpdateVictim();
    }

private:
    InstanceScript* _instance;
    EventMap _events;
};
} // namespace AlysrazorEncounter

void AddSC_boss_alysrazor()
{
    new npc_harbinger_of_flame();
    new npc_blazing_monstrosity();
    new npc_molten_barrage();
    new npc_egg_pile();
    new spell_alysrazor_cosmetic_egg_xplosion();
    new spell_alysrazor_turn_monstrosity();
    new spell_alysrazor_aggro_closest();
    new spell_alysrazor_fieroblast();

    using namespace AlysrazorEncounter;
    RegisterFirelandsAI(npc_majordomo_staghelm);
    RegisterFirelandsAI(boss_alysrazor);
    RegisterFirelandsAI(npc_alysrazor_molten_feather);
    RegisterFirelandsAI(npc_alysrazor_blazing_power);
    RegisterFirelandsAI(npc_alysrazor_incindiary_cloud);
    RegisterFirelandsAI(npc_alysrazor_fiery_vortex);
    RegisterFirelandsAI(npc_alysrazor_fiery_tornado);
    RegisterFirelandsAI(npc_alysrazor_blazing_talon_initiate);
    RegisterFirelandsAI(npc_alysrazor_brushfire);
    RegisterFirelandsAI(npc_alysrazor_blazing_talon_clawshaper);
    RegisterFirelandsAI(npc_alysrazor_molten_egg);
    RegisterFirelandsAI(npc_alysrazor_voracious_hatchling);
    RegisterFirelandsAI(npc_alysrazor_plump_lava_worm);
    RegisterFirelandsAI(npc_alysrazor_herald_of_the_burning_end);
    RegisterFirelandsAI(npc_alysrazor_molten_meteor);
    RegisterSpellScript(spell_alysrazor_harsh_winds);
    RegisterSpellScript(spell_alysrazor_molten_feather);
    RegisterSpellScript(spell_alysrazor_molten_feather_script);
    RegisterSpellScript(spell_alysrazor_cataclysm);
    RegisterSpellScript(spell_alysrazor_firestorm);
}
