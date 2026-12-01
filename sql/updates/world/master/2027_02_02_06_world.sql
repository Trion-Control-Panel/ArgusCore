-- Court of Stars (map 1571): 46 spawns of gameobjects 280936 "Collision" (37) and 280941 "Fence" (9).
-- They come from the same 11.x sniff and id block as the five objects removed by 2027_01_29_14, have no template in any
-- 7.3.5 source, and the loader skipped every one of them at startup. The owner checked (2026-12-01): nothing about them
-- on the wiki or the web, and object ids this high belong to Battle for Azeroth or later - not Legion.
DELETE a FROM `gameobject_addon` a JOIN `gameobject` g ON g.`guid` = a.`guid` WHERE g.`id` IN (280936, 280941) AND g.`map` = 1571;
DELETE FROM `gameobject` WHERE `id` IN (280936, 280941) AND `map` = 1571;
