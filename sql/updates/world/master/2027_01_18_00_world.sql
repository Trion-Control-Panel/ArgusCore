-- Monk, second spell pass: script bindings for abilities, honor talents and artifact traits that had none.

-- 115288 Energizing Elixir: the script only refused the cast out of combat (the rule of the pre-Legion Energizing
-- Brew); the class is removed, its row would point at a missing script.
DELETE FROM `spell_script_names` WHERE `spell_id` = 115288 AND `ScriptName` = 'spell_monk_energizing_brew';

-- Baseline and talents
--  116092 Afterlife: Healing Sphere where an enemy died
--  157411 Windwalking: the Monk's own movement speed
--  216519 Celestial Fortune: extra heal at critical strike chance
--  228287 Mark of the Crane / 116847 Rushing Jade Wind: Cyclone Strikes counter
--  122783 Diffuse Magic: magic debuffs go back to their casters
--  116670 Vivify: target and the two nearest injured allies instead of everyone in range
--  162530 Refreshing Jade Wind: six allies at most
--  115313 Summon Jade Serpent Statue: one statue per Monk
--  115175 Soothing Mist: the statue's second Soothing Mist, Shroud of Mist
--  191837 Essence Font: Light on Your Feet
--  101545 Flying Serpent Kick: Yu'lon's Gift
--  115310 Revival: Blessings of Yu'lon
--  124682 / 227345 Enveloping Mist (and its Ancient Mistweaver Arts version): Dome of Mist
DELETE FROM `spell_script_names` WHERE `spell_id` = 116092 AND `ScriptName` = 'spell_monk_afterlife';
DELETE FROM `spell_script_names` WHERE `spell_id` = 157411 AND `ScriptName` = 'spell_monk_windwalking';
DELETE FROM `spell_script_names` WHERE `spell_id` = 216519 AND `ScriptName` = 'spell_monk_celestial_fortune';
DELETE FROM `spell_script_names` WHERE `spell_id` = 228287 AND `ScriptName` = 'spell_monk_mark_of_the_crane';
DELETE FROM `spell_script_names` WHERE `spell_id` = 116847 AND `ScriptName` = 'spell_monk_rushing_jade_wind';
DELETE FROM `spell_script_names` WHERE `spell_id` = 122783 AND `ScriptName` = 'spell_monk_diffuse_magic';
DELETE FROM `spell_script_names` WHERE `spell_id` = 116670 AND `ScriptName` = 'spell_monk_vivify';
DELETE FROM `spell_script_names` WHERE `spell_id` = 162530 AND `ScriptName` = 'spell_monk_refreshing_jade_wind_heal';
DELETE FROM `spell_script_names` WHERE `spell_id` = 115313 AND `ScriptName` = 'spell_monk_jade_serpent_statue';
DELETE FROM `spell_script_names` WHERE `spell_id` = 115175 AND `ScriptName` = 'spell_monk_soothing_mist_channel';
DELETE FROM `spell_script_names` WHERE `spell_id` = 191837 AND `ScriptName` = 'spell_monk_essence_font';
DELETE FROM `spell_script_names` WHERE `spell_id` = 101545 AND `ScriptName` = 'spell_monk_flying_serpent_kick_start';
DELETE FROM `spell_script_names` WHERE `spell_id` = 115310 AND `ScriptName` = 'spell_monk_revival';
DELETE FROM `spell_script_names` WHERE `spell_id` IN (124682, 227345) AND `ScriptName` = 'spell_monk_enveloping_mist_dome';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(116092, 'spell_monk_afterlife'),
(157411, 'spell_monk_windwalking'),
(216519, 'spell_monk_celestial_fortune'),
(228287, 'spell_monk_mark_of_the_crane'),
(116847, 'spell_monk_rushing_jade_wind'),
(122783, 'spell_monk_diffuse_magic'),
(116670, 'spell_monk_vivify'),
(162530, 'spell_monk_refreshing_jade_wind_heal'),
(115313, 'spell_monk_jade_serpent_statue'),
(115175, 'spell_monk_soothing_mist_channel'),
(191837, 'spell_monk_essence_font'),
(101545, 'spell_monk_flying_serpent_kick_start'),
(115310, 'spell_monk_revival'),
(124682, 'spell_monk_enveloping_mist_dome'),
(227345, 'spell_monk_enveloping_mist_dome');

-- Proc auras restricted to the spells their tooltip names (one script class, registered under several names)
--  196607 Eye of the Tiger (Tiger Palm), 196736 Blackout Combo (Blackout Strike), 196730 Special Delivery and
--  214372 Brew-Stache (Ironskin / Purifying Brew), 213161 Swift as a Coursing River (the three brews),
--  213340 Fortification (Fortifying Brew), 216913 Fortune Turned (Effuse), 199640 Celestial Breath (Thunder Focus Tea)
DELETE FROM `spell_script_names` WHERE `spell_id` = 196607 AND `ScriptName` = 'spell_monk_eye_of_the_tiger';
DELETE FROM `spell_script_names` WHERE `spell_id` = 196736 AND `ScriptName` = 'spell_monk_blackout_combo';
DELETE FROM `spell_script_names` WHERE `spell_id` = 196730 AND `ScriptName` = 'spell_monk_special_delivery_proc';
DELETE FROM `spell_script_names` WHERE `spell_id` = 214372 AND `ScriptName` = 'spell_monk_brew_stache';
DELETE FROM `spell_script_names` WHERE `spell_id` = 213161 AND `ScriptName` = 'spell_monk_swift_as_a_coursing_river';
DELETE FROM `spell_script_names` WHERE `spell_id` = 213340 AND `ScriptName` = 'spell_monk_fortification';
DELETE FROM `spell_script_names` WHERE `spell_id` = 216913 AND `ScriptName` = 'spell_monk_fortune_turned';
DELETE FROM `spell_script_names` WHERE `spell_id` = 199640 AND `ScriptName` = 'spell_monk_celestial_breath';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(196607, 'spell_monk_eye_of_the_tiger'),
(196736, 'spell_monk_blackout_combo'),
(196730, 'spell_monk_special_delivery_proc'),
(214372, 'spell_monk_brew_stache'),
(213161, 'spell_monk_swift_as_a_coursing_river'),
(213340, 'spell_monk_fortification'),
(216913, 'spell_monk_fortune_turned'),
(199640, 'spell_monk_celestial_breath');

-- Talents, honor talents and artifact traits with a spell of their own
--  196734 Special Delivery: the keg lands on one enemy
--  199888 The Mists of Sheilun: heal when the buff runs out
--  216113 / 216161 Way of the Crane: heal the three nearest allies for a share of damage done
--  222029 Strike of the Windlord / 242387 Thunderfist: stacks per enemy struck, one used per discharge
DELETE FROM `spell_script_names` WHERE `spell_id` = 196734 AND `ScriptName` = 'spell_monk_special_delivery';
DELETE FROM `spell_script_names` WHERE `spell_id` = 199888 AND `ScriptName` = 'spell_monk_the_mists_of_sheilun';
DELETE FROM `spell_script_names` WHERE `spell_id` = 216113 AND `ScriptName` = 'spell_monk_way_of_the_crane';
DELETE FROM `spell_script_names` WHERE `spell_id` = 216161 AND `ScriptName` = 'spell_monk_way_of_the_crane_heal';
DELETE FROM `spell_script_names` WHERE `spell_id` = 222029 AND `ScriptName` = 'spell_monk_strike_of_the_windlord_thunderfist';
DELETE FROM `spell_script_names` WHERE `spell_id` = 242387 AND `ScriptName` = 'spell_monk_thunderfist';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(196734, 'spell_monk_special_delivery'),
(199888, 'spell_monk_the_mists_of_sheilun'),
(216113, 'spell_monk_way_of_the_crane'),
(216161, 'spell_monk_way_of_the_crane_heal'),
(222029, 'spell_monk_strike_of_the_windlord_thunderfist'),
(242387, 'spell_monk_thunderfist');
