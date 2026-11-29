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
 * Kun-Lai Summit (zone 5841, map 870): the White Tiger Temple trials (Round 1 to Round 4), whose opponents Xuen sends into
 * the arena. See pandaria_zone_helpers.h for the partitioning rules every script here follows.
 */

#include "ScriptMgr.h"
#include "Player.h"
#include "QuestDef.h"
#include "ScriptedCreature.h"
#include "TemporarySummon.h"
#include "pandaria_zone_helpers.h"

namespace Scripts::Pandaria::KunLaiSummit
{
using Zones::ChallengerAbility;
using Zones::ChallengerTarget;
using Zones::PandariaChallengerAI;

static constexpr uint32 BroadcastIChallengeYou = 64676; // "I challenge you."

// One White Tiger Temple opponent: the trial quest, where Xuen calls it in, and its abilities
struct WhiteTigerOpponent
{
    uint32 QuestId;
    uint32 Entry;
    Position Spawn;
    std::array<ChallengerAbility, 3> Abilities; // SpellId 0 = unused slot
};

namespace WhiteTiger
{
    static constexpr Position RoundOne = { 3455.440f, 396.495f, 587.990f, 3.534870f };
    static constexpr Position RoundTwo = { 3727.387f, 354.103f, 596.644f, 2.873523f };
    static constexpr Position RoundThree = { 3678.923f, 668.206f, 636.749f, 4.385365f };
    static constexpr Position RoundFour = { 3795.768f, 533.490f, 639.007f, 2.990473f };

    static constexpr std::array<WhiteTigerOpponent, 11> Opponents =
    {{
        // Round 1: The Streetfighter
        { 30880, 60994, RoundOne, {{
            { 115008, 3s, 28s, ChallengerTarget::Victim },      // Chi Torpedo
            { 5164, 12s, 28s, ChallengerTarget::Random },       // Knockdown
            { 118593, 23s, 28s, ChallengerTarget::Random } } } }, // Spinning Crane Kick
        // Round 1: Brewmaster Chani
        { 30879, 60996, RoundOne, {{
            { 118256, 3s, 18s, ChallengerTarget::Victim },      // Bitter Brew
            { 125899, 12s, 18s, ChallengerTarget::Random } } } }, // The Steamer
        // Round 2: Kang Bramblestaff
        { 30882, 60978, RoundTwo, {{
            { 118505, 3s, 25s, ChallengerTarget::Victim },      // Death From Above
            { 5164, 12s, 25s, ChallengerTarget::Random },       // Knockdown
            { 118503, 20s, 25s, ChallengerTarget::Self } } } },  // Whirlwind
        // Round 2: Clever Ashyo & Ken-Ken
        { 30881, 60980, RoundTwo, {{
            { 119796, 3s, 18s, ChallengerTarget::Self },        // Summon Healing Sphere
            { 39207, 12s, 18s, ChallengerTarget::Random } } } }, // Water Spout
        { 30881, 60979, { 3732.874f, 356.998f, 596.645f, 3.010161f }, {{
            { 59697, 3s, 18s, ChallengerTarget::Self },         // Enrage
            { 118645, 12s, 18s, ChallengerTarget::Random } } } }, // Ken-Ken Rampage
        // Round 3: The Wrestler
        { 30883, 60997, RoundThree, {{
            { 118647, 3s, 25s, ChallengerTarget::Victim },      // Grapple Opponent
            { 125943, 12s, 25s, ChallengerTarget::Victim },     // Sling Sweat
            { 118676, 43s, 50s, ChallengerTarget::Self } } } },  // Vulnerable
        // Round 3: Master Boom Boom
        { 30885, 61013, RoundThree, {{
            { 119691, 3s, 18s, ChallengerTarget::Victim },      // Heavy Dynamite
            { 118402, 12s, 18s, ChallengerTarget::Victim } } } }, // Toss a Boom Boom
        // Round 4: Master Windfur
        { 30902, 61012, RoundFour, {{
            { 113504, 3s, 18s, ChallengerTarget::Victim },      // Wind Sword
            { 105497, 12s, 18s, ChallengerTarget::Victim } } } }, // Windfur Punch
        // Round 4: The P.U.G.
        { 30907, 61006, RoundFour, {{
            { 32731, 3s, 25s, ChallengerTarget::Self },         // Flay
            { 125954, 12s, 25s, ChallengerTarget::Random },     // Full-Contact Intervene
            { 125971, 18s, 25s, ChallengerTarget::Random } } } }, // Ground Pummel
        { 30907, 61004, { 3794.767f, 524.924f, 639.007f, 2.990473f }, {{
            { 118631, 3s, 25s, ChallengerTarget::Self },        // Healiss Oil
            { 16568, 18s, 25s, ChallengerTarget::Random } } } }, // Mind Flay
        { 30907, 61007, { 3796.669f, 542.368f, 639.007f, 2.990473f }, {{
            { 9591, 3s, 25s, ChallengerTarget::Victim },        // Acid Spit
            { 75360, 12s, 25s, ChallengerTarget::Victim },      // Backstab
            { 124951, 18s, 25s, ChallengerTarget::Random } } } } // Vile Spittle
    }};

    inline WhiteTigerOpponent const* FindByEntry(uint32 entry)
    {
        for (WhiteTigerOpponent const& opponent : Opponents)
            if (opponent.Entry == entry)
                return &opponent;
        return nullptr;
    }

    inline uint32 QuestOf(uint32 entry)
    {
        WhiteTigerOpponent const* opponent = FindByEntry(entry);
        return opponent ? opponent->QuestId : 0;
    }

    inline std::vector<ChallengerAbility> AbilitiesOf(uint32 entry)
    {
        std::vector<ChallengerAbility> abilities;
        if (WhiteTigerOpponent const* opponent = FindByEntry(entry))
            for (ChallengerAbility const& ability : opponent->Abilities)
                if (ability.SpellId)
                    abilities.push_back(ability);
        return abilities;
    }
}

// 60968 - Xuen: calls the opponents of the accepted trial into the arena, for that player only
struct npc_xuen_white_tiger_trials : public ScriptedAI
{
    npc_xuen_white_tiger_trials(Creature* creature) : ScriptedAI(creature) { }

    void OnQuestAccept(Player* player, Quest const* quest) override
    {
        for (WhiteTigerOpponent const& opponent : WhiteTiger::Opponents)
            if (opponent.QuestId == quest->GetQuestId())
                player->SummonCreature(opponent.Entry, opponent.Spawn, TEMPSUMMON_TIMED_DESPAWN, 10min, 0, 0, player->GetGUID());
    }
};

// 60978-60980, 60994, 60996, 60997, 61004, 61006, 61007, 61012, 61013: a White Tiger Temple opponent. A summoned one
// fights the player it was called for at once; the ones standing around the temple can be challenged through gossip.
struct npc_white_tiger_opponent : public PandariaChallengerAI
{
    npc_white_tiger_opponent(Creature* creature) : PandariaChallengerAI(creature, WhiteTiger::QuestOf(creature->GetEntry()),
        creature->GetEntry(), BroadcastIChallengeYou, WhiteTiger::AbilitiesOf(creature->GetEntry()))
    {
        SetStartOnSummon();
    }
};
}

void AddSC_zone_kun_lai_summit()
{
    using namespace Scripts::Pandaria::KunLaiSummit;

    RegisterCreatureAI(npc_xuen_white_tiger_trials);
    RegisterCreatureAI(npc_white_tiger_opponent);
}
