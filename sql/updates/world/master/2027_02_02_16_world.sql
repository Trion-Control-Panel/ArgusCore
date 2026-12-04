-- Trial of Valor: creatures have their real level and their per-difficulty health.
--
-- 56 of the 60 creature types of the raid (Odyn, Guarm and Helya included) were level 1,
-- and only a DifficultyID 0 row existed, so every raid size used the same health.
--
-- Source: TrinityCore master creature_template_difficulty (sniffed HealthModifier and
-- level delta per difficulty: 14 Normal, 15 Heroic, 16 Mythic, 17 Looking For Raid).
-- Reconstructed: the level itself. TrinityCore master stores it as ContentTuning + delta,
-- which 7.3.5 does not have; here it is 110 + delta (110 trash, 111-112 elites, 113 bosses).
-- Rows whose difficulty was never sniffed there (ContentTuningID 0) use the delta of a
-- sniffed difficulty of the same creature.
-- Every other column is copied from the creature's existing DifficultyID 0 row.

DROP TEMPORARY TABLE IF EXISTS `tmp_tov_difficulty`;
CREATE TEMPORARY TABLE `tmp_tov_difficulty` (
  `Entry` INT UNSIGNED NOT NULL,
  `DifficultyID` TINYINT UNSIGNED NOT NULL,
  `Level` INT NOT NULL,
  `HealthModifier` FLOAT NOT NULL,
  PRIMARY KEY (`Entry`, `DifficultyID`)
);

INSERT INTO `tmp_tov_difficulty` (`Entry`, `DifficultyID`, `Level`, `HealthModifier`) VALUES
(114263, 14, 113, 360), -- Odyn
(114263, 15, 113, 450),
(114263, 16, 113, 1327.5),
(114263, 17, 113, 270),
(114323, 14, 113, 360), -- Guarm
(114323, 15, 113, 495),
(114323, 16, 113, 1248.3),
(114323, 17, 113, 297),
(114341, 14, 110, 70), -- Guarm
(114341, 15, 110, 70),
(114341, 16, 110, 70),
(114341, 17, 110, 70),
(114343, 14, 110, 70), -- Guarm
(114343, 15, 110, 70),
(114343, 16, 110, 70),
(114343, 17, 110, 70),
(114344, 14, 110, 70), -- Guarm
(114344, 15, 110, 70),
(114344, 16, 110, 70),
(114344, 17, 110, 70),
(114360, 14, 112, 112), -- Hyrja
(114360, 15, 112, 140),
(114360, 16, 112, 388),
(114360, 17, 112, 84),
(114361, 14, 112, 112), -- Hymdall
(114361, 15, 112, 140),
(114361, 16, 112, 388),
(114361, 17, 112, 84),
(114467, 14, 110, 2.4), -- Spear of Light
(114467, 15, 110, 3),
(114467, 16, 110, 7.995),
(114467, 17, 110, 1.8),
(114523, 14, 110, 1), -- Orb of Corruption
(114523, 15, 110, 1),
(114523, 16, 110, 1),
(114523, 17, 110, 1),
(114532, 14, 112, 14.4), -- Bonespeaker Soulbinder
(114532, 15, 112, 18),
(114532, 16, 112, 47.97),
(114532, 17, 112, 10.8),
(114534, 14, 112, 12.8), -- Helhound
(114534, 15, 112, 16),
(114534, 16, 112, 42.64),
(114534, 17, 112, 9.6),
(114535, 14, 110, 0.8), -- Orb of Corrosion
(114535, 15, 110, 1),
(114535, 16, 110, 2.665),
(114535, 17, 110, 0.6),
(114537, 14, 112, 597.6), -- Helya
(114537, 15, 112, 747),
(114537, 16, 112, 2483.46),
(114537, 17, 112, 448.2),
(114538, 14, 112, 11.2), -- Kvaldir Spiritrender
(114538, 15, 112, 14),
(114538, 16, 112, 37.31),
(114538, 17, 112, 8.4),
(114539, 14, 112, 12.8), -- Kvaldir Reefcaller
(114539, 15, 112, 16),
(114539, 16, 112, 42.64),
(114539, 17, 112, 9.6),
(114546, 14, 112, 12.8), -- Risen Bonethrall
(114546, 15, 112, 16),
(114546, 16, 112, 42.64),
(114546, 17, 112, 9.6),
(114547, 14, 112, 12.8), -- Ancient Bonethrall
(114547, 15, 112, 16),
(114547, 16, 112, 42.64),
(114547, 17, 112, 9.6),
(114548, 14, 112, 38.4), -- Rotsoul Giant
(114548, 15, 112, 48),
(114548, 16, 112, 127.92),
(114548, 17, 112, 28.8),
(114553, 14, 110, 3.2), -- Bilewater Slime
(114553, 15, 110, 4),
(114553, 16, 110, 12.1598),
(114553, 17, 110, 1.2),
(114560, 14, 110, 0.01), -- Dancing Blade
(114560, 15, 110, 0.01),
(114560, 16, 110, 0.01),
(114560, 17, 110, 0.01),
(114566, 14, 110, 1), -- Orb of Corrosion
(114566, 15, 110, 1),
(114566, 16, 110, 1),
(114566, 17, 110, 1),
(114568, 14, 110, 3.2), -- Decaying Minion
(114568, 15, 110, 4),
(114568, 16, 110, 5),
(114568, 17, 110, 0.75),
(114614, 14, 112, 12.8), -- Kvaldir Spiritrender
(114614, 15, 112, 16),
(114614, 16, 112, 42.64),
(114614, 17, 112, 9.6),
(114639, 14, 112, 11.2), -- Kvaldir Reefcaller
(114639, 15, 112, 14),
(114639, 16, 112, 37.31),
(114639, 17, 112, 8.4),
(114640, 14, 112, 12.8), -- Helhound
(114640, 15, 112, 16),
(114640, 16, 112, 42.64),
(114640, 17, 112, 9.6),
(114672, 14, 110, 1), -- Brazier Stalker
(114672, 15, 110, 1),
(114672, 16, 110, 1),
(114672, 17, 110, 1),
(114709, 14, 112, 12.75), -- Grimelord
(114709, 15, 112, 17.85),
(114709, 16, 112, 48),
(114709, 17, 112, 10.2),
(114784, 14, 110, 3.5), -- Valarjar Champion
(114784, 15, 110, 3.5),
(114784, 16, 110, 3.5),
(114784, 17, 110, 3.5),
(114785, 14, 110, 4.9), -- Valarjar Marksman
(114785, 15, 110, 4.9),
(114785, 16, 110, 4.9),
(114785, 17, 110, 4.9),
(114786, 14, 110, 5), -- Valarjar Mystic
(114786, 15, 110, 5),
(114786, 16, 110, 5),
(114786, 17, 110, 5),
(114787, 14, 110, 5), -- Valarjar Runecarver
(114787, 15, 110, 5),
(114787, 16, 110, 5),
(114787, 17, 110, 5),
(114788, 14, 110, 5), -- Valarjar Thundercaller
(114788, 15, 110, 5),
(114788, 16, 110, 5),
(114788, 17, 110, 5),
(114789, 14, 111, 8), -- Stormforged Sentinel
(114789, 15, 111, 8),
(114789, 16, 111, 8),
(114789, 17, 111, 8),
(114791, 14, 110, 10), -- Chosen of Eyir
(114791, 15, 110, 10),
(114791, 16, 110, 10),
(114791, 17, 110, 10),
(114809, 14, 112, 7.92), -- Night Watch Mariner
(114809, 15, 112, 13.5),
(114809, 16, 112, 35.8748),
(114809, 17, 112, 4.158),
(114811, 14, 112, 12.8), -- Kvaldir Coral Maiden
(114811, 15, 112, 16),
(114811, 16, 112, 42.64),
(114811, 17, 112, 9.6),
(114812, 14, 110, 1), -- Night Watch Mariner
(114812, 15, 110, 1),
(114812, 16, 110, 1),
(114812, 17, 110, 1),
(114813, 14, 112, 12.8), -- Kvaldir Tide Witch
(114813, 15, 112, 16),
(114813, 16, 112, 42.64),
(114813, 17, 112, 9.6),
(114881, 14, 112, 1), -- Striking Tentacle
(114881, 15, 112, 1),
(114881, 16, 112, 1),
(114900, 14, 112, 9.6), -- Gripping Tentacle
(114900, 15, 112, 12),
(114900, 16, 112, 58.1305),
(114900, 17, 112, 6),
(114901, 14, 110, 1), -- Gripping Tentacle
(114901, 15, 110, 1),
(114901, 16, 110, 1),
(114901, 17, 110, 1),
(114905, 14, 111, 1), -- Gripping Tentacle
(114905, 15, 111, 1),
(114905, 16, 111, 1),
(114905, 17, 111, 1),
(114922, 14, 112, 12.8), -- Dark Seraph
(114922, 15, 112, 16),
(114922, 16, 112, 42.64),
(114922, 17, 112, 9.6),
(114923, 14, 112, 1.6), -- Shatterbone Skeleton
(114923, 15, 112, 2),
(114923, 16, 112, 5.33),
(114923, 17, 112, 1.2),
(114932, 14, 112, 25.6), -- Deepbrine Monstrosity
(114932, 15, 112, 32),
(114932, 16, 112, 85.28),
(114932, 17, 112, 19.2),
(114996, 14, 111, 2.76173), -- Valarjar Runebearer
(114996, 15, 111, 3.45216),
(114996, 16, 111, 9.20001),
(114996, 17, 111, 2.0713),
(115166, 14, 110, 0.8), -- Orb of Corruption
(115166, 15, 110, 1),
(115166, 16, 110, 2.665),
(115166, 17, 110, 0.6),
(115941, 14, 112, 1), -- Kvaldir Longboat
(115941, 15, 112, 1),
(115941, 16, 112, 1),
(115941, 17, 112, 1),
(116122, 14, 112, 10000), -- Sky Jump
(116122, 15, 112, 10000),
(116122, 16, 112, 10000),
(116122, 17, 112, 10000),
(116214, 14, 110, 1), -- Orb of Corruption
(116214, 15, 110, 1),
(116214, 16, 110, 1),
(116214, 17, 110, 1),
(116335, 16, 111, 25.7725), -- Helarjar Mistwatcher
(116404, 14, 113, 1), -- Guarm's Chew Toy
(116404, 15, 113, 1),
(116404, 16, 113, 1),
(116760, 14, 113, 400), -- Odyn
(116760, 15, 113, 500),
(116760, 16, 113, 675),
(116760, 17, 113, 300),
(116761, 14, 112, 88), -- Hymdall
(116761, 15, 112, 110),
(116761, 16, 112, 287.5),
(116761, 17, 112, 66),
(116762, 14, 110, 10), -- Chosen of Eyir
(116762, 15, 110, 10),
(116762, 16, 110, 10),
(116762, 17, 110, 10),
(116763, 14, 111, 8), -- Stormforged Sentinel
(116763, 15, 111, 8),
(116763, 16, 111, 8),
(116763, 17, 111, 8),
(116818, 14, 112, 300), -- Eyir
(116818, 15, 112, 300),
(116818, 16, 112, 300),
(116818, 17, 112, 300),
(116830, 14, 112, 88), -- Hyrja
(116830, 15, 112, 110),
(116830, 16, 112, 287.5),
(116830, 17, 112, 66),
(117783, 14, 110, 1), -- Gripping Tentacle
(117783, 15, 110, 1),
(117783, 16, 110, 1),
(117783, 17, 110, 1),
(117784, 14, 110, 1), -- Gripping Tentacle
(117784, 15, 110, 1),
(117784, 16, 110, 1),
(117784, 17, 110, 1);

-- Reconstructed: the Halls of Valor Stormforged Sentinel (96574) is also spawned in the raid and
-- was never sniffed there; it takes the level and health of the raid's own Sentinel (114789).
INSERT INTO `tmp_tov_difficulty` (`Entry`, `DifficultyID`, `Level`, `HealthModifier`) VALUES
(96574, 14, 111, 8),
(96574, 15, 111, 8),
(96574, 16, 111, 8),
(96574, 17, 111, 8);

DELETE FROM `creature_template_difficulty` WHERE `DifficultyID` IN (14, 15, 16, 17) AND `Entry` IN (SELECT `Entry` FROM `tmp_tov_difficulty`);

INSERT INTO `creature_template_difficulty`
  (`Entry`, `DifficultyID`, `MinLevel`, `MaxLevel`, `LevelScalingMin`, `LevelScalingMax`, `LevelScalingDeltaMin`, `LevelScalingDeltaMax`,
   `ContentTuningID`, `HealthScalingExpansion`, `HealthModifier`, `ManaModifier`, `ArmorModifier`, `DamageModifier`, `CreatureDifficultyID`,
   `TypeFlags`, `TypeFlags2`, `LootID`, `PickPocketLootID`, `SkinLootID`, `GoldMin`, `GoldMax`,
   `StaticFlags1`, `StaticFlags2`, `StaticFlags3`, `StaticFlags4`, `StaticFlags5`, `StaticFlags6`, `StaticFlags7`, `StaticFlags8`, `VerifiedBuild`)
SELECT d.`Entry`, t.`DifficultyID`, t.`Level`, t.`Level`, 0, 0, 0, 0,
   d.`ContentTuningID`, d.`HealthScalingExpansion`, t.`HealthModifier`, d.`ManaModifier`, d.`ArmorModifier`, d.`DamageModifier`, d.`CreatureDifficultyID`,
   d.`TypeFlags`, d.`TypeFlags2`, d.`LootID`, d.`PickPocketLootID`, d.`SkinLootID`, d.`GoldMin`, d.`GoldMax`,
   d.`StaticFlags1`, d.`StaticFlags2`, d.`StaticFlags3`, d.`StaticFlags4`, d.`StaticFlags5`, d.`StaticFlags6`, d.`StaticFlags7`, d.`StaticFlags8`, 0
FROM `tmp_tov_difficulty` t
JOIN `creature_template_difficulty` d ON d.`Entry` = t.`Entry` AND d.`DifficultyID` = 0;

DROP TEMPORARY TABLE `tmp_tov_difficulty`;

-- The DifficultyID 0 row is the fallback for any difficulty without a row of its own.
UPDATE `creature_template_difficulty` SET `MinLevel` = 110, `MaxLevel` = 110, `LevelScalingDeltaMin` = 0, `LevelScalingDeltaMax` = 0 WHERE `DifficultyID` = 0 AND `Entry` IN (114341, 114343, 114344, 114467, 114523, 114535, 114553, 114560, 114566, 114568, 114672, 114784, 114785, 114786, 114787, 114788, 114791, 114812, 114901, 115166, 116214, 116762, 117783, 117784);
UPDATE `creature_template_difficulty` SET `MinLevel` = 111, `MaxLevel` = 111, `LevelScalingDeltaMin` = 0, `LevelScalingDeltaMax` = 0 WHERE `DifficultyID` = 0 AND `Entry` IN (114789, 114905, 114996, 116335, 116763);
UPDATE `creature_template_difficulty` SET `MinLevel` = 112, `MaxLevel` = 112, `LevelScalingDeltaMin` = 0, `LevelScalingDeltaMax` = 0 WHERE `DifficultyID` = 0 AND `Entry` IN (114360, 114361, 114532, 114534, 114537, 114538, 114539, 114546, 114547, 114548, 114614, 114639, 114640, 114709, 114809, 114811, 114813, 114881, 114900, 114922, 114923, 114932, 115941, 116122, 116761, 116818, 116830);
UPDATE `creature_template_difficulty` SET `MinLevel` = 113, `MaxLevel` = 113, `LevelScalingDeltaMin` = 0, `LevelScalingDeltaMax` = 0 WHERE `DifficultyID` = 0 AND `Entry` IN (114263, 114323, 116404, 116760);
