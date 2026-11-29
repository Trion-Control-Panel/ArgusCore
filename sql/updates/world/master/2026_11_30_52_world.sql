-- Deadmines: bind the boss, event and Vision of the Past scripts

-- Instance script
UPDATE `instance_template` SET `script`='instance_deadmines' WHERE `map`=36;

-- Bosses
UPDATE `creature_template` SET `ScriptName`='boss_glubtok' WHERE `entry`=47162;
UPDATE `creature_template` SET `ScriptName`='boss_helix_gearbreaker' WHERE `entry`=47296;
UPDATE `creature_template` SET `ScriptName`='boss_foe_reaper_5000' WHERE `entry`=43778;
UPDATE `creature_template` SET `ScriptName`='boss_admiral_ripsnarl' WHERE `entry`=47626;
UPDATE `creature_template` SET `ScriptName`='boss_captain_cookie' WHERE `entry`=47739;
UPDATE `creature_template` SET `ScriptName`='boss_vanessa_vancleef' WHERE `entry`=49541;
UPDATE `creature_template` SET `ScriptName`='boss_mr_smite' WHERE `entry`=646;

-- Glubtok: firewall platters
UPDATE `creature_template` SET `ScriptName`='npc_glubtok_main_platter' WHERE `entry`=48974;
UPDATE `creature_template` SET `ScriptName`='npc_glubtok_secondary_platter' WHERE `entry` IN (48975, 49039, 49040);

-- Helix Gearbreaker: Lumbering Oaf, Sticky Bomb, Helix' Crew
UPDATE `creature_template` SET `ScriptName`='npc_lumbering_oaf' WHERE `entry`=47297;
UPDATE `creature_template` SET `ScriptName`='npc_sticky_bomb' WHERE `entry`=47314;
UPDATE `creature_template` SET `ScriptName`='npc_helix_crew' WHERE `entry`=49136;

-- Foe Reaper 5000: Defias Reaper / Defias Watcher
UPDATE `creature_template` SET `ScriptName`='npc_defias_watcher' WHERE `entry` IN (47403, 47404);

-- Admiral Ripsnarl: Vapor
UPDATE `creature_template` SET `ScriptName`='npc_vapor' WHERE `entry`=47714;

-- "Captain" Cookie: cauldron and food
UPDATE `creature_template` SET `ScriptName`='npc_captain_cookie_cauldron' WHERE `entry`=47754;
UPDATE `creature_template` SET `ScriptName`='npc_captain_cookie_good_food' WHERE `entry` IN (48006, 48294, 48296, 48297, 48300, 48301);
UPDATE `creature_template` SET `ScriptName`='npc_captain_cookie_bad_food' WHERE `entry` IN (48276, 48293, 48295, 48298, 48299, 48302);

-- Trash events: cannon, goblin engineers, Heavy Door
UPDATE `creature_template` SET `ScriptName`='npc_defias_cannon' WHERE `entry`=48266;
UPDATE `creature_template` SET `ScriptName`='npc_goblin_engineer' WHERE `entry` IN (48439, 48280);
UPDATE `gameobject_template` SET `ScriptName`='go_defias_cannon' WHERE `entry`=16398;
UPDATE `gameobject_template` SET `ScriptName`='go_heavy_door' WHERE `entry`=17154;

-- Vision of the Past
UPDATE `creature_template` SET `ScriptName`='npc_vision_of_the_past' WHERE `entry`=42693;
UPDATE `creature_template` SET `ScriptName`='npc_dm_edwin_vancleef' WHERE `entry`=42697;
UPDATE `creature_template` SET `ScriptName`='npc_dm_alliance_warrior' WHERE `entry`=42699;
UPDATE `creature_template` SET `ScriptName`='npc_dm_alliance_rogue' WHERE `entry`=42700;
UPDATE `creature_template` SET `ScriptName`='npc_dm_alliance_hunter' WHERE `entry`=42701;
UPDATE `creature_template` SET `ScriptName`='npc_dm_alliance_mage' WHERE `entry`=42702;
UPDATE `creature_template` SET `ScriptName`='npc_dm_alliance_priest' WHERE `entry`=42703;
UPDATE `creature_template` SET `ScriptName`='npc_dm_vanessa_vancleef' WHERE `entry`=42371;

-- Vanessa VanCleef (heroic): note, intro, ropes, nightmare and achievement controller
UPDATE `creature_template` SET `ScriptName`='npc_note' WHERE `entry`=49564;
UPDATE `creature_template` SET `ScriptName`='npc_vanessa_intro' WHERE `entry`=49429;
UPDATE `creature_template` SET `ScriptName`='npc_magma_pull' WHERE `entry`=49454;
UPDATE `creature_template` SET `ScriptName`='npc_rope_away' WHERE `entry`=49550;
UPDATE `creature_template` SET `ScriptName`='npc_rope_ship' WHERE `entry`=49552;
UPDATE `creature_template` SET `ScriptName`='npc_vanessa_anchor_bunny' WHERE `entry`=51624;
UPDATE `creature_template` SET `ScriptName`='npc_vanessa_nightmare' WHERE `entry`=49671;
UPDATE `creature_template` SET `ScriptName`='npc_glubtok_dm' WHERE `entry`=49670;
UPDATE `creature_template` SET `ScriptName`='npc_icycle_dm' WHERE `entry`=49481;
UPDATE `creature_template` SET `ScriptName`='npc_helix_dm' WHERE `entry`=49674;
UPDATE `creature_template` SET `ScriptName`='npc_mechanical_dm' WHERE `entry`=49681;
UPDATE `creature_template` SET `ScriptName`='npc_lightning_orbs' WHERE `entry`=49520;
UPDATE `creature_template` SET `ScriptName`='npc_enraged_worgen_dm' WHERE `entry`=49532;
UPDATE `creature_template` SET `ScriptName`='npc_james_dm' WHERE `entry`=49539;

-- Spell scripts
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN (
(87897, 'spell_glubtok_generic_proc'),
(87900, 'spell_glubtok_generic_proc'),
(91397, 'spell_glubtok_firewall_targetting'),
(88352, 'spell_helix_chest_bomb'),
(89267, 'spell_captain_cookie_setiated'),
(89732, 'spell_captain_cookie_nauseated'),
(89268, 'spell_captain_cookie_throw_food_targeting'),
(89740, 'spell_captain_cookie_throw_food_targeting'),
(90561, 'spell_captain_cookie_throw_food_targeting'),
(90562, 'spell_captain_cookie_throw_food_targeting'),
(90563, 'spell_captain_cookie_throw_food_targeting'),
(90564, 'spell_captain_cookie_throw_food_targeting'),
(90565, 'spell_captain_cookie_throw_food_targeting'),
(90582, 'spell_captain_cookie_throw_food_targeting'),
(90583, 'spell_captain_cookie_throw_food_targeting'),
(90584, 'spell_captain_cookie_throw_food_targeting'),
(90585, 'spell_captain_cookie_throw_food_targeting'),
(90586, 'spell_captain_cookie_throw_food_targeting'),
(92042, 'spell_coalesce_achievement'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(87897, 'spell_glubtok_generic_proc'),
(87900, 'spell_glubtok_generic_proc'),
(91397, 'spell_glubtok_firewall_targetting'),
(88352, 'spell_helix_chest_bomb'),
(89267, 'spell_captain_cookie_setiated'),
(89732, 'spell_captain_cookie_nauseated'),
(89268, 'spell_captain_cookie_throw_food_targeting'),
(89740, 'spell_captain_cookie_throw_food_targeting'),
(90561, 'spell_captain_cookie_throw_food_targeting'),
(90562, 'spell_captain_cookie_throw_food_targeting'),
(90563, 'spell_captain_cookie_throw_food_targeting'),
(90564, 'spell_captain_cookie_throw_food_targeting'),
(90565, 'spell_captain_cookie_throw_food_targeting'),
(90582, 'spell_captain_cookie_throw_food_targeting'),
(90583, 'spell_captain_cookie_throw_food_targeting'),
(90584, 'spell_captain_cookie_throw_food_targeting'),
(90585, 'spell_captain_cookie_throw_food_targeting'),
(90586, 'spell_captain_cookie_throw_food_targeting'),
(92042, 'spell_coalesce_achievement');

-- Prototype Prodigy (Foe Reaper 5000 heroic achievement)
DELETE FROM `criteria_data` WHERE `criteria_id`=16210 AND `type`=11;
INSERT INTO `criteria_data` (`criteria_id`, `type`, `value1`, `value2`, `ScriptName`) VALUES
(16210, 11, 0, 0, 'achievement_prototype_reaper');

-- Mr. Smite and the Vision of the Past lines
DELETE FROM `creature_text` WHERE `CreatureID` IN (646, 42371, 42693, 42697, 42699);
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(646, 0, 0, 'We''re under attack! Avast, ye swabs! Repel the invaders!', 14, 0, 100, 0, 0, 5777, 1149, 0, 'smite SAY_AGGRO'),
(42371, 0, 0, 'Father...', 12, 0, 100, 0, 0, 0, 38143, 0, 'Vanessa van Cleef to Edwin van Cleef'),
(42693, 0, 0, '|cFF768EBDFive years ago, in the heart of the Deadmines...|r |TInterface\\QuestFrame\\UI-QUESTLOG-BOOKICON.BLP:32|t', 42, 0, 100, 0, 0, 0, 42864, 0, 'Vision of the past to Player'),
(42697, 0, 0, 'None may challenge the Brotherhood!', 14, 0, 100, 0, 0, 5780, 6061, 0, 'Edwin van Cleef to Leader of Alliance'),
(42697, 1, 1, 'Lapdogs, all of you!', 14, 0, 100, 0, 0, 5782, 6063, 0, 'Edwin van Cleef'),
(42697, 2, 2, '%s calls more of his allies out of the shadows.', 16, 0, 100, 0, 0, 0, 1048, 0, 'Edwin van Cleef'),
(42697, 3, 3, 'Fools! Our cause is righteous!', 14, 0, 100, 0, 0, 5783, 6064, 0, 'Edwin van Cleef'),
(42697, 4, 4, 'The Brotherhood shall prevail!', 14, 0, 100, 0, 0, 5784, 6065, 0, 'Edwin van Cleef'),
(42699, 0, 0, 'There''s nowhere left to hide, VanCleef! The Defias are THROUGH!', 14, 0, 100, 22, 0, 0, 42593, 0, 'Warrior no hide'),
(42699, 1, 1, 'We''re here to finish this! Face us, coward!', 14, 0, 100, 397, 0, 0, 42594, 0, 'Warrior Face us'),
(42699, 2, 2, 'Victory for the Alliance! Glory to Stormwind!', 14, 0, 100, 5, 0, 0, 42602, 0, 'Victory speech'),
(42699, 3, 3, 'Let us return to Sentinel Hill, allies, and inform Gryan of VanCleef''s demise!', 12, 0, 100, 396, 0, 0, 42603, 0, 'Go home speech');
