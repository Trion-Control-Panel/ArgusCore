-- Throne of the Four Winds: bind the Conclave of Wind, Al'Akir and the platform travel scripts

-- Instance script
UPDATE `instance_template` SET `script`='instance_throne_of_the_four_winds' WHERE `map`=754;

-- Conclave of Wind: Anshal, Nezir, Rohash and Anshal's Ravenous Creepers
UPDATE `creature_template` SET `ScriptName`='boss_anshal' WHERE `entry`=45870;
UPDATE `creature_template` SET `ScriptName`='boss_nezir' WHERE `entry`=45871;
UPDATE `creature_template` SET `ScriptName`='boss_rohash' WHERE `entry`=45872;
UPDATE `creature_template` SET `ScriptName`='npc_conclave_of_wind_ravenous_creeper' WHERE `entry`=45812;
UPDATE `creature_template` SET `ScriptName`='npc_conclave_of_wind_ravenous_creeper_trigger' WHERE `entry`=45813;

-- Al'Akir, his Ice Storm and Stormlings
UPDATE `creature_template` SET `ScriptName`='boss_alakir' WHERE `entry`=46753;
UPDATE `creature_template` SET `ScriptName`='npc_alakir_ice_storm' WHERE `entry`=46734;
UPDATE `creature_template` SET `ScriptName`='npc_alakir_stormling' WHERE `entry`=47175;

-- Platform travel: Fall Catcher and the Slipstreams to Al'Akir
UPDATE `creature_template` SET `ScriptName`='npc_totfw_fall_catcher' WHERE `entry`=45710;
UPDATE `creature_template` SET `ScriptName`='npc_totfw_slipstream' WHERE `entry`=47066;

-- Old bindings to scripts that do not exist in this core (npc_cyclone is Karazhan's Wizard of Oz cyclone); cleared only if unchanged
UPDATE `creature_template` SET `ScriptName`='' WHERE `entry`=46207 AND `ScriptName`='npc_tornado_rohash';
UPDATE `creature_template` SET `ScriptName`='' WHERE `entry`=46419 AND `ScriptName`='npc_cyclone';
UPDATE `creature_template` SET `ScriptName`='' WHERE `entry`=46973 AND `ScriptName`='npc_ice_storm';
UPDATE `creature_template` SET `ScriptName`='' WHERE `entry` IN (47034, 48852) AND `ScriptName`='npc_squall_line';
UPDATE `creature_template` SET `ScriptName`='' WHERE `entry` IN (48854, 48855) AND `ScriptName`='npc_wind_funnel';
UPDATE `creature_template` SET `ScriptName`='' WHERE `entry`=47177 AND `ScriptName`='npc_stormling_pre_effect';
UPDATE `creature_template` SET `ScriptName`='' WHERE `entry`=47806 AND `ScriptName`='npc_relentless_storm_initial_vehicle';
UPDATE `creature_template` SET `ScriptName`='' WHERE `entry`=47807 AND `ScriptName`='npc_relentless_storm';
UPDATE `creature_template` SET `ScriptName`='' WHERE `entry` IN (48190, 48196) AND `ScriptName`='npc_lightning_coulds';

-- Squall Line vehicles and the Relentless Storm carry players: give them their vehicle kits (Vehicle.db2 1358, 1360, 1290)
UPDATE `creature_template` SET `VehicleId`=1358 WHERE `entry`=47034 AND `VehicleId`=0;
UPDATE `creature_template` SET `VehicleId`=1360 WHERE `entry`=48852 AND `VehicleId`=0;
UPDATE `creature_template` SET `VehicleId`=1290 WHERE `entry`=47807 AND `VehicleId`=0;

-- Each Squall Line vehicle carries eight funnels; Al'Akir's gap selection works on their seats
DELETE FROM `vehicle_template_accessory` WHERE `entry` IN (47034, 48852);
INSERT INTO `vehicle_template_accessory` (`entry`, `accessory_entry`, `seat_id`, `minion`, `description`, `summontype`, `summontimer`) VALUES
(47034, 48854, 0, 1, 'Squall Line Vehicle - SW - Squall Line SW', 5, 0),
(47034, 48854, 1, 1, 'Squall Line Vehicle - SW - Squall Line SW', 5, 0),
(47034, 48854, 2, 1, 'Squall Line Vehicle - SW - Squall Line SW', 5, 0),
(47034, 48854, 3, 1, 'Squall Line Vehicle - SW - Squall Line SW', 5, 0),
(47034, 48854, 4, 1, 'Squall Line Vehicle - SW - Squall Line SW', 5, 0),
(47034, 48854, 5, 1, 'Squall Line Vehicle - SW - Squall Line SW', 5, 0),
(47034, 48854, 6, 1, 'Squall Line Vehicle - SW - Squall Line SW', 5, 0),
(47034, 48854, 7, 1, 'Squall Line Vehicle - SW - Squall Line SW', 5, 0),
(48852, 48855, 0, 1, 'Squall Line Vehicle - SE - Squall Line SE', 5, 0),
(48852, 48855, 1, 1, 'Squall Line Vehicle - SE - Squall Line SE', 5, 0),
(48852, 48855, 2, 1, 'Squall Line Vehicle - SE - Squall Line SE', 5, 0),
(48852, 48855, 3, 1, 'Squall Line Vehicle - SE - Squall Line SE', 5, 0),
(48852, 48855, 4, 1, 'Squall Line Vehicle - SE - Squall Line SE', 5, 0),
(48852, 48855, 5, 1, 'Squall Line Vehicle - SE - Squall Line SE', 5, 0),
(48852, 48855, 6, 1, 'Squall Line Vehicle - SE - Squall Line SE', 5, 0),
(48852, 48855, 7, 1, 'Squall Line Vehicle - SE - Squall Line SE', 5, 0);

-- Clicking a Slipstream rides it (87742) instead of the old dummy aura (87713)
DELETE FROM `npc_spellclick_spells` WHERE `npc_entry`=47066 AND `spell_id` IN (87713, 87742);
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`, `user_type`) VALUES
(47066, 87742, 1, 0);

-- Jet streams between the platforms and the catch-fall trigger below them
DELETE FROM `areatrigger_scripts` WHERE `entry` IN (6274, 6275, 6276, 6277, 6278, 6279, 6280, 6281, 6290);
INSERT INTO `areatrigger_scripts` (`entry`, `ScriptName`) VALUES
(6274, 'at_totfw_jet_stream'),
(6275, 'at_totfw_jet_stream'),
(6276, 'at_totfw_jet_stream'),
(6277, 'at_totfw_jet_stream'),
(6278, 'at_totfw_jet_stream'),
(6279, 'at_totfw_jet_stream'),
(6280, 'at_totfw_jet_stream'),
(6290, 'at_totfw_jet_stream'),
(6281, 'at_totfw_catch_fall');

-- Spell scripts (the first block removes bindings to scripts that do not exist in this core)
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN (
(85483, 'spell_wind_blast'),
(86367, 'spell_nezir_sleet_storm'),
(88238, 'spell_lightning_strike_effect'),
(88214, 'spell_lightning_strike'),
(88427, 'spell_electrocute'),
(89588, 'spell_lightning_clouds_damage'),
(89104, 'at_reletness_storm'),
(85422, 'spell_nurture_aura'),
(85429, 'spell_nurture_aura'),
(93261, 'spell_wind_burst'),
(93262, 'spell_wind_burst'),
(93263, 'spell_wind_burst'));
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN (
(96508, 'spell_conclave_of_wind_winds_pre_effect_warning'),
(89843, 'spell_conclave_of_wind_teleport_to_center'),
(89844, 'spell_conclave_of_wind_teleport_to_center'),
(86193, 'spell_conclave_of_wind_wind_blast'),
(85480, 'spell_conclave_of_wind_wind_blast_triggered'),
(85483, 'spell_conclave_of_wind_wind_blast_effect'),
(86498, 'spell_conclave_of_wind_hurricane'),
(86481, 'spell_conclave_of_wind_hurricane_ride_vehicle'),
(86290, 'spell_conclave_of_wind_toxic_spores'),
(86367, 'spell_conclave_of_wind_sleet_storm'),
(91326, 'spell_alakir_lightning_strike_script'),
(88238, 'spell_alakir_lightning_strike_periodic'),
(88214, 'spell_alakir_lightning_strike_damage'),
(88427, 'spell_alakir_electrocute'),
(87652, 'spell_alakir_squall_line_pre_aura'),
(87855, 'spell_alakir_squall_line_script'),
(89528, 'spell_alakir_relentless_storm_initial_vehicle_ride_trigger'),
(89527, 'spell_alakir_relentless_storm_initial_vehicle_ride'),
(88858, 'spell_alakir_wind_burst'),
(89567, 'spell_alakir_lightning_clouds_periodic'),
(89588, 'spell_alakir_lightning_clouds_damage'),
(89628, 'spell_alakir_lightning_clouds_targeting'),
(89583, 'spell_alakir_lightning_clouds_dummy'),
(89667, 'spell_alakir_lightning_rod_damage'),
(89104, 'spell_alakir_relentless_storm'),
(88903, 'spell_alakir_storm_distance_check'),
(89642, 'spell_alakir_lightning_script'),
(84576, 'spell_totfw_jet_stream'),
(85269, 'spell_totfw_catch_fall_summon'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(96508, 'spell_conclave_of_wind_winds_pre_effect_warning'),
(89843, 'spell_conclave_of_wind_teleport_to_center'),
(89844, 'spell_conclave_of_wind_teleport_to_center'),
(86193, 'spell_conclave_of_wind_wind_blast'),
(85480, 'spell_conclave_of_wind_wind_blast_triggered'),
(85483, 'spell_conclave_of_wind_wind_blast_effect'),
(86498, 'spell_conclave_of_wind_hurricane'),
(86481, 'spell_conclave_of_wind_hurricane_ride_vehicle'),
(86290, 'spell_conclave_of_wind_toxic_spores'),
(86367, 'spell_conclave_of_wind_sleet_storm'),
(91326, 'spell_alakir_lightning_strike_script'),
(88238, 'spell_alakir_lightning_strike_periodic'),
(88214, 'spell_alakir_lightning_strike_damage'),
(88427, 'spell_alakir_electrocute'),
(87652, 'spell_alakir_squall_line_pre_aura'),
(87855, 'spell_alakir_squall_line_script'),
(89528, 'spell_alakir_relentless_storm_initial_vehicle_ride_trigger'),
(89527, 'spell_alakir_relentless_storm_initial_vehicle_ride'),
(88858, 'spell_alakir_wind_burst'),
(89567, 'spell_alakir_lightning_clouds_periodic'),
(89588, 'spell_alakir_lightning_clouds_damage'),
(89628, 'spell_alakir_lightning_clouds_targeting'),
(89583, 'spell_alakir_lightning_clouds_dummy'),
(89667, 'spell_alakir_lightning_rod_damage'),
(89104, 'spell_alakir_relentless_storm'),
(88903, 'spell_alakir_storm_distance_check'),
(89642, 'spell_alakir_lightning_script'),
(84576, 'spell_totfw_jet_stream'),
(85269, 'spell_totfw_catch_fall_summon');

-- Implicit targets of the platform, Conclave and Al'Akir spells
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry` IN (84610, 85275, 86290, 86481, 87406, 87652, 87904, 88779, 89104, 89527, 89583, 89843, 89844,
89898, 90262, 84651);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`,
`ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(13, 1, 84610, 0, 0, 31, 0, 3, 21252, 0, 0, 0, 0, '', 'Jet Stream - Target World Trigger'),
(13, 1, 84610, 0, 1, 31, 0, 3, 47924, 0, 0, 0, 0, '', 'Jet Stream - Target East Wind'),
(13, 1, 84610, 0, 2, 31, 0, 3, 47926, 0, 0, 0, 0, '', 'Jet Stream - Target North Wind'),
(13, 1, 84610, 0, 3, 31, 0, 3, 47925, 0, 0, 0, 0, '', 'Jet Stream - Target West Wind'),
(13, 1, 85275, 0, 0, 31, 0, 3, 21252, 0, 0, 0, 0, '', 'Catch Fall - Target World Trigger'),
(13, 1, 86290, 0, 0, 31, 0, 3, 45812, 0, 0, 0, 0, '', 'Toxic Spores - Target Ravenous Creeper'),
(13, 1, 86481, 0, 0, 31, 0, 3, 46419, 0, 0, 0, 0, '', 'Hurricane - Target Hurricane'),
(13, 1, 87406, 0, 0, 31, 0, 3, 46766, 0, 0, 0, 0, '', 'Ice Storm - Target Ice Storm Trigger'),
(13, 1, 87652, 0, 0, 31, 0, 3, 48854, 0, 0, 0, 0, '', 'Squall Line - Target Squall Line SW'),
(13, 1, 87652, 0, 1, 31, 0, 3, 48855, 0, 0, 0, 0, '', 'Squall Line - Target Squall Line SE'),
(13, 1, 87904, 0, 0, 31, 0, 3, 46753, 0, 0, 0, 0, '', 'Feedback - Target Al''Akir'),
(13, 1, 88779, 0, 0, 31, 0, 3, 46753, 0, 0, 0, 0, '', 'Squall Line - Target Al''Akir'),
(13, 1, 89104, 0, 0, 31, 0, 3, 47807, 0, 0, 0, 0, '', 'Relentless Storm - Target Relentless Storm'),
(13, 1, 89527, 0, 0, 31, 0, 3, 47806, 0, 0, 0, 0, '', 'Relentless Storm Initial Vehicle Ride - Target Relentless Storm Initial Vehicle'),
(13, 1, 89583, 0, 0, 31, 0, 3, 51598, 0, 0, 0, 0, '', 'Lightning Clouds - Target Lightning Clouds Extra Visuals'),
(13, 1, 89843, 0, 0, 31, 0, 3, 47926, 0, 0, 0, 0, '', 'Teleport to Center (North) - Target North Wind'),
(13, 1, 89844, 0, 0, 31, 0, 3, 47925, 0, 0, 0, 0, '', 'Teleport to Center (West) - Target West Wind'),
(13, 1, 89898, 0, 0, 31, 0, 3, 45870, 0, 0, 0, 0, '', 'Power Gain - Target Anshal'),
(13, 1, 89898, 0, 1, 31, 0, 3, 45871, 0, 0, 0, 0, '', 'Power Gain - Target Nezir'),
(13, 1, 89898, 0, 2, 31, 0, 3, 45872, 0, 0, 0, 0, '', 'Power Gain - Target Rohash'),
(13, 1, 90262, 0, 0, 31, 0, 3, 46419, 0, 0, 0, 0, '', 'Hurricane - Target Hurricane'),
(13, 7, 84651, 0, 0, 31, 0, 3, 45812, 0, 0, 0, 0, '', 'Zephyr - Target Ravenous Creeper');

-- Boss lines and the Conclave's full strength warning
DELETE FROM `creature_text` WHERE `CreatureID` IN (45870, 45871, 45872, 46753);
DELETE FROM `creature_text` WHERE `CreatureID`=21252 AND `GroupID`=0 AND `ID`=0;
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(21252, 0, 0, 'The Conclave of Wind is nearing full strength!', 41, 0, 100, 0, 0, 0, 48590, 3, 'World Trigger - Conclave of Wind near full strength'),
(45870, 0, 0, 'It shall be I that earns the favor of our lord by casting out the intruders. My calmest wind shall still prove too much for them!', 14, 0, 100, 0, 0, 0, 50596, 0, 'Anshal - Aggro'),
(45870, 1, 0, 'You think to outrun the wind? A fatal mistake.', 14, 0, 100, 0, 0, 0, 50599, 3, 'Anshal - Out of Range'),
(45870, 2, 0, 'My power grows feeble, brothers. I shamefully must rely on you for a time.', 14, 0, 100, 0, 0, 0, 50601, 3, 'Anshal - Gather Strength'),
(45870, 3, 0, '%s begins to gather strength from the remaining Wind Lords!', 41, 0, 100, 0, 0, 0, 48593, 3, 'Anshal - Announce Gather Strength'),
(45870, 4, 0, 'The power of our winds, UNLEASHED!', 14, 0, 100, 0, 0, 0, 50594, 3, 'Anshal - Special Ability'),
(45870, 5, 0, 'Begone, outsider!', 14, 0, 100, 0, 0, 0, 50597, 3, 'Anshal - Slay 1'),
(45870, 5, 1, 'Your presence shall no longer defile our home!', 14, 0, 100, 0, 0, 0, 50598, 3, 'Anshal - Slay 2'),
(45871, 0, 0, 'The honor of slaying the interlopers shall be mine, brothers! Their feeble bodies will freeze solid from my wind''s icy chill!', 14, 0, 100, 0, 0, 0, 50589, 0, 'Nezir - Aggro'),
(45871, 1, 0, 'You throw away your honor and flee as cowards? Then die!', 14, 0, 100, 0, 0, 0, 50592, 3, 'Nezir - Out of Range'),
(45871, 2, 0, 'Brothers, beware! These mortals are dangerous. I must pause and gather my strength.', 14, 0, 100, 0, 0, 0, 50595, 3, 'Nezir - Gather Strength'),
(45871, 3, 0, '%s begins to gather strength from the remaining Wind Lords!', 41, 0, 100, 0, 0, 0, 48593, 3, 'Nezir - Announce Gather Strength'),
(45871, 4, 0, 'The power of our winds, UNLEASHED!', 14, 0, 100, 0, 0, 0, 50594, 3, 'Nezir - Special Ability'),
(45871, 5, 0, 'Frozen solid.', 14, 0, 100, 0, 0, 0, 50590, 3, 'Nezir - Slay 1'),
(45871, 5, 1, 'Another mortal has taken their last breath!', 14, 0, 100, 0, 0, 0, 50591, 3, 'Nezir - Slay 2'),
(45872, 0, 0, 'As I am the strongest wind, it shall be I that tears the invaders apart!', 14, 0, 100, 0, 0, 0, 50602, 0, 'Rohash - Aggro'),
(45872, 1, 0, 'Why do you flee, mortals? There is nowhere you can run or hide here!', 14, 0, 100, 0, 0, 0, 50606, 3, 'Rohash - Out of Range'),
(45872, 2, 0, 'The intruders stand fast, brothers, I cannot break them. Allow me a brief respite to strengthen my winds.', 14, 0, 100, 0, 0, 0, 50607, 3, 'Rohash - Gather Strength'),
(45872, 3, 0, '%s begins to gather strength from the remaining Wind Lords!', 41, 0, 100, 0, 0, 0, 48593, 3, 'Rohash - Announce Gather Strength'),
(45872, 4, 0, 'The power of our winds, UNLEASHED!', 14, 0, 100, 0, 0, 0, 50594, 3, 'Rohash - Special Ability'),
(45872, 5, 0, 'Blown away!', 14, 0, 100, 0, 0, 0, 50603, 3, 'Rohash - Slay 1'),
(45872, 5, 1, 'Mere dust...', 14, 0, 100, 0, 0, 0, 50604, 3, 'Rohash - Slay 2'),
(45872, 6, 0, '|TInterface\\Icons\\spell_nature_cyclone.blp:20|t%s begins to cast|cFFFF9A20|Hspell:86193|h [Wind Blast]!|r', 41, 0, 100, 0, 0, 0, 50875, 0, 'Rohash - Announce Wind Blast'),
(46753, 0, 0, 'The Conclave of Wind has dissipated. Your honorable conduct and determination have earned you the right to face me in battle, mortals. I await your assault on my platform! Come!', 14, 0, 100, 0, 0, 0, 50553, 3, 'Al''Akir - Conclave of Wind defeated'),
(46753, 1, 0, 'Your challenge is accepted, mortals! Know that you face Al''Akir, Elemental Lord of Air! You have no hope of defeating me!', 14, 0, 100, 0, 0, 0, 50565, 3, 'Al''Akir - Aggro'),
(46753, 2, 0, '|TINTERFACE\\ICONS\\Spell_Frost_WindWalkOn.blp:20|t%s begins to cast |cFFFF0000|Hspell:87770|h[Wind Burst]|h|r!', 41, 0, 100, 0, 0, 0, 49014, 3, 'Al''Akir - Announce Wind Burst'),
(46753, 3, 0, 'Winds! Obey my command!', 14, 0, 100, 0, 0, 0, 50586, 3, 'Al''Akir - Squall Line'),
(46753, 4, 0, 'Your futile persistance angers me!', 14, 0, 100, 0, 0, 0, 50584, 3, 'Al''Akir - Phase 2'),
(46753, 5, 0, 'Storms! I summon you to my side!', 14, 0, 100, 0, 0, 0, 50587, 3, 'Al''Akir - Stormling'),
(46753, 6, 0, 'Enough! I will no longer be contained!', 14, 0, 100, 0, 0, 0, 50585, 3, 'Al''Akir - Phase 3'),
(46753, 7, 0, 'This little one shall vex me no longer.', 14, 0, 100, 0, 0, 0, 50573, 3, 'Al''Akir - Slay 1'),
(46753, 7, 1, 'Like swatting insects...', 14, 0, 100, 0, 0, 0, 50569, 3, 'Al''Akir - Slay 2'),
(46753, 8, 0, 'After every storm, comes the calm...', 14, 0, 100, 0, 0, 0, 50580, 3, 'Al''Akir - Death');
