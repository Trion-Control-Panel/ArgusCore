-- Trial of Valor: Odyn's intro lines, the Striking Tentacle emotes, Odyn's chest and loot for the three bosses.

-- Odyn's intro. Texts and sounds: 7.3.5 client data (BroadcastText 123104 - 123106).
DELETE FROM `creature_text` WHERE `CreatureID` = 114263 AND `GroupID` IN (6, 7, 8);
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `SoundPlayType`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(114263, 6, 0, 'Champions! You have spilled the blood of Helya''s minions. The time has come to enter Helheim itself and end the sea witch''s dark reign. But first... a final challenge!', 14, 0, 100, 0, 0, 77576, 0, 123104, 0, 'Odyn - Intro 1'),
(114263, 7, 0, 'Hymdall! Hyrja! Test the mettle of these mortals. I must be certain they possess the courage and skill needed for what is to come.', 14, 0, 100, 0, 0, 77577, 0, 123105, 0, 'Odyn - Intro 2'),
(114263, 8, 0, 'The battle is yours to begin, heroes!', 14, 0, 100, 0, 0, 77578, 0, 123106, 0, 'Odyn - Intro 3');

-- Striking Tentacle. Texts: 7.3.5 client data (BroadcastText 123529 and 125012).
DELETE FROM `creature_text` WHERE `CreatureID` = 114881;
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `SoundPlayType`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(114881, 0, 0, '|TInterface\\Icons\\inv_misc_monsterhorn_03.blp:20|t A %s emerges near Helya!', 41, 0, 100, 0, 0, 0, 0, 123529, 3, 'Striking Tentacle - near Helya'),
(114881, 1, 0, '|TInterface\\Icons\\inv_misc_monsterhorn_03.blp:20|t A %s emerges far from Helya!', 41, 0, 100, 0, 0, 0, 0, 125012, 3, 'Striking Tentacle - far from Helya');

-- Odyn's chest "Spoils" (260526). He does not die, so his loot is in the chest that appears in front of the
-- throne. Name, display, size and lock: TrinityCore master gameobject_template (sniffed); the remaining
-- columns follow our "Spoils of the Nightmare" (254168), with dungeon encounter 1958 and its own loot id.
DELETE FROM `gameobject_template` WHERE `entry` = 260526;
INSERT INTO `gameobject_template`
  (`entry`, `type`, `displayId`, `name`, `IconName`, `castBarCaption`, `unk1`, `size`, `Data0`, `Data1`, `Data2`, `Data3`, `Data4`, `Data5`, `Data6`, `Data7`, `Data8`, `Data9`,
   `Data10`, `Data11`, `Data12`, `Data13`, `Data14`, `Data15`, `Data16`, `Data17`, `Data18`, `Data19`, `Data20`, `Data21`, `Data22`, `Data23`, `Data24`, `Data25`, `Data26`,
   `Data27`, `Data28`, `Data29`, `Data30`, `Data31`, `Data32`, `Data33`, `RequiredLevel`, `AIName`, `ScriptName`, `StringId`, `VerifiedBuild`)
SELECT 260526, `type`, 8685, 'Spoils', '', `castBarCaption`, `unk1`, 2, `Data0`, 260526, `Data2`, `Data3`, `Data4`, `Data5`, `Data6`, `Data7`, `Data8`, `Data9`,
   `Data10`, `Data11`, `Data12`, `Data13`, `Data14`, `Data15`, `Data16`, `Data17`, `Data18`, `Data19`, `Data20`, `Data21`, `Data22`, `Data23`, `Data24`, 1958, `Data26`,
   `Data27`, `Data28`, `Data29`, `Data30`, `Data31`, `Data32`, `Data33`, `RequiredLevel`, `AIName`, `ScriptName`, `StringId`, 0
FROM `gameobject_template` WHERE `entry` = 254168;

-- Loot. Item lists: LegionCore (uWoW 7.3.5) world database, every item checked against the 7.3.5 client data.
-- Laid out the way the Legion dungeon bosses already are here: the equipment is one group with equal chances,
-- so one piece per kill. How many pieces a raid of a given size gets, and personal loot, are not modelled.
-- Left out: the two Vantus Rune techniques of Odyn (their drop chance is not known).
DELETE FROM `gameobject_loot_template` WHERE `Entry` = 260526;
INSERT INTO `gameobject_loot_template` (`Entry`, `ItemType`, `Item`, `Chance`, `QuestRequired`, `LootMode`, `GroupId`, `MinCount`, `MaxCount`, `Comment`) VALUES
(260526, 0, 142410, 0, 0, 1, 1, 1, 1, 'Odyn (Spoils) - Robes of Celestial Adornment'),
(260526, 0, 142411, 0, 0, 1, 1, 1, 1, 'Odyn (Spoils) - Cinch of Light'),
(260526, 0, 142419, 0, 0, 1, 1, 1, 1, 'Odyn (Spoils) - Sky-Valiant''s Wristguards'),
(260526, 0, 142421, 0, 0, 1, 1, 1, 1, 'Odyn (Spoils) - Leggings of the Undaunted'),
(260526, 0, 142422, 0, 0, 1, 1, 1, 1, 'Odyn (Spoils) - Radiant Soul Sabatons'),
(260526, 0, 142425, 0, 0, 1, 1, 1, 1, 'Odyn (Spoils) - Goldrune Legplates'),
(260526, 0, 142430, 0, 0, 1, 1, 1, 1, 'Odyn (Spoils) - Gloves of Issued Challenge'),
(260526, 0, 142431, 0, 0, 1, 1, 1, 1, 'Odyn (Spoils) - Gleaming Val''kyr Cuirass'),
(260526, 0, 142508, 0, 0, 1, 1, 1, 1, 'Odyn (Spoils) - Chains of the Valorous'),
(260526, 0, 142511, 0, 0, 1, 1, 1, 1, 'Odyn (Spoils) - Unforged Titansteel'),
(260526, 0, 142514, 0, 0, 1, 1, 1, 1, 'Odyn (Spoils) - Ravens'' Sight'),
(260526, 0, 142519, 0, 0, 1, 1, 1, 1, 'Odyn (Spoils) - Favor of the Prime Designate'),
(260526, 0, 142520, 0, 0, 1, 1, 1, 1, 'Odyn (Spoils) - Ring of Ascended Glory'),
(260526, 0, 142540, 0, 0, 1, 1, 1, 1, 'Odyn (Spoils) - Mantle of the Victorious Dead'),
(260526, 0, 140587, 47.5323, 0, 1, 0, 1, 1, 'Odyn (Spoils) - Defiled Augment Rune'),
(260526, 0, 143509, 0.0821, 0, 1, 0, 1, 1, 'Odyn (Spoils) - Ensemble: Vestment of the Chosen Dead'),
(260526, 0, 143513, 0.3779, 0, 1, 0, 1, 1, 'Odyn (Spoils) - Ensemble: Garb of the Chosen Dead'),
(260526, 0, 143517, 0.0912, 0, 1, 0, 1, 1, 'Odyn (Spoils) - Ensemble: Chains of the Chosen Dead'),
(260526, 0, 143521, 0.5565, 0, 1, 0, 1, 1, 'Odyn (Spoils) - Ensemble: Funerary Plate of the Chosen Dead'),
(260526, 0, 142487, 100, 1, 1, 0, 30, 60, 'Odyn (Spoils) - Valarjar Soul Fragment');

DELETE FROM `creature_loot_template` WHERE `Entry` = 114323;
INSERT INTO `creature_loot_template` (`Entry`, `ItemType`, `Item`, `Chance`, `QuestRequired`, `LootMode`, `GroupId`, `MinCount`, `MaxCount`, `Comment`) VALUES
(114323, 0, 142412, 0, 0, 1, 1, 1, 1, 'Guarm - Windwhipped Sailcloth'),
(114323, 0, 142413, 0, 0, 1, 1, 1, 1, 'Guarm - Leggings of the Lower Planes'),
(114323, 0, 142415, 0, 0, 1, 1, 1, 1, 'Guarm - Helhound Hair Bracers'),
(114323, 0, 142417, 0, 0, 1, 1, 1, 1, 'Guarm - Moccasins of Silent Passage'),
(114323, 0, 142423, 0, 0, 1, 1, 1, 1, 'Guarm - Bite-Resistant Wristclamps'),
(114323, 0, 142426, 0, 0, 1, 1, 1, 1, 'Guarm - Lead-Soled Seabed Striders'),
(114323, 0, 142432, 0, 0, 1, 1, 1, 1, 'Guarm - Helbeast Skin Tunic'),
(114323, 0, 142434, 0, 0, 1, 1, 1, 1, 'Guarm - Kvaldir Exult''s Grips'),
(114323, 0, 142435, 0, 0, 1, 1, 1, 1, 'Guarm - Reinforced Hound-Handler''s Gauntlets'),
(114323, 0, 142506, 0, 0, 1, 1, 1, 1, 'Guarm - Eye of Guarm'),
(114323, 0, 142512, 0, 0, 1, 1, 1, 1, 'Guarm - Accursed Cuspid'),
(114323, 0, 142515, 0, 0, 1, 1, 1, 1, 'Guarm - Chilled Incisor'),
(114323, 0, 142516, 0, 0, 1, 1, 1, 1, 'Guarm - Sizzling Fang'),
(114323, 0, 140587, 47.5323, 0, 1, 0, 1, 1, 'Guarm - Defiled Augment Rune'),
(114323, 0, 143509, 0.0821, 0, 1, 0, 1, 1, 'Guarm - Ensemble: Vestment of the Chosen Dead'),
(114323, 0, 143513, 0.3779, 0, 1, 0, 1, 1, 'Guarm - Ensemble: Garb of the Chosen Dead'),
(114323, 0, 143517, 0.0912, 0, 1, 0, 1, 1, 'Guarm - Ensemble: Chains of the Chosen Dead'),
(114323, 0, 143521, 0.5565, 0, 1, 0, 1, 1, 'Guarm - Ensemble: Funerary Plate of the Chosen Dead'),
(114323, 0, 142487, 100, 1, 1, 0, 30, 60, 'Guarm - Valarjar Soul Fragment');

DELETE FROM `creature_loot_template` WHERE `Entry` = 114537;
INSERT INTO `creature_loot_template` (`Entry`, `ItemType`, `Item`, `Chance`, `QuestRequired`, `LootMode`, `GroupId`, `MinCount`, `MaxCount`, `Comment`) VALUES
(114537, 0, 142414, 0, 0, 1, 1, 1, 1, 'Helya - Treads of the Drowned'),
(114537, 0, 142416, 0, 0, 1, 1, 1, 1, 'Helya - Strand of Whelk Shells'),
(114537, 0, 142418, 0, 0, 1, 1, 1, 1, 'Helya - Sucker-Scarred Leggings'),
(114537, 0, 142420, 0, 0, 1, 1, 1, 1, 'Helya - Anchor Chain Waistguard'),
(114537, 0, 142424, 0, 0, 1, 1, 1, 1, 'Helya - Krakenbone Waistplate'),
(114537, 0, 142427, 0, 0, 1, 1, 1, 1, 'Helya - Calcareous Wristclamps'),
(114537, 0, 142428, 0, 0, 1, 1, 1, 1, 'Helya - Sea Fan Pendant'),
(114537, 0, 142429, 0, 0, 1, 1, 1, 1, 'Helya - Oiled Rigger''s Handwraps'),
(114537, 0, 142433, 0, 0, 1, 1, 1, 1, 'Helya - Corroded Val''kyr Chainmail'),
(114537, 0, 142507, 0, 0, 1, 1, 1, 1, 'Helya - Brinewater Slime in a Bottle'),
(114537, 0, 142510, 0, 0, 1, 1, 1, 1, 'Helya - Phylactery of Unwilling Servitude'),
(114537, 0, 142513, 0, 0, 1, 1, 1, 1, 'Helya - Token of the Lightning Keeper'),
(114537, 0, 142517, 0, 0, 1, 1, 1, 1, 'Helya - Swell of the Tides'),
(114537, 0, 142518, 0, 0, 1, 1, 1, 1, 'Helya - Fury of the Sea'),
(114537, 0, 142521, 0, 0, 1, 1, 1, 1, 'Helya - Drape of the Unworthy'),
(114537, 0, 127932, 1.2, 0, 1, 0, 1, 1, 'Helya - Recipe: Flask of the Countless Armies'),
(114537, 0, 137848, 1.2, 0, 1, 0, 1, 1, 'Helya - Design: Blessed Dawnlight Medallion'),
(114537, 0, 140587, 47.5323, 0, 1, 0, 1, 1, 'Helya - Defiled Augment Rune'),
(114537, 0, 141591, 1.2, 0, 1, 0, 1, 1, 'Helya - Technique: Codex of the Tranquil Mind'),
(114537, 0, 143509, 0.0821, 0, 1, 0, 1, 1, 'Helya - Ensemble: Vestment of the Chosen Dead'),
(114537, 0, 143513, 0.3779, 0, 1, 0, 1, 1, 'Helya - Ensemble: Garb of the Chosen Dead'),
(114537, 0, 143517, 0.0912, 0, 1, 0, 1, 1, 'Helya - Ensemble: Chains of the Chosen Dead'),
(114537, 0, 143521, 0.5565, 0, 1, 0, 1, 1, 'Helya - Ensemble: Funerary Plate of the Chosen Dead'),
(114537, 0, 142487, 100, 1, 1, 0, 30, 60, 'Helya - Valarjar Soul Fragment'),
(114537, 0, 146706, 100, 1, 1, 0, 1, 1, 'Helya - Frostveined Shale');

UPDATE `creature_template_difficulty` SET `LootID` = 114323 WHERE `Entry` = 114323;
UPDATE `creature_template_difficulty` SET `LootID` = 114537 WHERE `Entry` = 114537;
