-- gameobject_queststarter / gameobject_questender: 11 rows that tie a gameobject to a quest id that does not exist in the
-- 7.3.5.26972 client (QuestV2.db2), so the quest can never be offered or completed.
--  * 66507 / 66508 (starter + ender on 187236 / 180746) are quest ids of a much later expansion; they are not in
--    quest_template either ("Quest N listed for entry N does not exist").
--  * 254, 779, 795, 8893, 5218, 5221, 5224 are pre-Cataclysm quests removed from the client; their ender objects
--    (37, 2933, 142071, 176361, 177289, 176393) have no gameobject_template ("has data for nonexistent gameobject entry").
-- Rows of the same objects for quests that still exist in QuestV2.db2 are kept.
DELETE FROM `gameobject_queststarter` WHERE (`id` = 187236 AND `quest` = 66507) OR (`id` = 180746 AND `quest` = 66508);
DELETE FROM `gameobject_questender` WHERE (`id` = 187236 AND `quest` = 66507) OR (`id` = 180746 AND `quest` = 66508);
DELETE FROM `gameobject_questender` WHERE (`id` = 37 AND `quest` = 254) OR (`id` = 2933 AND `quest` IN (779, 795))
 OR (`id` = 142071 AND `quest` = 8893) OR (`id` = 176361 AND `quest` = 5218) OR (`id` = 177289 AND `quest` = 5221)
 OR (`id` = 176393 AND `quest` = 5224);
