-- Raid entrances: the instance portal objects in front of four Legion raids and the walk-in / walk-out triggers of
-- The Nighthold, Tomb of Sargeras, Trial of Valor (out only) and Antorus (in only).
--
-- What was wrong: Legion instances have no client AreaTrigger.db2 row (0 of 3,717 rows lie on a Legion instance map),
--   so `areatrigger_teleport` cannot make a player walk in or out; that is done by server-side area triggers
--   (`areatrigger` + a custom template with a teleport action). We have those for the 13 Legion dungeons and for The
--   Emerald Nightmare, but for no other raid, and the swirling portal object was missing at four raid entrances.
--   `areatrigger_teleport` itself needs nothing: it already holds every Legion row both references have (-3 .. -47).
-- 1) Instance portal gameobjects (4 rows, guids 43570000..43570003). Source: AshamaneCore `gameobject`, rows sniffed
--    in 7.x builds (22810, 22810, 25928, 25961); template "Instance Portal" (253126 / 253129 / 253130, type 5) exists
--    here. Evidence independent of the cores: the sniffed 7.x build on each row, and each portal stands within 40 yd
--    of the client's own exit location of that raid (WorldSafeLocs 5708, 5687, 5890, 6162: the ids and names are in
--    WorldSafeLocs.db2 7.3.5.26972; their coordinates were read from the TrinityCore master world_safe_locs copy,
--    because the local 7.3.5 extract does not print the coordinate array: 12, 35, 33 and 19 yd).
--    Not imported: a portal for Trial of Valor - no source has one outside the raid.
-- 2) Walk-in / walk-out triggers (6 custom area triggers, ids 4350001..4350006 in areatrigger_template,
--    areatrigger_create_properties and `areatrigger`.SpawnId). They copy the shape of this project's own Emerald
--    Nightmare triggers (152001 / 152002: sphere, radius 4, teleport action type 2, target type 5).
--    Position: exactly on the instance portal object - outside on the rows of (1), inside on the portal object that
--    stands at the raid's start (Tomb of Sargeras 253126 from file 2027_01_31_93, sniffed 25961; The Nighthold 253128
--    and Trial of Valor 253130 from our existing later-build sniff). This is how the existing dungeon triggers lie.
--    Target: the client's WorldSafeLocs.db2 7.3.5.26972 location, the same PortLocID our areatrigger_teleport rows
--    name: 5338 "7.0 Suramar Raid - Entrance", 5708 "7.0 Suramar Raid - Exit Target", 5889 "7.2 Tomb Raid - Zone In
--    Location", 5890 "7.2 Tomb Raid - Zone Out Location", 5779 "Helheim Raid - Exit Target - MRN", 6161 "7.3 Argus
--    Raid - Entrance".
--    The references were NOT used for the positions: AshamaneCore's hand-made entrance trigger of The Nighthold has
--    the wrong sign on x (-1237 instead of the sniffed portal at +1237), which is why sniffed objects are used instead.
--    Left open, with the reason: Trial of Valor entrance (no sniffed portal outside; AshamaneCore's hand-made point
--    2356.1 910.2 257.3 has no independent confirmation) and Antorus exit (our portal inside Antorus is spawned in
--    PhaseId 169 and nothing shows which phase a player has there; target would be 6162 "7.3 Argus Raid - Exit").
-- Evidence summary: 4 of 4 objects by sniffed 7.x build + client location; 6 of 6 triggers by client WorldSafeLocs
--   target + sniffed portal position; 2 triggers left out for lack of evidence.

DELETE FROM `gameobject_addon` WHERE `guid` BETWEEN 43570000 AND 43570003;
DELETE FROM `gameobject` WHERE `guid` BETWEEN 43570000 AND 43570003;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `phaseUseFlags`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`, `ScriptName`, `StringId`, `VerifiedBuild`) VALUES
(43570000, 253126, 1220, 7637, 8431, '0', 0, 0, 0, -1, 1236.99, 4204.97, -64.0077, 5.91237, 0, 0, 0.184347, -0.982861, 7200, 255, 1, '', NULL, 22810), -- The Nighthold
(43570001, 253129, 1220, 7558, 8179, '0', 0, 0, 0, -1, 3613.88, 6505.34, 188.946, 3.88654, 0, 0, 0.93143, -0.363921, 7200, 255, 1, '', NULL, 22810), -- The Emerald Nightmare
(43570002, 253126, 1669, 8899, 8899, '0', 0, 0, 0, -1, -3207.09, 9414.27, -169.594, 5.61965, 0, 0, -0.325715, 0.945468, 120, 255, 1, '', NULL, 25961), -- Antorus, the Burning Throne
(43570003, 253130, 1220, 7543, 8548, '0', 0, 0, 0, -1, -539.802, 2433.68, 113.95, 2.2136, 0, 0, 0.894271, 0.447526, 120, 255, 1, '', NULL, 25928); -- Tomb of Sargeras

INSERT INTO `gameobject_addon` (`guid`, `parent_rotation0`, `parent_rotation1`, `parent_rotation2`, `parent_rotation3`, `invisibilityType`, `invisibilityValue`,
  `WorldEffectID`, `AIAnimKitID`, `Flags`) VALUES
(43570000, 0, 0, -0.184349, 0.982861, 0, 0, 0, 0, 0),
(43570001, 0, 0, -0.93143, 0.363921, 0, 0, 0, 0, 0);

DELETE FROM `areatrigger` WHERE `SpawnId` IN (4350001, 4350002, 4350003, 4350004, 4350005, 4350006);
DELETE FROM `areatrigger_create_properties` WHERE `Id` IN (4350001, 4350002, 4350003, 4350004, 4350005, 4350006) AND `IsCustom` = 1;
DELETE FROM `areatrigger_template_actions` WHERE `AreaTriggerId` IN (4350001, 4350002, 4350003, 4350004, 4350005, 4350006) AND `IsCustom` = 1;
DELETE FROM `areatrigger_template` WHERE `Id` IN (4350001, 4350002, 4350003, 4350004, 4350005, 4350006) AND `IsCustom` = 1;

INSERT INTO `areatrigger_template` (`Id`, `IsCustom`, `Flags`, `ActionSetId`, `ActionSetFlags`, `VerifiedBuild`) VALUES
(4350001, 1, 1, 0, 10, 0),
(4350002, 1, 1, 0, 10, 0),
(4350003, 1, 1, 0, 10, 0),
(4350004, 1, 1, 0, 10, 0),
(4350005, 1, 1, 0, 10, 0),
(4350006, 1, 1, 0, 10, 0);

INSERT INTO `areatrigger_template_actions` (`AreaTriggerId`, `IsCustom`, `ActionType`, `ActionParam`, `TargetType`) VALUES
(4350001, 1, 2, 5338, 5),
(4350002, 1, 2, 5708, 5),
(4350003, 1, 2, 5889, 5),
(4350004, 1, 2, 5890, 5),
(4350005, 1, 2, 5779, 5),
(4350006, 1, 2, 6161, 5);

INSERT INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `Flags`, `MoveCurveId`, `ScaleCurveId`, `MorphCurveId`,
  `FacingCurveId`, `AnimId`, `AnimKitId`, `DecalPropertiesId`, `SpellForVisuals`, `TimeToTargetScale`, `Speed`, `Shape`, `ShapeData0`, `ShapeData1`,
  `ShapeData2`, `ShapeData3`, `ShapeData4`, `ShapeData5`, `ScriptName`, `VerifiedBuild`) VALUES
(4350001, 1, 4350001, 1, 0, 0, 0, 0, 0, -1, 0, 0, NULL, 0, 1, 0, 4, 4, 0, 0, 0, 0, '', 0),
(4350002, 1, 4350002, 1, 0, 0, 0, 0, 0, -1, 0, 0, NULL, 0, 1, 0, 4, 4, 0, 0, 0, 0, '', 0),
(4350003, 1, 4350003, 1, 0, 0, 0, 0, 0, -1, 0, 0, NULL, 0, 1, 0, 4, 4, 0, 0, 0, 0, '', 0),
(4350004, 1, 4350004, 1, 0, 0, 0, 0, 0, -1, 0, 0, NULL, 0, 1, 0, 4, 4, 0, 0, 0, 0, '', 0),
(4350005, 1, 4350005, 1, 0, 0, 0, 0, 0, -1, 0, 0, NULL, 0, 1, 0, 4, 4, 0, 0, 0, 0, '', 0),
(4350006, 1, 4350006, 1, 0, 0, 0, 0, 0, -1, 0, 0, NULL, 0, 1, 0, 4, 4, 0, 0, 0, 0, '', 0);

INSERT INTO `areatrigger` (`SpawnId`, `AreaTriggerCreatePropertiesId`, `IsCustom`, `MapId`, `SpawnDifficulties`, `PosX`, `PosY`, `PosZ`, `Orientation`,
  `PhaseUseFlags`, `PhaseId`, `PhaseGroup`, `ScriptName`, `Comment`, `VerifiedBuild`) VALUES
(4350001, 4350001, 1, 1220, '0', 1236.99, 4204.97, -64.0077, 0, 0, 0, 0, '', 'The Nighthold - Entrance', 0),
(4350002, 4350002, 1, 1530, '14,15,16,17', -154.295, 3516.37, -249.364, 0, 0, 0, 0, '', 'The Nighthold - Exit', 0),
(4350003, 4350003, 1, 1220, '0', -539.802, 2433.68, 113.95, 0, 0, 0, 0, '', 'Tomb of Sargeras - Entrance', 0),
(4350004, 4350004, 1, 1676, '14,15,16,17', 5831.3, -796.205, 2957.74, 0, 0, 0, 0, '', 'Tomb of Sargeras - Exit', 0),
(4350005, 4350005, 1, 1648, '14,15,16,17', 3250.24, 528.172, 640, 0, 0, 0, 0, '', 'Trial of Valor - Exit', 0),
(4350006, 4350006, 1, 1669, '0', -3207.09, 9414.27, -169.594, 0, 0, 0, 0, '', 'Antorus, the Burning Throne - Entrance', 0);
