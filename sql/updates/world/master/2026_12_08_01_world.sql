-- The Lost Isles (map 648, zone 4720): phases of the first island and the scripts of its quest chain
-- (src/server/scripts/Maelstrom/zone_lost_isles.cpp)

-- Phases: the zone's spawns sit in phases 169-185 but the zone had no phase_area, so none of them were visible.
-- 170 until To the Rescue! (14237) is taken, 171 after it, 172 from To the Cliffs (14240) until Meet Me Up Top (14326),
-- 179 from Meet Me Up Top until It's a Town-In-A-Box (14245) is complete, 180 after that. 181-185 (main island) are not set up.
DELETE FROM `phase_area` WHERE `AreaId`=4720 AND `PhaseId` IN (169, 170, 171, 172, 179, 180);
INSERT INTO `phase_area` (`AreaId`, `PhaseId`, `Comment`) VALUES
(4720, 169, 'Lost Isles - default phase'),
(4720, 170, 'Lost Isles - First Isle - Part 1'),
(4720, 171, 'Lost Isles - First Isle - Part 2'),
(4720, 172, 'Lost Isles - First Isle - Part 3'),
(4720, 179, 'Lost Isles - First Isle - Part 4'),
(4720, 180, 'Lost Isles - Main Island - Part 1');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup` IN (170, 171, 172, 179, 180) AND `SourceEntry`=4720;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(26, 170, 4720, 0, 0, 47, 0, 14237, 1, 0, 0, 0, 0, '', 'Lost Isles phase 170 - quest 14237 not taken'),
(26, 171, 4720, 0, 0, 47, 0, 14237, 1, 0, 1, 0, 0, '', 'Lost Isles phase 171 - quest 14237 taken'),
(26, 172, 4720, 0, 0, 47, 0, 14240, 1, 0, 1, 0, 0, '', 'Lost Isles phase 172 - quest 14240 taken'),
(26, 172, 4720, 0, 0, 47, 0, 14326, 1, 0, 0, 0, 0, '', 'Lost Isles phase 172 - quest 14326 not taken'),
(26, 179, 4720, 0, 0, 47, 0, 14326, 1, 0, 1, 0, 0, '', 'Lost Isles phase 179 - quest 14326 taken'),
(26, 179, 4720, 0, 0, 47, 0, 14245, 66, 0, 1, 0, 0, '', 'Lost Isles phase 179 - quest 14245 not complete'),
(26, 180, 4720, 0, 0, 47, 0, 14245, 66, 0, 0, 0, 0, '', 'Lost Isles phase 180 - quest 14245 complete or rewarded');

-- Don't Go Into the Light!, Goblin Escape Pods
UPDATE `creature_template` SET `ScriptName`='npc_lost_isles_doc_zapnozzle' WHERE `entry`=36608;
UPDATE `gameobject_template` SET `ScriptName`='go_lost_isles_goblin_escape_pod' WHERE `entry`=195188;
UPDATE `creature_template` SET `ScriptName`='npc_lost_isles_escape_pod_survivor' WHERE `entry` IN (34748, 35649);

-- Monkey Business, Miner Troubles, Weed Whacker, Infrared = Infradead, To the Cliffs
UPDATE `creature_template` SET `ScriptName`='npc_lost_isles_bomb_monkey' WHERE `entry`=34699;
UPDATE `creature_template` SET `ScriptName`='npc_lost_isles_foreman_dampwick' WHERE `entry`=35769;
UPDATE `creature_template` SET `ScriptName`='npc_lost_isles_frightened_miner' WHERE `entry`=35813;
UPDATE `creature_template` SET `ScriptName`='npc_lost_isles_weed' WHERE `entry` IN (35896, 35897, 35995);
UPDATE `creature_template` SET `ScriptName`='npc_lost_isles_kilag_gorefang' WHERE `entry`=35917;
UPDATE `creature_template` SET `ScriptName`='npc_lost_isles_cliff_bastia' WHERE `entry`=36585;

-- Precious Cargo, Warchief's Revenge
UPDATE `creature_template` SET `ScriptName`='npc_lost_isles_gyrochoppa_quest_giver' WHERE `entry`=36127;
UPDATE `creature_template` SET `ScriptName`='npc_lost_isles_precious_cargo_gyrochoppa' WHERE `entry`=36143;
UPDATE `creature_template` SET `ScriptName`='npc_lost_isles_thrall_prisoner' WHERE `entry`=36145;
UPDATE `creature_template` SET `ScriptName`='npc_lost_isles_thrall_boat' WHERE `entry`=36161;
UPDATE `creature_template` SET `ScriptName`='npc_lost_isles_warchiefs_revenge_cyclone' WHERE `entry`=36178;

-- Up, Up & Away!
UPDATE `creature_template` SET `ScriptName`='npc_lost_isles_sassy_rocket_sling' WHERE `entry`=36425;
UPDATE `creature_template` SET `ScriptName`='npc_lost_isles_gallywix_sling' WHERE `entry`=36513;
UPDATE `creature_template` SET `ScriptName`='npc_lost_isles_gallywix_rocket' WHERE `entry`=36514;
UPDATE `gameobject_template` SET `ScriptName`='go_lost_isles_rocket_sling' WHERE `entry`=196439;
UPDATE `creature_template` SET `ScriptName`='npc_lost_isles_sling_rocket' WHERE `entry`=36505;

-- Vehicle ids (Vehicle.db2): Gyrochoppa, Cyclone of the Elements, both Sling Rockets, Bastia
UPDATE `creature_template` SET `VehicleId`=505 WHERE `entry`=36143;
UPDATE `creature_template` SET `VehicleId`=508 WHERE `entry`=36178;
UPDATE `creature_template` SET `VehicleId`=524 WHERE `entry`=36505;
UPDATE `creature_template` SET `VehicleId`=525 WHERE `entry`=36514;
UPDATE `creature_template` SET `VehicleId`=530 WHERE `entry`=36585;

-- Gallywix's own Sling Rocket brings him in the seat
DELETE FROM `vehicle_template_accessory` WHERE `entry`=36514 AND `seat_id`=0;
INSERT INTO `vehicle_template_accessory` (`entry`, `accessory_entry`, `seat_id`, `minion`, `description`, `summontype`, `summontimer`) VALUES
(36514, 36403, 0, 1, 'Sling Rocket - Trade Prince Gallywix', 5, 0);

-- Spell scripts
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN (
(69010, 'spell_lost_isles_near_death'),
(68280, 'spell_lost_isles_ctu_snapflash'),
(70641, 'spell_lost_isles_ctu_bind_sight'),
(68211, 'spell_lost_isles_weed_whacker'),
(68338, 'spell_lost_isles_infrared_orc_scout'),
(71091, 'spell_lost_isles_town_in_a_box_plunger'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(69010, 'spell_lost_isles_near_death'),
(68280, 'spell_lost_isles_ctu_snapflash'),
(70641, 'spell_lost_isles_ctu_bind_sight'),
(68211, 'spell_lost_isles_weed_whacker'),
(68338, 'spell_lost_isles_infrared_orc_scout'),
(71091, 'spell_lost_isles_town_in_a_box_plunger');

-- Texts: Doc Zapnozzle, and Geargrinder Gizmo's answer to him (group 0 is already in the world DB)
DELETE FROM `creature_text` WHERE `CreatureID`=36608;
DELETE FROM `creature_text` WHERE `CreatureID`=36600 AND `GroupID`=1;
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(36608, 0, 0, 'Gizmo, what are you doing just sitting there? Don''t you recognize who that is laying next to you?!', 12, 0, 100, 396, 0, 0, 36543, 0, 'Doc Zapnozzle to Player'),
(36608, 1, 0, 'That''s $n! $G He''s : She''s; the whole reason we''re still breathing and not crispy fried critters back on Kezan.', 12, 0, 100, 396, 0, 0, 36544, 0, 'Doc Zapnozzle to Player'),
(36608, 2, 0, 'Stay back, I''m going to resuscitate $g him : her;! I hope these wet jumper cables don''t kill us all!', 12, 0, 100, 396, 0, 0, 36545, 0, 'Doc Zapnozzle to Player'),
(36608, 3, 0, 'Come on! Clear!', 12, 0, 100, 396, 0, 0, 36546, 0, 'Doc Zapnozzle to Player'),
(36608, 4, 0, 'That''s all I''ve got. It''s up to $g him : her; now. You hear me, $n? Come on, snap out of it! Don''t go into the Light!', 12, 0, 100, 396, 0, 0, 36547, 0, 'Doc Zapnozzle to Player'),
(36608, 5, 0, 'You made the right choice. We all owe you a great deal, $n. Try not to get yourself killed out here.', 12, 0, 100, 396, 0, 0, 36548, 0, 'Doc Zapnozzle to Player'),
(36608, 6, 0, 'There are more survivors to tend to. I''ll see you on the shore.', 12, 0, 100, 397, 0, 0, 36549, 0, 'Doc Zapnozzle to Player'),
(36600, 1, 0, 'That''s $n?! Sorry, Doc, I thought $g he : she; was dead!', 12, 0, 100, 0, 0, 0, 36577, 0, 'Geargrinder Gizmo to Player');

-- Implicit targets: the four Capturing the Unknown sights, the bind sight bunny, the Frightened Miner's spawn point
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry` IN (68280, 70641, 68059);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(13, 1, 68280, 0, 1, 31, 0, 3, 37872, 0, 0, 0, 0, '', 'KTC Snapflash - target Capturing The Unknown - Bunny 1'),
(13, 1, 68280, 0, 2, 31, 0, 3, 37895, 0, 0, 0, 0, '', 'KTC Snapflash - target Capturing The Unknown - Bunny 2'),
(13, 1, 68280, 0, 3, 31, 0, 3, 37896, 0, 0, 0, 0, '', 'KTC Snapflash - target Capturing The Unknown - Bunny 3'),
(13, 1, 68280, 0, 4, 31, 0, 3, 37897, 0, 0, 0, 0, '', 'KTC Snapflash - target Capturing The Unknown - Bunny 4'),
(13, 1, 70641, 0, 0, 31, 0, 3, 23837, 0, 0, 0, 0, '', 'Capturing The Unknown: Player''s Bind Sight - target ELM General Purpose Bunny'),
(13, 1, 68059, 0, 0, 31, 0, 3, 35810, 0, 0, 0, 0, '', 'Miner Troubles: Summon Frightened Miner - at Frightened Miner');

-- Near Death! on the beach from Life Savings until Don't Go Into the Light! is taken;
-- the four Capturing the Unknown sights are visible while that quest is in progress
DELETE FROM `spell_area` WHERE `spell`=69010 AND `area`=4721;
DELETE FROM `spell_area` WHERE `spell` IN (70661, 70678, 70680, 70681) AND `area` IN (4778, 4780);
INSERT INTO `spell_area` (`spell`, `area`, `quest_start`, `quest_end`, `aura_spell`, `racemask`, `gender`, `flags`, `quest_start_status`, `quest_end_status`) VALUES
(69010, 4721, 14126, 14239, 0, 0, 2, 3, 64, 1),
(70661, 4778, 14031, 0, 0, 0, 2, 3, 8, 11),
(70661, 4780, 14031, 0, 0, 0, 2, 3, 8, 11),
(70678, 4778, 14031, 0, 0, 0, 2, 3, 8, 11),
(70678, 4780, 14031, 0, 0, 0, 2, 3, 8, 11),
(70680, 4778, 14031, 0, 0, 0, 2, 3, 8, 11),
(70680, 4780, 14031, 0, 0, 0, 2, 3, 8, 11),
(70681, 4778, 14031, 0, 0, 0, 2, 3, 8, 11),
(70681, 4780, 14031, 0, 0, 0, 2, 3, 8, 11);
