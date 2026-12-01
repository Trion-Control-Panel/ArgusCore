-- lfg_dungeon_template: remove the rows of two dungeon finder entries that are not in LFGDungeons.db2 7.3.5.26972.
--
-- What was wrong: "table `lfg_entrances` contains coordinates for wrong dungeon 18" and "... 165" (2 lines).
--   18 (Scarlet Monastery - Graveyard) and 165 (Scarlet Monastery - Library) were removed from the client when the
--   Scarlet Monastery wings were rebuilt in 5.0; the ids are not in LFGDungeons.db2 (logs/db2csv/LFGDungeons.csv),
--   so the dungeon finder can never offer them.
-- Rows: 2 deleted.

DELETE FROM `lfg_dungeon_template` WHERE `dungeonId` IN (18, 165);
