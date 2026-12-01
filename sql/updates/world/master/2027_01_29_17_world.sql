-- gameobject / game_event_gameobject: 8 Brewfest spawns of gameobject 367978 "Standing, Interior, Small 3 - Brewfest".
-- The object is from a later expansion: its entry is far above the highest 7.3.5 gameobject id (about 281,000), its
-- model (GameObjectDisplayInfo 69060) does not exist in the 7.3.5.26972 client, and the spawns carry VerifiedBuild 45338.
-- Each spawn was refused with "has an invalid displayId (69060), not loaded". The template row is left in place.
DELETE FROM `game_event_gameobject` WHERE `guid` IN (SELECT `guid` FROM `gameobject` WHERE `id` = 367978);
DELETE FROM `gameobject_addon` WHERE `guid` IN (SELECT `guid` FROM `gameobject` WHERE `id` = 367978);
DELETE FROM `gameobject` WHERE `id` = 367978;
