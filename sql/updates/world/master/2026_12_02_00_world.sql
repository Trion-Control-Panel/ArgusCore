-- Halls of Origination: bind Isiset, Ammunae, Setesh, Rajh, the Vault of Lights wardens and the Sun-Touched elementals

-- Isiset
UPDATE `creature_template` SET `AIName`='', `ScriptName`='boss_isiset' WHERE `entry`=39587;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_isiset_celestial_familiar' WHERE `entry`=39795;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_isiset_mirror_image' WHERE `entry` IN (39720, 39721, 39722);

-- Ammunae
UPDATE `creature_template` SET `AIName`='', `ScriptName`='boss_ammunae' WHERE `entry`=39731;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_ammunae_seedling_pod' WHERE `entry`=40550;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_ammunae_bloodpetal_blossom' WHERE `entry`=40620;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_ammunae_bloodpetal_sprout' WHERE `entry`=40630;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_ammunae_spore' WHERE `entry`=40585;

-- Setesh
UPDATE `creature_template` SET `AIName`='', `ScriptName`='boss_setesh' WHERE `entry`=39732;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_setesh_chaos_blast' WHERE `entry`=41041;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_setesh_chaos_seed' WHERE `entry`=41126;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_setesh_chaos_portal' WHERE `entry`=41055;

-- Rajh
UPDATE `creature_template` SET `AIName`='', `ScriptName`='boss_rajh' WHERE `entry`=39378;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_rajh_solar_winds' WHERE `entry`=39635;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_rajh_orb_of_the_sun' WHERE `entry`=40835;

-- Trash: Sun-Touched elementals, Vault of Lights wardens and their summons
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_hoo_sun_touched_servant' WHERE `entry` IN (39366, 39369, 39370);
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_hoo_flame_warden' WHERE `entry`=39800;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_hoo_earth_warden' WHERE `entry`=39801;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_hoo_water_warden' WHERE `entry`=39802;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_hoo_air_warden' WHERE `entry`=39803;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_hoo_whirling_winds' WHERE `entry`=41245;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_hoo_water_bubble' WHERE `entry`=41257;

-- Spell scripts
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN (
(74381, 'spell_isiset_astral_rain_controller'),
(74382, 'spell_isiset_mana_shield_controller'),
(74383, 'spell_isiset_astral_familiar_controller'),
(74133, 'spell_isiset_veil_of_sky'),
(74372, 'spell_isiset_veil_of_sky'),
(74373, 'spell_isiset_veil_of_sky'),
(74137, 'spell_isiset_supernova'),
(76670, 'spell_isiset_supernova'),
(69941, 'spell_isiset_mirror_image_starry_sky_spawner'),
(74264, 'spell_isiset_mirror_image_spawner'),
(74301, 'spell_isiset_image_explosion'),
(90755, 'spell_isiset_call_of_sky'),
(75725, 'spell_ammunae_consume_life_energy'),
(75774, 'spell_ammunae_summon_bloodpetal_blossom'),
(75790, 'spell_ammunae_rampant_growth'),
(73686, 'spell_ammunae_fixate'),
(76674, 'spell_setesh_chaos_blast'),
(76375, 'spell_rajh_summon_meteor'),
(76338, 'spell_rajh_summon_sun_orb'),
(80352, 'spell_rajh_summon_sun_orb_power_cost'),
(88097, 'spell_hoo_disperse'),
(88100, 'spell_hoo_disperse'),
(77335, 'spell_hoo_bubble_bound'),
(77339, 'spell_hoo_bubble_bound_script'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(74381, 'spell_isiset_astral_rain_controller'),
(74382, 'spell_isiset_mana_shield_controller'),
(74383, 'spell_isiset_astral_familiar_controller'),
(74133, 'spell_isiset_veil_of_sky'),
(74372, 'spell_isiset_veil_of_sky'),
(74373, 'spell_isiset_veil_of_sky'),
(74137, 'spell_isiset_supernova'),
(76670, 'spell_isiset_supernova'),
(69941, 'spell_isiset_mirror_image_starry_sky_spawner'),
(74264, 'spell_isiset_mirror_image_spawner'),
(74301, 'spell_isiset_image_explosion'),
(90755, 'spell_isiset_call_of_sky'),
(75725, 'spell_ammunae_consume_life_energy'),
(75774, 'spell_ammunae_summon_bloodpetal_blossom'),
(75790, 'spell_ammunae_rampant_growth'),
(73686, 'spell_ammunae_fixate'),
(76674, 'spell_setesh_chaos_blast'),
(76375, 'spell_rajh_summon_meteor'),
(76338, 'spell_rajh_summon_sun_orb'),
(80352, 'spell_rajh_summon_sun_orb_power_cost'),
(88097, 'spell_hoo_disperse'),
(88100, 'spell_hoo_disperse'),
(77335, 'spell_hoo_bubble_bound'),
(77339, 'spell_hoo_bubble_bound_script');

-- Implicit targets of entry-restricted spells
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry` IN (75774, 75790, 75657, 87653, 76784, 77607, 76676);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(13, 1, 75774, 0, 0, 31, 0, 3, 40550, 0, 0, 0, 0, '', 'Summon Bloodpetal Blossom - Target Seedling Pod'),
(13, 1, 75774, 0, 1, 31, 0, 3, 51329, 0, 0, 0, 0, '', 'Summon Bloodpetal Blossom - Target Seedling Pod'),
(13, 1, 75790, 0, 0, 31, 0, 3, 40550, 0, 0, 0, 0, '', 'Rampant Growth - Target Seedling Pod'),
(13, 1, 75790, 0, 1, 31, 0, 3, 51329, 0, 0, 0, 0, '', 'Rampant Growth - Target Seedling Pod'),
(13, 3, 75657, 0, 0, 31, 0, 3, 39731, 0, 0, 0, 0, '', 'Energize - Target Ammunae'),
(13, 1, 87653, 0, 0, 31, 0, 3, 47040, 0, 0, 0, 0, '', 'Inferno Leap - Target Inferno Leap'),
(13, 1, 76784, 0, 0, 31, 0, 3, 41055, 0, 0, 0, 0, '', 'Channel Chaos Portal - Target Chaos Portal'),
(13, 1, 77607, 0, 0, 31, 0, 3, 41055, 0, 0, 0, 0, '', 'Chaos Portal (Add Stalker) - Target Chaos Portal'),
(13, 1, 76676, 0, 0, 31, 0, 3, 41041, 0, 0, 0, 0, '', 'Chaos Blast - Target Chaos Blast');

-- Ammunae and Rajh lines
DELETE FROM `creature_text` WHERE `CreatureID` IN (39731, 39378);
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(39731, 0, 0, 'This chamber will flourish with your life energy!', 14, 0, 100, 0, 0, 18571, 44767, 0, 'Ammunae - Aggro'),
(39731, 1, 0, 'Your life, UNLEASHED!', 14, 0, 100, 0, 0, 18572, 44771, 0, 'Ammunae - Rampant Growth'),
(39731, 2, 0, 'The cycle continues...', 14, 0, 100, 0, 0, 18569, 44770, 0, 'Ammunae - Death'),
(39731, 3, 0, 'Wither away!', 14, 0, 100, 0, 0, 18573, 44768, 0, 'Ammunae - Slay'),
(39731, 3, 1, 'Waste of energy.', 14, 0, 100, 0, 0, 18574, 44769, 0, 'Ammunae - Slay'),
(39378, 0, 0, 'Defilers! Wretches! Fiends! Begone from here!', 14, 0, 100, 0, 0, 18911, 44757, 0, 'Rajh - Aggro'),
(39378, 1, 0, 'Can you feel it? The blessed warmth of the sun?', 14, 0, 100, 0, 0, 18912, 44761, 0, 'Rajh - Blessing of the Sun'),
(39378, 2, 0, 'I send you to your deity.', 14, 0, 100, 0, 0, 18914, 44758, 0, 'Rajh - Slay'),
(39378, 2, 1, 'I will take this life as an offering!', 14, 0, 100, 0, 0, 18913, 44759, 0, 'Rajh - Slay'),
(39378, 3, 0, 'Blazing rays of light, take me!', 14, 0, 100, 0, 0, 18910, 44760, 0, 'Rajh - Death');
