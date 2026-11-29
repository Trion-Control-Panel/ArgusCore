-- Death Knight, round 2: bindings for the abilities added in spell_dk.cpp and pet_dk.cpp.

-- Chill Streak (honor talent): the ability itself (204160) and the spell that picks the next victim
-- (204165) had no script, so the chain never started. 204199 and 204167 were bound already.
DELETE FROM `spell_script_names` WHERE `spell_id` = 204160 AND `ScriptName` = 'spell_dk_chill_streak_cast';
DELETE FROM `spell_script_names` WHERE `spell_id` = 204165 AND `ScriptName` = 'spell_dk_chill_streak_bounce';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(204160, 'spell_dk_chill_streak_cast'),
(204165, 'spell_dk_chill_streak_bounce');

-- Death and Decay damage (52212): Tremble Before Me. Bonestorm damage (196528): the heal follows the
-- damage. Obliterate main hand strike (222024): Abomination's Might. Remorseless Winter (196770):
-- Frozen Center.
DELETE FROM `spell_script_names` WHERE `spell_id` = 52212 AND `ScriptName` = 'spell_dk_death_and_decay_damage';
DELETE FROM `spell_script_names` WHERE `spell_id` = 196528 AND `ScriptName` = 'spell_dk_bonestorm_damage';
DELETE FROM `spell_script_names` WHERE `spell_id` = 222024 AND `ScriptName` = 'spell_dk_obliterate_damage';
DELETE FROM `spell_script_names` WHERE `spell_id` = 196770 AND `ScriptName` = 'spell_dk_remorseless_winter';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(52212, 'spell_dk_death_and_decay_damage'),
(196528, 'spell_dk_bonestorm_damage'),
(222024, 'spell_dk_obliterate_damage'),
(196770, 'spell_dk_remorseless_winter');

-- Inexorable Assault: the talent (253593), its 1 sec ticker (253594) and the stacking buff (253595).
DELETE FROM `spell_script_names` WHERE `spell_id` = 253593 AND `ScriptName` = 'spell_dk_inexorable_assault';
DELETE FROM `spell_script_names` WHERE `spell_id` = 253594 AND `ScriptName` = 'spell_dk_inexorable_assault_periodic';
DELETE FROM `spell_script_names` WHERE `spell_id` = 253595 AND `ScriptName` = 'spell_dk_inexorable_assault_buff';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(253593, 'spell_dk_inexorable_assault'),
(253594, 'spell_dk_inexorable_assault_periodic'),
(253595, 'spell_dk_inexorable_assault_buff');

-- Bloodworms: critical strike condition of the talent (195679) and the burst heal (197509).
DELETE FROM `spell_script_names` WHERE `spell_id` = 195679 AND `ScriptName` = 'spell_dk_bloodworms';
DELETE FROM `spell_script_names` WHERE `spell_id` = 197509 AND `ScriptName` = 'spell_dk_bloodworm_burst';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(195679, 'spell_dk_bloodworms'),
(197509, 'spell_dk_bloodworm_burst');

-- Dark Arbiter: Shadow Empowerment (211947) only goes to the caster's Val'kyr, and her Val'kyr Strike
-- (198715) is scaled by it.
DELETE FROM `spell_script_names` WHERE `spell_id` = 211947 AND `ScriptName` = 'spell_dk_shadow_empowerment';
DELETE FROM `spell_script_names` WHERE `spell_id` = 198715 AND `ScriptName` = 'spell_dk_valkyr_strike';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(211947, 'spell_dk_shadow_empowerment'),
(198715, 'spell_dk_valkyr_strike');

-- Abilities of the Risen Ally and of the abomination: all eight are dummy effects that cast the real
-- spell, or its Dark Transformation counterpart. Infected Claws rides on Claw and Cleaver.
DELETE FROM `spell_script_names` WHERE `spell_id` = 47468 AND `ScriptName` IN ('spell_dk_pet_claw', 'spell_dk_infected_claws');
DELETE FROM `spell_script_names` WHERE `spell_id` = 47481 AND `ScriptName` = 'spell_dk_pet_gnaw';
DELETE FROM `spell_script_names` WHERE `spell_id` = 47482 AND `ScriptName` = 'spell_dk_pet_leap';
DELETE FROM `spell_script_names` WHERE `spell_id` = 47484 AND `ScriptName` = 'spell_dk_pet_huddle';
DELETE FROM `spell_script_names` WHERE `spell_id` = 212333 AND `ScriptName` IN ('spell_dk_pet_cleaver', 'spell_dk_infected_claws');
DELETE FROM `spell_script_names` WHERE `spell_id` = 212336 AND `ScriptName` = 'spell_dk_pet_smash';
DELETE FROM `spell_script_names` WHERE `spell_id` = 212384 AND `ScriptName` = 'spell_dk_pet_protective_bile';
DELETE FROM `spell_script_names` WHERE `spell_id` = 212468 AND `ScriptName` = 'spell_dk_pet_hook';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(47468, 'spell_dk_pet_claw'),
(47468, 'spell_dk_infected_claws'),
(47481, 'spell_dk_pet_gnaw'),
(47482, 'spell_dk_pet_leap'),
(47484, 'spell_dk_pet_huddle'),
(212333, 'spell_dk_pet_cleaver'),
(212333, 'spell_dk_infected_claws'),
(212336, 'spell_dk_pet_smash'),
(212384, 'spell_dk_pet_protective_bile'),
(212468, 'spell_dk_pet_hook');

-- Minions without an AI: Val'kyr Battlemaiden (100876, Dark Arbiter), Risen Skulker (99541, All Will
-- Serve) and Bloodworm (99773). Only rows that have no script yet are touched.
UPDATE `creature_template` SET `ScriptName` = 'npc_pet_dk_valkyr_battlemaiden' WHERE `entry` = 100876 AND `ScriptName` = '';
UPDATE `creature_template` SET `ScriptName` = 'npc_pet_dk_risen_skulker' WHERE `entry` = 99541 AND `ScriptName` = '';
UPDATE `creature_template` SET `ScriptName` = 'npc_pet_dk_bloodworm' WHERE `entry` = 99773 AND `ScriptName` = '';

-- Procs whose condition is a spell named in the tooltip (the aura's proc flags and chance are client
-- data): Blood Feast, Rattling Bones and Mirror Ball (artifact traits), Avalanche (talent), Delirium
-- and Pandemic (honor talents). Pandemic's damage spell (199799) only hits diseased enemies and
-- refreshes the diseases.
DELETE FROM `spell_script_names` WHERE `spell_id` = 192548 AND `ScriptName` = 'spell_dk_blood_feast';
DELETE FROM `spell_script_names` WHERE `spell_id` = 192557 AND `ScriptName` = 'spell_dk_rattling_bones';
DELETE FROM `spell_script_names` WHERE `spell_id` = 189180 AND `ScriptName` = 'spell_dk_mirror_ball';
DELETE FROM `spell_script_names` WHERE `spell_id` = 207142 AND `ScriptName` = 'spell_dk_avalanche';
DELETE FROM `spell_script_names` WHERE `spell_id` = 233396 AND `ScriptName` = 'spell_dk_delirium';
DELETE FROM `spell_script_names` WHERE `spell_id` = 199724 AND `ScriptName` = 'spell_dk_pandemic';
DELETE FROM `spell_script_names` WHERE `spell_id` = 199799 AND `ScriptName` = 'spell_dk_pandemic_damage';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(192548, 'spell_dk_blood_feast'),
(192557, 'spell_dk_rattling_bones'),
(189180, 'spell_dk_mirror_ball'),
(207142, 'spell_dk_avalanche'),
(233396, 'spell_dk_delirium'),
(199724, 'spell_dk_pandemic'),
(199799, 'spell_dk_pandemic_damage');

-- Blood Shield (77535): Unending Thirst (artifact trait) lasts as long as the shield.
-- Blood for Blood (233411, honor talent): the health sacrifice.
DELETE FROM `spell_script_names` WHERE `spell_id` = 77535 AND `ScriptName` = 'spell_dk_blood_shield';
DELETE FROM `spell_script_names` WHERE `spell_id` = 233411 AND `ScriptName` = 'spell_dk_blood_for_blood';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(77535, 'spell_dk_blood_shield'),
(233411, 'spell_dk_blood_for_blood');
