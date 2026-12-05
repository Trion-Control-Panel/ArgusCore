-- The Emerald Nightmare: Dragons of Nightmare - script bindings, texts, areatriggers, add data.

UPDATE `creature_template` SET `ScriptName` = 'boss_ysondre_en' WHERE `entry` = 102679;
UPDATE `creature_template` SET `ScriptName` = 'boss_taerar_en' WHERE `entry` = 102681;
UPDATE `creature_template` SET `ScriptName` = 'boss_lethon_en' WHERE `entry` = 102682;
UPDATE `creature_template` SET `ScriptName` = 'boss_emeriss_en', `faction` = 14 WHERE `entry` = 102683;
UPDATE `creature_template` SET `ScriptName` = 'npc_nightmare_bloom', `faction` = 16 WHERE `entry` = 102804;
UPDATE `creature_template` SET `ScriptName` = 'npc_dread_horror', `faction` = 16 WHERE `entry` = 103044;
UPDATE `creature_template` SET `ScriptName` = 'npc_defiled_druid_spirit', `faction` = 16 WHERE `entry` = 103080;
UPDATE `creature_template` SET `ScriptName` = 'npc_lethon_spirit_shade', `faction` = 14 WHERE `entry` = 103100;
UPDATE `creature_template` SET `ScriptName` = 'npc_shade_of_taerar', `faction` = 16 WHERE `entry` = 103145;
UPDATE `creature_template` SET `ScriptName` = 'npc_essence_of_corruption', `faction` = 16 WHERE `entry` = 103691;
UPDATE `creature_template` SET `ScriptName` = 'npc_seeping_fog', `faction` = 16 WHERE `entry` = 103697;

-- Levels of the adds (LegionCore creature_template); their health modifiers are the ones already present.
UPDATE `creature_template_difficulty` SET `MinLevel` = 112, `MaxLevel` = 112 WHERE `Entry` IN (103044, 103080, 103145, 103691, 103697) AND `MinLevel` <= 1;
UPDATE `creature_template_difficulty` SET `MinLevel` = 110, `MaxLevel` = 110 WHERE `Entry` IN (102804, 103100) AND `MinLevel` <= 1;

-- Emeriss had no spawn and therefore no per-difficulty rows: she is a copy of the other three dragons
-- (same level, same health per difficulty; the four share their health).
DELETE FROM `creature_template_difficulty` WHERE `Entry` = 102683;
INSERT INTO `creature_template_difficulty`
  (`Entry`, `DifficultyID`, `MinLevel`, `MaxLevel`, `LevelScalingMin`, `LevelScalingMax`, `LevelScalingDeltaMin`, `LevelScalingDeltaMax`, `ContentTuningID`,
   `HealthScalingExpansion`, `HealthModifier`, `ManaModifier`, `ArmorModifier`, `DamageModifier`, `CreatureDifficultyID`, `TypeFlags`, `TypeFlags2`,
   `LootID`, `PickPocketLootID`, `SkinLootID`, `GoldMin`, `GoldMax`, `StaticFlags1`, `StaticFlags2`, `StaticFlags3`, `StaticFlags4`, `StaticFlags5`,
   `StaticFlags6`, `StaticFlags7`, `StaticFlags8`, `VerifiedBuild`)
SELECT 102683, `DifficultyID`, `MinLevel`, `MaxLevel`, `LevelScalingMin`, `LevelScalingMax`, `LevelScalingDeltaMin`, `LevelScalingDeltaMax`, `ContentTuningID`,
   `HealthScalingExpansion`, `HealthModifier`, `ManaModifier`, `ArmorModifier`, `DamageModifier`, 0, `TypeFlags`, `TypeFlags2`,
   0, 0, 0, 0, 0, `StaticFlags1`, `StaticFlags2`, `StaticFlags3`, `StaticFlags4`, `StaticFlags5`,
   `StaticFlags6`, `StaticFlags7`, `StaticFlags8`, 0
FROM `creature_template_difficulty` WHERE `Entry` = 102681;

-- Taerar and Lethon have a static spawn each (from a week in which they were the pair). Which dragons take part is
-- decided by Ysondre's script, which summons them, so the two static spawns move into a group that is never
-- spawned by itself. Nothing is deleted.
DELETE FROM `spawn_group_template` WHERE `groupId` = 1520001;
INSERT INTO `spawn_group_template` (`groupId`, `groupName`, `groupFlags`) VALUES
(1520001, 'The Emerald Nightmare - Dragons of Nightmare, static spawns replaced by script summons', 4);

DELETE FROM `spawn_group` WHERE `spawnType` = 0 AND `spawnId` IN (43010185, 43010177);
INSERT INTO `spawn_group` (`groupId`, `spawnType`, `spawnId`) VALUES
(1520001, 0, 43010185),
(1520001, 0, 43010177);

DELETE FROM `spell_script_names` WHERE `spell_id` IN (205281, 205282, 203102, 203121, 203124, 203125, 203147, 207573, 205331, 204030, 205329, 204078, 205172,
  203888, 204040, 204044, 203686);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(205281, 'spell_dragons_of_nightmare_energize'),
(205282, 'spell_dragons_of_nightmare_energize'),
(203102, 'spell_dragons_of_nightmare_mark'),
(203121, 'spell_dragons_of_nightmare_mark'),
(203124, 'spell_dragons_of_nightmare_mark'),
(203125, 'spell_dragons_of_nightmare_mark'),
(203147, 'spell_ysondre_nightmare_blast'),
(207573, 'spell_ysondre_call_defiled_spirit'),
(205331, 'spell_taerar_seeping_fog'),
(204030, 'spell_lethon_shadow_burst_selector'),
(205329, 'spell_lethon_gloom'),
(204078, 'spell_dragons_of_nightmare_players_only'),
(205172, 'spell_taerar_bellowing_roar_periodic'),
(203888, 'spell_lethon_siphon_spirit'),
(204040, 'spell_lethon_shadow_burst'),
(204044, 'spell_lethon_shadow_burst_damage'),
(203686, 'spell_ysondre_nightmare_bloom');

-- Dark Offering: the Spirit Shade that reached Lethon heals him (203896) and Ysondre (203897). Both spells target
-- "a nearby unit of an entry", which has to be named here.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 13 AND `SourceEntry` IN (203896, 203897);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`,
  `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(13, 1, 203896, 0, 0, 31, 0, 3, 102682, 0, '', 0, 0, 0, '', 'Dark Offering - target Lethon'),
(13, 1, 203897, 0, 0, 31, 0, 3, 102679, 0, '', 0, 0, 0, '', 'Dark Offering - target Ysondre');

-- Texts: 7.3.5 client data (BroadcastText); which line belongs to which moment: LegionCore creature_text.
-- The sounds of Ysondre's "Come forth" and of Emeriss' first line are left empty: LegionCore gives the same
-- sound for both, so at least one of the two is wrong.
DELETE FROM `creature_text` WHERE `CreatureID` IN (102679, 102681, 102682, 102683);
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `SoundPlayType`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(102679, 0, 0, 'The strands of life have been severed! The dreamers must be avenged!', 14, 0, 100, 0, 0, 58510, 0, 106175, 0, 'Ysondre - Aggro'),
(102679, 1, 0, 'Come forth, dreamers... and claim your vengeance!', 14, 0, 100, 0, 0, 0, 0, 106176, 0, 'Ysondre - Call Defiled Spirit'),
(102679, 2, 0, 'All will succumb to the Nightmare!', 14, 0, 100, 0, 0, 58512, 0, 106309, 0, 'Ysondre - not used by the script, moment unknown'),
(102679, 3, 0, 'It fades. It all fades away...', 14, 0, 100, 0, 0, 58511, 0, 106183, 0, 'Ysondre - Death'),
(102681, 0, 0, 'Peace is but a fleeting dream! Let the Nightmare reign!', 14, 0, 100, 0, 0, 58509, 0, 106181, 0, 'Taerar - joins the fight'),
(102681, 1, 0, 'Children of madness! I release you upon this world!', 14, 0, 100, 0, 0, 58501, 0, 106182, 0, 'Taerar - Shades of Taerar'),
(102682, 0, 0, 'I can sense the shadow on your hearts. There can be no rest for the wicked!', 14, 0, 100, 0, 0, 58508, 0, 106179, 0, 'Lethon - joins the fight'),
(102682, 1, 0, 'Your wicked souls shall feed my power!', 14, 0, 100, 0, 0, 58502, 0, 106180, 0, 'Lethon - Siphon Spirit'),
(102682, 2, 0, '|TInterface\\Icons\\Spell_Shadow_AuraOfDarkness:20|t%s begins to cast |cFFFF0000|Hspell:203888|h[Siphon Spirit]|h|r!', 41, 0, 100, 0, 0, 0, 0, 106307, 0, 'Lethon - Siphon Spirit warning'),
(102683, 0, 0, 'Hope is a disease of the soul! This land shall wither and die!', 14, 0, 100, 0, 0, 0, 0, 106177, 0, 'Emeriss - joins the fight'),
(102683, 1, 0, 'Taste the Nightmare''s corruption!', 14, 0, 100, 0, 0, 58503, 0, 106178, 0, 'Emeriss - Volatile Infection');

-- Areatriggers. Source: LegionCore world database (areatrigger_template: spell misc id -> areatrigger id, radius).
--   6350 / 8044  Nightmare Bloom (spell 203687), 5 yards, attached to the bloom
--   6108         Seeping Fog (spell 205337), 5 yards, attached to the fog
--   6052         Wasting Dread (spell 204729), 5 yards, attached to the Dread Horror. LegionCore does not know its
--                areatrigger id, so it uses a custom template (1520001): RECONSTRUCTED, the size is from LegionCore.
DELETE FROM `areatrigger_template` WHERE `Id` = 1520001 AND `IsCustom` = 1;
INSERT INTO `areatrigger_template` (`Id`, `IsCustom`, `Flags`, `ActionSetId`, `ActionSetFlags`, `VerifiedBuild`) VALUES
(1520001, 1, 0, 0, 0, 0);

DELETE FROM `areatrigger_create_properties` WHERE `Id` IN (6350, 8044, 6108, 6052) AND `IsCustom` = 0;
INSERT INTO `areatrigger_create_properties`
  (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `Flags`, `MoveCurveId`, `ScaleCurveId`, `MorphCurveId`, `FacingCurveId`, `AnimId`, `AnimKitId`,
   `DecalPropertiesId`, `SpellForVisuals`, `TimeToTargetScale`, `Speed`, `Shape`, `ShapeData0`, `ShapeData1`, `ShapeData2`, `ShapeData3`, `ShapeData4`, `ShapeData5`,
   `ScriptName`, `VerifiedBuild`) VALUES
(6350, 0, 11022, 0, 4, 0, 0, 0, 0, -1, 0, 0, NULL, 0, 1, 0, 5, 5, 0, 0, 0, 0, '', 0),
(8044, 0, 12310, 0, 4, 0, 0, 0, 0, -1, 0, 0, NULL, 0, 1, 0, 5, 5, 0, 0, 0, 0, '', 0),
(6108, 0, 10791, 0, 4, 0, 0, 0, 0, -1, 0, 0, NULL, 0, 1, 0, 5, 5, 0, 0, 0, 0, 'at_taerar_seeping_fog', 0),
(6052, 0, 1520001, 1, 4, 0, 0, 0, 0, -1, 0, 0, NULL, 0, 1, 0, 5, 5, 0, 0, 0, 0, 'at_dread_horror_wasting_dread', 0);
