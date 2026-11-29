-- Firelands: bind the instance, boss, add and spell scripts

-- Instance script
UPDATE `instance_template` SET `script`='instance_firelands' WHERE `map`=720;

-- Beth'tilac
UPDATE `creature_template` SET `ScriptName`='boss_bethtilac' WHERE `entry`=52498;
UPDATE `creature_template` SET `ScriptName`='npc_bethtilac_spiderweb_filament' WHERE `entry`=53082;
UPDATE `creature_template` SET `ScriptName`='npc_bethtilac_cinderweb_spinner' WHERE `entry`=52524;
UPDATE `creature_template` SET `ScriptName`='npc_bethtilac_cinderweb_drone' WHERE `entry`=52581;
UPDATE `creature_template` SET `ScriptName`='npc_bethtilac_cinderweb_spiderling' WHERE `entry`=52447;
UPDATE `creature_template` SET `ScriptName`='npc_bethtilac_engorged_broodling' WHERE `entry`=53745;

-- Lord Rhyolith
UPDATE `creature_template` SET `ScriptName`='boss_lord_rhyolith' WHERE `entry`=52558;
UPDATE `creature_template` SET `ScriptName`='npc_lord_rhyolith_rhyolith' WHERE `entry`=53772;
UPDATE `creature_template` SET `ScriptName`='npc_lord_rhyolith_left_foot' WHERE `entry`=52577;
UPDATE `creature_template` SET `ScriptName`='npc_lord_rhyolith_right_foot' WHERE `entry`=53087;
UPDATE `creature_template` SET `ScriptName`='npc_lord_rhyolith_volcano' WHERE `entry`=52582;
UPDATE `creature_template` SET `ScriptName`='npc_lord_rhyolith_crater' WHERE `entry`=52866;
UPDATE `creature_template` SET `ScriptName`='npc_lord_rhyolith_spark_of_rhyolith' WHERE `entry`=53211;
UPDATE `creature_template` SET `ScriptName`='npc_lord_rhyolith_fragment_of_rhyolith' WHERE `entry`=52620;
UPDATE `creature_template` SET `ScriptName`='npc_lord_rhyolith_liquid_obsidian' WHERE `entry`=52619;

-- Shannox
UPDATE `creature_template` SET `ScriptName`='boss_shannox' WHERE `entry`=53691;
UPDATE `creature_template` SET `ScriptName`='npc_shannox_riplimb' WHERE `entry`=53694;
UPDATE `creature_template` SET `ScriptName`='npc_shannox_rageface' WHERE `entry`=53695;
UPDATE `creature_template` SET `ScriptName`='npc_shannox_spear_of_shannox' WHERE `entry`=53752;
UPDATE `creature_template` SET `ScriptName`='npc_shannox_immolation_trap' WHERE `entry`=53724;
UPDATE `creature_template` SET `ScriptName`='npc_shannox_crystal_prison_trap' WHERE `entry`=53713;
UPDATE `creature_template` SET `ScriptName`='npc_shannox_crystal_prison' WHERE `entry`=53819;

-- Alysrazor and the Majordomo Staghelm who releases her
UPDATE `creature_template` SET `ScriptName`='boss_alysrazor' WHERE `entry`=52530;
UPDATE `creature_template` SET `ScriptName`='npc_majordomo_staghelm' WHERE `entry`=54015;
UPDATE `creature_template` SET `ScriptName`='npc_alysrazor_molten_feather' WHERE `entry`=53089;
UPDATE `creature_template` SET `ScriptName`='npc_alysrazor_blazing_power' WHERE `entry`=53554;
UPDATE `creature_template` SET `ScriptName`='npc_alysrazor_incindiary_cloud' WHERE `entry`=53541;
UPDATE `creature_template` SET `ScriptName`='npc_alysrazor_fiery_vortex' WHERE `entry`=53693;
UPDATE `creature_template` SET `ScriptName`='npc_alysrazor_fiery_tornado' WHERE `entry`=53698;
UPDATE `creature_template` SET `ScriptName`='npc_alysrazor_blazing_talon_initiate' WHERE `entry`=53896;
UPDATE `creature_template` SET `ScriptName`='npc_alysrazor_brushfire' WHERE `entry`=53372;
UPDATE `creature_template` SET `ScriptName`='npc_alysrazor_blazing_talon_clawshaper' WHERE `entry`=53734;
UPDATE `creature_template` SET `ScriptName`='npc_alysrazor_molten_egg' WHERE `entry`=53681;
UPDATE `creature_template` SET `ScriptName`='npc_alysrazor_voracious_hatchling' WHERE `entry`=53898;
UPDATE `creature_template` SET `ScriptName`='npc_alysrazor_plump_lava_worm' WHERE `entry`=53520;
UPDATE `creature_template` SET `ScriptName`='npc_alysrazor_herald_of_the_burning_end' WHERE `entry`=53375;
UPDATE `creature_template` SET `ScriptName`='npc_alysrazor_molten_meteor' WHERE `entry`=53489;
UPDATE `creature_template` SET `ScriptName`='npc_alysrazor_molten_meteor' WHERE `entry`=53784;

-- Majordomo Staghelm
UPDATE `creature_template` SET `ScriptName`='boss_majordomo_staghelm' WHERE `entry`=52571;

-- Ragnaros
UPDATE `creature_template` SET `ScriptName`='boss_ragnaros_firelands' WHERE `entry`=52409;
UPDATE `creature_template` SET `ScriptName`='npc_ragnaros_sulfuras_smash_trigger' WHERE `entry`=53266;
UPDATE `creature_template` SET `ScriptName`='npc_ragnaros_lava_wave' WHERE `entry`=53363;
UPDATE `creature_template` SET `ScriptName`='npc_ragnaros_magma_trap' WHERE `entry`=53086;
UPDATE `creature_template` SET `ScriptName`='npc_ragnaros_splitting_blow' WHERE `entry`=53393;
UPDATE `creature_template` SET `ScriptName`='npc_ragnaros_sulfuras' WHERE `entry`=53420;
UPDATE `creature_template` SET `ScriptName`='npc_ragnaros_son_of_flame' WHERE `entry`=53140;
UPDATE `creature_template` SET `ScriptName`='npc_ragnaros_engulfing_flames' WHERE `entry`=53485;
UPDATE `creature_template` SET `ScriptName`='npc_ragnaros_molten_seed' WHERE `entry`=53186;
UPDATE `creature_template` SET `ScriptName`='npc_ragnaros_molten_elemental' WHERE `entry`=53189;
UPDATE `creature_template` SET `ScriptName`='npc_ragnaros_lava_scion' WHERE `entry`=53231;
UPDATE `creature_template` SET `ScriptName`='npc_ragnaros_blazing_heat' WHERE `entry`=53473;
UPDATE `creature_template` SET `ScriptName`='npc_ragnaros_living_meteor' WHERE `entry`=53500;
UPDATE `creature_template` SET `ScriptName`='npc_ragnaros_heart_of_ragnaros' WHERE `entry`=54293;

-- Older script names for these spells that have no script in this core
DELETE FROM `spell_script_names` WHERE (`spell_id`,`ScriptName`) IN ((98451,'spell_staghelm_burning_orbs'), (98229,'spell_staghelm_concentration_aura'), (98450,'spell_staghelm_searing_seeds_aura'), (98518,'spell_molten_inferno'));

-- Spell scripts
DELETE FROM `spell_script_names` WHERE (`spell_id`,`ScriptName`) IN (
(99052,'spell_bethtilac_smoldering_devastation'),
(98934,'spell_bethtilac_ember_flare'),
(98471,'spell_bethtilac_burning_acid'),
(97282,'spell_lord_rhyolith_conclusive_stomp'),
(97225,'spell_lord_rhyolith_magma_flow'),
(99875,'spell_lord_rhyolith_fuse'),
(98034,'spell_lord_rhyolith_drink_magma'),
(98276,'spell_lord_rhyolith_lava_strike'),
(101111,'spell_shannox_riplimb_dogged_determination'),
(99837,'spell_shannox_crystal_prison_trap'),
(99838,'spell_shannox_immolation_trap'),
(100640,'spell_alysrazor_harsh_winds'),
(97128,'spell_alysrazor_molten_feather'),
(97734,'spell_alysrazor_molten_feather_script'),
(102111,'spell_alysrazor_cataclysm'),
(100745,'spell_alysrazor_firestorm'),
(98386,'spell_majordomo_staghelm_form_controller'),
(101165,'spell_majordomo_staghelm_leaping_flames_targeting'),
(98476,'spell_majordomo_staghelm_leaping_flames'),
(98450,'spell_majordomo_staghelm_searing_seeds'),
(98229,'spell_majordomo_staghelm_concentration'),
(98451,'spell_majordomo_staghelm_burning_orbs'),
(99125,'spell_ragnaros_blazing_heat'),
(98518,'spell_ragnaros_molten_inferno'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(99052,'spell_bethtilac_smoldering_devastation'),
(98934,'spell_bethtilac_ember_flare'),
(98471,'spell_bethtilac_burning_acid'),
(97282,'spell_lord_rhyolith_conclusive_stomp'),
(97225,'spell_lord_rhyolith_magma_flow'),
(99875,'spell_lord_rhyolith_fuse'),
(98034,'spell_lord_rhyolith_drink_magma'),
(98276,'spell_lord_rhyolith_lava_strike'),
(101111,'spell_shannox_riplimb_dogged_determination'),
(99837,'spell_shannox_crystal_prison_trap'),
(99838,'spell_shannox_immolation_trap'),
(100640,'spell_alysrazor_harsh_winds'),
(97128,'spell_alysrazor_molten_feather'),
(97734,'spell_alysrazor_molten_feather_script'),
(102111,'spell_alysrazor_cataclysm'),
(100745,'spell_alysrazor_firestorm'),
(98386,'spell_majordomo_staghelm_form_controller'),
(101165,'spell_majordomo_staghelm_leaping_flames_targeting'),
(98476,'spell_majordomo_staghelm_leaping_flames'),
(98450,'spell_majordomo_staghelm_searing_seeds'),
(98229,'spell_majordomo_staghelm_concentration'),
(98451,'spell_majordomo_staghelm_burning_orbs'),
(99125,'spell_ragnaros_blazing_heat'),
(98518,'spell_ragnaros_molten_inferno');

-- Ragnaros: Sulfuras Smash lands on its trigger, Splitting Blow on its hammer stalker, Invoke Sons on the Sons of Flame
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry` IN (98710, 98951, 98952, 98953, 99051);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(13, 1, 98710, 0, 0, 31, 0, 3, 53266, 0, 0, 0, 0, '', 'Sulfuras Smash - Sulfuras Smash trigger'),
(13, 1, 98951, 0, 0, 31, 0, 3, 53393, 0, 0, 0, 0, '', 'Splitting Blow - Splitting Blow'),
(13, 1, 98952, 0, 0, 31, 0, 3, 53393, 0, 0, 0, 0, '', 'Splitting Blow - Splitting Blow'),
(13, 1, 98953, 0, 0, 31, 0, 3, 53393, 0, 0, 0, 0, '', 'Splitting Blow - Splitting Blow'),
(13, 1, 99051, 0, 0, 31, 0, 3, 53140, 0, 0, 0, 0, '', 'Invoke Sons - Son of Flame');

-- Achievements: Bucket List (Shannox), Not an Ambi-Turner (Lord Rhyolith)
DELETE FROM `criteria_data` WHERE `type`=11 AND `criteria_id` IN (17576, 17775, 17776, 17777, 17778, 17779, 17450);
INSERT INTO `criteria_data` (`criteria_id`, `type`, `value1`, `value2`, `ScriptName`) VALUES
(17576, 11, 0, 0, 'achievement_bucket_list'),
(17775, 11, 0, 0, 'achievement_bucket_list'),
(17776, 11, 0, 0, 'achievement_bucket_list'),
(17777, 11, 0, 0, 'achievement_bucket_list'),
(17778, 11, 0, 0, 'achievement_bucket_list'),
(17779, 11, 0, 0, 'achievement_bucket_list'),
(17450, 11, 0, 0, 'achievement_not_an_ambi_turner');

-- Texts: Lord Rhyolith and Majordomo Staghelm (4.3.4 data), Ragnaros (7.3.5 broadcast texts)
DELETE FROM `creature_text` WHERE `CreatureID` IN (52558, 52571, 52409);
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(52558, 0, 0, 'Hah? Hruumph? Soft little fleshy-things? Here? Nuisances, nuisances!', 14, 0, 100, 0, 0, 24537, 52229, 0, 'Lord Rhyolith - Engage'),
(52558, 1, 0, 'I\'ll crush you underfoot!', 14, 0, 100, 0, 0, 24557, 52239, 0, 'Lord Rhyolith - Concussive Stomp 1'),
(52558, 1, 1, 'Stomp now.', 14, 0, 100, 0, 0, 24556, 52238, 0, 'Lord Rhyolith - Concussive Stomp 2'),
(52558, 2, 0, '%s begins to drink from the magma pools.', 41, 0, 100, 0, 0, 0, 52585, 0, 'Lord Rhyolith - Announce Drink Magma'),
(52558, 3, 0, 'Buuurrrnn!', 14, 0, 100, 0, 0, 24550, 52241, 0, 'Lord Rhyolith - Heated Volcano 1'),
(52558, 3, 1, 'Succumb to living flame.', 14, 0, 100, 0, 0, 24551, 52242, 0, 'Lord Rhyolith - Heated Volcano 2'),
(52558, 4, 0, '%s\'s armor is weakened by the active volcano.', 41, 0, 100, 0, 0, 0, 51876, 0, 'Lord Rhyolith - Announce Obsidian Armor Weakened'),
(52558, 5, 0, 'Uurrghh now you... you infuriate me!', 14, 0, 100, 0, 0, 24543, 52236, 0, 'Lord Rhyolith - Obsidian Armor Weakened 1'),
(52558, 5, 1, 'Oww now hey.', 14, 0, 100, 0, 0, 24540, 52233, 0, 'Lord Rhyolith - Obsidian Armor Weakened 2'),
(52558, 5, 2, 'Graaahh!', 14, 0, 100, 0, 0, 24541, 52234, 0, 'Lord Rhyolith - Obsidian Armor Weakened 3'),
(52558, 5, 3, 'Augh - smooshy little pests, look what you\'ve done!', 14, 0, 100, 0, 0, 24542, 52235, 0, 'Lord Rhyolith - Obsidian Armor Weakened 4'),
(52558, 9, 0, 'Finished.', 14, 0, 100, 0, 0, 24546, 52230, 0, 'Lord Rhyolith - Slay 1'),
(52558, 9, 1, 'So soft!', 14, 0, 100, 0, 0, 24547, 52231, 0, 'Lord Rhyolith - Slay 2'),
(52558, 9, 2, 'Squeak, little pest.', 14, 0, 100, 0, 0, 24548, 52232, 0, 'Lord Rhyolith - Slay 3'),
(52571, 1, 0, 'The master\'s power takes on many forms...', 14, 0, 100, 0, 0, 24483, 52430, 0, 'Majordomo Staghelm - Scorpion Form'),
(52571, 2, 0, '|TInterface\\Icons\\inv_mount_hordescorpiong.blp:20|t%s transforms into a |c0087CEFA|Hspell:98379|h[Scorpion]|h|r!', 41, 0, 100, 0, 0, 0, 52646, 0, 'Majordomo Staghelm - Announce Scorpion Form'),
(52571, 3, 0, 'Behold the rage of the Firelands!', 14, 0, 100, 0, 0, 24485, 52431, 0, 'Majordomo Staghelm - Cat Form'),
(52571, 4, 0, '|TInterface\\Icons\\ability_druid_tigersroar.blp:20|t%s transforms into a |c0087CEFA|Hspell:98374|h[Cat]|h|r!', 41, 0, 100, 0, 0, 0, 52645, 0, 'Majordomo Staghelm - Announce Cat Form'),
(52571, 5, 0, 'Blaze of Glory!', 14, 0, 100, 0, 0, 24472, 52427, 0, 'Majordomo Staghelm - Searing Seeds'),
(52571, 6, 0, '|c00FF0000Searing Seeds begin to grow!|r', 41, 0, 100, 0, 0, 0, 52491, 0, 'Majordomo Staghelm - Announce Searing Seeds'),
(52571, 7, 0, 'Nothing but ash!', 14, 0, 100, 0, 0, 24478, 52422, 0, 'Majordomo Staghelm - Burning Orbs'),
(52571, 8, 0, '|c00FF0000%s summons Burning Orbs!|r', 41, 0, 100, 0, 0, 0, 52484, 0, 'Majordomo Staghelm - Announce Burning Orbs'),
(52571, 9, 0, 'Burn.', 14, 0, 100, 0, 0, 24477, 52418, 0, 'Majordomo Staghelm - Slay'),
(52571, 9, 1, 'Soon ALL of Azeroth will burn!', 14, 0, 100, 0, 0, 24479, 52419, 0, 'Majordomo Staghelm - Slay'),
(52571, 9, 2, 'So much power!', 14, 0, 100, 0, 0, 24480, 52420, 0, 'Majordomo Staghelm - Slay'),
(52571, 9, 3, 'You stood in the fire!', 14, 0, 100, 0, 0, 24481, 52421, 0, 'Majordomo Staghelm - Slay'),
(52571, 10, 0, 'My studies... had only just begun...', 14, 0, 100, 0, 0, 24471, 52432, 0, 'Majordomo Staghelm to Player'),
(52571, 11, 0, 'Well, well. I admire your tenacity. Baleroc stood guard over this keep for a thousand mortal lifetimes.', 14, 0, 100, 0, 0, 24473, 52415, 3, 'Majordomo Staghelm - Baleroc Outro 1'),
(52571, 12, 0, 'But none may enter the Firelord\'s abode!', 14, 0, 100, 0, 0, 24474, 52416, 3, 'Majordomo Staghelm - Baleroc Outro'),
(52571, 13, 0, 'Beg for mercy now, and I may yet allow you to live. Well, "heroes?" What is your answer?', 14, 0, 100, 0, 0, 24475, 52417, 3, 'Majordomo Staghelm - Baleroc Outro'),
(52409, 0, 0, 'Mortal Insects! You dare trespass into MY domain?  Your arrogance will be purged in living flame.', 14, 0, 100, 0, 0, 24517, 52203, 3, 'Ragnaros - Intro'),
(52409, 1, 0, 'Die, insect!', 14, 0, 100, 0, 0, 24531, 52204, 0, 'Ragnaros - Slay'),
(52409, 1, 1, 'Pathetic.', 14, 0, 100, 0, 0, 24530, 52205, 0, 'Ragnaros - Slay'),
(52409, 1, 2, 'This is MY realm!', 14, 0, 100, 0, 0, 24529, 52206, 0, 'Ragnaros - Slay'),
(52409, 2, 0, 'Come forth, my servants! Defend your master!', 14, 0, 100, 0, 0, 24513, 52207, 3, 'Ragnaros - Intermission 1'),
(52409, 2, 1, 'Minions of fire! Purge the outsiders!', 14, 0, 100, 0, 0, 24514, 52208, 3, 'Ragnaros - Intermission 1'),
(52409, 3, 0, 'Denizens of flame, come to me!', 14, 0, 100, 0, 0, 24515, 52209, 3, 'Ragnaros - Intermission 2'),
(52409, 3, 1, 'Arise, servants of fire, consume their flesh!', 14, 0, 100, 0, 0, 24516, 52210, 3, 'Ragnaros - Intermission 2'),
(52409, 4, 0, 'Too soon! ... You have come too soon...', 14, 0, 100, 0, 0, 24519, 52218, 3, 'Ragnaros - Defeat'),
(52409, 5, 0, 'You will be crushed!', 14, 0, 100, 0, 0, 24520, 52212, 0, 'Ragnaros - Sulfuras Smash'),
(52409, 5, 1, 'Die!', 14, 0, 100, 0, 0, 24521, 52213, 0, 'Ragnaros - Sulfuras Smash'),
(52409, 5, 2, 'Your judgment has come!', 14, 0, 100, 0, 0, 24522, 52214, 0, 'Ragnaros - Sulfuras Smash');
