-- quest_template: reward / drop columns that point at nothing in 7.3.5.
--
-- Startup errors removed (618 lines):
--   "Quest N has `RewardSpellCast` = N but spell N does not exist, quest will not have a spell reward." (502)
--   "Quest N has `ItemDropN` = 0 but `ItemDropQuantityN` = N." (106)
--   "Quest N has `RewardCurrencyId1` = N but currency with entry N does not exist, quest can't be done." (7)
--   "Quest N has `RewardCurrencyId1` = 738 but `RewardCurrencyCount1` = 0, quest can't be done." (2)
--   "Quest 33424 has `NextQuestInChain` = 33169 but quest 33169 does not exist, quest chain will not work." (1)
--
-- Checks:
--  1. All 243 RewardSpell values are absent from Spell.db2, SpellMisc.db2 and SpellEffect.db2 of 7.3.5.26972 and from
--     `serverside_spell`. AshamaneCore and DestinyCore have RewardSpell = 0 for all 502 quests. The quests are kept.
--  2. Both references have ItemDropN = 0 and ItemDropQuantityN = 0 for all 106 quest / slot pairs.
--  3-5. See the comments on the statements.
-- The loader already ignores every one of these values, so nothing changes in game; the columns now say what the
-- server does.
--
-- Not touched: the other 41 "NextQuestInChain" lines (the next quest IS in QuestV2.db2 7.3.5 but has no quest_template
-- row - missing data, not a wrong reference) and the 212 lines about quest items without an ItemSparse row.
--
-- Rows: 502 + 106 + 7 + 2 + 1 updated. Validated with a rolled back dry run on the test database.

-- 1. RewardSpell: 243 spells that are not in Spell.db2 7.3.5 (502 quests)
UPDATE `quest_template` SET `RewardSpell`=0 WHERE `RewardSpell` IN (
    83137, 83737, 83854, 84192, 84205, 85448, 87003, 87477, 87523, 88469, 89249, 89550, 89669, 89762, 89781, 89848, 89978, 90062, 90372, 90404, 91127,
    91182, 91203, 94552, 94641, 94667, 94710, 94998, 95203, 95818, 98867, 99730, 100562, 101170, 103137, 103632, 103634, 105812, 107001, 108380, 108475,
    108476, 109716, 110227, 110702, 110854, 110889, 111721, 111805, 113342, 113625, 113892, 114032, 114251, 114422, 114481, 114620, 115576, 116156,
    116530, 116739, 116857, 117706, 118130, 118395, 119055, 119486, 121274, 123076, 123468, 123858, 124154, 124412, 125991, 126963, 127609, 127688,
    127839, 128070, 128218, 128392, 128400, 128402, 128404, 128888, 130087, 130114, 130241, 130915, 131398, 131400, 131404, 131410, 131420, 131432,
    132383, 133438, 134304, 134440, 134599, 135036, 138844, 139583, 139855, 139948, 142290, 143653, 146457, 148450, 154631, 155644, 156350, 158091,
    158587, 159091, 162438, 163456, 163575, 163576, 163920, 164665, 164667, 165078, 165142, 165209, 165620, 165634, 166317, 166488, 166551, 167298,
    167783, 167912, 169493, 170919, 172221, 172782, 173290, 173919, 173920, 174885, 176566, 178075, 178876, 178924, 179029, 179055, 179164, 179783,
    179883, 181865, 182417, 182418, 182442, 182444, 182445, 182446, 182447, 182448, 182449, 182451, 182452, 182458, 182843, 184784, 185172, 186691,
    190132, 190492, 192953, 197368, 199302, 202642, 203668, 204070, 204071, 205016, 205493, 206562, 206563, 207606, 208269, 208270, 208271, 208272,
    208273, 209624, 210139, 210335, 210796, 210798, 210799, 210800, 214323, 214611, 216436, 218190, 218348, 218577, 218747, 220412, 221478, 222738,
    223875, 223876, 223884, 223886, 223887, 223893, 223895, 223897, 223902, 224391, 224809, 225563, 225995, 225999, 226292, 228550, 228551, 228708,
    237602, 239446, 239804, 239856, 241661, 241662, 242637, 243675, 245540, 245544, 245572, 245575, 247031, 259545, 261578, 262234, 262473, 262487,
    262488, 262489, 262916, 262917
);

-- 2. ItemDropQuantityN left behind without an ItemDropN (106 quests)
UPDATE `quest_template` SET `ItemDropQuantity1`=0 WHERE `ItemDrop1`=0 AND `ItemDropQuantity1`<>0 AND `ID` IN (
    2459, 14483, 14488, 24626, 25001, 25908, 26404, 26536, 26543, 26556, 26572, 26613, 27392, 27805, 27992, 28229, 28264, 28406, 28463, 28466, 28473,
    28692, 29314, 29893, 30051, 30584, 30585, 30698, 30700, 30753, 30754, 30763
);
UPDATE `quest_template` SET `ItemDropQuantity2`=0 WHERE `ItemDrop2`=0 AND `ItemDropQuantity2`<>0 AND `ID` IN (
    9798, 13121, 13148, 13625, 13665, 13745, 13750, 13756, 13761, 13767, 13772, 13777, 13782, 13787, 13790, 13793, 13811, 13814, 14483, 14488, 24979,
    25047, 25644, 26399, 26400, 26404, 26412, 26782, 26783, 27392, 27805, 28393, 28394, 28398, 28399, 28401, 28457, 28458, 28461, 28465, 28775, 28776,
    28777, 28778, 29295, 29314, 29352, 29353, 29356, 29434, 29436, 29969, 29970
);
UPDATE `quest_template` SET `ItemDropQuantity3`=0 WHERE `ItemDrop3`=0 AND `ItemDropQuantity3`<>0 AND `ID` IN (
    12760, 13699, 13713, 13723, 13724, 13725, 13726, 13727, 13728, 13729, 13731, 14488, 24745, 27106, 27392, 27805
);
UPDATE `quest_template` SET `ItemDropQuantity4`=0 WHERE `ItemDrop4`=0 AND `ItemDropQuantity4`<>0 AND `ID` IN (
    13677, 14070, 24492, 24745, 25014
);

-- 3. RewardCurrencyID1 390 (Conquest Points) / 392 (Honor Points): both currencies were removed in 7.0 and are not in
--    CurrencyTypes.db2 7.3.5; both references have 0 / 0 for these seven quests
UPDATE `quest_template` SET `RewardCurrencyID1`=0, `RewardCurrencyQty1`=0 WHERE `RewardCurrencyID1` IN (390, 392)
    AND `ID` IN (35866, 37933, 39292, 39293, 39294, 39295, 39521);

-- 4. RewardCurrencyQty1 = 0 for currency 738 (Lesser Charm of Good Fortune): both references have 1
UPDATE `quest_template` SET `RewardCurrencyQty1`=1 WHERE `RewardCurrencyID1`=738 AND `RewardCurrencyQty1`=0 AND `ID` IN (33749, 33750);

-- 5. RewardNextQuest 33169 is not in QuestV2.db2 7.3.5 (both references have 0)
UPDATE `quest_template` SET `RewardNextQuest`=0 WHERE `ID`=33424 AND `RewardNextQuest`=33169;
