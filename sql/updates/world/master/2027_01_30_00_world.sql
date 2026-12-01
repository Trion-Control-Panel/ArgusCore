-- gameobject: the 9 spawns on map 2106 (guid 7000000-7000004, 7000008-7000011).
--
-- Map 2106 is the remade Warsong Gulch of patch 8.1.5. It is not in Map.db2 7.3.5.26972 (768 maps, highest id 1903), so
-- the loader skips 7 of the rows with "spawned on a non-existed map (Id: 2106)" and the other 2 (entries 227740 /
-- 227741) with "non existing gameobject entry". The creature spawns of the same map went with 2027_01_29_48.
--
-- The rows cannot simply be moved to the 7.3.5 map 489: the remake changed the terrain. Compared with the 7.3.5 buff
-- triggers of AreaTrigger.db2 26972 (ids 3686, 3687, 3706-3709, all on map 489) and with the positions AshamaneCore and
-- DestinyCore use for map 489, five of the six buff objects here sit 0.4 - 2.2 yards higher and they are up to 8 yards
-- away (food buff 179906: 1104.7 1352.2 318.6 here, trigger 3708 at 1112.6 1351.1 316.6); the two flags sit 0.7 and
-- 1.75 yards higher.
-- 242273 "Collision PC Size" at 1524.5 1514.4 358.0 has no counterpart in either 7.3.5 reference.
-- The 7.3.5 buff objects for map 489 are added by 2027_01_30_01.
--
-- Checked: none of the 9 rows has a gameobject_addon, pool_members, spawn_group or game_event_gameobject row (the
-- gameobject_addon delete below matches 0 rows and is there for safety only).
-- Supersedes the held-back build/_review/dbfix/held/2027_01_29_13_world.sql.
-- Rows: 9 deleted. Validated with a rolled back dry run on the test database.

DELETE FROM `gameobject_addon` WHERE `guid` IN (SELECT `guid` FROM `gameobject` WHERE `map` = 2106);
DELETE FROM `gameobject` WHERE `map` = 2106;
