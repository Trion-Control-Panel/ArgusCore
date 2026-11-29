-- Krasarang Wilds (map 870): bind the quest scripts of zone_krasarang_wilds.cpp

-- In the House of the Red Crane: Anduin, his escort and Chi-Ji
UPDATE `creature_template` SET `ScriptName`='npc_anduin_wrynn_red_crane' WHERE `entry`=59608;
UPDATE `creature_template` SET `ScriptName`='npc_anduin_wrynn_red_crane_escort' WHERE `entry`=66975;
UPDATE `creature_template` SET `ScriptName`='npc_chi_ji_red_crane' WHERE `entry`=59653;

-- Temple of the Red Crane dailies: Thelonius and his challengers, Spirit of the Crane, Students of Chi-Ji
UPDATE `creature_template` SET `ScriptName`='npc_thelonius_red_crane' WHERE `entry`=60506;
UPDATE `creature_template` SET `ScriptName`='npc_red_crane_challenger' WHERE `entry` IN
(60530, 60532, 60533, 60534, 60535, 60536, 60537, 60538, 60539, 60540, 60541, 60542, 60543, 60544, 60545);
UPDATE `creature_template` SET `ScriptName`='npc_spirit_of_the_crane' WHERE `entry`=60487;
UPDATE `creature_template` SET `ScriptName`='npc_student_of_chi_ji' WHERE `entry` IN (60601, 60602, 60603);

-- Chi Torpedo (used by the monk challengers)
DELETE FROM `spell_script_names` WHERE `spell_id`=119539 AND `ScriptName`='spell_chi_torpedo_periodic';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(119539, 'spell_chi_torpedo_periodic');
