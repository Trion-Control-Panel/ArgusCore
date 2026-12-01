-- areatrigger / areatrigger_scripts: the Warsong Gulch and Arathi Basin triggers that 2027_01_29_33 moved from the
-- remake maps 2106 / 2107 to the 7.3.5 maps 489 / 529 still had the positions of the remakes.
--
-- 1. Warsong Gulch flag capture points (SpawnId 35 Alliance, 36 Horde). battleground_warsong_gulch.cpp takes its two
--    capture points from these static spawns, and a flag is captured at the own flag's stand. The stored positions are
--    those of the remade flag rooms: 1540.45 1481.22 353.577 and 917.311 1434.0 346.134. In 7.3.5 the flags stand at
--    1540.423 1481.325 351.8284 (facing 3.089233) and 916.0226 1434.405 345.413 (facing 0.01745329) - the positions
--    AshamaneCore and DestinyCore both use for map 489 (BattlegroundWS.cpp, BG_WS_OBJECT_A_FLAG / BG_WS_OBJECT_H_FLAG).
--    The 7.3.5 client has no trigger of its own for the capture (AreaTrigger.db2 26972 has only the six buff triggers
--    and 3649 on map 489), so the server-side spawns stay and only their position is corrected: 1.75 yards lower on
--    the Alliance side, 1.5 yards away on the Horde side.
-- 2. Arathi Basin buff triggers (SpawnId 30 Farm, 31 Gold Mine, 32 Lumber Mill, 33 Blacksmith). They are server-side
--    stand-ins the remake map needed because the client triggers are bound to map 529. On map 529 the 7.3.5 client has
--    the real ones: AreaTrigger.db2 26972 ids 3866 (Stables), 3867 (Farm), 3868 (Lumber Mill), 3869 (Gold Mine) and
--    3870 (Blacksmith). The four stand-ins are 0.2 - 2.7 yards off those positions and the Stables one is missing.
--    The five client triggers are bound to at_battleground_buffs, like the buff triggers of the other battlegrounds
--    (and of Warsong Gulch in 2027_01_30_01), and the four stand-ins are removed so that a spot has one trigger.
--    areatrigger_create_properties / areatrigger_template 29 are left in place (unused after this).
-- Source: client AreaTrigger.db2 7.3.5.26972 (wago.tools export), BattlegroundWS.cpp of the two reference cores.
-- Rows: 2 updated, 4 deleted, 5 inserted. Validated with a rolled back dry run on the test database.

UPDATE `areatrigger` SET `PosX` = 1540.423, `PosY` = 1481.325, `PosZ` = 351.8284, `Orientation` = 3.089233 WHERE `SpawnId` = 35 AND `MapId` = 489;
UPDATE `areatrigger` SET `PosX` = 916.0226, `PosY` = 1434.405, `PosZ` = 345.413, `Orientation` = 0.01745329 WHERE `SpawnId` = 36 AND `MapId` = 489;

DELETE FROM `areatrigger` WHERE `SpawnId` IN (30, 31, 32, 33) AND `MapId` = 529 AND `ScriptName` = 'areatrigger_battleground_buffs';

DELETE FROM `areatrigger_scripts` WHERE `entry` IN (3866, 3867, 3868, 3869, 3870);
INSERT INTO `areatrigger_scripts` (`entry`, `ScriptName`) VALUES
(3866, 'at_battleground_buffs'),
(3867, 'at_battleground_buffs'),
(3868, 'at_battleground_buffs'),
(3869, 'at_battleground_buffs'),
(3870, 'at_battleground_buffs');
