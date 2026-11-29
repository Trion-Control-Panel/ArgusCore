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
 * Krasarang Wilds (zone 6134, map 870): In the House of the Red Crane and the Temple of the Red Crane dailies.
 * See pandaria_zone_helpers.h for the partitioning rules every script here follows.
 */

#include "ScriptMgr.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "QuestDef.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "SpellAuraEffects.h"
#include "SpellScript.h"
#include "TemporarySummon.h"
#include "pandaria_zone_helpers.h"

namespace Scripts::Pandaria::KrasarangWilds
{
using Zones::ChallengerAbility;
using Zones::ChallengerTarget;
using Zones::CreditPlayerFrom;
using Zones::DoWithPair;
using Zones::PandariaChallengerAI;

namespace QuestData
{
    // In the House of the Red Crane
    static constexpr uint32 QuestInTheHouseOfTheRedCrane = 30273;
    static constexpr uint32 NpcAnduinEscort             = 66975;
    static constexpr uint32 NpcShaOfDespair             = 59651;
    static constexpr uint32 BroadcastTouchChiJi         = 59163; // "<Reach out to touch Chi-Ji.>"
    static constexpr uint32 GossipActionTouchChiJi      = GOSSIP_ACTION_INFO_DEF + 2;

    // Chasing Hope
    static constexpr uint32 QuestChasingHope            = 30716;
    static constexpr uint32 NpcKillCreditSpiritOfTheCrane = 60487;

    // Students of Chi-Ji
    static constexpr uint32 QuestStudentsOfChiJi        = 30718;
    static constexpr uint32 NpcKillCreditStudentOfChiJi = 60601;

    // Chi Torpedo
    static constexpr uint32 SpellChiTorpedoDamage       = 119520;
}

// The challengers Thelonius sends into the ring of the Temple of the Red Crane, one quest each
struct RedCraneChallenger
{
    uint32 QuestId;
    uint32 Entry;
    Position Spawn;
    std::array<ChallengerAbility, 4> Abilities; // SpellId 0 = unused slot
};

namespace RedCrane
{
    static constexpr Position RingCenter = { -2318.079f, 1449.463f, 29.617f, 0.539766f };

    static constexpr std::array<RedCraneChallenger, 15> Challengers =
    {{
        { 30725, 60530, RingCenter, {{
            { 119007, 3s, 7s, ChallengerTarget::Victim },       // Jab
            { 119008, 6s, 7s, ChallengerTarget::Random } } } },  // Kick
        { 30739, 60545, RingCenter, {{
            { 132095, 3s, 15s, ChallengerTarget::Random },      // Cry Out In Despair
            { 117009, 8s, 15s, ChallengerTarget::Random },      // Sha Blast
            { 117010, 13s, 15s, ChallengerTarget::Random } } } }, // Sha Spike
        { 30727, 60533, RingCenter, {{
            { 119004, 3s, 7s, ChallengerTarget::Random },       // Fierce Jab
            { 119006, 6s, 7s, ChallengerTarget::Random } } } },  // Fierce Kick
        { 30732, 60538, RingCenter, {{
            { 119004, 3s, 15s, ChallengerTarget::Random },      // Fierce Jab
            { 119014, 8s, 15s, ChallengerTarget::Random },      // Fists of Fury
            { 119010, 13s, 15s, ChallengerTarget::Random } } } }, // Vicious Kick
        { 30728, 60534, RingCenter, {{
            { 132165, 3s, 7s, ChallengerTarget::Victim },       // Breath of Fire
            { 119070, 6s, 7s, ChallengerTarget::Random } } } },  // Storm Stout
        { 30737, 60543, RingCenter, {{
            { 119057, 3s, 15s, ChallengerTarget::Random },      // Fat Long-Flop
            { 132165, 8s, 15s, ChallengerTarget::Random },      // Breath of Fire
            { 119070, 13s, 15s, ChallengerTarget::Random } } } }, // Storm Stout
        { 30734, 60540, { -2322.529f, 1624.929f, 0.381f, 5.288279f }, {{
            { 119517, 3s, 18s, ChallengerTarget::Victim },      // Wheelbarrow Roll
            { 119526, 8s, 18s, ChallengerTarget::Random },      // Wheel Punch
            { 67546, 13s, 18s, ChallengerTarget::Random } } } }, // Rolling Throw
        { 30730, 60536, { -2615.302f, 1457.653f, 1.537f, 2.407458f }, {{
            { 90958, 3s, 18s, ChallengerTarget::Self },         // Evasion
            { 119077, 8s, 18s, ChallengerTarget::Random },      // Fluid Like Water
            { 119078, 13s, 18s, ChallengerTarget::Random } } } }, // Still Waters Run Deep
        { 30729, 60535, { -2471.108f, 1594.382f, 0.267f, 5.878917f }, {{
            { 119074, 3s, 7s, ChallengerTarget::Victim },       // Hundred Hand Slap
            { 132218, 8s, 7s, ChallengerTarget::Self } } } },    // Soothing Mist
        { 30731, 60537, { -2473.856f, 1241.124f, 36.133f, 1.293773f }, {{
            { 119500, 3s, 21s, ChallengerTarget::Victim },      // Flying Serpent Kick
            { 119496, 8s, 21s, ChallengerTarget::Random },      // Paw Punch
            { 119498, 15s, 21s, ChallengerTarget::Random } } } }, // Uppercut
        { 30735, 60541, RingCenter, {{
            { 119535, 3s, 12s, ChallengerTarget::Victim },      // Sunflare Kick
            { 119538, 8s, 12s, ChallengerTarget::Random } } } }, // Sunstrike
        { 30726, 60532, { -2502.585f, 1449.352f, 15.786f, 0.030857f }, {{
            { 119018, 3s, 12s, ChallengerTarget::Victim },      // Spinning Crane Kick
            { 119010, 8s, 12s, ChallengerTarget::Random } } } }, // Vicious Kick
        { 30738, 60544, { -2322.529f, 1624.929f, 0.381f, 5.288279f }, {{
            { 119498, 3s, 25s, ChallengerTarget::Victim },      // Uppercut
            { 119018, 8s, 25s, ChallengerTarget::Random },      // Spinning Crane Kick
            { 119074, 13s, 25s, ChallengerTarget::Victim },     // Hundred Hand Slap
            { 119500, 20s, 25s, ChallengerTarget::Random } } } }, // Flying Serpent Kick
        { 30733, 60539, { -2457.983f, 1352.873f, 20.287f, 0.202678f }, {{
            { 119510, 3s, 20s, ChallengerTarget::Victim },      // Pound You
            { 119506, 8s, 20s, ChallengerTarget::Random },      // Kick You
            { 119504, 13s, 20s, ChallengerTarget::Victim } } } }, // Punch You
        { 30736, 60542, { -2473.856f, 1241.124f, 36.133f, 1.293773f }, {{
            { 119498, 3s, 20s, ChallengerTarget::Victim },      // Uppercut
            { 119500, 8s, 20s, ChallengerTarget::Random },      // Flying Serpent Kick
            { 119496, 13s, 20s, ChallengerTarget::Victim } } } } // Paw Punch
    }};

    inline RedCraneChallenger const* FindByEntry(uint32 entry)
    {
        for (RedCraneChallenger const& challenger : Challengers)
            if (challenger.Entry == entry)
                return &challenger;
        return nullptr;
    }

    inline std::vector<ChallengerAbility> AbilitiesOf(uint32 entry)
    {
        std::vector<ChallengerAbility> abilities;
        if (RedCraneChallenger const* challenger = FindByEntry(entry))
            for (ChallengerAbility const& ability : challenger->Abilities)
                if (ability.SpellId)
                    abilities.push_back(ability);
        return abilities;
    }
}

// 60506 - Thelonius: sends the challenger of the accepted Red Crane quest into the ring, for that player only
struct npc_thelonius_red_crane : public ScriptedAI
{
    npc_thelonius_red_crane(Creature* creature) : ScriptedAI(creature) { }

    void OnQuestAccept(Player* player, Quest const* quest) override
    {
        for (RedCraneChallenger const& challenger : RedCrane::Challengers)
            if (challenger.QuestId == quest->GetQuestId())
                player->SummonCreature(challenger.Entry, challenger.Spawn, TEMPSUMMON_TIMED_DESPAWN, 10min, 0, 0, player->GetGUID());
    }
};

// 60530, 60532-60545: a Red Crane challenger, fights the player it was summoned for and yields at 10% health
struct npc_red_crane_challenger : public PandariaChallengerAI
{
    npc_red_crane_challenger(Creature* creature) : PandariaChallengerAI(creature, QuestOf(creature->GetEntry()), creature->GetEntry(), 0,
        RedCrane::AbilitiesOf(creature->GetEntry()), 10, true)
    {
        SetStartOnSummon();
    }

    static uint32 QuestOf(uint32 entry)
    {
        RedCraneChallenger const* challenger = RedCrane::FindByEntry(entry);
        return challenger ? challenger->QuestId : 0;
    }
};

// 60487 - Spirit of the Crane (Chasing Hope: found by speaking to it)
struct npc_spirit_of_the_crane : public ScriptedAI
{
    npc_spirit_of_the_crane(Creature* creature) : ScriptedAI(creature) { }

    bool OnGossipHello(Player* player) override
    {
        if (player->GetQuestStatus(QuestData::QuestChasingHope) != QUEST_STATUS_INCOMPLETE)
            return false;

        CloseGossipMenuFor(player);
        player->KilledMonsterCredit(QuestData::NpcKillCreditSpiritOfTheCrane);
        me->RemoveNpcFlag(UNIT_NPC_FLAG_GOSSIP);
        me->DespawnOrUnsummon(1s);
        return true;
    }
};

// 60601, 60602, 60603 - Student of Chi-Ji (Students of Chi-Ji: a duel, the student yields instead of dying)
struct npc_student_of_chi_ji : public ScriptedAI
{
    npc_student_of_chi_ji(Creature* creature) : ScriptedAI(creature) { }

    void JustEngagedWith(Unit* /*who*/) override
    {
        switch (me->GetEntry())
        {
            case 60601:
                ScheduleAbility(129929, 3s, 7s, false);  // Gift of Chi-Ji
                ScheduleAbility(129919, 6s, 7s, true);   // Blessing of Chi-Ji
                ScheduleAbility(129917, 11s, 7s, false); // Wrath of Chi-Ji
                break;
            case 60602:
                ScheduleAbility(129112, 3s, 15s, false); // Blackout Kick
                ScheduleAbility(119500, 8s, 15s, false); // Flying Serpent Kick
                ScheduleAbility(119007, 13s, 15s, false); // Jab
                break;
            case 60603:
                ScheduleAbility(129636, 3s, 7s, false);  // Mighty Chop
                ScheduleAbility(129869, 6s, 7s, false);  // Strike from the Heavens
                break;
            default:
                break;
        }
    }

    void DamageTaken(Unit* attacker, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        if (_yielded)
        {
            damage = 0;
            return;
        }

        if (damage < me->GetHealth())
            return;

        Player* player = attacker ? attacker->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr;
        if (!player)
            return;

        // a player without the quest kills the student normally; the quest check needs the player, so it is done in the
        // guarded action and the yield itself happens there too
        damage = 0;
        _yielded = true;
        DoWithPair(me, player, [](WorldObject* self, WorldObject* target)
        {
            Creature* student = self->ToCreature();
            Player* duelist = target->ToPlayer();
            if (duelist->GetQuestStatus(QuestData::QuestStudentsOfChiJi) == QUEST_STATUS_INCOMPLETE)
            {
                duelist->KilledMonsterCredit(QuestData::NpcKillCreditStudentOfChiJi);
                student->CombatStop(true);
                student->SetReactState(REACT_PASSIVE);
                student->DespawnOrUnsummon(2s);
            }
            else if (npc_student_of_chi_ji* ai = dynamic_cast<npc_student_of_chi_ji*>(student->AI()))
                ai->_yielded = false;
        });
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        _scheduler.CancelAll();
        _yielded = false;
        ScriptedAI::EnterEvadeMode(why);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _scheduler.Update(diff);
    }

private:
    void ScheduleAbility(uint32 spellId, Milliseconds first, Milliseconds repeat, bool self)
    {
        _scheduler.Schedule(first, [this, spellId, repeat, self](TaskContext task)
        {
            if (me->HasUnitState(UNIT_STATE_CASTING))
            {
                task.Repeat(1s);
                return;
            }

            if (self)
                DoCastSelf(spellId);
            else if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true))
                DoCast(target, spellId);
            task.Repeat(repeat);
        });
    }

    TaskScheduler _scheduler;
    bool _yielded = false;
};

// 59608 - Anduin Wrynn (In the House of the Red Crane: comes along to Chi-Ji)
struct npc_anduin_wrynn_red_crane : public ScriptedAI
{
    npc_anduin_wrynn_red_crane(Creature* creature) : ScriptedAI(creature) { }

    void OnQuestAccept(Player* player, Quest const* quest) override
    {
        if (quest->GetQuestId() == QuestData::QuestInTheHouseOfTheRedCrane)
            player->SummonCreature(QuestData::NpcAnduinEscort, *player, TEMPSUMMON_TIMED_DESPAWN, 30min, 0, 0, player->GetGUID());
    }
};

// 66975 - Anduin Wrynn: follows the player and joins the fight against the Sha of Despair
struct npc_anduin_wrynn_red_crane_escort : public ScriptedAI
{
    npc_anduin_wrynn_red_crane_escort(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(WorldObject* summoner) override
    {
        Player* player = summoner->ToPlayer();
        if (!player)
            return;

        _playerGuid = player->GetGUID();
        me->GetMotionMaster()->MoveFollow(player, 2.0f, float(M_PI / 2));

        _scheduler.Schedule(1s, [this](TaskContext task)
        {
            Player* owner = ObjectAccessor::GetPlayer(*me, _playerGuid);
            if (!owner)
            {
                me->DespawnOrUnsummon();
                return;
            }

            DoWithPair(me, owner, [](WorldObject* self, WorldObject* target)
            {
                Creature* anduin = self->ToCreature();
                Player* player = target->ToPlayer();
                if (player->GetQuestStatus(QuestData::QuestInTheHouseOfTheRedCrane) != QUEST_STATUS_INCOMPLETE)
                {
                    anduin->DespawnOrUnsummon(2s);
                    return;
                }

                Unit* victim = player->GetVictim();
                if (victim && victim->GetEntry() == QuestData::NpcShaOfDespair && !anduin->IsInCombat())
                    anduin->AI()->AttackStart(victim);
            });
            task.Repeat();
        });
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        ScriptedAI::EnterEvadeMode(why);
        if (Player* player = ObjectAccessor::GetPlayer(*me, _playerGuid))
            me->GetMotionMaster()->MoveFollow(player, 2.0f, float(M_PI / 2));
    }

    void UpdateAI(uint32 diff) override
    {
        _scheduler.Update(diff);

        if (!UpdateVictim())
            return;
    }

private:
    TaskScheduler _scheduler;
    ObjectGuid _playerGuid;
};

// 59653 - Chi-Ji: touching Chi-Ji calls out the Sha of Despair, for that player only
struct npc_chi_ji_red_crane : public ScriptedAI
{
    npc_chi_ji_red_crane(Creature* creature) : ScriptedAI(creature) { }

    bool OnGossipHello(Player* player) override
    {
        if (player->GetQuestStatus(QuestData::QuestInTheHouseOfTheRedCrane) != QUEST_STATUS_INCOMPLETE)
            return false;

        Zones::SendGossipWithOption(player, me, QuestData::BroadcastTouchChiJi, QuestData::GossipActionTouchChiJi);
        return true;
    }

    bool OnGossipSelect(Player* player, uint32 /*menuId*/, uint32 gossipListId) override
    {
        if (!Zones::IsGossipOption(player, gossipListId, QuestData::BroadcastTouchChiJi, QuestData::GossipActionTouchChiJi))
            return false;

        CloseGossipMenuFor(player);
        if (player->GetQuestStatus(QuestData::QuestInTheHouseOfTheRedCrane) == QUEST_STATUS_INCOMPLETE)
            player->SummonCreature(QuestData::NpcShaOfDespair, *me, TEMPSUMMON_TIMED_OR_DEAD_DESPAWN, 5min, 0, 0, player->GetGUID());
        return true;
    }
};

// 119539 - Chi Torpedo: the periodic damage goes to the caster's victim, not to the caster
class spell_chi_torpedo_periodic : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ QuestData::SpellChiTorpedoDamage });
    }

    void OnTick(AuraEffect const* /*aurEff*/)
    {
        PreventDefaultAction();

        if (Unit* caster = GetCaster())
            if (Unit* victim = caster->GetVictim())
                caster->CastSpell(victim, QuestData::SpellChiTorpedoDamage, true);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_chi_torpedo_periodic::OnTick, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    }
};
}

void AddSC_zone_krasarang_wilds()
{
    using namespace Scripts::Pandaria::KrasarangWilds;

    RegisterCreatureAI(npc_thelonius_red_crane);
    RegisterCreatureAI(npc_red_crane_challenger);
    RegisterCreatureAI(npc_spirit_of_the_crane);
    RegisterCreatureAI(npc_student_of_chi_ji);
    RegisterCreatureAI(npc_anduin_wrynn_red_crane);
    RegisterCreatureAI(npc_anduin_wrynn_red_crane_escort);
    RegisterCreatureAI(npc_chi_ji_red_crane);
    RegisterSpellScript(spell_chi_torpedo_periodic);
}
