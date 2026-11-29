-- The Jade Forest (map 870): bind the quest scripts of zone_the_jade_forest.cpp

-- Getting Permission: the three Pandriarchs
UPDATE `creature_template` SET `ScriptName`='npc_pandriarch_windfur' WHERE `entry`=56206;
UPDATE `creature_template` SET `ScriptName`='npc_pandriarch_bramblestaff' WHERE `entry`=56209;
UPDATE `creature_template` SET `ScriptName`='npc_pandriarch_goldendraft' WHERE `entry`=56210;

-- The Pearlfin Situation, A Perfect Match, Family Heirlooms
UPDATE `creature_template` SET `ScriptName`='npc_pearlfin_situation' WHERE `entry` IN (54960, 56690, 56693, 59058);
UPDATE `creature_template` SET `ScriptName`='npc_pearlfin_aqualyte' WHERE `entry` IN (54959, 56585, 56591, 56592);
UPDATE `creature_template` SET `ScriptName`='npc_pearlfin_villager' WHERE `entry`=56233;

-- Freeing Our Brothers: Hozen Cage
UPDATE `gameobject_template` SET `ScriptName`='go_hozen_cage' WHERE `entry`=209586;

-- A Tangled Web: Widow's Web
UPDATE `creature_template` SET `ScriptName`='npc_widows_web' WHERE `entry`=65634;

-- The Jade Serpent: Fei
UPDATE `creature_template` SET `ScriptName`='npc_fei_jade_serpent' WHERE `entry`=56784;

-- Order of the Cloud Serpent: It's A..., They Grow Like Weeds, Ring Round-Up, Riding the Skies, The Trainer's Challenge
UPDATE `creature_template` SET `ScriptName`='npc_instructor_skythorn' WHERE `entry`=58228;
UPDATE `creature_template` SET `ScriptName`='npc_instructor_windblade' WHERE `entry`=58420;
UPDATE `creature_template` SET `ScriptName`='npc_cloud_ring' WHERE `entry`=58426;
UPDATE `creature_template` SET `ScriptName`='npc_elder_anli' WHERE `entry`=58564;
UPDATE `creature_template` SET `ScriptName`='npc_jade_forest_trainer_challenger' WHERE `entry` IN (66025, 66026, 66027, 66028, 66029);
