-- The enders of the zone quests on Krasus' Landing and over the Dalaran flight path. Both Khadgars, Sky Admiral
-- Rogers: sniffed positions (VerifiedBuild 22624). Nathanos Blightcaller and Warbrave Oro have no sniff; they stand at
-- the turn-in points of their quest POIs.
DELETE FROM `creature` WHERE `guid` BETWEEN 12200004 AND 12200008;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `phaseUseFlags`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`, `modelid`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curHealthPct`, `MovementType`, `npcflag`, `unit_flags`, `unit_flags2`, `unit_flags3`, `ScriptName`, `StringId`, `VerifiedBuild`) VALUES
(12200004, 86563, 1220, 0, 0, '0', 0, 0, 0, -1, 0, 0, -840.747, 4257.66, 746.278, 1.2578, 300, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 22624), -- Archmage Khadgar: Paradise Lost
(12200005, 91172, 1220, 0, 0, '0', 0, 0, 0, -1, 0, 0, -825.156, 4293.75, 746.276, 1.1128, 300, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 22624), -- Archmage Khadgar: The Tranquil Forest
(12200006, 96644, 1220, 0, 0, '0', 0, 0, 0, -1, 0, 0, -838.907, 4621.74, 749.642, 0.4831, 300, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 22624), -- Sky Admiral Rogers: Stormheim (Alliance)
(12200007, 96683, 1220, 0, 0, '0', 0, 0, 0, -1, 0, 0, -847, 4635, 749.35, 4.71, 300, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 0), -- Nathanos Blightcaller: Stormheim (Horde) (position estimated, no sniff)
(12200008, 97666, 1220, 0, 0, '0', 0, 0, 0, -1, 0, 0, -828, 4294, 746.28, 3.14, 300, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 0); -- Warbrave Oro: The Lone Mountain (position estimated, no sniff)
