-- Legion Dalaran: the flight master. Krasus' Landing had the client's taxi node 1774 but no Aludane Whitecloud (96813):
-- his Legion template was a bare placeholder. Template values and the spawn are sniffed 7.3.5 data (VerifiedBuild 22624);
-- the gossip menu 18723 ("I need a ride.") is already in gossip_menu/gossip_menu_option.
UPDATE `creature_template` SET `faction`=2007, `npcflag`=8193, `unit_flags`=32768, `subname`='Flight Master' WHERE `entry`=96813;

DELETE FROM `creature_template_gossip` WHERE `CreatureID`=96813;
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`, `VerifiedBuild`) VALUES (96813, 18723, 48676);

DELETE FROM `creature` WHERE `guid`=12203000;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `phaseUseFlags`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`, `modelid`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curHealthPct`, `MovementType`, `npcflag`, `unit_flags`, `unit_flags2`, `unit_flags3`, `ScriptName`, `StringId`, `VerifiedBuild`) VALUES
(12203000, 96813, 1220, 7502, 7505, '0', 0, 0, 0, -1, 0, 0, -863.934, 4298.43, 745.425, 5.6776, 300, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 22624); -- Aludane Whitecloud, Flight Master, Krasus' Landing
