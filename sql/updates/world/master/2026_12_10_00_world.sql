-- Blackwing Descent: bind the instance, boss, event and spell scripts

-- Instance script
UPDATE `instance_template` SET `script`='instance_blackwing_descent' WHERE `map`=669;

-- Stale DestinyCore binding: the Sonic Breath script belongs to 78075, not to the channel 78098
DELETE FROM `spell_script_names` WHERE `spell_id`=78098 AND `ScriptName`='spell_atramedes_sonic_breath';

-- Magmaw: boss, heroic Nefarian, Lava Parasites and Blazing Bone Construct
UPDATE `creature_template` SET `ScriptName`='boss_magmaw' WHERE `entry`=41570;
UPDATE `creature_template` SET `ScriptName`='npc_magmaw_nefarian' WHERE `entry`=49427;
UPDATE `creature_template` SET `ScriptName`='npc_magmaw_lava_parasite' WHERE `entry` IN (41806, 42321);
UPDATE `creature_template` SET `ScriptName`='npc_magmaw_blazing_bone_construct' WHERE `entry`=49416;
-- Pincers, spike stalker and pillar need no script (the old names have no script in this core)
UPDATE `creature_template` SET `ScriptName`='' WHERE `entry`=41620 AND `ScriptName`='npc_magmaws_pincer';
UPDATE `creature_template` SET `ScriptName`='' WHERE `entry`=41767 AND `ScriptName`='npc_spike_stalker';
UPDATE `creature_template` SET `ScriptName`='' WHERE `entry`=41843 AND `ScriptName`='npc_pillar_of_flame';

-- Magmaw builds his own body (pincers, exposed heads); the static head accessory would take the first pincer's seat
DELETE FROM `vehicle_template_accessory` WHERE `entry`=41570 AND `accessory_entry`=42347 AND `seat_id`=0;

-- Clicking Magmaw during Massive Crash puts the player on a free pincer (Ride Vehicle, retargeted by the script)
DELETE FROM `npc_spellclick_spells` WHERE `npc_entry`=41570 AND `spell_id` IN (41020, 46598, 77901);
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`, `user_type`) VALUES
(41570, 77901, 1, 0);

-- The pincers' Launch Hook (vehicle action bar)
DELETE FROM `creature_template_spell` WHERE `CreatureID` IN (41620, 41789) AND `Index`=0;
INSERT INTO `creature_template_spell` (`CreatureID`, `Index`, `Spell`, `VerifiedBuild`) VALUES
(41620, 0, 77917, 0),
(41789, 0, 77941, 0);

-- Magmaw sits in his lava pool where the exposed head and the crash targets expect him
UPDATE `creature` SET `position_x`=-302.467, `position_y`=-31.7101, `position_z`=210.848, `orientation`=4.11898 WHERE `id`=41570 AND `map`=669;

-- Room Stalkers (Massive Crash light show and charge targets) and the Magmaw Spike Stalker, missing from the 7.3.5 spawns
DELETE FROM `creature` WHERE `guid` BETWEEN 26121001 AND 26121041;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `phaseUseFlags`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`, `modelid`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curHealthPct`, `MovementType`, `npcflag`, `unit_flags`, `unit_flags2`, `unit_flags3`, `ScriptName`, `StringId`, `VerifiedBuild`) VALUES
(26121001, 41767, 669, 5094, 5094, '3,4,5,6', 0, 0, 0, -1, 0, 0, -314.238, -45.7587, 213.597, 0.959931, 7200, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(26121002, 47196, 669, 5094, 5094, '3,4,5,6', 0, 0, 0, -1, 0, 0, -301.389, -48.184, 212.725, 0.593412, 7200, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(26121003, 47196, 669, 5094, 5094, '3,4,5,6', 0, 0, 0, -1, 0, 0, -349.906, -62.3403, 215.352, 0.0174533, 7200, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(26121004, 47196, 669, 5094, 5094, '3,4,5,6', 0, 0, 0, -1, 0, 0, -322.063, -67.8993, 213.49, 1.0472, 7200, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(26121005, 47196, 669, 5094, 5094, '3,4,5,6', 0, 0, 0, -1, 0, 0, -295.868, -67.7691, 213.633, 1.01229, 7200, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(26121006, 47196, 669, 5094, 5094, '3,4,5,6', 0, 0, 0, -1, 0, 0, -319.583, -79.7934, 213.529, 0.820305, 7200, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(26121007, 47196, 669, 5094, 5094, '3,4,5,6', 0, 0, 0, -1, 0, 0, -334.538, -71.0017, 213.488, 1.0821, 7200, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(26121008, 47196, 669, 5094, 5094, '3,4,5,6', 0, 0, 0, -1, 0, 0, -341.177, -52.6892, 212.832, 0.10472, 7200, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(26121009, 47196, 669, 5094, 5094, '3,4,5,6', 0, 0, 0, -1, 0, 0, -294.569, -56.066, 213.071, 1.06465, 7200, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(26121010, 47196, 669, 5094, 5094, '3,4,5,6', 0, 0, 0, -1, 0, 0, -307.99, -75.2205, 214.026, 0.680678, 7200, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(26121011, 47196, 669, 5094, 5094, '3,4,5,6', 0, 0, 0, -1, 0, 0, -344.514, -73.4253, 214.168, 0.122173, 7200, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(26121012, 47196, 669, 5094, 5094, '3,4,5,6', 0, 0, 0, -1, 0, 0, -317.28, -58.316, 213.071, 1.06465, 7200, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(26121013, 47196, 669, 5094, 5094, '3,4,5,6', 0, 0, 0, -1, 0, 0, -304.632, -57.7813, 212.651, 0.994838, 7200, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(26121014, 47196, 669, 5094, 5094, '3,4,5,6', 0, 0, 0, -1, 0, 0, -327.238, -78.3177, 213.984, 1.0472, 7200, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(26121015, 47196, 669, 5094, 5094, '3,4,5,6', 0, 0, 0, -1, 0, 0, -328.76, -62.691, 212.579, 0.942478, 7200, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(26121016, 47196, 669, 5094, 5094, '3,4,5,6', 0, 0, 0, -1, 0, 0, -350.08, -60.0764, 214.058, 0.0698132, 7200, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(26121017, 47196, 669, 5094, 5094, '3,4,5,6', 0, 0, 0, -1, 0, 0, -332.335, -88.3212, 213.992, 1.0472, 7200, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(26121018, 47196, 669, 5094, 5094, '3,4,5,6', 0, 0, 0, -1, 0, 0, -338.257, -62.4462, 212.957, 0.0523599, 7200, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(26121019, 47196, 669, 5094, 5094, '3,4,5,6', 0, 0, 0, -1, 0, 0, -304.181, -90.1806, 214.165, 1.43117, 7200, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(26121020, 47196, 669, 5094, 5094, '3,4,5,6', 0, 0, 0, -1, 0, 0, -328.618, -50.2396, 211.982, 0.366519, 7200, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(26121021, 47196, 669, 5094, 5094, '3,4,5,6', 0, 0, 0, -1, 0, 0, -323.554, -90.3785, 214.027, 0.767945, 7200, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(26121022, 47196, 669, 5094, 5094, '3,4,5,6', 0, 0, 0, -1, 0, 0, -321.983, -54.4618, 212.152, 1.01229, 7200, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(26121023, 47196, 669, 5094, 5094, '3,4,5,6', 0, 0, 0, -1, 0, 0, -351.951, -84.474, 214.022, 5.86431, 7200, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(26121024, 47196, 669, 5094, 5094, '3,4,5,6', 0, 0, 0, -1, 0, 0, -313.292, -87.1059, 214.17, 0.750492, 7200, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(26121025, 47196, 669, 5094, 5094, '3,4,5,6', 0, 0, 0, -1, 0, 0, -328.802, -24.9653, 211.336, 6.07375, 7200, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(26121026, 47196, 669, 5094, 5094, '3,4,5,6', 0, 0, 0, -1, 0, 0, -307.531, -35.4375, 211.815, 1.02974, 7200, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(26121027, 47196, 669, 5094, 5094, '3,4,5,6', 0, 0, 0, -1, 0, 0, -333.566, -33.6076, 211.458, 6.10865, 7200, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(26121028, 47196, 669, 5094, 5094, '3,4,5,6', 0, 0, 0, -1, 0, 0, -307.519, -41.3299, 211.779, 1.11701, 7200, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(26121029, 47196, 669, 5094, 5094, '3,4,5,6', 0, 0, 0, -1, 0, 0, -342.142, -80.7257, 214.04, 1.13446, 7200, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(26121030, 47196, 669, 5094, 5094, '3,4,5,6', 0, 0, 0, -1, 0, 0, -322.295, -38.5278, 211.791, 6.24828, 7200, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(26121031, 47196, 669, 5094, 5094, '3,4,5,6', 0, 0, 0, -1, 0, 0, -298.063, -79.6476, 214.023, 1.01229, 7200, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(26121032, 47196, 669, 5094, 5094, '3,4,5,6', 0, 0, 0, -1, 0, 0, -313.043, -67.6042, 213.106, 0.733038, 7200, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(26121033, 47196, 669, 5094, 5094, '3,4,5,6', 0, 0, 0, -1, 0, 0, -308.677, -26.7292, 211.418, 6.23082, 7200, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(26121034, 47196, 669, 5094, 5094, '3,4,5,6', 0, 0, 0, -1, 0, 0, -296.743, -42.9635, 211.961, 0.994838, 7200, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(26121035, 47196, 669, 5094, 5094, '3,4,5,6', 0, 0, 0, -1, 0, 0, -314.66, -44.7049, 212.787, 1.01229, 7200, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(26121036, 47196, 669, 5094, 5094, '3,4,5,6', 0, 0, 0, -1, 0, 0, -346.333, -31.7135, 211.643, 6.16101, 7200, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(26121037, 47196, 669, 5094, 5094, '3,4,5,6', 0, 0, 0, -1, 0, 0, -311.465, -48.5972, 212.807, 1.06465, 7200, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(26121038, 47196, 669, 5094, 5094, '3,4,5,6', 0, 0, 0, -1, 0, 0, -317.934, -29.7604, 211.392, 6.10865, 7200, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(26121039, 47196, 669, 5094, 5094, '3,4,5,6', 0, 0, 0, -1, 0, 0, -337.375, -43.6615, 212.085, 0.0174533, 7200, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 0);

-- Spell scripts
DELETE FROM `spell_script_names` WHERE `ScriptName` LIKE 'spell_magmaw_%' AND `spell_id` IN (77901, 77907, 77917, 77941, 77969, 77998, 78017, 78019, 78643, 88200, 88253, 88287, 92047, 95280, 95536);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(77901, 'spell_magmaw_ride_vehicle'),
(77907, 'spell_magmaw_impale_self'),
(77917, 'spell_magmaw_launch_hook'),
(77941, 'spell_magmaw_launch_hook'),
(77969, 'spell_magmaw_lava_parasite_summon'),
(77998, 'spell_magmaw_pillar_of_flame_forcecast'),
(78017, 'spell_magmaw_pillar_of_flame_dummy'),
(78019, 'spell_magmaw_lava_parasite'),
(78643, 'spell_magmaw_eject_passenger'),
(88200, 'spell_magmaw_captured'),
(88253, 'spell_magmaw_massive_crash'),
(92047, 'spell_magmaw_mangle'),
(95280, 'spell_magmaw_magma_spit'),
(95536, 'spell_magmaw_shadow_breath_targeting');

-- Implicit targets: pincer hooks on the spike, chains, pillar missile, Mangle seat, head seats
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry` IN (77917, 77929, 77940, 77941, 78010, 78017, 78360, 78643, 79025, 79026, 88200, 89743, 94996);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(13, 1, 77917, 0, 0, 31, 0, 3, 41767, 0, 0, 0, 0, '', 'Launch Hook - Target Magmaw Spike Stalker'),
(13, 1, 77929, 0, 0, 31, 0, 3, 41570, 0, 0, 0, 0, '', 'Chain Visual - Target Magmaw'),
(13, 1, 77940, 0, 0, 31, 0, 3, 41570, 0, 0, 0, 0, '', 'Chain Visual - Target Magmaw'),
(13, 1, 77941, 0, 0, 31, 0, 3, 41767, 0, 0, 0, 0, '', 'Launch Hook - Target Magmaw Spike Stalker'),
(13, 1, 78010, 0, 0, 31, 0, 3, 41843, 0, 0, 0, 0, '', 'Pillar of Flame - Target Pillar of Flame'),
(13, 2, 78017, 0, 0, 31, 0, 3, 41570, 0, 0, 0, 0, '', 'Pillar of Flame - Target Magmaw'),
(13, 1, 78360, 0, 0, 31, 0, 3, 41570, 0, 0, 0, 0, '', 'Ride Vehicle - Target Magmaw'),
(13, 1, 78643, 0, 0, 31, 0, 3, 41789, 0, 0, 0, 0, '', 'Eject Passenger - Target Magmaw\'s Pincer'),
(13, 1, 78643, 0, 1, 31, 0, 3, 41620, 0, 0, 0, 0, '', 'Eject Passenger - Target Magmaw\'s Pincer'),
(13, 1, 79025, 0, 0, 31, 0, 3, 42347, 0, 0, 0, 0, '', 'Chain Visual - Target Exposed Head of Magmaw'),
(13, 1, 79026, 0, 0, 31, 0, 3, 42347, 0, 0, 0, 0, '', 'Spell 79026 targets entry 42347'),
(13, 1, 88200, 0, 0, 31, 0, 3, 41570, 0, 0, 0, 0, '', 'Captured - Target Magmaw'),
(13, 1, 89743, 0, 0, 31, 0, 3, 41570, 0, 0, 0, 0, '', 'Ride Vehicle - Target Magmaw'),
(13, 1, 94996, 0, 0, 31, 0, 3, 41570, 0, 0, 0, 0, '', 'Ride Vehicle - Target Magmaw');

-- Magmaw emotes and heroic Nefarian lines
DELETE FROM `creature_text` WHERE `CreatureID` IN (41570, 49427);
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(41570, 0, 0, '%s begins to erupt, spewing Lava Parasites onto the ground!', 41, 0, 100, 0, 0, 8717, 51464, 0, 'Magmaw - Announce Lava Parasites'),
(41570, 1, 0, '%s slumps forward, exposing his pincers!', 41, 0, 100, 0, 0, 8717, 47603, 0, 'Magmaw - Announce Exposing Pincers'),
(41570, 2, 0, '%s becomes impaled on the spike, exposing his head!', 41, 0, 100, 0, 0, 8717, 41614, 0, 'Magmaw - Announce Exposed Head'),
(49427, 0, 0, 'I found this fascinating specimen in the lava underneath this very room. Magmaw should provide an adequate challenge for your pathetic little band.', 14, 0, 100, 0, 0, 23367, 49060, 0, 'Nefarian - Intro 1'),
(49427, 1, 0, 'On second thought, what fun is an "adequate" challenge?', 14, 0, 100, 0, 0, 23369, 49061, 0, 'Nefarian - Intro 2'),
(49427, 2, 0, 'Inconceivable! You may actually defeat my lava worm! Perhaps I can help... tip the scales.', 14, 0, 100, 0, 0, 23368, 49782, 0, 'Nefarian - Low Health Heroic'),
(49427, 3, 0, 'You won? How... disappointing. I could have easily watched you all continue to stand in the fire.', 14, 0, 100, 0, 0, 23366, 49062, 0, 'Nefarian - Death Heroic');

-- Omnotron Defense System: controller, the four golems, heroic Lord Victor Nefarius and the golem summons
UPDATE `creature_template` SET `ScriptName`='boss_omnotron_defense_system' WHERE `entry`=42186;
UPDATE `creature_template` SET `ScriptName`='npc_omnotron_electron' WHERE `entry`=42179;
UPDATE `creature_template` SET `ScriptName`='npc_omnotron_magmatron' WHERE `entry`=42178;
UPDATE `creature_template` SET `ScriptName`='npc_omnotron_toxitron' WHERE `entry`=42180;
UPDATE `creature_template` SET `ScriptName`='npc_omnotron_arcanotron' WHERE `entry`=42166;
UPDATE `creature_template` SET `ScriptName`='npc_lord_victor_nefarius_omnotron' WHERE `entry`=49226;
UPDATE `creature_template` SET `ScriptName`='npc_omnotron_poison_bomb' WHERE `entry`=42897;
UPDATE `creature_template` SET `ScriptName`='npc_omnotron_ground_effect' WHERE `entry` IN (42733, 42920, 42934);

-- Spell scripts (78741 is bound to a script that does not exist in this core)
DELETE FROM `spell_script_names` WHERE `spell_id`=78741 AND `ScriptName`='spell_omnotron_active_trigger';
DELETE FROM `spell_script_names` WHERE `ScriptName` LIKE 'spell_omnotron_%' AND `spell_id` IN (78696, 78697, 78698, 78699, 78700, 78726, 78740, 79499, 79501, 79504, 79582, 79879, 79900, 80086, 91857, 91881, 92050, 92051, 95499);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(78696, 'spell_omnotron_controller_recharge'),
(78697, 'spell_omnotron_recharging'),
(78698, 'spell_omnotron_recharging'),
(78699, 'spell_omnotron_recharging'),
(78700, 'spell_omnotron_recharging'),
(78726, 'spell_omnotron_inactive'),
(78740, 'spell_omnotron_activated'),
(79499, 'spell_omnotron_acquiring_target'),
(79501, 'spell_omnotron_acquiring_target_periodic'),
(79504, 'spell_omnotron_flamethrower'),
(79582, 'spell_omnotron_barrier'),
(79879, 'spell_omnotron_electrical_discharge'),
(79900, 'spell_omnotron_unstable_shield'),
(80086, 'spell_omnotron_poison_bomb'),
(91857, 'spell_omnotron_overcharged_power_generator'),
(91881, 'spell_omnotron_overcharge'),
(92050, 'spell_omnotron_shadow_infusion'),
(92051, 'spell_omnotron_shadow_conductor'),
(95499, 'spell_omnotron_electrical_discharge_trigger');

-- Implicit targets: controller charge, recharge, shared health, chemical cloud, heroic Nefarius
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry` IN (78696, 78697, 78698, 78699, 78700, 79920, 80164, 91823, 91881);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(13, 1, 78696, 0, 0, 31, 0, 3, 42179, 0, 0, 0, 0, '', 'Controller Recharge - Target Electron'),
(13, 1, 78696, 0, 1, 31, 0, 3, 42178, 0, 0, 0, 0, '', 'Controller Recharge - Target Magmatron'),
(13, 1, 78696, 0, 2, 31, 0, 3, 42180, 0, 0, 0, 0, '', 'Controller Recharge - Target Toxitron'),
(13, 1, 78696, 0, 3, 31, 0, 3, 42166, 0, 0, 0, 0, '', 'Controller Recharge - Target Arcanotron'),
(13, 1, 78697, 0, 0, 31, 0, 3, 42179, 0, 0, 0, 0, '', 'Recharging - Target Electron'),
(13, 1, 78698, 0, 0, 31, 0, 3, 42178, 0, 0, 0, 0, '', 'Recharging - Target Magmatron'),
(13, 1, 78699, 0, 0, 31, 0, 3, 42166, 0, 0, 0, 0, '', 'Recharging - Target Arcanotron'),
(13, 1, 78700, 0, 0, 31, 0, 3, 42180, 0, 0, 0, 0, '', 'Recharging - Target Toxitron'),
(13, 1, 79920, 0, 0, 31, 0, 3, 42179, 0, 0, 0, 0, '', 'Shared Health - Target Electron'),
(13, 1, 79920, 0, 1, 31, 0, 3, 42178, 0, 0, 0, 0, '', 'Shared Health - Target Magmatron'),
(13, 1, 79920, 0, 2, 31, 0, 3, 42180, 0, 0, 0, 0, '', 'Shared Health - Target Toxitron'),
(13, 1, 79920, 0, 3, 31, 0, 3, 42166, 0, 0, 0, 0, '', 'Shared Health - Target Arcanotron'),
(13, 1, 80164, 0, 0, 31, 0, 3, 42179, 0, 0, 0, 0, '', 'Chemical Cloud - Target Electron'),
(13, 1, 80164, 0, 1, 31, 0, 3, 42178, 0, 0, 0, 0, '', 'Chemical Cloud - Target Magmatron'),
(13, 1, 80164, 0, 2, 31, 0, 3, 42180, 0, 0, 0, 0, '', 'Chemical Cloud - Target Toxitron'),
(13, 1, 80164, 0, 3, 31, 0, 3, 42166, 0, 0, 0, 0, '', 'Chemical Cloud - Target Arcanotron'),
(13, 1, 91823, 0, 3, 31, 0, 3, 42934, 0, 0, 0, 0, '', 'Shadow Teleport - Target Chemical Cloud'),
(13, 1, 91881, 0, 3, 31, 0, 3, 42733, 0, 0, 0, 0, '', 'Overcharge - Target Power Generator');

-- Omnotron, golem emotes and heroic Lord Victor Nefarius lines
DELETE FROM `creature_text` WHERE `CreatureID` IN (42186, 42178, 42166, 42179, 42180, 49226);
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(42186, 0, 0, 'Electron unit activated.', 14, 0, 100, 0, 0, 21865, 47924, 0, 'Omnotron - Activate Electron'),
(42186, 1, 0, 'Toxitron unit activated.', 14, 0, 100, 0, 0, 21867, 47926, 0, 'Omnotron - Activate Toxitron'),
(42186, 2, 0, 'Magmatron unit activated.', 14, 0, 100, 0, 0, 21866, 47925, 0, 'Omnotron - Activate Magmatron'),
(42186, 3, 0, 'Arcanotron unit activated.', 14, 0, 100, 0, 0, 23378, 47927, 0, 'Omnotron - Activate Arcanotron'),
(42186, 4, 0, 'Electron unit shield systems online.', 14, 0, 100, 0, 0, 21869, 47928, 0, 'Omnotron - Shield Electron'),
(42186, 5, 0, 'Toxitron unit shield systems online.', 14, 0, 100, 0, 0, 21871, 47956, 0, 'Omnotron - Shield Toxitron'),
(42186, 6, 0, 'Arcanotron unit shield systems online.', 14, 0, 100, 0, 0, 21872, 47930, 0, 'Omnotron - Shield Arcanotron'),
(42186, 7, 0, 'Magmatron unit shield systems online.', 14, 0, 100, 0, 0, 21870, 47929, 0, 'Omnotron - Shield Magmatron'),
(42186, 8, 0, 'Rerouting excess energy to Magmatron unit. Engage flamethrower device.', 14, 0, 100, 0, 0, 21873, 47931, 0, 'Omnotron - Magmatron Flamethrower'),
(42186, 9, 0, 'Defense systems obliterated. Powering down...', 14, 0, 100, 0, 0, 21864, 47934, 0, 'Omnotron - Defeat'),
(42178, 0, 0, '|TInterface\\Icons\\ability_hunter_mastermarksman.blp:20|t%s sets his eye on |cFFFF0000$n|r and begins to cast|cFFFF0000|Hspell:79501|h [Acquiring Target]!|r', 41, 0, 100, 0, 0, 0, 46359, 0, 'Magmatron to Player'),
(42166, 0, 0, '|TInterface\\Icons\\spell_arcane_arcaneresilience.blp:20|t%s begins to cast|cFFFE1CF7|Hspell:79729|h [Power Conversion]!|r', 41, 0, 100, 0, 0, 0, 46354, 0, 'Arcanotron'),
(42179, 0, 0, '|TInterface\\Icons\\spell_shaman_staticshock.blp:20|t%s casts|cFF1CF2FE|Hspell:79888|h [Lightning Conductor]|h|r at |cFF1CF2FE$n|r!', 41, 0, 100, 0, 0, 0, 47759, 0, 'Electron to Player'),
(42179, 1, 0, '|TInterface\\Icons\\spell_nature_lightningshield.blp:20|t%s begins to cast|cFF1CF2FE|Hspell:79900|h [Unstable Shield]!|r', 41, 0, 100, 0, 0, 0, 46355, 0, 'Electron'),
(42180, 0, 0, '|TInterface\\Icons\\spell_nature_nullifydisease.blp:20|t%s begins to cast|cFF1CFE1C|Hspell:79835|h [Poison Soaked Shell]!|r', 41, 0, 100, 0, 0, 0, 46356, 0, 'Toxitron'),
(49226, 0, 0, 'Hmm... the Omnotron Defense System. Centuries ago these constructs were considered the Dwarves\' greatest technical achievements. With so many counters to each construct\'s attacks, I\'ll have to rectify these designs for them to provide me any entertainment.', 14, 0, 100, 0, 0, 23374, 49054, 0, 'Lord Victor Nefarius to Player'),
(49226, 1, 0, 'Lightning Conductor works much better in a crowd, yes?', 14, 0, 100, 0, 0, 23377, 49057, 0, 'Lord Victor Nefarius to Player'),
(49226, 2, 0, 'Were you planning on using Toxitron\'s chemicals to damage the other constructs? Clever plan, let me ruin that for you.', 14, 0, 100, 0, 0, 23378, 49058, 0, 'Lord Victor Nefarius to Toxitron'),
(49226, 3, 0, 'You would like to move away from that, wouldn\'t you? Too bad.', 14, 0, 100, 0, 0, 23375, 49055, 0, 'Lord Victor Nefarius to Toxitron'),
(49226, 4, 0, 'Stupid Dwarves and your fascination with runes! Why would you create something that would help your enemy?', 14, 0, 100, 0, 0, 23376, 49056, 0, 'Lord Victor Nefarius to Toxitron');

-- Chimaeron, Finkle Einhorn and the Bile-O-Tron 800
UPDATE `creature_template` SET `ScriptName`='npc_chimaeron_finkle_einhorn' WHERE `entry`=44202 AND `ScriptName` IN ('', 'mob_finkle_einhorn');
UPDATE `creature_template` SET `ScriptName`='npc_chimaeron_bile_o_tron' WHERE `entry`=44418 AND `ScriptName` IN ('', 'mob_bile_o_tron');

-- Spell scripts (82705 was bound to a script that does not exist in this core)
DELETE FROM `spell_script_names` WHERE `spell_id`=82705 AND `ScriptName`='spell_finkles_mixture';
DELETE FROM `spell_script_names` WHERE `ScriptName` LIKE 'spell_chimaeron_%' AND `spell_id` IN (82705, 82871, 82935, 88826, 88861, 88872, 91304);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(82705, 'spell_chimaeron_finkles_mixture'),
(82871, 'spell_chimaeron_caustic_slime_targeting'),
(82935, 'spell_chimaeron_caustic_slime'),
(88826, 'spell_chimaeron_double_attack'),
(88861, 'spell_chimaeron_reroute_power'),
(88872, 'spell_chimaeron_feud'),
(91304, 'spell_chimaeron_shadow_whip');

-- Shadow Whip targets Chimaeron
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry` IN (91304);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(13, 1, 91304, 0, 0, 31, 0, 3, 43296, 0, 0, 0, 0, '', 'Shadow Whip - Target Chimaeron');

-- Chimaeron, Finkle Einhorn and Bile-O-Tron 800 lines
DELETE FROM `creature_text` WHERE `CreatureID` IN (43296, 44202, 44418);
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(43296, 0, 0, '%s snorts loudly.', 16, 0, 100, 0, 0, 0, 44599, 0, 'Chimaeron to Player'),
(43296, 1, 0, '%s grunts and opens one eye.', 16, 0, 100, 0, 0, 0, 44600, 0, 'Chimaeron to Player'),
(43296, 2, 0, '%s wakes up!', 16, 0, 100, 0, 0, 0, 44601, 0, 'Chimaeron to Player'),
(43296, 3, 0, '%s prepares to massacre his foes!', 41, 0, 100, 0, 0, 0, 47958, 0, 'Chimaeron'),
(44202, 0, 0, 'A little help?', 14, 0, 100, 0, 0, 20835, 49319, 0, 'Finkle Einhorn'),
(44202, 0, 1, 'Hey! Over here!', 14, 0, 100, 0, 0, 20834, 49318, 0, 'Finkle Einhorn'),
(44202, 0, 2, 'Help! I\'m trapped in here!', 14, 0, 100, 0, 0, 20833, 49317, 0, 'Finkle Einhorn'),
(44202, 1, 0, 'Poor little fella.', 14, 0, 100, 0, 0, 20836, 49320, 0, 'Finkle Einhorn to Chimaeron'),
(44202, 2, 0, 'Great job guys! The key should be in his guts somewhere. Just, uh, fish around in there \'till you find it.', 14, 0, 100, 0, 0, 20838, 49322, 0, 'Finkle Einhorn to Player'),
(44418, 0, 0, 'The Bile-O-Tron springs to life and begins to emit a foul smelling substance.', 16, 0, 100, 0, 0, 0, 44593, 0, 'Bile-O-Tron 800 to Player'),
(44418, 1, 0, '|c00FF0000Chimaeron\'s Massacre has knocked the Bile-O-Tron offline!|r', 41, 0, 100, 0, 0, 0, 48052, 0, 'Bile-O-Tron 800 to Bile-O-Tron 800'),
(44418, 2, 0, '|c0000FF00The Bile-O-Tron is back online!|r', 41, 0, 100, 0, 0, 0, 48053, 0, 'Bile-O-Tron 800 to Bile-O-Tron 800'),
(44418, 3, 0, 'The Bile-O-Tron signals in the affirmative and shuts down permanently.', 16, 0, 100, 0, 0, 0, 48794, 0, 'Bile-O-Tron 800 to Player');

-- Blackwing Descent: Atramedes and Maloriak

-- Atramedes, the Ancient Dwarven Shields (summoned by the boss), heroic Lord Victor Nefarius and the encounter adds
UPDATE `creature_template` SET `ScriptName`='boss_atramedes' WHERE `entry`=41442;
UPDATE `creature_template` SET `ScriptName`='npc_atramedes_ancient_dwarven_shield' WHERE `entry` IN (41445, 42947, 42949, 42951, 42954, 42956, 42958, 42960);
UPDATE `creature_template` SET `ScriptName`='npc_atramedes_lord_victor_nefarius' WHERE `entry`=49580;
UPDATE `creature_template` SET `ScriptName`='npc_atramedes_obnoxious_fiend' WHERE `entry`=49740;
UPDATE `creature_template` SET `ScriptName`='npc_atramedes_reverberating_flame' WHERE `entry`=41962;
UPDATE `creature_template` SET `ScriptName`='npc_atramedes_roaring_flame' WHERE `entry`=42001;
-- Sonar Pulse needs no script (the old name has no script in this core)
UPDATE `creature_template` SET `ScriptName`='' WHERE `entry` IN (41546, 49623) AND `ScriptName`='mob_sonar_pulse';

-- Maloriak, his experiments (summoned by the boss), heroic Lord Victor Nefarius and the encounter adds
UPDATE `creature_template` SET `ScriptName`='boss_maloriak' WHERE `entry`=41378;
UPDATE `creature_template` SET `ScriptName`='npc_maloriak_experiment' WHERE `entry` IN (41440, 41841);
UPDATE `creature_template` SET `ScriptName`='npc_maloriak_flash_freeze' WHERE `entry`=41576;
UPDATE `creature_template` SET `ScriptName`='npc_maloriak_magma_jet' WHERE `entry`=50030;
UPDATE `creature_template` SET `ScriptName`='npc_maloriak_lord_victor_nefarius' WHERE `entry`=49799;
UPDATE `creature_template` SET `ScriptName`='npc_maloriak_vile_swill' WHERE `entry`=49811;
-- Absolute Zero is driven by its spells (the old name has no script in this core)
UPDATE `creature_template` SET `ScriptName`='' WHERE `entry`=41961 AND `ScriptName`='mob_absolute_zero';

-- Spell scripts (the first two pairs are bindings to scripts that do not exist in this core)
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN (
(77569, 'spell_release_abberations'),
(77991, 'spell_release_all_abberations'),
(77612, 'spell_atramedes_modulation'),
(78230, 'spell_atramedes_roaring_flame_breath_reverse_cast'),
(78221, 'spell_atramedes_roaring_flame_breath'),
(78431, 'spell_atramedes_roaring_flame_breath_fire_periodic'),
(77611, 'spell_atramedes_resonating_clash_ground'),
(78168, 'spell_atramedes_resonating_clash_air'),
(77709, 'spell_atramedes_resonating_clash'),
(88824, 'spell_atramedes_sound_bar'),
(78897, 'spell_atramedes_noisy'),
(77717, 'spell_atramedes_vertigo'),
(78864, 'spell_atramedes_sonic_flames'),
(78898, 'spell_atramedes_devastation_trigger'),
(78075, 'spell_atramedes_sonic_breath'),
(92607, 'spell_atramedes_destroy_shield'),
(77925, 'spell_maloriak_throw_bottle'),
(77932, 'spell_maloriak_throw_bottle'),
(77937, 'spell_maloriak_throw_bottle'),
(92831, 'spell_maloriak_throw_bottle'),
(77928, 'spell_maloriak_throw_bottle_triggered'),
(77934, 'spell_maloriak_throw_bottle_triggered'),
(77938, 'spell_maloriak_throw_bottle_triggered'),
(92837, 'spell_maloriak_throw_bottle_triggered'),
(77786, 'spell_maloriak_consuming_flames'),
(97693, 'spell_maloriak_flash_freeze_targeting'),
(77716, 'spell_maloriak_flash_freeze_dummy'),
(77569, 'spell_maloriak_release_experiments'),
(77991, 'spell_maloriak_release_experiments'),
(93022, 'spell_maloriak_magma_jets_script'),
(93018, 'spell_maloriak_magma_jets_periodic'),
(78206, 'spell_maloriak_absolute_zero'),
(92720, 'spell_maloriak_vile_swill'),
(92737, 'spell_maloriak_vile_swill_summon'),
(89798, 'spell_maloriak_master_adventurer_award'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(77612, 'spell_atramedes_modulation'),
(78230, 'spell_atramedes_roaring_flame_breath_reverse_cast'),
(78221, 'spell_atramedes_roaring_flame_breath'),
(78431, 'spell_atramedes_roaring_flame_breath_fire_periodic'),
(77611, 'spell_atramedes_resonating_clash_ground'),
(78168, 'spell_atramedes_resonating_clash_air'),
(77709, 'spell_atramedes_resonating_clash'),
(88824, 'spell_atramedes_sound_bar'),
(78897, 'spell_atramedes_noisy'),
(77717, 'spell_atramedes_vertigo'),
(78864, 'spell_atramedes_sonic_flames'),
(78898, 'spell_atramedes_devastation_trigger'),
(78075, 'spell_atramedes_sonic_breath'),
(92607, 'spell_atramedes_destroy_shield'),
(77925, 'spell_maloriak_throw_bottle'),
(77932, 'spell_maloriak_throw_bottle'),
(77937, 'spell_maloriak_throw_bottle'),
(92831, 'spell_maloriak_throw_bottle'),
(77928, 'spell_maloriak_throw_bottle_triggered'),
(77934, 'spell_maloriak_throw_bottle_triggered'),
(77938, 'spell_maloriak_throw_bottle_triggered'),
(92837, 'spell_maloriak_throw_bottle_triggered'),
(77786, 'spell_maloriak_consuming_flames'),
(97693, 'spell_maloriak_flash_freeze_targeting'),
(77716, 'spell_maloriak_flash_freeze_dummy'),
(77569, 'spell_maloriak_release_experiments'),
(77991, 'spell_maloriak_release_experiments'),
(93022, 'spell_maloriak_magma_jets_script'),
(93018, 'spell_maloriak_magma_jets_periodic'),
(78206, 'spell_maloriak_absolute_zero'),
(92720, 'spell_maloriak_vile_swill'),
(92737, 'spell_maloriak_vile_swill_summon'),
(89798, 'spell_maloriak_master_adventurer_award');

-- Implicit targets: Atramedes, the shields, the reverberating flames, the experiments, the cauldron stalker and Flash Freeze
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry` IN (77569, 77611, 77615, 77715, 77716, 77925, 77928, 77932, 77934, 77937, 77938, 77948, 77991, 78168, 78230, 78431, 78945, 92607, 92831, 92837);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(13, 1, 78168, 0, 0, 31, 0, 3, 41442, 0, 0, 0, 0, '', 'Resonating Clash - Target Atramedes'),
(13, 3, 77611, 0, 0, 31, 0, 3, 41442, 0, 0, 0, 0, '', 'Resonating Clash - Target Atramedes'),
(13, 1, 78230, 0, 0, 31, 0, 3, 41442, 0, 0, 0, 0, '', 'Roaring Flame Breath Reverse Cast - Target Atramedes'),
(13, 1, 78431, 0, 0, 31, 0, 3, 42001, 0, 0, 0, 0, '', 'Roaring Flame Breath Fire Periodic - Target Reverberating Flame'),
(13, 1, 78945, 0, 0, 31, 0, 3, 41445, 0, 0, 0, 0, '', 'Sonic Flames - Target Ancient Dwarven Shield'),
(13, 1, 78945, 0, 1, 31, 0, 3, 42947, 0, 0, 0, 0, '', 'Sonic Flames - Target Ancient Dwarven Shield'),
(13, 1, 78945, 0, 2, 31, 0, 3, 42949, 0, 0, 0, 0, '', 'Sonic Flames - Target Ancient Dwarven Shield'),
(13, 1, 78945, 0, 3, 31, 0, 3, 42951, 0, 0, 0, 0, '', 'Sonic Flames - Target Ancient Dwarven Shield'),
(13, 1, 78945, 0, 4, 31, 0, 3, 42954, 0, 0, 0, 0, '', 'Sonic Flames - Target Ancient Dwarven Shield'),
(13, 1, 78945, 0, 5, 31, 0, 3, 42956, 0, 0, 0, 0, '', 'Sonic Flames - Target Ancient Dwarven Shield'),
(13, 1, 78945, 0, 6, 31, 0, 3, 42958, 0, 0, 0, 0, '', 'Sonic Flames - Target Ancient Dwarven Shield'),
(13, 1, 78945, 0, 7, 31, 0, 3, 42960, 0, 0, 0, 0, '', 'Sonic Flames - Target Ancient Dwarven Shield'),
(13, 1, 92607, 0, 0, 31, 0, 3, 41445, 0, 0, 0, 0, '', 'Destroy Shield - Target Ancient Dwarven Shield'),
(13, 1, 92607, 0, 1, 31, 0, 3, 42947, 0, 0, 0, 0, '', 'Destroy Shield - Target Ancient Dwarven Shield'),
(13, 1, 92607, 0, 2, 31, 0, 3, 42949, 0, 0, 0, 0, '', 'Destroy Shield - Target Ancient Dwarven Shield'),
(13, 1, 92607, 0, 3, 31, 0, 3, 42951, 0, 0, 0, 0, '', 'Destroy Shield - Target Ancient Dwarven Shield'),
(13, 1, 92607, 0, 4, 31, 0, 3, 42954, 0, 0, 0, 0, '', 'Destroy Shield - Target Ancient Dwarven Shield'),
(13, 1, 92607, 0, 5, 31, 0, 3, 42956, 0, 0, 0, 0, '', 'Destroy Shield - Target Ancient Dwarven Shield'),
(13, 1, 92607, 0, 6, 31, 0, 3, 42958, 0, 0, 0, 0, '', 'Destroy Shield - Target Ancient Dwarven Shield'),
(13, 1, 92607, 0, 7, 31, 0, 3, 42960, 0, 0, 0, 0, '', 'Destroy Shield - Target Ancient Dwarven Shield'),
(13, 1, 77569, 0, 0, 31, 0, 3, 41440, 0, 0, 0, 0, '', 'Release Aberrations - Target Aberration'),
(13, 1, 77991, 0, 0, 31, 0, 3, 41440, 0, 0, 0, 0, '', 'Release All Minions - Target Aberration'),
(13, 2, 77991, 0, 0, 31, 0, 3, 41841, 0, 0, 0, 0, '', 'Release All Minions - Target Prime Subject'),
(13, 1, 77716, 0, 0, 31, 0, 3, 41576, 0, 0, 0, 0, '', 'Flash Freeze - Target Flash Freeze'),
(13, 1, 77925, 0, 0, 31, 0, 3, 41505, 0, 0, 0, 0, '', 'Throw Red Bottle - Target Cauldron Trigger'),
(13, 1, 77928, 0, 0, 31, 0, 3, 41505, 0, 0, 0, 0, '', 'Throw Red Bottle - Target Cauldron Trigger'),
(13, 1, 77932, 0, 0, 31, 0, 3, 41505, 0, 0, 0, 0, '', 'Throw Blue Bottle - Target Cauldron Trigger'),
(13, 1, 77934, 0, 0, 31, 0, 3, 41505, 0, 0, 0, 0, '', 'Throw Blue Bottle - Target Cauldron Trigger'),
(13, 1, 77937, 0, 0, 31, 0, 3, 41505, 0, 0, 0, 0, '', 'Throw Green Bottle - Target Cauldron Trigger'),
(13, 1, 77938, 0, 0, 31, 0, 3, 41505, 0, 0, 0, 0, '', 'Throw Green Bottle - Target Cauldron Trigger'),
(13, 1, 92831, 0, 0, 31, 0, 3, 41505, 0, 0, 0, 0, '', 'Throw Black Bottle - Target Cauldron Trigger'),
(13, 1, 92837, 0, 0, 31, 0, 3, 41505, 0, 0, 0, 0, '', 'Throw Black Bottle - Target Cauldron Trigger'),
(13, 2, 77615, 0, 0, 31, 0, 3, 41378, 0, 0, 0, 0, '', 'Debilitating Slime - Target Maloriak'),
(13, 4, 77615, 0, 0, 31, 0, 3, 41440, 0, 0, 0, 0, '', 'Debilitating Slime - Target Aberration'),
(13, 4, 77615, 0, 1, 31, 0, 3, 41841, 0, 0, 0, 0, '', 'Debilitating Slime - Target Prime Subject'),
(13, 2, 77948, 0, 0, 31, 0, 3, 41378, 0, 0, 0, 0, '', 'Debilitating Slime - Target Maloriak'),
(13, 4, 77948, 0, 0, 31, 0, 3, 41440, 0, 0, 0, 0, '', 'Debilitating Slime - Target Aberration'),
(13, 4, 77948, 0, 1, 31, 0, 3, 41841, 0, 0, 0, 0, '', 'Debilitating Slime - Target Prime Subject'),
(13, 2, 77715, 0, 0, 31, 0, 3, 41576, 0, 0, 0, 0, '', 'Shatter - Target Flash Freeze');

-- Boss and Lord Victor Nefarius lines
DELETE FROM `creature_text` WHERE `CreatureID` IN (41442, 49580, 41378, 49799);
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(41442, 0, 0, 'I have no need for eyes to see my enemies. Your clumsy footsteps and foul stench give you away!', 14, 0, 100, 0, 0, 20820, 48030, 0, 'Atramedes - Aggro'),
(41442, 1, 0, '|TInterface\\Icons\\spell_fire_selfdestruct.blp:20|t%s rears back and casts |cFFFF0000|Hspell:77982|h[Searing Flame]|h|r!', 41, 0, 100, 0, 0, 0, 42180, 0, 'Atramedes - Announce Searing Flame'),
(41442, 2, 0, 'You cannot hide from searing flame!', 14, 0, 100, 0, 0, 20826, 48036, 0, 'Atramedes - Searing Flame'),
(41442, 3, 0, 'Yes, run! With every step your heart quickens. The beating, loud and thunderous... Almost deafening. You cannot escape!', 14, 0, 100, 0, 0, 20827, 48038, 0, 'Atramedes - Roaring Flame Breath'),
(41442, 4, 0, 'Death waits in the darkness!', 14, 0, 100, 0, 0, 20822, 48033, 0, 'Atramedes - Slay 1'),
(41442, 4, 1, 'Sighted, but blind to the truth. Embrace the finality of it all!', 14, 0, 100, 0, 0, 20821, 48031, 0, 'Atramedes - Slay 2'),
(41442, 5, 0, 'This miserable existence finally ends.', 14, 0, 100, 0, 0, 20823, 48034, 0, 'Atramedes - Death'),
(49580, 0, 0, 'Atramedes, are you going deaf as well as blind? Hurry up and kill them all.', 14, 0, 100, 0, 0, 23360, 49074, 0, 'Lord Victor Nefarius (Atramedes)'),
(49580, 1, 0, 'Atramedes, the heroes are right THERE!', 14, 0, 100, 0, 0, 23359, 49075, 0, 'Lord Victor Nefarius (Atramedes)'),
(49580, 2, 0, 'These shields are proving quite the nuisance.', 14, 0, 100, 0, 0, 23358, 49076, 0, 'Lord Victor Nefarius (Atramedes)'),
(41378, 0, 0, 'There can be no disruptions! Mustn''t keep the master waiting! Mustn''t fail again!', 14, 0, 100, 0, 0, 19847, 47028, 0, 'Maloriak'),
(41378, 1, 0, 'Mix and stir, apply heat...', 14, 0, 100, 0, 0, 19851, 41594, 0, 'Maloriak'),
(41378, 2, 0, '|TInterface\\Icons\\INV_POTION_24.BLP:20|tMaloriak throws a |cFFFF0000red|r vial into the cauldron!', 41, 0, 100, 0, 0, 0, 47036, 0, 'Maloriak'),
(41378, 3, 0, 'How well does the mortal shell handle extreme temperature change? Must find out! For science!', 14, 0, 100, 0, 0, 19853, 41595, 0, 'Maloriak'),
(41378, 4, 0, '|TInterface\\Icons\\INV_POTION_20.BLP:20|tMaloriak throws a |cFF809FFEblue|r vial into the cauldron!', 41, 0, 100, 0, 0, 0, 47037, 0, 'Maloriak'),
(41378, 5, 0, 'This one''s a little unstable, but what''s progress without failure?', 14, 0, 100, 0, 0, 19852, 41596, 0, 'Maloriak'),
(41378, 6, 0, '|TInterface\\Icons\\INV_POTION_162.BLP:20|tMaloriak throws a |cFF33FF00green|r vial into the cauldron!', 41, 0, 100, 0, 0, 0, 47038, 0, 'Maloriak'),
(41378, 7, 0, 'What they lack in intelligence they make up for in ferocity!', 14, 0, 100, 0, 0, 19856, 47032, 0, 'Maloriak'),
(41378, 7, 1, 'My failings will be your downfall!', 14, 0, 100, 0, 0, 19857, 47033, 0, 'Maloriak'),
(41378, 8, 0, 'Meet the brawn to my brains! Prime subjects, devour them!', 14, 0, 100, 0, 0, 19859, 47035, 0, 'Maloriak'),
(41378, 8, 1, 'Too early, but no choice... They must be tested! Face now my prime subjects!', 14, 0, 100, 0, 0, 19858, 47034, 0, 'Maloriak'),
(41378, 8, 2, 'When pushed to the edge, results may become unpredictable...', 14, 0, 100, 0, 0, 19854, 41625, 0, 'Maloriak'),
(41378, 9, 0, 'Nothing goes to waste...', 14, 0, 100, 0, 0, 19848, 47029, 0, 'Maloriak'),
(41378, 9, 1, 'Strip the flesh, harvest the organs!', 14, 0, 100, 0, 0, 19849, 47030, 0, 'Maloriak'),
(41378, 10, 0, 'There will never be another like me...', 14, 0, 100, 0, 0, 19850, 47031, 0, 'Maloriak'),
(49799, 0, 0, 'Maloriak, try not to lose to these mortals. Semicompetent help is SO hard to create.', 14, 0, 100, 0, 0, 23372, 49068, 0, 'Lord Victor Nefarius (Maloriak)'),
(49799, 1, 0, 'Your mixtures are weak, Maloriak! They need a bit more... kick!', 14, 0, 100, 0, 0, 23370, 49069, 0, 'Lord Victor Nefarius (Maloriak)'),
(49799, 2, 0, '|TInterface\\Icons\\INV_ELEMENTAL_PRIMAL_SHADOW.BLP:20|t%s throws |cFF660099dark|r magic into the cauldron!', 41, 0, 100, 0, 0, 0, 49793, 0, 'Lord Victor Nefarius (Maloriak)'),
(49799, 3, 0, 'Congratulations! Allow me to grant you a title befitting the amazing achievement you just performed. Henceforth you shall be known as the "Slayer of Stupid, Incompetent, and Disappointing Minions."', 14, 0, 100, 21, 0, 23371, 49070, 0, 'Lord Victor Nefarius (Maloriak)');

-- Nefarian's End: Nefarian, Onyxia, Lord Victor Nefarius, adds, Orb of Culmination
UPDATE `creature_template` SET `ScriptName`='boss_nefarians_end' WHERE `entry`=41376;
UPDATE `creature_template` SET `ScriptName`='npc_nefarians_end_onyxia' WHERE `entry`=41270;
UPDATE `creature_template` SET `ScriptName`='npc_nefarians_end_lord_victor_nefarius' WHERE `entry`=41379;
UPDATE `creature_template` SET `ScriptName`='npc_nefarians_end_animated_bone_warrior' WHERE `entry`=41918;
UPDATE `creature_template` SET `ScriptName`='npc_nefarians_end_chromatic_prototype' WHERE `entry`=41948;
UPDATE `creature_template` SET `ScriptName`='npc_nefarians_end_shadowblaze' WHERE `entry` IN (42595, 42596);
UPDATE `gameobject_template` SET `ScriptName`='go_nefarians_end_orb_of_culmination' WHERE `entry`=203254;

-- Nefarian's End spell scripts (the first two pairs bind scripts that do not exist in this core)
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN (
(77827, 'spell_nefarian_tail_lash'),
(77944, 'spell_onyxia_lightning_discharge'),
(78949, 'spell_nefarians_end_electrical_charge'),
(95793, 'spell_nefarians_end_electrical_charge'),
(77832, 'spell_nefarians_end_lightning_discharge_triggered_periodic_aura'),
(77833, 'spell_nefarians_end_lightning_discharge_cone'),
(77836, 'spell_nefarians_end_lightning_discharge_cone'),
(77943, 'spell_nefarians_end_lightning_discharge_damage'),
(80785, 'spell_nefarians_end_children_of_deathwing'),
(80787, 'spell_nefarians_end_children_of_deathwing'),
(78122, 'spell_nefarians_end_animate_bones'),
(78123, 'spell_nefarians_end_animate_bones_dummy'),
(77826, 'spell_nefarians_end_shadowflame_breath'),
(81007, 'spell_nefarians_end_shadowblaze'),
(79205, 'spell_nefarians_end_jump_down_to_platform'),
(80963, 'spell_nefarians_end_shadow_of_cowardice'),
(81517, 'spell_nefarians_end_onyxia_start_fight_2_effect'),
(79329, 'spell_nefarians_end_empowering_strikes'),
(94630, 'spell_nefarians_end_brushfire_pre_start_periodic'),
(79813, 'spell_nefarians_end_brushfire_start'),
(79393, 'spell_nefarians_end_brushfire_growth'),
(94211, 'spell_nefarians_end_dominion_dummy'),
(79318, 'spell_nefarians_end_dominion'),
(81664, 'spell_nefarians_end_determine_farthest_portal_stalker'),
(81752, 'spell_nefarians_end_dominion_portal_trigger'),
(79323, 'spell_nefarians_end_free_your_mind'),
(79319, 'spell_nefarians_end_siphon_power'),
(79339, 'spell_nefarians_end_explosive_cinders'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(78949, 'spell_nefarians_end_electrical_charge'),
(95793, 'spell_nefarians_end_electrical_charge'),
(77832, 'spell_nefarians_end_lightning_discharge_triggered_periodic_aura'),
(77833, 'spell_nefarians_end_lightning_discharge_cone'),
(77836, 'spell_nefarians_end_lightning_discharge_cone'),
(77943, 'spell_nefarians_end_lightning_discharge_damage'),
(80785, 'spell_nefarians_end_children_of_deathwing'),
(80787, 'spell_nefarians_end_children_of_deathwing'),
(78122, 'spell_nefarians_end_animate_bones'),
(78123, 'spell_nefarians_end_animate_bones_dummy'),
(77826, 'spell_nefarians_end_shadowflame_breath'),
(81007, 'spell_nefarians_end_shadowblaze'),
(79205, 'spell_nefarians_end_jump_down_to_platform'),
(80963, 'spell_nefarians_end_shadow_of_cowardice'),
(81517, 'spell_nefarians_end_onyxia_start_fight_2_effect'),
(79329, 'spell_nefarians_end_empowering_strikes'),
(94630, 'spell_nefarians_end_brushfire_pre_start_periodic'),
(79813, 'spell_nefarians_end_brushfire_start'),
(79393, 'spell_nefarians_end_brushfire_growth'),
(94211, 'spell_nefarians_end_dominion_dummy'),
(79318, 'spell_nefarians_end_dominion'),
(81664, 'spell_nefarians_end_determine_farthest_portal_stalker'),
(81752, 'spell_nefarians_end_dominion_portal_trigger'),
(79323, 'spell_nefarians_end_free_your_mind'),
(79319, 'spell_nefarians_end_siphon_power'),
(79339, 'spell_nefarians_end_explosive_cinders');

-- Nefarian's End implicit targets: chains/electrocute stalkers, sibling buff, bone warriors, jump and brushfire helpers
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry` IN (81198, 81159, 81174, 81176, 81158, 81175, 81177, 78619, 78620, 78682, 77826, 79205, 79813, 79401, 81007);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(13, 1, 81198, 0, 0, 31, 0, 3, 42844, 0, 0, 0, 0, '', 'Electrocute - Invisible Stalker'),
(13, 1, 81159, 0, 0, 31, 0, 3, 41270, 0, 0, 0, 0, '', 'Chains A Steel - Onyxia'),
(13, 1, 81174, 0, 0, 31, 0, 3, 41270, 0, 0, 0, 0, '', 'Chains B Steel - Onyxia'),
(13, 1, 81176, 0, 0, 31, 0, 3, 41270, 0, 0, 0, 0, '', 'Chains C Steel - Onyxia'),
(13, 1, 81158, 0, 0, 31, 0, 3, 41270, 0, 0, 0, 0, '', 'Chains A Lightning - Onyxia'),
(13, 1, 81175, 0, 0, 31, 0, 3, 41270, 0, 0, 0, 0, '', 'Chains B Lightning - Onyxia'),
(13, 1, 81177, 0, 0, 31, 0, 3, 41270, 0, 0, 0, 0, '', 'Chains C Lightning - Onyxia'),
(13, 1, 78619, 0, 0, 31, 0, 3, 41376, 0, 0, 0, 0, '', 'Children of Deathwing - Nefarian'),
(13, 1, 78620, 0, 0, 31, 0, 3, 41270, 0, 0, 0, 0, '', 'Children of Deathwing - Onyxia'),
(13, 1, 78682, 0, 0, 31, 0, 3, 42844, 0, 0, 0, 0, '', 'Hail of Bones - Invisible Stalker'),
(13, 4, 77826, 0, 0, 31, 0, 3, 41918, 0, 0, 0, 0, '', 'Shadowflame Breath - Animated Bone Warrior'),
(13, 1, 79205, 0, 0, 31, 0, 3, 42098, 0, 0, 0, 0, '', 'Jump down to platform - Invisible Stalker'),
(13, 1, 79813, 0, 0, 31, 0, 3, 41918, 0, 0, 0, 0, '', 'Brushfire Start - Animated Bone Warrior'),
(13, 1, 79401, 0, 0, 31, 0, 3, 42856, 0, 0, 0, 0, '', 'Brushfire Check Valid Location - Controller Stalker'),
(13, 2, 81007, 0, 0, 31, 0, 3, 41918, 0, 0, 0, 0, '', 'Shadowblaze - Animated Bone Warrior');

-- Nefarian's End texts
DELETE FROM `creature_text` WHERE `CreatureID` IN (41376, 41379, 41270);
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(41376, 0, 0, 'The air crackles with electricity!', 41, 0, 100, 0, 0, 0, 43521, 3, 'Nefarian - Electrocute'),
(41376, 1, 0, 'See how the shadowflame animates their bones! They fight at my command!', 14, 0, 100, 0, 0, 20073, 49418, 3, 'Nefarian - Hail of Bones'),
(41376, 2, 0, 'Curse you, mortals! Such a callous disregard for one''s possessions must be met with extreme force!', 14, 0, 100, 15, 0, 20082, 49420, 3, 'Nefarian - Onyxia died'),
(41376, 3, 0, 'I hope you can swim... in molten lava!', 14, 0, 100, 0, 0, 20075, 49421, 3, 'Nefarian - Phase 2'),
(41376, 4, 0, 'I have tried to be an accommodating host, but you simply will not die! Time to throw all pretense aside and just... KILL YOU ALL!', 14, 0, 100, 0, 0, 20077, 49422, 3, 'Nefarian - Phase 3'),
(41376, 5, 0, 'Flesh turns to ash!', 14, 0, 100, 0, 0, 20074, 49419, 3, 'Nefarian - Shadowblaze Spark'),
(41376, 6, 0, 'It has been a pleasure!', 14, 0, 100, 0, 0, 20079, 49424, 3, 'Nefarian - Slay'),
(41376, 6, 1, 'HAH!', 14, 0, 100, 0, 0, 20080, 49425, 3, 'Nefarian - Slay'),
(41376, 6, 2, 'You really have to want it!', 14, 0, 100, 0, 0, 20081, 49426, 3, 'Nefarian - Slay'),
(41376, 7, 0, 'Defeat has never tasted so bitter...', 14, 0, 100, 0, 0, 20083, 49427, 3, 'Nefarian - Death'),
(41376, 8, 0, 'Mortal minds... So easily manipulated.', 14, 0, 100, 0, 0, 20078, 49423, 3, 'Nefarian - Dominion'),
(41379, 0, 0, 'Ha ha ha ha ha! The heroes have made it to the glorious finale. I take it you are in good spirits? Prepared for the final battle? Then gaze now upon my ultimate creation! RISE, SISTER!', 14, 0, 100, 1, 0, 20066, 41762, 3, 'Lord Victor Nefarius - Intro 1'),
(41379, 1, 0, 'Behold the brood mother, Onyxia, REBORN! Perhaps my finest work.', 14, 0, 100, 22, 0, 20070, 49416, 3, 'Lord Victor Nefarius - Intro 2'),
(41379, 2, 0, 'My dearest sibling, do you hunger? THEN FEAST UPON OUR ENEMIES!', 14, 0, 100, 22, 0, 20071, 49417, 3, 'Lord Victor Nefarius - Intro 3'),
(41270, 0, 0, 'Energy begins to arc across Onyxia''s body as her electrical charge increases.', 41, 0, 100, 0, 0, 0, 43631, 3, 'Onyxia - Electrical Charge 50'),
(41270, 1, 0, 'The arcing bolts intensify as Onyxia''s electrical charge reaches dangerous levels!', 41, 0, 100, 0, 0, 0, 43632, 3, 'Onyxia - Electrical Charge 80');

-- Lord Victor Nefarius (entrance and boss comments), Drakonid Chainwielder, Spirits of the Dwarven Council, Ancient Bell
UPDATE `creature_template` SET `ScriptName`='npc_bwd_lord_victor_nefarius' WHERE `entry`=48964;
UPDATE `creature_template` SET `ScriptName`='npc_bwd_drakonid_chainwielder' WHERE `entry`=42649;
UPDATE `creature_template` SET `ScriptName`='npc_bwd_dwarven_spirit' WHERE `entry` IN (43119, 43122, 43125, 43126, 43127, 43128, 43129, 43130);
UPDATE `gameobject_template` SET `ScriptName`='go_bwd_ancient_bell' WHERE `entry`=204276;

-- Entrance areatrigger
DELETE FROM `areatrigger_scripts` WHERE `entry`=6583;
INSERT INTO `areatrigger_scripts` (`entry`, `ScriptName`) VALUES
(6583, 'at_bwd_intro');

-- Spell scripts
DELETE FROM `spell_script_names` WHERE `ScriptName` LIKE 'spell_bwd_%' AND `spell_id` IN (80051, 80655, 80727, 80729, 85176);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(80051, 'spell_bwd_grievous_wound'),
(80655, 'spell_bwd_stoneblood'),
(80727, 'spell_bwd_execution_sentence'),
(80729, 'spell_bwd_execution_sentence_visual'),
(85176, 'spell_bwd_execution_sentence_dummy');

-- Implicit targets: Overhead Smash, Bestowals of the Dwarven Council, Execution Sentence cleanup
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry` IN (79580, 80871, 80872, 80873, 80874, 80875, 80876, 80877, 80878, 85176);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(13, 1, 79580, 0, 0, 31, 0, 3, 42690, 0, 0, 0, 0, '', 'Overhead Smash - Overhead Smash'),
(13, 1, 80871, 0, 0, 31, 0, 3, 43119, 0, 0, 0, 0, '', 'Bestowal of Thaurissan'),
(13, 1, 80871, 0, 1, 31, 0, 3, 43127, 0, 0, 0, 0, '', 'Bestowal of Thaurissan'),
(13, 1, 80871, 0, 2, 31, 0, 3, 43130, 0, 0, 0, 0, '', 'Bestowal of Thaurissan'),
(13, 1, 80872, 0, 0, 31, 0, 3, 43119, 0, 0, 0, 0, '', 'Bestowal of Burningeye'),
(13, 1, 80872, 0, 1, 31, 0, 3, 43127, 0, 0, 0, 0, '', 'Bestowal of Burningeye'),
(13, 1, 80872, 0, 2, 31, 0, 3, 43126, 0, 0, 0, 0, '', 'Bestowal of Burningeye'),
(13, 1, 80873, 0, 0, 31, 0, 3, 43125, 0, 0, 0, 0, '', 'Bestowal of Shadowforge'),
(13, 1, 80873, 0, 1, 31, 0, 3, 43128, 0, 0, 0, 0, '', 'Bestowal of Shadowforge'),
(13, 1, 80873, 0, 2, 31, 0, 3, 43122, 0, 0, 0, 0, '', 'Bestowal of Shadowforge'),
(13, 1, 80874, 0, 0, 31, 0, 3, 43125, 0, 0, 0, 0, '', 'Bestowal of Anvilrage'),
(13, 1, 80874, 0, 1, 31, 0, 3, 43129, 0, 0, 0, 0, '', 'Bestowal of Anvilrage'),
(13, 1, 80874, 0, 2, 31, 0, 3, 43122, 0, 0, 0, 0, '', 'Bestowal of Anvilrage'),
(13, 1, 80875, 0, 0, 31, 0, 3, 43119, 0, 0, 0, 0, '', 'Bestowal of Ironstar'),
(13, 1, 80875, 0, 1, 31, 0, 3, 43126, 0, 0, 0, 0, '', 'Bestowal of Ironstar'),
(13, 1, 80875, 0, 2, 31, 0, 3, 43130, 0, 0, 0, 0, '', 'Bestowal of Ironstar'),
(13, 1, 80876, 0, 0, 31, 0, 3, 43128, 0, 0, 0, 0, '', 'Bestowal of Moltenfist'),
(13, 1, 80876, 0, 1, 31, 0, 3, 43129, 0, 0, 0, 0, '', 'Bestowal of Moltenfist'),
(13, 1, 80876, 0, 2, 31, 0, 3, 43122, 0, 0, 0, 0, '', 'Bestowal of Moltenfist'),
(13, 1, 80877, 0, 0, 31, 0, 3, 43125, 0, 0, 0, 0, '', 'Bestowal of Corehammer'),
(13, 1, 80877, 0, 1, 31, 0, 3, 43128, 0, 0, 0, 0, '', 'Bestowal of Corehammer'),
(13, 1, 80877, 0, 2, 31, 0, 3, 43129, 0, 0, 0, 0, '', 'Bestowal of Corehammer'),
(13, 1, 80878, 0, 0, 31, 0, 3, 43127, 0, 0, 0, 0, '', 'Bestowal of Angerforge'),
(13, 1, 80878, 0, 1, 31, 0, 3, 43126, 0, 0, 0, 0, '', 'Bestowal of Angerforge'),
(13, 1, 80878, 0, 2, 31, 0, 3, 43130, 0, 0, 0, 0, '', 'Bestowal of Angerforge'),
(13, 1, 85176, 0, 0, 31, 0, 3, 43210, 0, 0, 0, 0, '', 'Execution Sentence - Target Execution Sentence'),
(13, 1, 85176, 0, 1, 31, 0, 3, 43206, 0, 0, 0, 0, '', 'Execution Sentence - Target Execution Sentence Visual');

-- Lord Victor Nefarius lines
DELETE FROM `creature_text` WHERE `CreatureID` IN (48964);
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(48964, 0, 0, 'Ah, Chimaeron, truly a living testament to my scientific prowess. I reworked and twisted his form countless times over the years, and the final result is truly something to behold.', 14, 0, 100, 0, 0, 23362, 49063, 3, 'Lord Victor Nefarius to Player'),
(48964, 1, 0, 'Stop fighting yourself this instant, Chimaeron!', 14, 0, 100, 0, 0, 23364, 49065, 3, 'Lord Victor Nefarius to Chimaeron'),
(48964, 2, 0, 'This fight has gotten a bit stale; allow me to spice things up!', 14, 0, 100, 0, 0, 23365, 49066, 3, 'Lord Victor Nefarius to Chimaeron'),
(48964, 3, 0, 'Hmm... a shame to lose that experiment.', 14, 0, 100, 0, 0, 23361, 49067, 3, 'Lord Victor Nefarius to Player'),
(48964, 4, 0, 'Mortals that fancy themselves HEROES have entered the Broken Hall. Oh, I do hope this "raid" will amuse me more than the last.', 14, 0, 100, 0, 0, 23379, 49053, 3, 'Lord Victor Nefarius to Player'),
(48964, 5, 0, 'Welcome to my personal sanctum, heroes! I hope you find the accommodations to your liking. Herein you will find many of my failed experiments and ultimately my greatest triumph!', 14, 0, 100, 0, 0, 20090, 49415, 3, ''),
(48964, 6, 0, 'Finally someone to deal with that unsightly pest! You have my thanks, "heroes."', 14, 0, 100, 0, 0, 20085, 49410, 3, ''),
(48964, 7, 0, 'That malfunctioning piece of junk was murder on the repair bills.', 14, 0, 100, 0, 0, 20086, 49411, 3, 'Lord Victor Nefarius to Player'),
(48964, 8, 0, 'Impressive. You have managed to destroy one of my most horrific creations, a task I had thought impossible until now.', 14, 0, 100, 0, 0, 20088, 49413, 3, ''),
(48964, 9, 0, 'Now that was really unnecessary.', 14, 0, 100, 0, 0, 20087, 49412, 3, ''),
(48964, 10, 0, 'We never did see eye to eye... Good riddance I say!', 14, 0, 100, 0, 0, 20089, 49414, 3, '');
