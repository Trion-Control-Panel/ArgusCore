-- gameobject_template: 17 templates of later expansions, with the 8 spawns of one of them.
--
-- Entries 311580 (Gnomish Mayhem Detector), 351981, 364426, 364428 - 364435, 364437 - 364439 (Chair), 367977 / 367978
-- (Standing, Interior, Small 2 / 3 - Brewfest) and 376257 (Orb of Translocation), all with VerifiedBuild 0.
-- Check: gameobject ids grow with the patches. The highest template id of this database below these is 281339, and
-- neither AshamaneCore nor DestinyCore (7.3.5 dumps) has any of the 17 ids; the ids between 300000 and 1000000 those
-- dumps do have are their own custom blocks. This project's own custom templates start at 1107001 and are not touched.
-- No source file, no smart script, condition, loot, quest relation, pool or spawn group refers to any of the 17.
--
-- Spawned: only 367977, 8 times (guid 500518, 500519, 500528, 500535, 500538, 500543, 500549, 500555, sniffed on build
-- 45338) among the Brewfest decorations of Stormwind (-8858 646, map 0) under game event 24. The other Brewfest
-- objects there (entries 1952xx) are 7.3.5 templates and stay. The spawns of 367978 went with an earlier update.
-- Rows: 8 game_event_gameobject, 8 gameobject, 2 gameobject_template_addon, 17 gameobject_template deleted (the
-- gameobject_addon delete matches 0 rows today). Validated with a rolled back dry run on the test database.

DELETE FROM `game_event_gameobject` WHERE `guid` IN (SELECT `guid` FROM `gameobject` WHERE `id` IN
    (311580, 351981, 364426, 364428, 364429, 364430, 364431, 364432, 364433, 364434, 364435, 364437, 364438, 364439, 367977, 367978, 376257));
DELETE FROM `gameobject_addon` WHERE `guid` IN (SELECT `guid` FROM `gameobject` WHERE `id` IN
    (311580, 351981, 364426, 364428, 364429, 364430, 364431, 364432, 364433, 364434, 364435, 364437, 364438, 364439, 367977, 367978, 376257));
DELETE FROM `gameobject` WHERE `id` IN
    (311580, 351981, 364426, 364428, 364429, 364430, 364431, 364432, 364433, 364434, 364435, 364437, 364438, 364439, 367977, 367978, 376257);
DELETE FROM `gameobject_template_addon` WHERE `entry` IN
    (311580, 351981, 364426, 364428, 364429, 364430, 364431, 364432, 364433, 364434, 364435, 364437, 364438, 364439, 367977, 367978, 376257);
DELETE FROM `gameobject_template` WHERE `entry` IN
    (311580, 351981, 364426, 364428, 364429, 364430, 364431, 364432, 364433, 364434, 364435, 364437, 364438, 364439, 367977, 367978, 376257);
