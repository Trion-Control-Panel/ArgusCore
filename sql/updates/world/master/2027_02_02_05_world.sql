-- Fluga the Scalekeeper (111420), flight master of Hafr Fjall in Stormheim.
-- Left out of the Broken Isles import because only DestinyCore has the spawn and the row is hand-made there. Confirmed
-- since: the owner found her on warcraft.wiki.gg as a Stormheim flight master added in 7.0.3 (id 111420), our sniffed
-- template has the subname "Flight Master", and the reference position lies 7.9 yards from the client's taxi node
-- 1863 "Hafr Fjall, Stormheim" (TaxiNodes.db2 7.3.5.26972: 1797.35 1816.70 298.40). Position and facing are DestinyCore's.
DELETE FROM `creature` WHERE `guid` = 40900000;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES
(40900000,111420,1220,7541,8393,'0',0,0,0,-1,0,0,1800.12,1809.34,298.341,2.64147,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,0);

-- flight master flag (8192), which the template lacked
UPDATE `creature_template` SET `npcflag` = `npcflag` | 8192 WHERE `entry` = 111420;
