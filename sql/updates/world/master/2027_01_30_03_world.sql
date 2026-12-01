-- quest_poi / quest_poi_points: map blobs of two 7.3.5 quests that lie on Battle for Azeroth maps.
--
-- Quests 45079 ("REUSE") and 47148 ("Something Different") are in QuestV2.db2 7.3.5.26972 and stay. Their only POI
-- rows (5 and 2) were sniffed on build 28153 and point at maps 1642 (Zandalar) and 1643 (Kul Tiras), which are not in
-- Map.db2 7.3.5 (768 maps, highest id 1903): the quest ids were reused for 8.0 content. A 7.3.5 client cannot draw a
-- blob on a map it does not have. AshamaneCore and DestinyCore have no quest_poi row for either quest.
-- quest_poi_points has no map column; its 7 rows are the points of exactly these 7 blobs (same QuestID / Idx1).
-- Rows: 7 quest_poi_points + 7 quest_poi deleted. Validated with a rolled back dry run on the test database.

DELETE `p` FROM `quest_poi_points` `p`
    INNER JOIN `quest_poi` `q` ON `q`.`QuestID` = `p`.`QuestID` AND `q`.`Idx1` = `p`.`Idx1`
    WHERE `q`.`QuestID` IN (45079, 47148) AND `q`.`MapID` IN (1642, 1643);
DELETE FROM `quest_poi` WHERE `QuestID` IN (45079, 47148) AND `MapID` IN (1642, 1643);
