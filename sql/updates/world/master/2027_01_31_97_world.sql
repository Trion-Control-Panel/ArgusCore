-- lfg_dungeon_rewards: the daily reward quests of Random Legion Dungeon (1045) and Random Legion Heroic (1046).
--
-- What was wrong: the table ends at Wrath of the Lich King (dungeon ids 258-288); the two Legion random queues gave no
--   reward.
-- Source: identical rows in the AshamaneCore and DestinyCore world dumps: (1045, 110, 42901, 42903) and
--   (1046, 110, 42897, 42899).
-- Evidence independent of the two cores:
--   dungeon ids  LFGDungeons.db2 7.3.5.26972: 1045 "Random Legion Dungeon" (TypeID 6, difficulty 1, levels 98-110) and
--                1046 "Random Legion Heroic" (TypeID 6, difficulty 2, level 110).
--   maxLevel 110 the client's own MaxLevel of both entries (and the 7.3.5 level cap).
--   quests       all four exist in our quest_template with a sniffed build (VerifiedBuild 24330) and say what they are:
--                42901 "Daily Normal Random (1st) (Legion)", 42903 "Daily Normal Random (Nth)(Legion)",
--                42897 "Daily Heroic Random (1st) (Legion)", 42899 "Daily Heroic Random (Nth) (Legion)".
--                42901 / 42903 are also in QuestV2.db2; 42897 / 42899 are not, so for those two the sniffed
--                quest_template row is the evidence.
-- Evidence summary: 2 of 2 rows confirmed (client LFGDungeons + sniffed quests); none left out.
-- lfg_dungeon_template: nothing to import - neither reference (nor the TrinityCore master dump) has a row with an id
--   >= 1000; the entrance position of the Legion dungeons comes from areatrigger_teleport (rows -3 .. -47 exist).

DELETE FROM `lfg_dungeon_rewards` WHERE `dungeonId` IN (1045, 1046);
INSERT INTO `lfg_dungeon_rewards` (`dungeonId`, `maxLevel`, `firstQuestId`, `otherQuestId`) VALUES
(1045, 110, 42901, 42903),
(1046, 110, 42897, 42899);
