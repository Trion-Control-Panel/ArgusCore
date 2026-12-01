-- gameobject_template: 12 existing templates whose spawns were refused or reported for their displayId
-- ("has an invalid displayId (N), not loaded" / "doesn't have a displayId (0), not loaded").
--  * 7 placeholder rows of the base dump (type 0, displayId 0, no data, VerifiedBuild 0) for objects of Return to Karazhan
--    and Trueshot Lodge are replaced by the sniffed row of the TrinityCore master TDB 1210.26091 (same checks as in
--    2027_01_29_11_world.sql: displayId in the 7.3.5 GameObjectDisplayInfo.db2, no field past the 7.3.5 structure), with
--    their gameobject_template_addon rows (faction in FactionTemplate.db2, WorldEffectID in WorldEffect.db2, AIAnimKitID
--    in AnimKit.db2).
--  * 195254 (Brewfest decoration, 16 spawns) had the later remodel 57059, which the 7.3.5 client does not have; both 7.3.5
--    reference databases use 8988.
--  * 176573 Alliance Bell had displayId 0; both reference databases and TrinityCore master have 3972.
--  * 182522 / 182523 Zangarmarsh Banner and 185324 Chessboard (Karazhan chess event aura generator) had 1287, which is
--    not in the 7.3.5 GameObjectDisplayInfo.db2, so their spawns were not loaded; both reference databases use 299.
-- Only the listed columns change; names, ScriptName and StringId stay.
UPDATE `gameobject_template` SET `type`=10, `displayId`=39070, `IconName`='', `castBarCaption`='', `size`=1, `Data13`=1, `VerifiedBuild`=64877 WHERE `entry`=266295 AND `type`=0 AND `displayId`=0;
UPDATE `gameobject_template` SET `type`=10, `displayId`=39195, `IconName`='', `castBarCaption`='', `size`=1, `Data3`=10000, `VerifiedBuild`=64877 WHERE `entry`=266576 AND `type`=0 AND `displayId`=0;
UPDATE `gameobject_template` SET `type`=10, `displayId`=39195, `IconName`='', `castBarCaption`='', `size`=1, `Data3`=10000, `Data13`=1, `VerifiedBuild`=64877 WHERE `entry`=266577 AND `type`=0 AND `displayId`=0;
UPDATE `gameobject_template` SET `type`=3, `displayId`=10315, `IconName`='questinteract', `castBarCaption`='', `size`=1, `Data0`=1634, `Data3`=1, `Data10`=1, `Data11`=1, `Data12`=1, `Data13`=1, `Data20`=543, `Data25`=1959, `Data27`=1, `Data30`=70641, `VerifiedBuild`=64877 WHERE `entry`=266592 AND `type`=0 AND `displayId`=0;
UPDATE `gameobject_template` SET `type`=10, `displayId`=10315, `IconName`='', `castBarCaption`='', `size`=24.7312, `Data3`=100, `Data10`=232397, `Data13`=1, `Data23`=1, `Data26`=1, `VerifiedBuild`=64877 WHERE `entry`=266826 AND `type`=0 AND `displayId`=0;
UPDATE `gameobject_template` SET `type`=3, `displayId`=39966, `IconName`='', `castBarCaption`='Retrieving', `size`=1, `Data0`=93, `Data14`=23645, `Data20`=2048, `Data30`=71309, `Data31`=1, `VerifiedBuild`=64877 WHERE `entry`=267190 AND `type`=0 AND `displayId`=0;
UPDATE `gameobject_template` SET `type`=45, `displayId`=9510, `IconName`='', `castBarCaption`='', `size`=1, `Data0`=232, `VerifiedBuild`=61609 WHERE `entry`=268621 AND `type`=0 AND `displayId`=0;

UPDATE `gameobject_template` SET `displayId`=8988 WHERE `entry`=195254 AND `displayId`=57059;
UPDATE `gameobject_template` SET `displayId`=3972 WHERE `entry`=176573 AND `displayId`=0;
UPDATE `gameobject_template` SET `displayId`=299 WHERE `entry` IN (182522, 182523, 185324) AND `displayId`=1287;

DELETE FROM `gameobject_template_addon` WHERE `entry` IN (266295, 266576, 266577, 266592, 266826, 267190, 268621);
INSERT INTO `gameobject_template_addon`
(`entry`, `faction`, `flags`, `mingold`, `maxgold`, `artkit0`, `artkit1`, `artkit2`, `artkit3`, `artkit4`, `WorldEffectID`, `AIAnimKitID`) VALUES
(266295, 114, 4194336, 0, 0, 0, 0, 0, 0, 0, 0, 0),
(266576, 114, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0),
(266577, 114, 32, 0, 0, 0, 0, 0, 0, 0, 0, 0),
(266592, 94, 2113568, 0, 0, 0, 0, 0, 0, 0, 2437, 0),
(266826, 0, 32, 0, 0, 0, 0, 0, 0, 0, 2869, 0),
(267190, 0, 4, 0, 0, 0, 0, 0, 0, 0, 0, 12379),
(268621, 0, 262144, 0, 0, 0, 0, 0, 0, 0, 0, 0);
