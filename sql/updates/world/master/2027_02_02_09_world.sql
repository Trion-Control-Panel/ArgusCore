-- Battle Pay: the Blizzard shop items of the Legion era.
--
-- RECONSTRUCTED DATA, on request of the server owner (2026-12-03). The items are real: every one was sold in the
-- Blizzard shop while Legion was current and exists in the 7.3.5.26972 client (ItemSparse / Item, class and
-- subclass checked: 15/5 mount, 15/2 companion pet, 4/x helm). Source of the list: warcraft.wiki.gg "Shop items"
-- (sections Mounts, Pets and Removed), rows introduced up to Legion and not removed before 2019.
-- What is NOT original: Blizzard's catalogue ids and layout are not in the client and were never captured, so
-- product, display, group and entry ids (1001+) and the tab names are this project's. Prices are the usual shop
-- prices in US dollars (mounts 25, pets 10, transmog helms 15, per the same wiki page) expressed 1:1 in the server's
-- "Shop Points", which the client shows as dollars; individual historical prices were not verified.
-- The shop stays off by default (FeatureSystem.BpayStore.Enabled = 0).
--
-- Cross-check in the client's own data: Mount.SourceTypeEnum = 9 ("In-Game Shop") marks exactly the 11 Legion-era
-- mounts below, and BattlePetSpecies.SourceTypeEnum = 9 marks 19 pets: the 17 below plus Gryphon Hatchling and Wind
-- Rider Cub, which came with plush toys and were never shop items.
--
-- Left out on purpose:
--   Shu-Zen, the Divine Sentinel (Legion) - no item of that name in the 7.3.5.26972 client data
--   services, WoW Token, game time        - no working delivery path for them (see BattlePay/README.md)
-- Moonkin Hatchling is two items, one per faction (ItemSparse Flags[1]: 68618 Alliance only, 68619 Horde only); both are
-- offered, told apart by the description line.
-- Added at the explicit wish of the server owner although they were NOT in the western shop during Legion:
--   Guardian Cub (72068, the tradeable shop version) - sold from 2011, removed from the shop in June 2014
--   Tyrael's Charger (76755)                         - Annual Pass reward in NA/EU, a shop item only in CN/KR/TW
-- Warforged Nightmare was sold together with the Nightmarish Hitching Post toy (112324): one product, two items.

DELETE FROM `battlepay_shop_entry` WHERE `EntryID` BETWEEN 1001 AND 1099;
DELETE FROM `battlepay_product_item` WHERE `ID` BETWEEN 1001 AND 1099;
DELETE FROM `battlepay_product` WHERE `ProductID` BETWEEN 1001 AND 1099;
DELETE FROM `battlepay_display_info` WHERE `DisplayInfoId` BETWEEN 1001 AND 1099;
DELETE FROM `battlepay_product_group` WHERE `GroupID` IN (1, 2, 15);

-- GroupID follows Battlepay::ProductGroups (Mount = 1, Pets = 2, Transmogs = 15). Icons are item icons of the client.
INSERT INTO `battlepay_product_group` (`GroupID`, `Name`, `IconFileDataID`, `DisplayType`, `Ordering`) VALUES
(1, 'Mounts', 369225, 0, 1),
(2, 'Pets', 254652, 0, 2),
(15, 'Appearances', 841140, 0, 3);

INSERT INTO `battlepay_display_info` (`DisplayInfoId`, `Name1`, `Name3`) VALUES
(1001, 'Celestial Steed', ''),
(1002, 'Winged Guardian', ''),
(1003, 'Heart of the Aspects', ''),
(1004, 'Swift Windsteed', ''),
(1005, 'Armored Bloodwing', ''),
(1006, 'Enchanted Fey Dragon', ''),
(1007, 'Iron Skyreaver', ''),
(1008, 'Warforged Nightmare', ''),
(1009, 'Grinning Reaver', ''),
(1010, 'Mystic Runesaber', ''),
(1011, 'Luminous Starseeker', ''),
(1012, 'Pandaren Monk', ''),
(1013, 'Lil'' Phylactery', ''),
(1014, 'Lil'' XT', ''),
(1015, 'Lil'' Ragnaros', ''),
(1016, 'Cenarion Hatchling', ''),
(1017, 'Soul of the Aspects', ''),
(1018, 'Cinder Kitten', ''),
(1019, 'Blossoming Ancient', ''),
(1020, 'Alterac Brandy', ''),
(1021, 'Argi', ''),
(1022, 'Brightpaw', ''),
(1023, 'Mischief', ''),
(1024, 'Twilight', ''),
(1025, 'Shadow', ''),
(1026, 'Jewel of the Firelord', ''),
(1027, 'Crown of Eternal Winter', ''),
(1028, 'Hood of Hungering Darkness', ''),
(1029, 'Moonkin Hatchling', 'Alliance'),
(1030, 'Moonkin Hatchling', 'Horde'),
(1031, 'Guardian Cub', ''),
(1032, 'Tyrael''s Charger', '');

-- WebsiteType: 21 mount, 30 battle pet, 3 item (Battlepay::WebsiteType)
INSERT INTO `battlepay_product` (`ProductID`, `Type`, `WebsiteType`, `DisplayInfoID`, `ShopPointsPrice`) VALUES
(1001, 0, 21, 1001, 25), -- Celestial Steed (Wrath of the Lich King)
(1002, 0, 21, 1002, 25), -- Winged Guardian (Cataclysm)
(1003, 0, 21, 1003, 25), -- Heart of the Aspects (Cataclysm)
(1004, 0, 21, 1004, 25), -- Swift Windsteed (Mists of Pandaria)
(1005, 0, 21, 1005, 25), -- Armored Bloodwing (Mists of Pandaria)
(1006, 0, 21, 1006, 25), -- Enchanted Fey Dragon (Mists of Pandaria)
(1007, 0, 21, 1007, 25), -- Iron Skyreaver (Mists of Pandaria)
(1008, 0, 21, 1008, 25), -- Warforged Nightmare (Warlords of Draenor)
(1009, 0, 21, 1009, 25), -- Grinning Reaver (Warlords of Draenor)
(1010, 0, 21, 1010, 25), -- Mystic Runesaber (Warlords of Draenor)
(1011, 0, 21, 1011, 25), -- Luminous Starseeker (Legion)
(1012, 0, 30, 1012, 10), -- Pandaren Monk (Wrath of the Lich King)
(1013, 0, 30, 1013, 10), -- Lil' Phylactery (Wrath of the Lich King)
(1014, 0, 30, 1014, 10), -- Lil' XT (Wrath of the Lich King)
(1015, 0, 30, 1015, 10), -- Lil' Ragnaros (Cataclysm)
(1016, 0, 30, 1016, 10), -- Cenarion Hatchling (Cataclysm)
(1017, 0, 30, 1017, 10), -- Soul of the Aspects (Cataclysm)
(1018, 0, 30, 1018, 10), -- Cinder Kitten (Mists of Pandaria)
(1019, 0, 30, 1019, 10), -- Blossoming Ancient (Mists of Pandaria)
(1020, 0, 30, 1020, 10), -- Alterac Brandy (Mists of Pandaria)
(1021, 0, 30, 1021, 10), -- Argi (Warlords of Draenor)
(1022, 0, 30, 1022, 10), -- Brightpaw (Warlords of Draenor)
(1023, 0, 30, 1023, 10), -- Mischief (Legion)
(1024, 0, 30, 1024, 10), -- Twilight (Legion)
(1025, 0, 30, 1025, 10), -- Shadow (Legion)
(1026, 0, 3, 1026, 15), -- Jewel of the Firelord (Mists of Pandaria)
(1027, 0, 3, 1027, 15), -- Crown of Eternal Winter (Mists of Pandaria)
(1028, 0, 3, 1028, 15), -- Hood of Hungering Darkness (Mists of Pandaria)
(1029, 0, 30, 1029, 10), -- Moonkin Hatchling, Alliance (Cataclysm)
(1030, 0, 30, 1030, 10), -- Moonkin Hatchling, Horde (Cataclysm)
(1031, 0, 30, 1031, 10), -- Guardian Cub (Cataclysm) - not in the Legion shop
(1032, 0, 21, 1032, 25); -- Tyrael's Charger (Cataclysm) - not in the western Legion shop

INSERT INTO `battlepay_product_item` (`ID`, `ProductID`, `ItemID`, `Quantity`) VALUES
(1001, 1001, 54811, 1),
(1002, 1002, 69846, 1),
(1003, 1003, 78924, 1),
(1004, 1004, 92724, 1),
(1005, 1005, 95341, 1),
(1006, 1006, 97989, 1),
(1007, 1007, 107951, 1),
(1008, 1008, 112326, 1),
(1009, 1008, 112324, 1),
(1010, 1009, 112327, 1),
(1011, 1010, 122469, 1),
(1012, 1011, 147901, 1),
(1013, 1012, 49665, 1),
(1014, 1013, 49693, 1),
(1015, 1014, 54847, 1),
(1016, 1015, 68385, 1),
(1017, 1016, 70099, 1),
(1018, 1017, 78916, 1),
(1019, 1018, 92707, 1),
(1020, 1019, 98550, 1),
(1021, 1020, 106240, 1),
(1022, 1021, 118516, 1),
(1023, 1022, 128424, 1),
(1024, 1023, 141893, 1),
(1025, 1024, 147900, 1),
(1026, 1025, 151234, 1),
(1027, 1026, 95474, 1),
(1028, 1027, 95475, 1),
(1029, 1028, 97213, 1),
(1030, 1029, 68618, 1),
(1031, 1030, 68619, 1),
(1032, 1031, 72068, 1),
(1033, 1032, 76755, 1);

INSERT INTO `battlepay_shop_entry` (`EntryID`, `GroupID`, `ProductID`, `Ordering`) VALUES
(1001, 1, 1001, 0),
(1002, 1, 1002, 1),
(1003, 1, 1003, 2),
(1004, 1, 1004, 3),
(1005, 1, 1005, 4),
(1006, 1, 1006, 5),
(1007, 1, 1007, 6),
(1008, 1, 1008, 7),
(1009, 1, 1009, 8),
(1010, 1, 1010, 9),
(1011, 1, 1011, 10),
(1012, 2, 1012, 0),
(1013, 2, 1013, 1),
(1014, 2, 1014, 2),
(1015, 2, 1015, 3),
(1016, 2, 1016, 4),
(1017, 2, 1017, 5),
(1018, 2, 1018, 6),
(1019, 2, 1019, 7),
(1020, 2, 1020, 8),
(1021, 2, 1021, 9),
(1022, 2, 1022, 10),
(1023, 2, 1023, 11),
(1024, 2, 1024, 12),
(1025, 2, 1025, 13),
(1026, 15, 1026, 0),
(1027, 15, 1027, 1),
(1028, 15, 1028, 2),
(1029, 2, 1029, 14),
(1030, 2, 1030, 15),
(1031, 2, 1031, 16),
(1032, 1, 1032, 11);

-- Icons and 3D models, from 7.3.5 client data:
--   icon   = Item.IconFileDataID of the delivered item (battlepay_display_info.FileDataID)
--   mounts = Item -> ItemEffect spell -> Mount (SourceSpellID) -> MountXDisplay.CreatureDisplayInfoID
--   pets   = Item -> ItemEffect spell -> BattlePetSpecies (SummonSpellID) -> CreatureID -> first creature_template_model
--            display of that creature in the world database
-- VisualId is the UiModelScene the model is shown in. The shop looks for an actor tagged "item" in it; the scenes of
-- the mount and pet journals (Mount.UiModelSceneID, BattlePetSpecies.CardUIModelSceneID) do not have one and show
-- nothing. Which scene Blizzard used for which product is not known: scene 10 (actor at the origin, NormalizedScale
-- 0.37) for all, scene 72 (origin, 0.7) for three pets that overflow their tile with 10. Chosen by eye in game: a
-- HIGHER NormalizedScale shows the model SMALLER (0.25, 0.16 and 0.10 were tried first and each was bigger).
-- The client draws a tile from the display info of the shop entry and falls back to the product's; both point at
-- the same row here.
UPDATE `battlepay_display_info` SET `FileDataID` = 369225 WHERE `DisplayInfoId` = 1001;
UPDATE `battlepay_display_info` SET `FileDataID` = 526356 WHERE `DisplayInfoId` = 1002;
UPDATE `battlepay_display_info` SET `FileDataID` = 576138 WHERE `DisplayInfoId` = 1003;
UPDATE `battlepay_display_info` SET `FileDataID` = 773250 WHERE `DisplayInfoId` = 1004;
UPDATE `battlepay_display_info` SET `FileDataID` = 804461 WHERE `DisplayInfoId` = 1005;
UPDATE `battlepay_display_info` SET `FileDataID` = 841541 WHERE `DisplayInfoId` = 1006;
UPDATE `battlepay_display_info` SET `FileDataID` = 943739 WHERE `DisplayInfoId` = 1007;
UPDATE `battlepay_display_info` SET `FileDataID` = 986419 WHERE `DisplayInfoId` = 1008;
UPDATE `battlepay_display_info` SET `FileDataID` = 986420 WHERE `DisplayInfoId` = 1009;
UPDATE `battlepay_display_info` SET `FileDataID` = 1096090 WHERE `DisplayInfoId` = 1010;
UPDATE `battlepay_display_info` SET `FileDataID` = 1616898 WHERE `DisplayInfoId` = 1011;
UPDATE `battlepay_display_info` SET `FileDataID` = 328269 WHERE `DisplayInfoId` = 1012;
UPDATE `battlepay_display_info` SET `FileDataID` = 134514 WHERE `DisplayInfoId` = 1013;
UPDATE `battlepay_display_info` SET `FileDataID` = 254104 WHERE `DisplayInfoId` = 1014;
UPDATE `battlepay_display_info` SET `FileDataID` = 254652 WHERE `DisplayInfoId` = 1015;
UPDATE `battlepay_display_info` SET `FileDataID` = 656241 WHERE `DisplayInfoId` = 1016;
UPDATE `battlepay_display_info` SET `FileDataID` = 574806 WHERE `DisplayInfoId` = 1017;
UPDATE `battlepay_display_info` SET `FileDataID` = 666530 WHERE `DisplayInfoId` = 1018;
UPDATE `battlepay_display_info` SET `FileDataID` = 874857 WHERE `DisplayInfoId` = 1019;
UPDATE `battlepay_display_info` SET `FileDataID` = 132620 WHERE `DisplayInfoId` = 1020;
UPDATE `battlepay_display_info` SET `FileDataID` = 1044790 WHERE `DisplayInfoId` = 1021;
UPDATE `battlepay_display_info` SET `FileDataID` = 1116250 WHERE `DisplayInfoId` = 1022;
UPDATE `battlepay_display_info` SET `FileDataID` = 1411879 WHERE `DisplayInfoId` = 1023;
UPDATE `battlepay_display_info` SET `FileDataID` = 1616893 WHERE `DisplayInfoId` = 1024;
UPDATE `battlepay_display_info` SET `FileDataID` = 1634262 WHERE `DisplayInfoId` = 1025;
UPDATE `battlepay_display_info` SET `FileDataID` = 840662 WHERE `DisplayInfoId` = 1026;
UPDATE `battlepay_display_info` SET `FileDataID` = 841140 WHERE `DisplayInfoId` = 1027;
UPDATE `battlepay_display_info` SET `FileDataID` = 841875 WHERE `DisplayInfoId` = 1028;
UPDATE `battlepay_display_info` SET `FileDataID` = 467893 WHERE `DisplayInfoId` = 1029;
UPDATE `battlepay_display_info` SET `FileDataID` = 467894 WHERE `DisplayInfoId` = 1030;
UPDATE `battlepay_display_info` SET `FileDataID` = 519402 WHERE `DisplayInfoId` = 1031;
UPDATE `battlepay_display_info` SET `FileDataID` = 577318 WHERE `DisplayInfoId` = 1032;

DELETE FROM `battlepay_display_info_visuals` WHERE `DisplayInfoId` BETWEEN 1001 AND 1099;
INSERT INTO `battlepay_display_info_visuals` (`DisplayInfoId`, `DisplayId`, `VisualId`, `ProductName`) VALUES
(1001, 31958, 10, 'Celestial Steed'),
(1002, 38260, 10, 'Winged Guardian'),
(1003, 40029, 10, 'Heart of the Aspects'),
(1004, 46729, 10, 'Swift Windsteed'),
(1005, 48020, 10, 'Armored Bloodwing'),
(1006, 48714, 10, 'Enchanted Fey Dragon'),
(1007, 53038, 10, 'Iron Skyreaver'),
(1008, 55896, 10, 'Warforged Nightmare'),
(1009, 55907, 10, 'Grinning Reaver'),
(1010, 62148, 10, 'Mystic Runesaber'),
(1011, 76586, 10, 'Luminous Starseeker'),
(1012, 30414, 10, 'Pandaren Monk'),
(1013, 30507, 72, 'Lil'' Phylactery'),
(1014, 32031, 10, 'Lil'' XT'),
(1015, 37541, 72, 'Lil'' Ragnaros'),
(1016, 16943, 10, 'Cenarion Hatchling'),
(1017, 40019, 10, 'Soul of the Aspects'),
(1018, 46720, 10, 'Cinder Kitten'),
(1019, 48934, 72, 'Blossoming Ancient'),
(1020, 51988, 10, 'Alterac Brandy'),
(1021, 61128, 10, 'Argi'),
(1022, 64621, 10, 'Brightpaw'),
(1023, 73353, 10, 'Mischief'),
(1024, 76595, 10, 'Twilight'),
(1025, 77501, 10, 'Shadow'),
(1029, 37526, 10, 'Moonkin Hatchling'),
(1030, 37527, 10, 'Moonkin Hatchling'),
(1031, 38359, 10, 'Guardian Cub'),
(1032, 39530, 10, 'Tyrael''s Charger');

UPDATE `battlepay_shop_entry` SET `DisplayInfoID` = `ProductID` WHERE `EntryID` BETWEEN 1001 AND 1099;
