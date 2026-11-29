-- Zul'Aman: Akil'zon and Jan'alai encounter scripts

-- Akil'zon: Soaring Eagles and the Amani Kidnapper (heroic Gust of Wind)
UPDATE `creature_template` SET `ScriptName`='npc_akilzon_soaring_eagle' WHERE `entry`=24858;
UPDATE `creature_template` SET `ScriptName`='npc_akilzon_amani_kidnapper' WHERE `entry`=52638;

-- Jan'alai: Amani'shi Hatchers
UPDATE `creature_template` SET `ScriptName`='npc_janalai_amanishi_hatcher' WHERE `entry` IN (23818, 24504);

-- Spell scripts
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN (
(43648, 'spell_akilzon_electrical_storm'),
(43657, 'spell_akilzon_electrical_storm_damage'),
(43658, 'spell_akilzon_electrical_overload_graphic_pulse'),
(44006, 'spell_akilzon_teleport_self'),
(98869, 'spell_akilzon_grab_passenger'),
(97316, 'spell_akilzon_summon_amani_kidnapper'),
(43140, 'spell_janalai_flame_breath'),
(43096, 'spell_janalai_summon_all_players'),
(42621, 'spell_janalai_fire_bomb'),
(42628, 'spell_janalai_fire_bomb_dummy'),
(43144, 'spell_janalai_hatch_all_eggs'),
(42471, 'spell_janalai_hatch_eggs'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(43648, 'spell_akilzon_electrical_storm'),
(43657, 'spell_akilzon_electrical_storm_damage'),
(43658, 'spell_akilzon_electrical_overload_graphic_pulse'),
(44006, 'spell_akilzon_teleport_self'),
(98869, 'spell_akilzon_grab_passenger'),
(97316, 'spell_akilzon_summon_amani_kidnapper'),
(43140, 'spell_janalai_flame_breath'),
(43096, 'spell_janalai_summon_all_players'),
(42621, 'spell_janalai_fire_bomb'),
(42628, 'spell_janalai_fire_bomb_dummy'),
(43144, 'spell_janalai_hatch_all_eggs'),
(42471, 'spell_janalai_hatch_eggs');

-- Electrical Storm: the safe zone and the arc visuals are now cast by the scripts above (the linked 44007 was cast after the
-- target had been lifted). The (44007, -43657) immunity row is kept.
DELETE FROM `spell_linked_spell` WHERE (`spell_trigger`, `spell_effect`, `type`) IN (
(43648, 44007, 1),
(43658, 43653, 0),
(43658, 43654, 0),
(43658, 43655, 0),
(43658, 43656, 0),
(43658, 43659, 0));

-- Implicit targets: Fire Bomb (Zul'Aman), Dragonhawk Eggs
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceGroup`=1 AND `SourceEntry` IN (42631, 43144, 42471) AND `SourceId`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(13, 1, 42631, 0, 0, 31, 0, 3, 23920, 0, 0, 0, 0, '', 'Fire Bomb - Target Fire Bomb (Zul''Aman)'),
(13, 1, 43144, 0, 0, 31, 0, 3, 23817, 0, 0, 0, 0, '', 'Hatch All Eggs - Target Dragonhawk Egg'),
(13, 1, 42471, 0, 0, 31, 0, 3, 23817, 0, 0, 0, 0, '', 'Hatch Eggs - Target Dragonhawk Egg');

-- Jan'alai: Teleport to Center destination (as in the 7.3.5 dump)
DELETE FROM `spell_target_position` WHERE `ID`=43098 AND `EffectIndex`=0;
INSERT INTO `spell_target_position` (`ID`, `EffectIndex`, `MapID`, `PositionX`, `PositionY`, `PositionZ`, `VerifiedBuild`) VALUES
(43098, 0, 568, -34.6677, 1149.56, 19.1438, 0);

-- Jan'alai: the Dragonhawk Eggs are summoned by the boss (no 7.3.5 dump spawns them), positions from the 4.3.4 sniff
DELETE FROM `creature_summon_groups` WHERE `summonerId`=23578 AND `summonerType`=0 AND `groupId`=0;
INSERT INTO `creature_summon_groups` (`summonerId`, `summonerType`, `groupId`, `entry`, `position_x`, `position_y`, `position_z`, `orientation`, `summonType`, `summonTime`) VALUES
(23578, 0, 0, 23817, -28.0851, 1214.2236, 18.7947, 3.3859, 6, 4000),
(23578, 0, 0, 23817, -34.4183, 1213.3547, 18.7947, 2.2689, 6, 4000),
(23578, 0, 0, 23817, -39.7272, 1216.0912, 18.7947, 5.5851, 6, 4000),
(23578, 0, 0, 23817, -30.4304, 1216.3942, 18.7947, 4.9044, 6, 4000),
(23578, 0, 0, 23817, -32.0784, 1218.5543, 18.7947, 5.6549, 6, 4000),
(23578, 0, 0, 23817, -38.5764, 1218.6827, 18.7947, 4.9742, 6, 4000),
(23578, 0, 0, 23817, -28.0705, 1216.8098, 18.7947, 1.3963, 6, 4000),
(23578, 0, 0, 23817, -29.8651, 1211.3844, 18.7947, 2.9496, 6, 4000),
(23578, 0, 0, 23817, -36.2872, 1218.1055, 18.7947, 0.0349, 6, 4000),
(23578, 0, 0, 23817, -27.0043, 1211.9861, 18.7947, 3.9444, 6, 4000),
(23578, 0, 0, 23817, -32.7619, 1215.3273, 18.7947, 2.8100, 6, 4000),
(23578, 0, 0, 23817, -29.7244, 1208.4321, 18.7947, 4.9393, 6, 4000),
(23578, 0, 0, 23817, -33.1212, 1209.7712, 18.7947, 2.7751, 6, 4000),
(23578, 0, 0, 23817, -37.3368, 1212.5256, 18.7947, 0.3142, 6, 4000),
(23578, 0, 0, 23817, -36.4398, 1209.9254, 18.7947, 0.3316, 6, 4000),
(23578, 0, 0, 23817, -39.3636, 1209.7333, 18.7947, 0.5934, 6, 4000),
(23578, 0, 0, 23817, -34.0586, 1207.2329, 18.7947, 4.6077, 6, 4000),
(23578, 0, 0, 23817, -38.9577, 1207.2461, 18.7947, 4.0666, 6, 4000),
(23578, 0, 0, 23817, -29.1757, 1090.2692, 18.7948, 0.6807, 6, 4000),
(23578, 0, 0, 23817, -33.5926, 1090.1617, 18.7948, 5.1313, 6, 4000),
(23578, 0, 0, 23817, -35.0347, 1084.9237, 18.7948, 5.2185, 6, 4000),
(23578, 0, 0, 23817, -38.2802, 1088.1442, 18.7948, 1.2741, 6, 4000),
(23578, 0, 0, 23817, -31.0391, 1088.3273, 18.7948, 2.7053, 6, 4000),
(23578, 0, 0, 23817, -40.0005, 1090.5522, 18.7948, 1.1170, 6, 4000),
(23578, 0, 0, 23817, -31.6647, 1081.8824, 18.7948, 6.1785, 6, 4000),
(23578, 0, 0, 23817, -36.2434, 1088.1467, 18.7948, 1.7279, 6, 4000),
(23578, 0, 0, 23817, -26.5745, 1084.4418, 18.7948, 2.7925, 6, 4000),
(23578, 0, 0, 23817, -33.6638, 1087.0233, 18.7948, 0.9599, 6, 4000),
(23578, 0, 0, 23817, -28.4201, 1082.0940, 18.7948, 4.0143, 6, 4000),
(23578, 0, 0, 23817, -30.5146, 1084.7174, 18.7948, 1.7977, 6, 4000),
(23578, 0, 0, 23817, -40.7069, 1088.5051, 18.7948, 0.0175, 6, 4000),
(23578, 0, 0, 23817, -38.8813, 1084.2035, 18.7948, 0.5760, 6, 4000),
(23578, 0, 0, 23817, -34.0568, 1082.0223, 18.7947, 2.6704, 6, 4000),
(23578, 0, 0, 23817, -41.1770, 1084.5925, 18.7948, 1.0647, 6, 4000),
(23578, 0, 0, 23817, -39.7956, 1081.4669, 18.7948, 2.7402, 6, 4000),
(23578, 0, 0, 23817, -42.8135, 1085.9435, 18.7948, 2.0420, 6, 4000);

-- Texts: the 7.3.5 rows are shuffled between groups; rebuilt from the confirmed broadcast texts
DELETE FROM `creature_text` WHERE `CreatureID` IN (23574, 23578);
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(23574, 0, 0, 'I be da predator! You da prey...', 14, 0, 100, 0, 0, 12013, 23235, 0, 'Akil''zon - SAY_AGGRO'),
(23574, 1, 0, 'Feed, me bruddahs!', 14, 0, 100, 0, 0, 12014, 23931, 0, 'Akil''zon - SAY_SUMMON_EAGLES'),
(23574, 2, 0, 'An electrical storm appears!', 41, 0, 100, 0, 0, 0, 23603, 0, 'Akil''zon - EMOTE_ELECTRICAL_STORM'),
(23574, 3, 0, 'Stop your cryin''!', 14, 0, 100, 0, 0, 0, 23233, 0, 'Akil''zon - SAY_SLAY'),
(23574, 3, 1, 'Ya got nothin''!', 14, 0, 100, 0, 0, 0, 23234, 0, 'Akil''zon - SAY_SLAY'),
(23574, 4, 0, 'You can''t... kill... me spirit!', 14, 0, 100, 0, 0, 12019, 23232, 0, 'Akil''zon - SAY_DEATH'),
(23578, 0, 0, 'Spirits of da wind be your doom!', 14, 0, 100, 0, 0, 12031, 23590, 0, 'Jan''alai - SAY_AGGRO'),
(23578, 1, 0, '%s goes into a frenzy!', 41, 0, 100, 0, 0, 0, 36719, 0, 'Jan''alai - EMOTE_FRENZY'),
(23578, 2, 0, 'I burn ya now!', 14, 0, 100, 0, 0, 12032, 23589, 0, 'Jan''alai - SAY_FIRE_BOMB'),
(23578, 3, 0, 'I show you strength... in numbers.', 14, 0, 100, 0, 0, 12034, 22838, 0, 'Jan''alai - SAY_HATCH_ALL_EGGS'),
(23578, 4, 0, 'Where ma hatcha? Get to work on dem eggs!', 14, 0, 100, 0, 0, 12033, 23528, 0, 'Jan''alai - SAY_SUMMON_AMANI_HATCHER'),
(23578, 5, 0, 'It all be over now, mon!', 14, 0, 100, 0, 0, 12036, 23585, 0, 'Jan''alai - SAY_SLAY'),
(23578, 5, 1, 'Tazaga-choo!', 14, 0, 100, 0, 0, 12037, 23586, 0, 'Jan''alai - SAY_SLAY'),
(23578, 6, 0, 'Zul''jin... got a surprise for you....', 14, 0, 100, 0, 0, 12038, 23587, 0, 'Jan''alai - SAY_DEATH');
