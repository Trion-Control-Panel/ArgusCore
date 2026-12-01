-- Five custom gameobject templates of ours replaced by the real Legion objects they stood in for.
--
-- What was wrong: the artifact forge of the warlock hall, the warlock scenario's Tome, the portal at Caer Darrow and the
-- two demon hunter troop training objects were templates with invented ids (1107001, 1522002, 1220012, 1519001,
-- 1519002) and invented looks, although the real objects exist.
--
-- Sources:
--  245004 Felblood Altar (type 47 artifact forge): template and spawn sniffed in build 22810 (AshamaneCore and DestinyCore
--         world dumps, gameobject guid 20372813 on map 1107, template addon flags 270336); the name is missing there and
--         comes from the TrinityCore master dump (build 46924, same data). The spawn moves to the sniffed place.
--  245924 Tome of Blighted Implements (type 3 chest, personal loot 64011): TrinityCore master dump, build 32305 (8.2.5);
--         the 7.3.5 dumps know the entry by name only. Open text 19676 is "Collecting" in broadcast_text. No spawn was
--         sniffed: ours stays where it was placed. Loot 64011 is the retail loot id; its content (item 132512, the
--         quest's Tome) is what our stand-in dropped, the chance is not sniffed. The template addon flag 16 (not
--         selectable) is ours: the scenario script lifts it when Nelach falls.
--  251699 Portal to Tol Barad (type 10 goober casting 218595 Teleport: Tol Barad as the player): TrinityCore master dump,
--         build 32305 (8.2.5); the 7.3.5 dumps know the entry by name only. No spawn was sniffed: ours stays.
--  250891 / 250892 Training Troops (type 45, shipment containers 137 / 138): the templates are already in our data
--         (build 22566). 250892 has a sniffed spawn (build 22810, guid 20375067 in both 7.3.5 dumps), which is used;
--         250891 has none, ours stays where it was placed.
--
-- That these are Legion (7.3.5 or earlier) content, independent of the reference cores:
--  245004: the row itself is a 7.1 sniff (VerifiedBuild 22810); warcraft.wiki.gg "Felblood Altar" (the warlocks' artifact
--          forge in Dreadscar Rift): "Patch 7.0.3 (2016-07-19): Added."
--  250891 / 250892: our own base rows are 7.0.3 sniffs (VerifiedBuild 22566), the spawn a 7.1 sniff (22810).
--  245924: Wowhead's tooltip data lists object 245924 "Tome of Blighted Implements" as a Container in Dreadscar Rift (zone
--          7918, a Legion zone); warcraft.wiki.gg "Tome of Blighted Implements": "Patch 7.0.3 (2016-07-19): Added."; our
--          gameobject_template has 17 rows with ids 245900..245950 sniffed in 7.x and 3,091 rows with higher ids sniffed
--          in 7.0.3 / 7.1 (builds 22522..22810), so the id was allocated before Legion's release. Wowhead's "Added in
--          patch" field itself could not be read (the page serves it by script). The template DATA is from 8.2.5.
--  251699: Wowhead's tooltip data lists object 251699 "Portal to Tol Barad" (Interactive) in Western Plaguelands at
--          69.2, 79 (Caer Darrow, where ours stands); warcraft.wiki.gg "An Eye for a Scepter" (objective "Take the portal
--          to Tol Barad"): "Patch 7.0.3 (2016-07-19): Added."; 53 rows with ids 251650..251750 in our data are 7.x
--          sniffs. Its spell 218595 "Teleport: Tol Barad" is in the 7.3.5.26972 client. The template DATA is from 8.2.5.
--
-- Rows: 3 templates added, 2 addons, 1 loot row, 5 spawns switched (2 of them moved to sniffed positions), 2 visibility
-- conditions re-keyed, 5 custom templates removed with their addon / loot rows.
-- Validated with a rolled-back dry run on the test database; not tested in game.
-- The script constant GO_TOME_OF_BLIGHTED_IMPLEMENTS changes with this file (instance_dreadscar_rift_scenario.cpp).

DELETE FROM `gameobject_template` WHERE `entry` IN (245004, 245924, 251699);
INSERT INTO `gameobject_template` (`entry`, `type`, `displayId`, `name`, `IconName`, `castBarCaption`, `unk1`, `size`, `Data0`, `Data1`, `Data2`, `Data3`,
    `Data4`, `Data5`, `Data6`, `Data7`, `Data8`, `Data9`, `Data10`, `Data11`, `Data12`, `Data13`, `Data14`, `Data15`, `Data16`, `Data17`, `Data18`, `Data19`,
    `Data20`, `Data21`, `Data22`, `Data23`, `Data24`, `Data25`, `Data26`, `Data27`, `Data28`, `Data29`, `Data30`, `Data31`, `Data32`, `Data33`,
    `RequiredLevel`, `AIName`, `ScriptName`, `VerifiedBuild`) VALUES
(245004, 47, 31145, 'Felblood Altar', '', '', '', 1, 38731, 1, 0, 652, 15, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, '', 'go_felblood_altar', 22810),
(245924, 3, 26998, 'Tome of Blighted Implements', 'questinteract', 'Collecting', '', 1, 1691, 0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 19676, 0, 0, 0, 0, 0, 1,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 64011, 0, 0, 0, 0, '', '', 32305),
(251699, 10, 8834, 'Portal to Tol Barad', 'questinteract', '', '', 1, 0, 0, 0, 3000, 0, 0, 0, 0, 0, 0, 218595, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 0, 43929, 1, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, '', '', 32305);

DELETE FROM `gameobject_template_addon` WHERE `entry` IN (245004, 245924);
INSERT INTO `gameobject_template_addon` (`entry`, `faction`, `flags`) VALUES
(245004, 0, 270336),
(245924, 0, 16);

DELETE FROM `gameobject_loot_template` WHERE `Entry` = 64011;
INSERT INTO `gameobject_loot_template` (`Entry`, `ItemType`, `Item`, `Chance`, `QuestRequired`, `LootMode`, `GroupId`, `MinCount`, `MaxCount`, `Comment`) VALUES
(64011, 0, 132512, 100, 0, 1, 0, 1, 1, 'Tome of Blighted Implements');

-- Felblood Altar: the sniffed spawn
UPDATE `gameobject` SET `id` = 245004, `position_x` = 3132.8, `position_y` = 1131.16, `position_z` = 286.731, `orientation` = 3.92708,
    `rotation0` = 0, `rotation1` = 0, `rotation2` = 0.923862, `rotation3` = -0.382725, `spawntimesecs` = 7200, `VerifiedBuild` = 22810
    WHERE `guid` = 11070000 AND `id` IN (1107001, 245004);
-- Training Troops (Illidari): the sniffed spawn
UPDATE `gameobject` SET `id` = 250892, `position_x` = 1602.93, `position_y` = 1411.72, `position_z` = 243.793, `orientation` = 0.205928,
    `rotation0` = 0, `rotation1` = 0, `rotation2` = 0.102782, `rotation3` = 0.994704, `spawntimesecs` = 7200, `VerifiedBuild` = 22810
    WHERE `guid` = 15191002 AND `id` IN (1519002, 250892);
-- No sniffed spawn: the place stays
UPDATE `gameobject` SET `id` = 250891 WHERE `guid` = 15191001 AND `id` = 1519001;
UPDATE `gameobject` SET `id` = 245924 WHERE `guid` = 15220002 AND `id` = 1522002;
UPDATE `gameobject` SET `id` = 251699 WHERE `guid` = 10000017 AND `id` = 1220012;

UPDATE `conditions` SET `SourceEntry` = 251699 WHERE `SourceTypeOrReferenceId` = 32 AND `SourceGroup` = 5 AND `SourceEntry` = 1220012;
UPDATE `conditions` SET `SourceEntry` = 245924 WHERE `SourceTypeOrReferenceId` = 32 AND `SourceGroup` = 5 AND `SourceEntry` = 1522002;

DELETE FROM `gameobject_template` WHERE `entry` IN (1107001, 1522002, 1220012, 1519001, 1519002);
DELETE FROM `gameobject_template_addon` WHERE `entry` IN (1107001, 1522002, 1220012, 1519001, 1519002);
DELETE FROM `gameobject_loot_template` WHERE `Entry` = 1522002;
