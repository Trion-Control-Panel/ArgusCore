-- Shaman spell pass, round 2: areatriggers and totem / elemental AIs.

-- Crashing Storm: 210797 EFFECT_0 is SPELL_EFFECT_CREATE_AREATRIGGER with MiscValue 6826.
-- Voodoo Totem:   196935 EFFECT_0 is SPELL_AURA_AREA_TRIGGER with MiscValue 7108.
-- Rows of the DestinyCore and AshamaneCore world dumps (identical in both):
--   spell_areatrigger    (SpellMiscId 6826, AreaTriggerId 11353, no curves, TimeToTarget 0, TimeToTargetScale 0, VerifiedBuild 26365)
--   areatrigger_template (Id 11353, Type 4 = cylinder, Flags 0, Data 8 / 8 / 4 / 4 / 0.3 / 0.3, VerifiedBuild 26365)
--   spell_areatrigger    (SpellMiscId 7108, AreaTriggerId 11577, no curves, TimeToTarget 0, TimeToTargetScale 0, VerifiedBuild 26365)
--   areatrigger_template (Id 11577, Type 0 = sphere, Flags 4 = attached, Data0/Data1 = 8 yd, VerifiedBuild 26365)
-- The old template Flags are the Flags of areatrigger_create_properties here.
INSERT IGNORE INTO `areatrigger_template` (`Id`, `IsCustom`, `Flags`, `ActionSetId`, `ActionSetFlags`, `VerifiedBuild`) VALUES
(11353, 0, 0, 0, 0, 26365),
(11577, 0, 0, 0, 0, 26365);

INSERT IGNORE INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `Flags`, `MoveCurveId`, `ScaleCurveId`, `MorphCurveId`, `FacingCurveId`, `AnimId`, `AnimKitId`, `DecalPropertiesId`, `SpellForVisuals`, `TimeToTargetScale`, `Speed`, `Shape`, `ShapeData0`, `ShapeData1`, `ShapeData2`, `ShapeData3`, `ShapeData4`, `ShapeData5`, `ScriptName`, `VerifiedBuild`) VALUES
(6826, 0, 11353, 0, 0, 0, 0, 0, 0, -1, 0, 0, NULL, 0, 1, 4, 8, 8, 4, 4, 0.3, 0.3, 'areatrigger_sha_crashing_storm', 26365),
(7108, 0, 11577, 0, 4, 0, 0, 0, 0, -1, 0, 0, NULL, 0, 1, 0, 8, 8, 0, 0, 0, 0, 'areatrigger_sha_voodoo_totem', 26365);

-- If the rows were there already they keep their data and only get the script.
UPDATE `areatrigger_create_properties` SET `ScriptName` = 'areatrigger_sha_crashing_storm' WHERE `Id` = 6826 AND `IsCustom` = 0 AND `ScriptName` = '';
UPDATE `areatrigger_create_properties` SET `ScriptName` = 'areatrigger_sha_voodoo_totem' WHERE `Id` = 7108 AND `IsCustom` = 0 AND `ScriptName` = '';

-- Totems that had no AI and therefore never cast anything (pet_shaman.cpp). Both reference dumps bind an AI to each of
-- these creature entries (all but the Storm Totem, whose aura they left out).
UPDATE `creature_template` SET `ScriptName` = 'npc_pet_shaman_healing_tide_totem' WHERE `entry` = 59764;          -- Healing Tide Totem
UPDATE `creature_template` SET `ScriptName` = 'npc_pet_shaman_earthgrab_totem' WHERE `entry` = 60561;             -- Earthgrab Totem
UPDATE `creature_template` SET `ScriptName` = 'npc_pet_shaman_lightning_surge_totem' WHERE `entry` = 61245;       -- Lightning Surge Totem
UPDATE `creature_template` SET `ScriptName` = 'npc_pet_shaman_cloudburst_totem' WHERE `entry` = 78001;            -- Cloudburst Totem
UPDATE `creature_template` SET `ScriptName` = 'npc_pet_shaman_liquid_magma_totem' WHERE `entry` = 97369;          -- Liquid Magma Totem
UPDATE `creature_template` SET `ScriptName` = 'npc_pet_shaman_voodoo_totem' WHERE `entry` = 100099;               -- Voodoo Totem
UPDATE `creature_template` SET `ScriptName` = 'npc_pet_shaman_resonance_totem' WHERE `entry` = 102392;            -- Resonance Totem (Totem Mastery)
UPDATE `creature_template` SET `ScriptName` = 'npc_pet_shaman_ancestral_protection_totem' WHERE `entry` = 104818; -- Ancestral Protection Totem
UPDATE `creature_template` SET `ScriptName` = 'npc_pet_shaman_storm_totem' WHERE `entry` = 106317;                -- Storm Totem (Totem Mastery)
UPDATE `creature_template` SET `ScriptName` = 'npc_pet_shaman_ember_totem' WHERE `entry` = 106319;                -- Ember Totem (Totem Mastery)
UPDATE `creature_template` SET `ScriptName` = 'npc_pet_shaman_tailwind_totem' WHERE `entry` = 106321;             -- Tailwind Totem (Totem Mastery)

-- Greater Storm Elemental (Storm Elemental 192249 -> 157299): casts Wind Gust and Call Lightning
UPDATE `creature_template` SET `ScriptName` = 'npc_pet_shaman_storm_elemental' WHERE `entry` = 77936;
