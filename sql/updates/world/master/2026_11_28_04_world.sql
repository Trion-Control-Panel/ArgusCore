-- Azsuna (zone 7334) had no graveyard_zone rows, so a death anywhere in the zone sent the ghost to the faction
-- default in Westfall. These are the client's WorldSafeLocs for the zone; 5652 (underwater), 5675 and 5856 are left
-- out because they belong to special areas or phases.
DELETE FROM `graveyard_zone` WHERE `GhostZone`=7334;
INSERT INTO `graveyard_zone` (`ID`, `GhostZone`, `Comment`) VALUES
(4949, 7334, '7.0 Azsuna - (01) Azurewing Repose'),
(4950, 7334, '7.0 Azsuna - (02) Crumbled Palace'),
(4951, 7334, '7.0 Azsuna - (03) Ruins of Nar''thalas'),
(4952, 7334, '7.0 Azsuna - (04) Shipwreck Arena'),
(4953, 7334, '7.0 Azsuna - (05) Oceanus Cove'),
(4954, 7334, '7.0 Azsuna - (06) Illidari Stand'),
(4983, 7334, '7.0 Azsuna - (07) Rhut''van Passage'),
(4984, 7334, '7.0 Azsuna - (08) The Lost Orchard'),
(4985, 7334, '7.0 Azsuna - (09) Vanquish Point'),
(5010, 7334, '7.0 Azsuna - (10) Mak''rana'),
(5011, 7334, '7.0 Azsuna - (11) El''dranil Lagoon'),
(5012, 7334, '7.0 Azsuna - (12) Hatecoil Warcamp'),
(5013, 7334, '7.0 Azsuna - (13) Farondale'),
(5014, 7334, '7.0 Azsuna - (14) Llothien Woods'),
(5015, 7334, '7.0 Azsuna - (15) Timeworn Strand North'),
(5613, 7334, '7.0 Azsuna - (16) Isle of the Watchers Central'),
(5610, 7334, '7.0 Azsuna - (17) Isle of the Watchers East'),
(5612, 7334, '7.0 Azsuna - (18) Isle of the Watchers North'),
(5614, 7334, '7.0 Azsuna - (19) Timeworn Strand South'),
(5621, 7334, '7.0 Azsuna - (20) Illidari Perch'),
(5745, 7334, '7.0 Azsuna - (23) El''dranil Peak'),
(5780, 7334, '7.0 Azsuna - (24) Seabreak Isle'),
(5782, 7334, '7.0 Azsuna - (25) Eye of Azshara E'),
(5781, 7334, '7.0 Azsuna - (26) Eye of Azshara W');

-- Ael'Yith (90267), target of The Nightborne Prince (37861), had faction 35 and could not be attacked.
-- Ishkaneth (90389) and Tyndrissen (90390), the lieutenants of Leyline Abuse (37960), were friendly and had no spawn.
-- 2635 is the hostile Nightborne faction; the spawns are the sniffed 7.3.5 positions from the DestinyCore data.
UPDATE `creature_template` SET `faction`=2635 WHERE `entry` IN (90267, 90389, 90390);

DELETE FROM `creature` WHERE `guid` BETWEEN 12205320 AND 12205321;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `PhaseId`, `PhaseGroup`, `modelid`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `MovementType`, `npcflag`, `unit_flags`, `unit_flags2`, `unit_flags3`, `VerifiedBuild`) VALUES
(12205320, 90389, 1220, 7334, 7361, '0', 0, 0, 0, 0, 1026.21, 6087.9, 93.1284, 0.737406, 300, 0, 0, 0, NULL, NULL, NULL, NULL, 22810),
(12205321, 90390, 1220, 7334, 7361, '0', 0, 0, 0, 0, 1115.21, 6029.86, 85.6023, 6.03813, 300, 0, 0, 0, NULL, NULL, NULL, NULL, 22810);
