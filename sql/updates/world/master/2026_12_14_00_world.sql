-- The Lost Isles (map 648, zone 4720), main island: phases 181-185 and the scripts of the main quest chain
-- (src/server/scripts/Maelstrom/zone_lost_isles_main.cpp)

-- Phases, from the 7.3.5 spawns of the quest NPCs (the town NPCs stand at the same spot in 180, 181 and 182, so
-- those three never overlap; Thrall, Aggra and Kilag at the Horde camp exist only in 180, so 180 comes back with 183):
-- 180 from It's a Town-In-A-Box (14245) until Town-In-A-Box: Under Attack (24901) is taken,
--     and again from Volcanoth! (24958) complete until Let's Ride (25100) is rewarded
-- 181 from Town-In-A-Box: Under Attack (24901) taken until Oomlot Dealt With (24937) is rewarded (the Oomlot attack)
-- 182 from Oomlot Dealt With (24937) rewarded until Volcanoth! (24958) is complete (zombies and the volcano)
-- 183 from Volcanoth! (24958) complete until Wild Mine Cart Ride (25184) is complete (Alliance invasion, labor mine)
-- 184 from Wild Mine Cart Ride (25184) complete until Final Confrontation (25251) is complete (Gallywix's villa)
-- 185 from Final Confrontation (25251) complete (Victory!, Warchief's Emissary)
DELETE FROM `phase_area` WHERE `AreaId`=4720 AND `PhaseId` IN (181, 182, 183, 184, 185);
INSERT INTO `phase_area` (`AreaId`, `PhaseId`, `Comment`) VALUES
(4720, 181, 'Lost Isles - Main Island - Part 2'),
(4720, 182, 'Lost Isles - Main Island - Part 3'),
(4720, 183, 'Lost Isles - Main Island - Part 4'),
(4720, 184, 'Lost Isles - Main Island - Part 5'),
(4720, 185, 'Lost Isles - Main Island - Part 6');

-- Phase 180 keeps its committed row (14245 complete or rewarded, else group 0); these rows narrow it
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=180 AND `SourceEntry`=4720 AND `ConditionTypeOrReference`=47 AND `ConditionValue1` IN (24901, 24958, 25100);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup` IN (181, 182, 183, 184, 185) AND `SourceEntry`=4720;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(26, 180, 4720, 0, 0, 47, 0, 24901, 1, 0, 0, 0, 0, '', 'Lost Isles phase 180 - quest 24901 not taken'),
(26, 180, 4720, 0, 1, 47, 0, 24958, 66, 0, 0, 0, 0, '', 'Lost Isles phase 180 - or quest 24958 complete or rewarded'),
(26, 180, 4720, 0, 1, 47, 0, 25100, 64, 0, 1, 0, 0, '', 'Lost Isles phase 180 - and quest 25100 not rewarded'),
(26, 181, 4720, 0, 0, 47, 0, 24901, 1, 0, 1, 0, 0, '', 'Lost Isles phase 181 - quest 24901 taken'),
(26, 181, 4720, 0, 0, 47, 0, 24937, 64, 0, 1, 0, 0, '', 'Lost Isles phase 181 - quest 24937 not rewarded'),
(26, 182, 4720, 0, 0, 47, 0, 24937, 64, 0, 0, 0, 0, '', 'Lost Isles phase 182 - quest 24937 rewarded'),
(26, 182, 4720, 0, 0, 47, 0, 24958, 66, 0, 1, 0, 0, '', 'Lost Isles phase 182 - quest 24958 not complete'),
(26, 183, 4720, 0, 0, 47, 0, 24958, 66, 0, 0, 0, 0, '', 'Lost Isles phase 183 - quest 24958 complete or rewarded'),
(26, 183, 4720, 0, 0, 47, 0, 25184, 66, 0, 1, 0, 0, '', 'Lost Isles phase 183 - quest 25184 not complete'),
(26, 184, 4720, 0, 0, 47, 0, 25184, 66, 0, 0, 0, 0, '', 'Lost Isles phase 184 - quest 25184 complete or rewarded'),
(26, 184, 4720, 0, 0, 47, 0, 25251, 66, 0, 1, 0, 0, '', 'Lost Isles phase 184 - quest 25251 not complete'),
(26, 185, 4720, 0, 0, 47, 0, 25251, 66, 0, 0, 0, 0, '', 'Lost Isles phase 185 - quest 25251 complete or rewarded');

-- Sassy Hardwrench at the Horde camp in phase 183 (gives Mine Disposal, the Goblin Way and The Pride of Kezan, takes them
-- back and gives The Warchief Wants You): missing from the 7.3.5 spawns, position from the SkyFire 5.4.8 world dump
DELETE FROM `creature` WHERE `guid`=26121401;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `phaseUseFlags`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`, `modelid`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curHealthPct`, `MovementType`, `VerifiedBuild`) VALUES
(26121401, 38387, 648, 4720, 4912, '0', 0, 183, 0, -1, 0, 1, 1619.51, 2697.07, 88.2944, 0.942478, 120, 0, 0, 100, 0, 0);

-- Vehicle ids (Vehicle.db2) and vehicle spells, missing from the 7.3.5 world data (values from the AshamaneCore and
-- DestinyCore dumps): Mechashark X-Steam (A Goblin in Shark's Clothing), Super Booster Rocket Boots, and the
-- B.C. Eliminator's Fire Cannon (its vehicle id is already set)
UPDATE `creature_template` SET `VehicleId`=628 WHERE `entry`=38318;
UPDATE `creature_template` SET `VehicleId`=653 WHERE `entry`=38802;
DELETE FROM `creature_template_spell` WHERE `CreatureID` IN (38318, 38526);
INSERT INTO `creature_template_spell` (`CreatureID`, `Index`, `Spell`, `VerifiedBuild`) VALUES
(38318, 0, 71659, 25549), -- Freakin' Laser Beam
(38318, 1, 71658, 25549), -- Egg-splosive Barrage
(38318, 2, 71660, 25549), -- Repair
(38526, 0, 72206, 25549); -- Fire Cannon

-- Creature scripts
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_lost_isles_oomlot_warrior' WHERE `entry`=38531;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_lost_isles_super_booster_rocket_boots' WHERE `entry`=38802;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_lost_isles_volcanoth' WHERE `entry`=38855;

-- Quest script: Warchief's Emissary sends the player to Orgrimmar
UPDATE `quest_template_addon` SET `ScriptName`='quest_lost_isles_warchiefs_emissary' WHERE `ID`=25266;

-- Spell scripts
DELETE FROM `spell_script_names` WHERE (`spell_id`=71170 AND `ScriptName`='spell_lost_isles_remote_control_fireworks')
    OR (`spell_id`=72891 AND `ScriptName`='spell_lost_isles_super_booster_rocket_boots')
    OR (`spell_id`=72889 AND `ScriptName`='spell_lost_isles_rocket_boots_summon')
    OR (`spell_id`=72885 AND `ScriptName`='spell_lost_isles_rocket_boots_damage_trigger')
    OR (`spell_id`=72886 AND `ScriptName`='spell_lost_isles_rocket_boots_damage')
    OR (`spell_id`=73583 AND `ScriptName`='spell_lost_isles_kaja_cola_zero_one')
    OR (`spell_id`=73947 AND `ScriptName`='spell_lost_isles_escape_velocity_interact');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(71170, 'spell_lost_isles_remote_control_fireworks'),
(72891, 'spell_lost_isles_super_booster_rocket_boots'),
(72889, 'spell_lost_isles_rocket_boots_summon'),
(72885, 'spell_lost_isles_rocket_boots_damage_trigger'),
(72886, 'spell_lost_isles_rocket_boots_damage'),
(73583, 'spell_lost_isles_kaja_cola_zero_one'),
(73947, 'spell_lost_isles_escape_velocity_interact');
