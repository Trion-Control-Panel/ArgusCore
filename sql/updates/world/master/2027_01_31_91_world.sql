-- access_requirement: level requirements for the Legion dungeons and raids (no Legion instance had a row).
--
-- What was wrong: none of the 18 Legion instance maps had an access_requirement row, so a character of any level could
--   enter any of them in any difficulty.
-- Which rows: one per (map, difficulty) the references list - 54 rows, the same keys in AshamaneCore and DestinyCore.
--   Every difficulty was checked against MapDifficulty.db2 7.3.5.26972 (all 54 exist for their map; the Mythic Keystone
--   difficulty 8 has no reference row and gets none).
-- `level_min` is NOT taken from the references, because neither is evidence: AshamaneCore has 111 on almost every row
--   (above the 7.3.5 level cap of 110: a lock on content that core had not opened), DestinyCore a flat hand-made 100.
--   It is the client's own requirement: LFGDungeons.db2 7.3.5.26972 MinLevel of the dungeon finder entry for the same
--   map and difficulty (41 rows: 98 for the four levelling dungeons on Normal, 105 for Assault on Violet Hold Normal,
--   110 for everything else, Raid Finder from the wing entries).
--   The 13 Mythic dungeon rows (difficulty 23) have no LFGDungeons entry - Mythic was never in the dungeon finder. They
--   get 110, the client's Heroic value of the same map. This is an inference (Mythic was max-level content), flagged
--   in the report; it is the only value in this file that is not read directly from client data.
-- All other columns (items, quests, achievement) are 0 in both references and stay 0. `level_max` 0 = no upper bound.
-- Evidence summary: 41 of 54 rows confirmed by 7.3.5 client data (map, difficulty and level); 13 rows map + difficulty
--   confirmed by client data with an inferred level; none left out.

DELETE FROM `access_requirement` WHERE `mapId` IN (1456, 1458, 1466, 1477, 1492, 1493, 1501, 1516, 1520, 1530, 1544, 1571, 1648, 1651, 1676, 1677, 1712, 1753);
INSERT INTO `access_requirement` (`mapId`, `difficulty`, `level_min`, `level_max`, `item`, `item2`, `quest_done_A`, `quest_done_H`,
  `completed_achievement`, `quest_failed_text`, `comment`) VALUES
(1456, 1, 98, 0, 0, 0, 0, 0, 0, NULL, 'Eye of Azshara (Entrance) - Normal'),
(1456, 2, 110, 0, 0, 0, 0, 0, 0, NULL, 'Eye of Azshara (Entrance) - Heroic'),
(1456, 23, 110, 0, 0, 0, 0, 0, 0, NULL, 'Eye of Azshara (Entrance) - Mythic'),
(1458, 1, 98, 0, 0, 0, 0, 0, 0, NULL, 'Neltharion''s Lair (Entrance) - Normal'),
(1458, 2, 110, 0, 0, 0, 0, 0, 0, NULL, 'Neltharion''s Lair (Entrance) - Heroic'),
(1458, 23, 110, 0, 0, 0, 0, 0, 0, NULL, 'Neltharion''s Lair (Entrance) - Mythic'),
(1466, 1, 98, 0, 0, 0, 0, 0, 0, NULL, 'Darkheart Thicket (Entrance) - Normal'),
(1466, 2, 110, 0, 0, 0, 0, 0, 0, NULL, 'Darkheart Thicket (Entrance) - Heroic'),
(1466, 23, 110, 0, 0, 0, 0, 0, 0, NULL, 'Darkheart Thicket (Entrance) - Mythic'),
(1477, 1, 98, 0, 0, 0, 0, 0, 0, NULL, 'Halls of Valor (Entrance) - Normal'),
(1477, 2, 110, 0, 0, 0, 0, 0, 0, NULL, 'Halls of Valor (Entrance) - Heroic'),
(1477, 23, 110, 0, 0, 0, 0, 0, 0, NULL, 'Halls of Valor (Entrance) - Mythic'),
(1492, 1, 110, 0, 0, 0, 0, 0, 0, NULL, 'Maw of Souls (Entrance) - Normal'),
(1492, 2, 110, 0, 0, 0, 0, 0, 0, NULL, 'Maw of Souls (Entrance) - Heroic'),
(1492, 23, 110, 0, 0, 0, 0, 0, 0, NULL, 'Maw of Souls (Entrance) - Mythic'),
(1493, 1, 110, 0, 0, 0, 0, 0, 0, NULL, 'Vault of the Wardens (Entrance) - Normal'),
(1493, 2, 110, 0, 0, 0, 0, 0, 0, NULL, 'Vault of the Wardens (Entrance) - Heroic'),
(1493, 23, 110, 0, 0, 0, 0, 0, 0, NULL, 'Vault of the Wardens (Entrance) - Mythic'),
(1501, 1, 110, 0, 0, 0, 0, 0, 0, NULL, 'Black Rook Hold (Entrance) - Normal'),
(1501, 2, 110, 0, 0, 0, 0, 0, 0, NULL, 'Black Rook Hold (Entrance) - Heroic'),
(1501, 23, 110, 0, 0, 0, 0, 0, 0, NULL, 'Black Rook Hold (Entrance) - Mythic'),
(1516, 2, 110, 0, 0, 0, 0, 0, 0, NULL, 'The Arcway (Entrance) - Heroic'),
(1516, 23, 110, 0, 0, 0, 0, 0, 0, NULL, 'The Arcway (Entrance) - Mythic'),
(1520, 14, 110, 0, 0, 0, 0, 0, 0, NULL, 'The Emerald Nightmare (Entrance) - Normal'),
(1520, 15, 110, 0, 0, 0, 0, 0, 0, NULL, 'The Emerald Nightmare (Entrance) - Heroic'),
(1520, 16, 110, 0, 0, 0, 0, 0, 0, NULL, 'The Emerald Nightmare (Entrance) - Mythic'),
(1520, 17, 110, 0, 0, 0, 0, 0, 0, NULL, 'The Emerald Nightmare (Entrance) - Raid Finder'),
(1530, 14, 110, 0, 0, 0, 0, 0, 0, NULL, 'The Nighthold (Entrance) - Normal'),
(1530, 15, 110, 0, 0, 0, 0, 0, 0, NULL, 'The Nighthold (Entrance) - Heroic'),
(1530, 16, 110, 0, 0, 0, 0, 0, 0, NULL, 'The Nighthold (Entrance) - Mythic'),
(1530, 17, 110, 0, 0, 0, 0, 0, 0, NULL, 'The Nighthold (Entrance) - Raid Finder'),
(1544, 1, 105, 0, 0, 0, 0, 0, 0, NULL, 'Assault on Violet Hold (Entrance) - Normal'),
(1544, 2, 110, 0, 0, 0, 0, 0, 0, NULL, 'Assault on Violet Hold (Entrance) - Heroic'),
(1544, 23, 110, 0, 0, 0, 0, 0, 0, NULL, 'Assault on Violet Hold (Entrance) - Mythic'),
(1571, 2, 110, 0, 0, 0, 0, 0, 0, NULL, 'Court of Stars (Entrance) - Heroic'),
(1571, 23, 110, 0, 0, 0, 0, 0, 0, NULL, 'Court of Stars (Entrance) - Mythic'),
(1648, 14, 110, 0, 0, 0, 0, 0, 0, NULL, 'Trial of Valor (Entrance) - Normal'),
(1648, 15, 110, 0, 0, 0, 0, 0, 0, NULL, 'Trial of Valor (Entrance) - Heroic'),
(1648, 16, 110, 0, 0, 0, 0, 0, 0, NULL, 'Trial of Valor (Entrance) - Mythic'),
(1648, 17, 110, 0, 0, 0, 0, 0, 0, NULL, 'Trial of Valor (Entrance) - Raid Finder'),
(1651, 2, 110, 0, 0, 0, 0, 0, 0, NULL, 'Return to Karazhan (Entrance) - Heroic'),
(1651, 23, 110, 0, 0, 0, 0, 0, 0, NULL, 'Return to Karazhan (Entrance) - Mythic'),
(1676, 14, 110, 0, 0, 0, 0, 0, 0, NULL, 'Tomb of Sargeras (Entrance) - Normal'),
(1676, 15, 110, 0, 0, 0, 0, 0, 0, NULL, 'Tomb of Sargeras (Entrance) - Heroic'),
(1676, 16, 110, 0, 0, 0, 0, 0, 0, NULL, 'Tomb of Sargeras (Entrance) - Mythic'),
(1676, 17, 110, 0, 0, 0, 0, 0, 0, NULL, 'Tomb of Sargeras (Entrance) - Raid Finder'),
(1677, 2, 110, 0, 0, 0, 0, 0, 0, NULL, 'Cathedral of Eternal Night (Entrance) - Heroic'),
(1677, 23, 110, 0, 0, 0, 0, 0, 0, NULL, 'Cathedral of Eternal Night (Entrance) - Mythic'),
(1712, 14, 110, 0, 0, 0, 0, 0, 0, NULL, 'Antorus, the Burning Throne (Entrance) - Normal'),
(1712, 15, 110, 0, 0, 0, 0, 0, 0, NULL, 'Antorus, the Burning Throne (Entrance) - Heroic'),
(1712, 16, 110, 0, 0, 0, 0, 0, 0, NULL, 'Antorus, the Burning Throne (Entrance) - Mythic'),
(1712, 17, 110, 0, 0, 0, 0, 0, 0, NULL, 'Antorus, the Burning Throne (Entrance) - Raid Finder'),
(1753, 2, 110, 0, 0, 0, 0, 0, 0, NULL, 'Seat of the Triumvirate (Entrance) - Heroic'),
(1753, 23, 110, 0, 0, 0, 0, 0, 0, NULL, 'Seat of the Triumvirate (Entrance) - Mythic');
