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

#ifndef FIRELANDS_H_
#define FIRELANDS_H_

#include "CreatureAIImpl.h"
#include "EventProcessor.h"
#include "ScriptedCreature.h"

class Creature;

#define DataHeader "FL"
#define FirelandsScriptName "instance_firelands"

uint32 const EncounterCount = 7;

enum FLDataTypes
{
    // Encounters
    DATA_BETH_TILAC             = 0,
    DATA_LORD_RHYOLITH          = 1,
    DATA_SHANNOX                = 2,
    DATA_ALYSRAZOR              = 3,
    DATA_BALEROC                = 4,
    DATA_MAJORDOMO_STAGHELM     = 5,
    DATA_RAGNAROS               = 6,

    // Tracked creatures
    DATA_RIPLIMB,
    DATA_RAGEFACE,
    DATA_KAR_THE_EVERBURNING,

    // Tracked gameobjects
    DATA_SULFURON_BRIDGE,
    DATA_RAGNAROS_PLATFORM,

    // Values
    DATA_RHYOLITH_HEALTH_SHARED,    // Lord Rhyolith's legs share one health pool
    DATA_PORTALS_EVENT,             // Branch of Nordrassil opened the Circle of Thorns portals (legendary staff questline)
    DATA_MAJORDOMO_ALYSRAZOR        // Majordomo Staghelm flew away to release Alysrazor
};

enum FLCreatureIds
{
    // Bosses
    NPC_SHANNOX                     = 53691,
    NPC_LORD_RHYOLITH               = 52558,
    NPC_BETH_TILAC                  = 52498,
    NPC_ALYSRAZOR                   = 52530,
    NPC_BALEROC                     = 53494,
    NPC_MAJORDOMO_STAGHELM          = 52571,
    NPC_RAGNAROS                    = 52409,

    // Shannox
    NPC_RAGEFACE                    = 53695,
    NPC_RIPLIMB                     = 53694,

    // Trash
    NPC_KAR_THE_EVERBURNING         = 53616,

    // Alysrazor
    NPC_BLAZING_MONSTROSITY_LEFT    = 53786,
    NPC_BLAZING_MONSTROSITY_RIGHT   = 53791,
    NPC_EGG_PILE                    = 53795,
    NPC_HARBINGER_OF_FLAME          = 53793,
    NPC_MOLTEN_EGG_TRASH            = 53914,
    NPC_SMOULDERING_HATCHLING       = 53794,

    // Baleroc
    NPC_MAGMA_CONDUIT               = 54145,
    NPC_MAGMAKIN                    = 54144,

    // Ragnaros
    NPC_SULFURAS_SMASH              = 53268,
    NPC_MAGMA_TRAP                  = 53086,
    NPC_LAVA_WAVE                   = 53363,
    NPC_SPLITTING_BLOW              = 53393,
    NPC_ENGULFING_FLAMES            = 53485,
    NPC_MOLTEN_SEED                 = 53186,
    NPC_LAVA_SCION                  = 53231,
    NPC_SON_OF_FLAME                = 53140,
    NPC_LIVING_METEOR               = 53500,
    NPC_MOLTEN_ELEMENTAL            = 53189,
    NPC_SULFURAS                    = 53420,
    NPC_ENTRAPPING_ROOTS            = 54074,
    NPC_DREADFLAME                  = 54127,
    NPC_CLOUDBURST                  = 54147,
    NPC_DREADFLAME_SPAWN            = 54203,
    NPC_BREATH_OF_FROST             = 53953,
    NPC_HAMUUL                      = 54109,
    NPC_MALFURION                   = 54110,
    NPC_CENARIUS                    = 53872,
    NPC_HEART_OF_RAGNAROS           = 54293,

    // Legendary staff questline
    NPC_CIRCLE_OF_THORNS_PORTAL     = 54247,
    NPC_DULL_RHYOLITH_FOCUS         = 53951,
    NPC_DULL_EMBERSTONE_FOCUS       = 53968,
    NPC_DULL_CHITINOUS_FOCUS        = 53970,
    NPC_DULL_PYRESHELL_FOCUS        = 53963,
    NPC_CHARGED_RHYOLITH_FOCUS      = 53955,
    NPC_CHARGED_EMBERSTONE_FOCUS    = 53969,
    NPC_CHARGED_CHITINOUS_FOCUS     = 53971,
    NPC_CHARGED_PYRESHELL_FOCUS     = 53967
};

enum GameobjectIds
{
    GO_BALEROC_FIREWALL             = 209066,
    GO_CIRCLE_OF_THORNS_PORTAL      = 209098,
    GO_BRIDGE_OF_RHYOLITH           = 209255,
    GO_RAID_BRIDGE_FORMING          = 209277,
    GO_RAGNAROS_PLATFORM            = 208835, // destructible, heroic
    GO_STICKY_WEB                   = 208877,
    GO_MOLTEN_METEOR                = 208966,
    GO_FIRE_WALL_FENDRAL            = 208906,
    GO_CACHE_OF_THE_FIRELORD        = 208967,
    GO_CACHE_OF_THE_FIRELORD_H      = 209261,
    GO_SULFURON_BRIDGE              = 209251,
    GO_RAGNAROS_DOOR                = 209073,
    GO_VOLCANO                      = 209253,
    GO_MOLTEN_GROUND                = 209252,

    // Legendary staff questline
    GO_RHYOLITH_FRAGMENT            = 209033,
    GO_EMBERSTONE_FRAGMENT          = 209035,
    GO_PYRESHELL_FRAGMENT           = 209036,
    GO_OBSIDIAN_FLECKED_CHITIN      = 209037
};

enum FirelandsSpells
{
    SPELL_SMOULDERING_1                         = 101089,
    SPELL_SMOULDERING_2                         = 101092,

    // Legendary staff questline: the bosses leave the fragments the quest needs
    SPELL_CREATE_EMBERSTONE_FRAGMENT            = 100518,
    SPELL_CREATE_PYRESHELL_FRAGMENT             = 100519,
    SPELL_CREATE_CHITINOUS_FRAGMENT             = 100520,
    SPELL_TRANSFORM_CHARGED_RHYOLITH_FOCUS      = 100477,
    SPELL_TRANSFORM_CHARGED_EMBERSTONE_FOCUS    = 100496,
    SPELL_TRANSFORM_CHARGED_PYRESHELL_FOCUS     = 100497,
    SPELL_TRANSFORM_CHARGED_CHITINOUS_FOCUS     = 100498,
    SPELL_LEGENDARY_PORTAL_OPENING              = 101029
};

enum FirelandsQuests
{
    QUEST_HEART_OF_FLAME_A          = 29307,
    QUEST_HEART_OF_FLAME_H          = 29308
};

enum FirelandsMisc
{
    EVENT_PORTALS                   = 28888, // Branch of Nordrassil used at the Circle of Thorns
    ACTION_LAUNCH_EVENT_ALYSRAZOR   = 0,
    ACTION_MAJORDOMO_BALEROC_DIED   = 2  // Majordomo Staghelm speaks once Baleroc is dead
};

class DelayedAttackStartEvent : public BasicEvent
{
    public:
        DelayedAttackStartEvent(Creature* owner) : _owner(owner) { }

        bool Execute(uint64 /*e_time*/, uint32 /*p_time*/) override;

    private:
        Creature* _owner;
};

class DelayedSpellCastEvent : public BasicEvent
{
    public:
        DelayedSpellCastEvent(Creature* owner, Unit* target, uint32 spellId, bool triggered) : _owner(owner), _target(target), _spellId(spellId), _triggered(triggered) { }

        bool Execute(uint64 /*e_time*/, uint32 /*p_time*/) override;

    private:
        Creature* _owner;
        Unit* _target;
        uint32 _spellId;
        bool _triggered;
};

class PlayerCheck
{
    public:
        bool operator()(WorldObject* object) const
        {
            return object->GetTypeId() != TYPEID_PLAYER;
        }
};

struct firelands_bossAI : public BossAI
{
    firelands_bossAI(Creature* creature, uint32 bossId) : BossAI(creature, bossId) { }

    void JustEngagedWith(Unit* target) override;
    void JustDied(Unit* killer) override;
    void EnterEvadeMode(EvadeReason why) override;
};

// Heart of Flame (legendary staff): every boss checks the raid for the quest when it dies
void CastFirelandsSmouldering(Creature* boss);

template<typename AI>
inline AI* GetFirelandsAI(Creature* creature)
{
    return GetInstanceAI<AI>(creature, FirelandsScriptName);
}

#define RegisterFirelandsAI(AI) RegisterCreatureAIWithFactory(AI, GetFirelandsAI)

#endif // FIRELANDS_H_
