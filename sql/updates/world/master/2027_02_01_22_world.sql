-- creature / spawn_group_template / spawn_group / conditions: the spirit guides of Arathi Basin (map 529).
--
-- 1. Twelve spirit guides: Alliance Spirit Guide 13116 and Horde Spirit Guide 13117 at each of the five node graveyards, 13116 at
--    the Alliance base graveyard and 13117 at the Horde base graveyard. Positions and facings are BG_AB_SpiritGuidePos of
--    BattlegroundAB.h (identical in AshamaneCore and DestinyCore). Each stands 2 - 9 yards from the graveyard it serves in
--    WorldSafeLocs.db2 26972 (893 Farm, 894 Blacksmith, 895 Stables, 896 Gold Mine, 897 Lumber Mill, 898 Alliance base, 899
--    Horde base; positions read from the client file). Both templates are in 7.3.5 and get their auras from creature_template_addon.
-- 2. The ten node guides are in spawn groups with SPAWNGROUP_FLAG_DESPAWN_ON_CONDITION_FAILURE (32) and a world state condition,
--    the model of the Battle for Gilneas groups 1242 - 1247: a guide is spawned while its side controls the node. The world
--    state is the one the capture point of the node writes (gameobject_template Data10: 5834 Stables, 8799 Blacksmith, 8808
--    Farm, 8809 Gold Mine, 8805 Lumber Mill), value 4 = Horde controlled, 5 = Alliance controlled (AreaPOIState.db2 26972,
--    BattlegroundCapturePointState). GameObject::UpdateCapturePoint re-evaluates the groups on every node change.
--    The two base guides are plain spawns.
-- Guids 44000000 - 44000011 and group ids 44000000 - 44000009 were free.
-- Rows: 12 creature, 10 spawn_group_template, 10 spawn_group, 10 conditions. Validated with a rolled back dry run.

DELETE FROM `spawn_group` WHERE `spawnType` = 0 AND `spawnId` BETWEEN 44000000 AND 44000011;
DELETE FROM `creature_addon` WHERE `guid` BETWEEN 44000000 AND 44000011;
DELETE FROM `creature` WHERE `guid` BETWEEN 44000000 AND 44000011;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `phaseUseFlags`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`,
    `modelid`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`,
    `currentwaypoint`, `curHealthPct`, `MovementType`, `ScriptName`, `StringId`, `VerifiedBuild`) VALUES
(44000000, 13116, 529, 3358, 3358, '0', 0, 0, 0, -1, 0, 1, 1200.03, 1171.09, -56.47, 5.15, 7200, 0, 0, 100, 0, '', NULL, 0), -- Alliance Spirit Guide - Stables
(44000001, 13117, 529, 3358, 3358, '0', 0, 0, 0, -1, 0, 1, 1200.03, 1171.09, -56.47, 5.15, 7200, 0, 0, 100, 0, '', NULL, 0), -- Horde Spirit Guide - Stables
(44000002, 13116, 529, 3358, 3358, '0', 0, 0, 0, -1, 0, 1, 1017.43, 960.61, -42.95, 4.88, 7200, 0, 0, 100, 0, '', NULL, 0), -- Alliance Spirit Guide - Blacksmith
(44000003, 13117, 529, 3358, 3358, '0', 0, 0, 0, -1, 0, 1, 1017.43, 960.61, -42.95, 4.88, 7200, 0, 0, 100, 0, '', NULL, 0), -- Horde Spirit Guide - Blacksmith
(44000004, 13116, 529, 3358, 3358, '0', 0, 0, 0, -1, 0, 1, 833, 793, -57.25, 5.27, 7200, 0, 0, 100, 0, '', NULL, 0), -- Alliance Spirit Guide - Farm
(44000005, 13117, 529, 3358, 3358, '0', 0, 0, 0, -1, 0, 1, 833, 793, -57.25, 5.27, 7200, 0, 0, 100, 0, '', NULL, 0), -- Horde Spirit Guide - Farm
(44000006, 13116, 529, 3358, 3358, '0', 0, 0, 0, -1, 0, 1, 1207.48, 787, -83.36, 5.51, 7200, 0, 0, 100, 0, '', NULL, 0), -- Alliance Spirit Guide - Gold Mine
(44000007, 13117, 529, 3358, 3358, '0', 0, 0, 0, -1, 0, 1, 1207.48, 787, -83.36, 5.51, 7200, 0, 0, 100, 0, '', NULL, 0), -- Horde Spirit Guide - Gold Mine
(44000008, 13116, 529, 3358, 3358, '0', 0, 0, 0, -1, 0, 1, 775.17, 1206.4, 15.79, 1.9, 7200, 0, 0, 100, 0, '', NULL, 0), -- Alliance Spirit Guide - Lumber Mill
(44000009, 13117, 529, 3358, 3358, '0', 0, 0, 0, -1, 0, 1, 775.17, 1206.4, 15.79, 1.9, 7200, 0, 0, 100, 0, '', NULL, 0), -- Horde Spirit Guide - Lumber Mill
(44000010, 13116, 529, 3358, 3358, '0', 0, 0, 0, -1, 0, 1, 1354.05, 1275.48, -11.3, 4.77, 7200, 0, 0, 100, 0, '', NULL, 0), -- Alliance Spirit Guide - Trollbane Hall
(44000011, 13117, 529, 3358, 3358, '0', 0, 0, 0, -1, 0, 1, 714.61, 646.15, -10.87, 4.34, 7200, 0, 0, 100, 0, '', NULL, 0); -- Horde Spirit Guide - Defiler's Den

DELETE FROM `spawn_group_template` WHERE `groupId` BETWEEN 44000000 AND 44000009;
INSERT INTO `spawn_group_template` (`groupId`, `groupName`, `groupFlags`) VALUES
(44000000, 'Arathi Basin - Stables - Alliance Controlled (graveyard)', 32),
(44000001, 'Arathi Basin - Stables - Horde Controlled (graveyard)', 32),
(44000002, 'Arathi Basin - Blacksmith - Alliance Controlled (graveyard)', 32),
(44000003, 'Arathi Basin - Blacksmith - Horde Controlled (graveyard)', 32),
(44000004, 'Arathi Basin - Farm - Alliance Controlled (graveyard)', 32),
(44000005, 'Arathi Basin - Farm - Horde Controlled (graveyard)', 32),
(44000006, 'Arathi Basin - Gold Mine - Alliance Controlled (graveyard)', 32),
(44000007, 'Arathi Basin - Gold Mine - Horde Controlled (graveyard)', 32),
(44000008, 'Arathi Basin - Lumber Mill - Alliance Controlled (graveyard)', 32),
(44000009, 'Arathi Basin - Lumber Mill - Horde Controlled (graveyard)', 32);

INSERT INTO `spawn_group` (`groupId`, `spawnType`, `spawnId`) VALUES
(44000000, 0, 44000000),
(44000001, 0, 44000001),
(44000002, 0, 44000002),
(44000003, 0, 44000003),
(44000004, 0, 44000004),
(44000005, 0, 44000005),
(44000006, 0, 44000006),
(44000007, 0, 44000007),
(44000008, 0, 44000008),
(44000009, 0, 44000009);

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 33 AND `SourceGroup` = 0 AND `SourceEntry` BETWEEN 44000000 AND 44000009;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`,
    `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(33, 0, 44000000, 0, 0, 11, 0, 5834, 5, 0, '', 0, 0, 0, '', 'Arathi Basin - Stables - Alliance Controlled'),
(33, 0, 44000001, 0, 0, 11, 0, 5834, 4, 0, '', 0, 0, 0, '', 'Arathi Basin - Stables - Horde Controlled'),
(33, 0, 44000002, 0, 0, 11, 0, 8799, 5, 0, '', 0, 0, 0, '', 'Arathi Basin - Blacksmith - Alliance Controlled'),
(33, 0, 44000003, 0, 0, 11, 0, 8799, 4, 0, '', 0, 0, 0, '', 'Arathi Basin - Blacksmith - Horde Controlled'),
(33, 0, 44000004, 0, 0, 11, 0, 8808, 5, 0, '', 0, 0, 0, '', 'Arathi Basin - Farm - Alliance Controlled'),
(33, 0, 44000005, 0, 0, 11, 0, 8808, 4, 0, '', 0, 0, 0, '', 'Arathi Basin - Farm - Horde Controlled'),
(33, 0, 44000006, 0, 0, 11, 0, 8809, 5, 0, '', 0, 0, 0, '', 'Arathi Basin - Gold Mine - Alliance Controlled'),
(33, 0, 44000007, 0, 0, 11, 0, 8809, 4, 0, '', 0, 0, 0, '', 'Arathi Basin - Gold Mine - Horde Controlled'),
(33, 0, 44000008, 0, 0, 11, 0, 8805, 5, 0, '', 0, 0, 0, '', 'Arathi Basin - Lumber Mill - Alliance Controlled'),
(33, 0, 44000009, 0, 0, 11, 0, 8805, 4, 0, '', 0, 0, 0, '', 'Arathi Basin - Lumber Mill - Horde Controlled');
