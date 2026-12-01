-- points_of_interest: 47 map markers that guard gossip options point to but that do not exist.
--
-- Startup log: "Table `gossip_menu_option` for menu N, id N use non-existing ActionPoiID N, ignoring" (49 lines,
-- 47 ids): the guard still answers, but no marker is put on the map. Menus: Orgrimmar 3284, Thunder Bluff 3330,
-- Undercity 3355 / 10767 / 10768 / 10769, Azure Watch 8138, Eversong 8205, Dalaran 10097.
--
-- Source: AshamaneCore and DestinyCore 7.3.5 dumps (identical rows under the same ids). The ids are the
-- TrinityCore 4.3.4 TDB ids + 10000 and every row was compared with that TDB too (same name, same position), so
-- three dumps agree. Exception: 10347 - both 7.3.5 dumps have overwritten it with "Orgrimmar Auction House", while
-- the option that uses it opens menu 10756 ("If you want to learn to mine, talk to Brom Killian..."); the 4.3.4
-- row 347 "Undercity Mining Trainer" is used instead.
-- Each marker was checked against the text of the submenu the same option opens (ActionMenuID); they agree.
-- NOT fixed here: in the Undercity guard menus 10767 / 10768 / 10769 the option LABELS are shifted against their
-- (ActionMenuID, ActionPoiID) pair in every dump (e.g. "Guild Master & Vendor" opens the battlemaster text and
-- marker). The marker rows are right for the submenu; the labels need a sniff of those menus.
-- Rows: 47 inserted.
-- Validation: none of the ids exists in points_of_interest; column layout identical to the reference; dry run in a
-- rolled-back transaction.

DELETE FROM `points_of_interest` WHERE `ID` IN (
    10189, 10212, 10227, 10230, 10231, 10233, 10235, 10296, 10318, 10319, 10320, 10321, 10322, 10323, 10324, 10325,
    10326, 10327, 10330, 10331, 10332, 10333, 10334, 10335, 10336, 10337, 10338, 10339, 10340, 10341, 10342, 10343,
    10344, 10345, 10346, 10347, 10348, 10376, 10391, 10392, 10393, 10394, 10395, 10396, 10397, 10622, 10623
);
INSERT INTO `points_of_interest` (`ID`, `PositionX`, `PositionY`, `Icon`, `Flags`, `Importance`, `Name`, `VerifiedBuild`) VALUES
(10189, 1842, -4477.72, 7, 99, 0, 'Orgrimmar Inscription', 0),
(10212, -3887, -11485, 7, 99, 0, 'Exodar Inscription', 0),
(10227, -4191, -12469.6, 7, 583, 0, 'Azure Watch, Alchemist', 0),
(10230, -4157, -12470.4, 7, 583, 0, 'Azure Watch, Engineering Trainer', 0),
(10231, -4199, -12469.9, 7, 583, 0, 'Azure Watch, First Aid Trainer', 0),
(10233, -4189, -12459.5, 7, 583, 0, 'Azure Watch, Herbalist', 0),
(10235, -4179, -12493.1, 7, 583, 0, 'Azure Watch, Mining Trainer', 0),
(10296, -999.381, 213.664, 7, 99, 0, 'Thunder Bluff Inscription', 0),
(10318, 1650.31, 240.191, 7, 99, 0, 'Undercity Auction House', 0),
(10319, 1595.64, 232.456, 7, 99, 0, 'Undercity Bank', 0),
(10320, 1576.99, 195.566, 7, 99, 0, 'Undercity Barber', 0),
(10321, 1565.9, 271.435, 7, 99, 0, 'Undercity Bat Handler', 0),
(10322, 1299.13, 347.983, 7, 99, 0, 'Battlemasters Undercity', 0),
(10323, 1594.17, 205.572, 7, 99, 0, 'Undercity Guild Master', 0),
(10324, 1639.43, 220.998, 7, 99, 0, 'Undercity Inn', 0),
(10325, 1499.75, 53.1442, 7, 103, 0, 'Undercity Locksmith', 0),
(10326, 1632.69, 219.403, 7, 99, 0, 'Undercity Mailbox', 0),
(10327, 1634.18, 226.768, 7, 99, 0, 'Anya Maulray', 0),
(10330, 1299.26, 316.787, 7, 99, 0, 'Champion Cyssa Dawnrose', 0),
(10331, 1781.09, 53.0096, 7, 99, 0, 'Undercity Mage Trainers', 0),
(10332, 1758.34, 401.507, 7, 99, 0, 'Undercity Priest Trainers', 0),
(10333, 1418.56, 65.0243, 7, 99, 0, 'Undercity Rogue Trainers', 0),
(10334, 1780.92, 53.1697, 7, 99, 0, 'Undercity Warlock Trainers', 0),
(10335, 1775.6, 418.193, 7, 99, 0, 'Undercity Warrior Trainers', 0),
(10336, 1419.83, 417.197, 7, 99, 0, 'The Apothecarium', 0),
(10337, 1696, 285.042, 7, 99, 0, 'Undercity Blacksmithing Trainer', 0),
(10338, 1596.35, 274.684, 7, 99, 0, 'Undercity Cooking Trainer', 0),
(10339, 1488.54, 280.194, 7, 99, 0, 'Undercity Enchanting Trainer', 0),
(10340, 1408.59, 143.431, 7, 99, 0, 'Undercity Engineering Trainer', 0),
(10341, 1519.65, 167.199, 7, 99, 0, 'Undercity First Aid Trainer', 0),
(10342, 1679.9, 89.0227, 7, 99, 0, 'Undercity Fishing Trainer', 0),
(10343, 1558.09, 349.37, 7, 99, 0, 'Undercity Herbalism Trainer', 0),
(10344, 1502.57, 285.859, 7, 99, 0, 'Undercity Inscription', 0),
(10345, 1498.76, 196.433, 7, 99, 0, 'Undercity Leatherworking Trainer', 0),
(10346, 1498.61, 196.466, 7, 99, 0, 'Undercity Skinning Trainer', 0),
(10347, 1642.88, 335.588, 7, 99, 0, 'Undercity Mining Trainer', 0),
(10348, 1689.55, 193.023, 7, 99, 0, 'Undercity Tailoring Trainer', 0),
(10376, 9956.29, -7238.35, 7, 99, 0, 'Silvermoon City Inscription', 0),
(10391, 8661.25, -6367.09, 7, 583, 0, 'Saltheril''s Haven, Alchemist', 0),
(10392, 8986.45, -7418.87, 7, 583, 0, 'Farstrider Retreat, Blacksmith', 0),
(10393, 9494.83, -6879.43, 7, 583, 0, 'Falconwing Square, Cook', 0),
(10394, 8657.49, -6366.78, 7, 583, 0, 'Saltheril''s Haven, Enchanter', 0),
(10395, 9479.51, -6880.07, 7, 583, 0, 'Falconwing Square, First Aid Trainer', 0),
(10396, 8678.66, -6329.33, 7, 583, 0, 'Saltheril''s Haven, Herbalist', 0),
(10397, 9484.8, -6876.82, 7, 583, 0, 'Falconwing Square, Jewelcrafter', 0),
(10622, 5758.11, 715.641, 7, 99, 0, 'Dalaran Silver Enclave', 26365),
(10623, 5857.26, 595.421, 7, 99, 0, 'Dalaran Sunreaver''s Sanctuary', 26365);
