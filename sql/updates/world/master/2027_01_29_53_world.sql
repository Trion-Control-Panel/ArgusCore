-- creature_template_addon / creature_addon / creature_equip_template: mounts, an emote and items that are not in the
-- 7.3.5 client, replaced by the values of the 7.3.5 references where they have one.
--
-- Startup errors removed (30 lines):
--   "Creature (Entry: N) has invalid displayInfoId (N) for mount defined in `creature_template_addon`" (4)
--   "Creature (GUID: N) has invalid displayInfoId (N) for mount defined in `creature_addon`" (9)
--   "Creature (GUID: N) has invalid emote (718) defined in `creature_addon`." (6)
--   "Unknown item (ID=N) in creature_equip_template.ItemIDN for CreatureID = N and ID=1, forced to 0." (11)
--
-- 1. Mount displays 23056, 24447, 24891, 26363 are not in CreatureDisplayInfo.db2 7.3.5.26972. AshamaneCore and
--    DestinyCore have 17722, 27913, 9074, 26303 for the same four templates; all four are in the client table.
--    The nine creature_addon rows are spawns of two of those templates (27220, 29344) and carry the same dead display
--    as their template; they get the template's replacement.
-- 2. Emote 718 is not in Emotes.db2 7.3.5; the six spawns keep their addon row with emote 0, as the loader does.
-- 3. Items 53835, 50127, 153892, 165700, 165701 are not in Item.db2 7.3.5. Both references have 118409 in place of
--    53835 (seven creatures), 32336 in place of 50127 (58765) and 33295 in place of 153892 (132659); all three are
--    in Item.db2. 46140 is in neither reference, so its two slots are cleared (what the loader does).
--
-- Rows: 4 + 9 + 6 + 10 updated. Validated with a rolled back dry run on the test database.

-- 1. mounts
UPDATE `creature_template_addon` SET `mount`=17722 WHERE `entry`=25286 AND `mount`=23056;
UPDATE `creature_template_addon` SET `mount`=27913 WHERE `entry`=27220 AND `mount`=24447;
UPDATE `creature_template_addon` SET `mount`=9074 WHERE `entry`=28063 AND `mount`=24891;
UPDATE `creature_template_addon` SET `mount`=26303 WHERE `entry`=29344 AND `mount`=26363;
UPDATE `creature_addon` SET `mount`=27913 WHERE `mount`=24447 AND `guid` IN (103388, 103391, 103394, 103396, 103398, 103400, 103403, 103411)
    AND `guid` IN (SELECT `guid` FROM `creature` WHERE `id`=27220);
UPDATE `creature_addon` SET `mount`=26303 WHERE `mount`=26363 AND `guid`=123495 AND `guid` IN (SELECT `guid` FROM `creature` WHERE `id`=29344);

-- 2. emote
UPDATE `creature_addon` SET `emote`=0 WHERE `emote`=718 AND `guid` IN (55168, 55169, 55170, 55171, 55172, 55173);

-- 3. equipment
UPDATE `creature_equip_template` SET `ItemID1`=118409 WHERE `ItemID1`=53835 AND `ID`=1 AND `CreatureID` IN (10540, 31649, 39654, 40391, 42283, 52924, 53069);
UPDATE `creature_equip_template` SET `ItemID3`=32336 WHERE `ItemID3`=50127 AND `ID`=1 AND `CreatureID`=58765;
UPDATE `creature_equip_template` SET `ItemID2`=33295 WHERE `ItemID2`=153892 AND `ID`=1 AND `CreatureID`=132659;
UPDATE `creature_equip_template` SET `ItemID1`=0, `AppearanceModID1`=0, `ItemVisual1`=0, `ItemID2`=0, `AppearanceModID2`=0, `ItemVisual2`=0
    WHERE `ItemID1`=165700 AND `ItemID2`=165701 AND `ID`=1 AND `CreatureID`=46140;
