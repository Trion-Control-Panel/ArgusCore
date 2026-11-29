-- Heart of Fear (map 1009): instance, boss and trash scripts (src/server/scripts/Pandaria/HeartOfFear)
INSERT INTO `instance_template` (`map`, `parent`, `script`) VALUES (1009, 870, 'instance_heart_of_fear') ON DUPLICATE KEY UPDATE `script`=VALUES(`script`);

-- ---- boss_zorlok ----
-- Imperial Vizier Zor'lok, his Echoes and the Sonic Ring / Sonic Pulse movers
UPDATE `creature_template` SET `ScriptName`='boss_zorlok' WHERE `entry`=62980;
UPDATE `creature_template` SET `ScriptName`='npc_zorlok_echo' WHERE `entry` IN (65173, 65174);
UPDATE `creature_template` SET `ScriptName`='npc_zorlok_sonic_wave' WHERE `entry` IN (62689, 63837);

-- Zor'lok spell scripts
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN (
(122761, 'spell_zorlok_exhale'),
(122760, 'spell_zorlok_exhale_damage'),
(122740, 'spell_zorlok_convert'),
(122718, 'spell_zorlok_force_and_verve'),
(122336, 'spell_zorlok_sonic_ring'),
(124673, 'spell_zorlok_sonic_pulse'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(122761, 'spell_zorlok_exhale'),
(122760, 'spell_zorlok_exhale_damage'),
(122740, 'spell_zorlok_convert'),
(122718, 'spell_zorlok_force_and_verve'),
(122336, 'spell_zorlok_sonic_ring'),
(124673, 'spell_zorlok_sonic_pulse');

-- Noise Cancelling zones (122731, create properties per difficulty); no effect when the rows do not exist
UPDATE `areatrigger_create_properties` SET `ScriptName`='at_zorlok_noise_cancelling' WHERE `Id` IN (351, 428, 429, 430, 431) AND `IsCustom`=0;

-- Sonic Ring / Sonic Pulse damage (TARGET_UNIT_SRC_AREA_ENTRY) only hits players
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry` IN (122336, 124673);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `Comment`) VALUES
(13, 3, 122336, 0, 0, 32, 0, 16, 0, 0, 0, 'Sonic Ring - target players'),
(13, 1, 124673, 0, 0, 32, 0, 16, 0, 0, 0, 'Sonic Pulse - target players');

-- ---- boss_tayak ----
-- Blade Lord Ta'yak: creature scripts
UPDATE `creature_template` SET `ScriptName`='boss_tayak' WHERE `entry`=62543;
UPDATE `creature_template` SET `ScriptName`='npc_tayak_tempest_slash_tornado' WHERE `entry`=62908;
UPDATE `creature_template` SET `ScriptName`='npc_tayak_storm_unleashed_tornado' WHERE `entry`=63278;
UPDATE `creature_template` SET `ScriptName`='npc_tayak_gale_winds_stalker' WHERE `entry`=63292;

-- Storm Unleashed tornado carries players (Vehicle 2326, as in the 7.3.5 reference dump)
UPDATE `creature_template` SET `VehicleId`=2326 WHERE `entry`=63278;

-- Blade Lord Ta'yak: spell scripts
DELETE FROM `spell_script_names` WHERE (`spell_id`,`ScriptName`) IN (
(123175,'spell_tayak_wind_step'),
(122994,'spell_tayak_unseen_strike_dmg'),
(124258,'spell_tayak_storm_unleashed_ride_me'),
(124783,'spell_tayak_storm_unleashed_dmg'),
(123633,'spell_tayak_gale_winds'),
(125310,'spell_tayak_blade_tempest'));
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(123175,'spell_tayak_wind_step'),
(122994,'spell_tayak_unseen_strike_dmg'),
(124258,'spell_tayak_storm_unleashed_ride_me'),
(124783,'spell_tayak_storm_unleashed_dmg'),
(123633,'spell_tayak_gale_winds'),
(125310,'spell_tayak_blade_tempest');

-- Blade Lord Ta'yak: texts (no BroadcastTextId: the 7.3.5 BroadcastText data available here does not contain them)
DELETE FROM `creature_text` WHERE `CreatureID`=62543;
INSERT INTO `creature_text` (`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Language`,`Probability`,`Emote`,`Duration`,`Sound`,`BroadcastTextId`,`TextRange`,`comment`) VALUES
(62543,0,0,'On your guard, invaders. I, Ta''yak, Lord of Blades, will be your opponent.',14,0,100,0,0,29252,62941,0,'Blade Lord Ta''yak - Aggro'),
(62543,1,0,'I''d always hoped to cut someone like that someday, to hear that sound. But to have it happen to my own prothorax is ridiculous.',14,0,100,0,0,29253,62944,0,'Blade Lord Ta''yak - Death'),
(62543,2,0,'Mere initiates.',14,0,100,0,0,29254,64302,0,'Blade Lord Ta''yak - Trash killed'),
(62543,2,1,'They should have studied harder.',14,0,100,0,0,29255,64303,0,'Blade Lord Ta''yak - Trash killed'),
(62543,2,2,'One technique alone is not enough.',14,0,100,0,0,29256,64304,0,'Blade Lord Ta''yak - Trash killed'),
(62543,2,3,'They failed their test. Will you?',14,0,100,0,0,29257,64305,0,'Blade Lord Ta''yak - Trash killed'),
(62543,3,0,'They approach? Good. Now, if only my students were here to see and learn from the coming display of martial prowess...',14,0,100,0,0,29258,64306,0,'Blade Lord Ta''yak - Intro'),
(62543,4,0,'A perfect cut.',14,0,100,0,0,29259,62942,0,'Blade Lord Ta''yak - Slay'),
(62543,4,1,'This is the technique of a Blade Lord.',14,0,100,0,0,29260,62943,0,'Blade Lord Ta''yak - Slay'),
(62543,5,0,'Can you follow my blade?',14,0,100,0,0,29261,66887,0,'Blade Lord Ta''yak - Storm Unleashed'),
(62543,6,0,'Blade Lord Ta''yak marks $N for [Unseen Strike]!',41,0,100,0,0,0,63522,0,'Blade Lord Ta''yak - Unseen Strike emote'),
(62543,7,0,'Now go, impart my techniques to the initiates.',14,0,100,0,0,0,64272,0,'Blade Lord Ta''yak - Players enter the Training Quarters');

-- ---- boss_garalon ----
-- Garalon: script bindings (Garalon himself is not spawned in either reference dump)
UPDATE `creature_template` SET `ScriptName`='boss_garalon' WHERE `entry`=62164;
UPDATE `creature_template` SET `ScriptName`='npc_garalon_leg' WHERE `entry`=63053;
UPDATE `creature_template` SET `ScriptName`='npc_pheromone_trail' WHERE `entry`=63021;

-- Garalon is vehicle 584 (Vehicle.db2), his four legs are its accessories
UPDATE `creature_template` SET `VehicleId`=584 WHERE `entry`=62164;
DELETE FROM `vehicle_template_accessory` WHERE `entry`=62164;
INSERT INTO `vehicle_template_accessory` (`entry`, `accessory_entry`, `seat_id`, `minion`, `description`, `summontype`, `summontimer`) VALUES
(62164, 63053, 0, 1, 'Garalon - Garalon''s Leg', 8, 0),
(62164, 63053, 1, 1, 'Garalon - Garalon''s Leg', 8, 0),
(62164, 63053, 2, 1, 'Garalon - Garalon''s Leg', 8, 0),
(62164, 63053, 3, 1, 'Garalon - Garalon''s Leg', 8, 0);

-- Ride spell the accessories board with (accessories are not loaded without a spellclick row)
DELETE FROM `npc_spellclick_spells` WHERE `npc_entry`=62164 AND `spell_id`=123432;
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`, `user_type`) VALUES
(62164, 123432, 1, 0);

-- Garalon spell scripts
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN (
(122735, 'spell_garalon_furious_swipe'),
(123808, 'spell_garalon_pheromones_forcecast'),
(123495, 'spell_garalon_mend_leg'),
(117709, 'spell_garalon_crush_trigger'),
(123109, 'spell_garalon_pheromones_taunt'),
(128573, 'spell_garalon_pheromones_summon'),
(123120, 'spell_garalon_pheromones_trail_dmg'),
(123100, 'spell_garalon_pheromones_switch'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(122735, 'spell_garalon_furious_swipe'),
(123808, 'spell_garalon_pheromones_forcecast'),
(123495, 'spell_garalon_mend_leg'),
(117709, 'spell_garalon_crush_trigger'),
(123109, 'spell_garalon_pheromones_taunt'),
(128573, 'spell_garalon_pheromones_summon'),
(123120, 'spell_garalon_pheromones_trail_dmg'),
(123100, 'spell_garalon_pheromones_switch');

-- Scripts dropped from the reference: their old bindings would log "script not found"
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN (
(122786, 'spell_garalon_broken_leg'),
(123818, 'spell_garalon_damaged'),
(123081, 'spell_garalon_pungency'));

-- ---- boss_meljarak ----
-- Wind Lord Mel'jarak (boss_meljarak.cpp)

-- Creature scripts
UPDATE `creature_template` SET `ScriptName`='boss_wind_lord_meljarak' WHERE `entry`=62397;
UPDATE `creature_template` SET `ScriptName`='npc_korthik_elite_blademaster' WHERE `entry`=62402;
UPDATE `creature_template` SET `ScriptName`='npc_srathik_amber_trapper' WHERE `entry`=62405;
UPDATE `creature_template` SET `ScriptName`='npc_zarthik_battle_mender' WHERE `entry`=62408;
UPDATE `creature_template` SET `ScriptName`='npc_wind_bomb_meljarak' WHERE `entry`=67053;
UPDATE `creature_template` SET `ScriptName`='npc_meljarak_corrosive_resin_pool' WHERE `entry`=67046;
UPDATE `creature_template` SET `ScriptName`='npc_amber_prison_meljarak' WHERE `entry`=62531;
UPDATE `creature_template` SET `ScriptName`='npc_meljarak_whirling_blade' WHERE `entry`=63930;

-- Kri'thik Weapon Rack
UPDATE `gameobject_template` SET `ScriptName`='go_krithik_weapon_rack' WHERE `entry`=211675;

-- Spell scripts (the reference names spell_whirling_blade_sword, spell_whirling_blade_damages and spell_mending are replaced)
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN (
(121897, 'spell_whirling_blade_sword'),
(121898, 'spell_whirling_blade_damages'),
(122147, 'spell_mending'),
(121896, 'spell_meljarak_whirling_blade'),
(121897, 'spell_meljarak_whirling_blade_sword'),
(121898, 'spell_meljarak_whirling_blade_damage'),
(122064, 'spell_meljarak_corrosive_resin'),
(121876, 'spell_meljarak_amber_prison'),
(121885, 'spell_meljarak_amber_prison_aura'),
(122147, 'spell_meljarak_mending'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(121896, 'spell_meljarak_whirling_blade'),
(121897, 'spell_meljarak_whirling_blade_sword'),
(121898, 'spell_meljarak_whirling_blade_damage'),
(122064, 'spell_meljarak_corrosive_resin'),
(121876, 'spell_meljarak_amber_prison'),
(121885, 'spell_meljarak_amber_prison_aura'),
(122147, 'spell_meljarak_mending');

-- Implicit targets of the area-entry effects
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry` IN (122399, 121874, 131830, 131842, 122125);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `Comment`) VALUES
(13, 127, 122399, 0, 0, 31, 0, 3, 62402, 0, 0, 'Cowards! - Kor''thik Elite Blademaster'),
(13, 127, 122399, 0, 1, 31, 0, 3, 62405, 0, 0, 'Cowards! - Sra''thik Amber-Trapper'),
(13, 127, 122399, 0, 2, 31, 0, 3, 62408, 0, 0, 'Cowards! - Zar''thik Battle-Mender'),
(13, 1, 121874, 0, 0, 31, 0, 4, 0, 0, 0, 'Amber Prison - only players'),
(13, 1, 131830, 0, 0, 31, 0, 4, 0, 0, 0, 'Wind Bomb (landing) - only players'),
(13, 1, 131842, 0, 0, 31, 0, 4, 0, 0, 0, 'Wind Bomb (explosion) - only players'),
(13, 1, 122125, 0, 0, 31, 0, 4, 0, 0, 0, 'Corrosive Resin Pool - only players');

-- Texts: none of these lines is in the 7.3.5 BroadcastText data available here, so BroadcastTextId stays 0
DELETE FROM `creature_text` WHERE `CreatureID`=62397;
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(62397, 0, 0, 'Your defiance of the Empress ends here!', 14, 0, 100, 0, 0, 30335, 62853, 0, 'Wind Lord Mel''jarak - Intro'),
(62397, 1, 0, 'All of Pandaria will fall beneath the wings of the Empress!', 14, 0, 100, 0, 0, 30336, 62854, 0, 'Wind Lord Mel''jarak - Aggro'),
(62397, 2, 0, 'The Empress commands it!', 14, 0, 100, 0, 0, 30338, 62856, 0, 'Wind Lord Mel''jarak - Slay'),
(62397, 2, 1, 'Pitiful.', 14, 0, 100, 0, 0, 30339, 62857, 0, 'Wind Lord Mel''jarak - Slay'),
(62397, 3, 0, 'Empress... I have... failed you...', 14, 0, 100, 0, 0, 30337, 62855, 0, 'Wind Lord Mel''jarak - Death'),
(62397, 4, 0, 'My blade never misses its mark!', 14, 0, 100, 0, 0, 30340, 62858, 0, 'Wind Lord Mel''jarak - Whirling Blade'),
(62397, 5, 0, 'The skies belong to the Empress!', 14, 0, 100, 0, 0, 30341, 62859, 0, 'Wind Lord Mel''jarak - Rain of Blades'),
(62397, 6, 0, 'You fight like cowards!', 14, 0, 100, 0, 0, 30333, 62866, 0, 'Wind Lord Mel''jarak - Cowards!'),
(62397, 7, 0, 'To die for the Empress is an honor!', 14, 0, 100, 0, 0, 30345, 62863, 0, 'Wind Lord Mel''jarak - Add group died'),
(62397, 7, 1, 'The wings of the Empress cannot fail!', 14, 0, 100, 0, 0, 30346, 62864, 0, 'Wind Lord Mel''jarak - Add group died'),
(62397, 7, 2, 'You will pay for your transgressions!', 14, 0, 100, 0, 0, 30347, 62865, 0, 'Wind Lord Mel''jarak - Add group died');

-- ---- boss_unsok ----
-- Heart of Fear: Amber-Shaper Un'sok and his adds
UPDATE `creature_template` SET `ScriptName`='boss_unsok' WHERE `entry`=62511;
UPDATE `creature_template` SET `ScriptName`='npc_unsok_amber_scalpel' WHERE `entry`=62510;
UPDATE `creature_template` SET `ScriptName`='npc_unsok_living_amber' WHERE `entry`=62691;
UPDATE `creature_template` SET `ScriptName`='npc_unsok_mutated_construct' WHERE `entry`=62701;
UPDATE `creature_template` SET `ScriptName`='npc_unsok_amber_monstrosity' WHERE `entry`=62711;
UPDATE `creature_template` SET `ScriptName`='npc_unsok_amber_pool_stalker' WHERE `entry`=62762;
UPDATE `creature_template` SET `ScriptName`='npc_unsok_amber_globule' WHERE `entry`=64283;

-- Un'sok spell scripts (also drop the reference core's bindings, whose scripts do not exist here)
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN (
(121995, 'spell_amber_scalpel'),
(122395, 'spell_struggle_for_control'),
(122413, 'spell_fling'),
(122415, 'spell_grab'),
(122420, 'spell_fling_thrown'),
(123014, 'spell_volatile_amber'),
(123060, 'spell_break_free'),
(123156, 'spell_consume_amber'),
(121995, 'spell_unsok_amber_scalpel'),
(122413, 'spell_unsok_fling'),
(122415, 'spell_unsok_grab'),
(122547, 'spell_unsok_draw_power'),
(123014, 'spell_unsok_volatile_amber'),
(123060, 'spell_unsok_break_free'),
(123156, 'spell_unsok_consume_amber'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(121995, 'spell_unsok_amber_scalpel'),
(122413, 'spell_unsok_fling'),
(122415, 'spell_unsok_grab'),
(122547, 'spell_unsok_draw_power'),
(123014, 'spell_unsok_volatile_amber'),
(123060, 'spell_unsok_break_free'),
(123156, 'spell_unsok_consume_amber');

-- ---- boss_shekzeer ----
-- Heart of Fear: Grand Empress Shek'zeer encounter (boss_shekzeer.cpp)
UPDATE `creature_template` SET `ScriptName`='boss_shekzeer' WHERE `entry`=62837;
UPDATE `creature_template` SET `ScriptName`='npc_shekzeer_setthik_windblade' WHERE `entry`=63589;
UPDATE `creature_template` SET `ScriptName`='npc_shekzeer_korthik_reaver' WHERE `entry`=63591;
UPDATE `creature_template` SET `ScriptName`='npc_shekzeer_sticky_resin' WHERE `entry`=63730;
UPDATE `creature_template` SET `ScriptName`='npc_shekzeer_amber_trap' WHERE `entry`=64351;
UPDATE `creature_template` SET `ScriptName`='npc_shekzeer_dissonance_field' WHERE `entry`=62847;
UPDATE `creature_template` SET `ScriptName`='npc_shekzeer_sha_of_fear' WHERE `entry`=63942;
UPDATE `creature_template` SET `ScriptName`='npc_shekzeer_heart_of_fear' WHERE `entry`=63445;

-- Shek'zeer spell scripts (old reference names removed as well)
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN (
(123707, 'spell_eyes_of_the_empress'),
(123713, 'spell_servant_of_the_empress'),
(123792, 'spell_cry_of_terror'),
(124843, 'spell_amassing_darkness'),
(124845, 'spell_calamity'),
(124862, 'spell_visions_of_demise'),
(123707, 'spell_shekzeer_eyes_of_the_empress'),
(123713, 'spell_shekzeer_servant_of_the_empress'),
(123792, 'spell_shekzeer_cry_of_terror'),
(124843, 'spell_shekzeer_amassing_darkness'),
(124845, 'spell_shekzeer_calamity'),
(124862, 'spell_shekzeer_visions_of_demise'),
(125390, 'spell_shekzeer_fixate'),
(123735, 'spell_shekzeer_dread_screech'),
(126125, 'spell_shekzeer_corrupt_dissonance_field'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(123707, 'spell_shekzeer_eyes_of_the_empress'),
(123713, 'spell_shekzeer_servant_of_the_empress'),
(123792, 'spell_shekzeer_cry_of_terror'),
(124843, 'spell_shekzeer_amassing_darkness'),
(124845, 'spell_shekzeer_calamity'),
(124862, 'spell_shekzeer_visions_of_demise'),
(125390, 'spell_shekzeer_fixate'),
(123735, 'spell_shekzeer_dread_screech'),
(126125, 'spell_shekzeer_corrupt_dissonance_field');

-- Servant of the Empress (effect 0) and Ultimate Corruption use TARGET_UNIT_NEARBY_ENTRY: target Shek'zeer
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceGroup`=1 AND `SourceEntry` IN (123713, 125451);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`,
`ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(13, 1, 123713, 0, 0, 31, 0, 3, 62837, 0, 0, 0, 0, '', 'Servant of the Empress - Target Grand Empress Shek''zeer'),
(13, 1, 125451, 0, 0, 31, 0, 3, 62837, 0, 0, 0, 0, '', 'Ultimate Corruption - Target Grand Empress Shek''zeer');

-- ---- heart_of_fear ----
-- Heart of Fear trash (heart_of_fear.cpp)

-- Oratorium / Training Quarters trash
UPDATE `creature_template` SET `ScriptName`='mob_kor_thik_slicer' WHERE `entry`=63048;
UPDATE `creature_template` SET `ScriptName`='mob_kor_thik_extremist' WHERE `entry`=63036;
UPDATE `creature_template` SET `ScriptName`='mob_sra_thik_shield_master' WHERE `entry`=63032;
UPDATE `creature_template` SET `ScriptName`='mob_set_thik_swiftblade' WHERE `entry`=63049;
UPDATE `creature_template` SET `ScriptName`='mob_zar_thik_supplicant' WHERE `entry` IN (63853, 66181, 67177);
UPDATE `creature_template` SET `ScriptName`='mob_enslaved_bonesmasher' WHERE `entry`=63030;
UPDATE `creature_template` SET `ScriptName`='mob_set_thik_fanatic' WHERE `entry`=63031;
UPDATE `creature_template` SET `ScriptName`='mob_zar_thik_zealot' WHERE `entry`=63035;

-- Ta'yak's Training Quarters (their deaths make Ta'yak talk)
UPDATE `creature_template` SET `ScriptName`='mob_set_thik_tempest' WHERE `entry`=64358;
UPDATE `creature_template` SET `ScriptName`='mob_set_thik_gale_slicer' WHERE `entry`=64353;
UPDATE `creature_template` SET `ScriptName`='mob_instructor_kli_thak' WHERE `entry`=64338;
UPDATE `creature_template` SET `ScriptName`='mob_instructor_tak_thok' WHERE `entry`=64339;
UPDATE `creature_template` SET `ScriptName`='mob_instructor_maltik' WHERE `entry`=64340;
UPDATE `creature_template` SET `ScriptName`='mob_instructor_zarik' WHERE `entry`=64341;
UPDATE `creature_template` SET `ScriptName`='mob_kor_thik_swarmer' WHERE `entry`=64357;
UPDATE `creature_template` SET `ScriptName`='mob_kor_thik_silentwing' WHERE `entry`=64355;

-- Garalon's terrace (the last of them makes Garalon visible) and the Zephyr summon
UPDATE `creature_template` SET `ScriptName`='mob_set_thik_zephyrian' WHERE `entry`=63593;
UPDATE `creature_template` SET `ScriptName`='mob_set_thik_gustwing' WHERE `entry`=63592;
UPDATE `creature_template` SET `ScriptName`='mob_hof_zephyr' WHERE `entry`=63599;

-- Atrium: swarmguards protecting ambercallers, fleshrender patrol
UPDATE `creature_template` SET `ScriptName`='mob_korthik_swarmguard' WHERE `entry`=64916;
UPDATE `creature_template` SET `ScriptName`='mob_srathik_ambercaller' WHERE `entry`=64917;
UPDATE `creature_template` SET `ScriptName`='mob_korthik_fleshrender' WHERE `entry`=64902;

-- Amber Research Sanctum
UPDATE `creature_template` SET `ScriptName`='mob_coagulated_amber' WHERE `entry` IN (63594, 63597);
UPDATE `creature_template` SET `ScriptName`='mob_amber_searsting' WHERE `entry`=63569;
UPDATE `creature_template` SET `ScriptName`='mob_amberridden_mushan' WHERE `entry`=63568;
UPDATE `creature_template` SET `ScriptName`='mob_srathik_pooltender' WHERE `entry`=63570;

-- Shek'zeer's antechamber (the last of them starts Shek'zeer)
UPDATE `creature_template` SET `ScriptName`='mob_zarthik_augurer' WHERE `entry`=64454;
UPDATE `creature_template` SET `ScriptName`='mob_setthik_windblade' WHERE `entry`=64453;
UPDATE `creature_template` SET `ScriptName`='mob_korthik_warsinger' WHERE `entry`=64458;

-- Vital Strikes (Kor'thik Slicer)
DELETE FROM `spell_script_names` WHERE `spell_id`=123421 AND `ScriptName`='spell_hof_vital_strikes';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(123421, 'spell_hof_vital_strikes');

