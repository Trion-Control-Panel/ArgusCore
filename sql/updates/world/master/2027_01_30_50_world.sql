-- creature: 8 spawns sniffed on a later client (8.0.1.27326 / 8.1.5.30706) that duplicate an older spawn of ours.
--
-- Each deleted row has a twin with VerifiedBuild <= 26972 (7.3.5.26365 or 4.3.4.15595): same entry, same map, same
-- PhaseId / PhaseGroup, same spawnDifficulties, same game event (none), same StringId, same spawn group, at the same
-- point (0.00 yd for 6, 0.20 - 0.34 yd for the 3 on map 648). Two creatures stand inside each other.
-- The later-build row is the duplicate and goes; the older row and its creature_addon row stay.
-- (later guid <- kept guid): 379118 <- 259244, 379203 <- 259320, 379205 <- 259321, 379206 <- 259323, 380052 <- 377888, 389369 <- 253763, 389376
--   <- 253762, 389380 <- 253770
-- Entries: 48535 x2, 49547 x1, 46763 x1, 45394 x1, 36600 x1, 34763 x1, 36719 x1; map 762: 3, map 648: 3, map 0: 2.
-- Not deleted: 4 Demolishers (34775) on map 628 that look the same but belong to different spawn groups / StringIds
-- (bg_ioc_faction_1735 vs _1732), and 222 near-twins that differ in phase, difficulty or game event.
-- Dependents checked: creature_addon (8 rows, removed here; the kept twins have their own identical rows), none in
-- pool_members, creature_formations, linked_respawn, smart_scripts, spawn_tracking, conditions, game_event_*,
-- vehicle_accessory; no guid occurs in src/server. Reference cores were not used as evidence.
-- Dry run on the test database (rolled back): creature_addon 8, spawn_group 1, creature 8.

DELETE FROM `creature_addon` WHERE `guid` IN (
    379118, 379203, 379205, 379206, 380052, 389369, 389376, 389380);
DELETE FROM `game_event_creature` WHERE `guid` IN (
    379118, 379203, 379205, 379206, 380052, 389369, 389376, 389380);
DELETE FROM `spawn_group` WHERE `spawnType` = 0 AND `spawnId` IN (
    379118, 379203, 379205, 379206, 380052, 389369, 389376, 389380);
DELETE FROM `pool_members` WHERE `type` = 0 AND `spawnId` IN (
    379118, 379203, 379205, 379206, 380052, 389369, 389376, 389380);
DELETE FROM `creature` WHERE ABS(`VerifiedBuild`) > 26972 AND `guid` IN (
    379118, 379203, 379205, 379206, 380052, 389369, 389376, 389380);
