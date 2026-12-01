-- creature: the six Ashran spawns have an empty spawnDifficulties list.
--
-- Startup errors removed (6 lines):
--   "Table `creature` has creature (GUID: N) that is not spawned in any difficulty, skipped." (GUIDs 371542-371547)
--
-- Map 1191 (Ashran) has exactly one MapDifficulty.db2 row in 7.3.5.26972: DifficultyID 25. All 1,976 Ashran spawns of
-- the AshamaneCore dump have spawnDifficulties = '25'. The six rows here are the only creature spawns on that map and
-- have an empty list, so the loader drops them.
--
-- In game: six creatures (82876, 85445, 86087, 86829, 88975 x2) start to spawn in Ashran. Needs an in-game look.
-- The four gameobject lines of the same message belong to the gameobject family.
--
-- Rows: 6 updated. Validated with a rolled back dry run on the test database.

UPDATE `creature` SET `spawnDifficulties`='25' WHERE `map`=1191 AND `spawnDifficulties`='' AND `guid` IN (371542, 371543, 371544, 371545, 371546, 371547);
