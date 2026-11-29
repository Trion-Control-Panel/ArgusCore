-- Warrior spell pass: script bindings.

-- New scripts.
DELETE FROM `spell_script_names` WHERE (`spell_id` = 18499 AND `ScriptName` = 'spell_warr_berserker_rage')
    OR (`spell_id` = 12292 AND `ScriptName` = 'spell_warr_bloodbath')
    OR (`spell_id` = 20243 AND `ScriptName` = 'spell_warr_devastate')
    OR (`spell_id` = 100130 AND `ScriptName` = 'spell_warr_furious_slash')
    OR (`spell_id` = 248621 AND `ScriptName` = 'spell_warr_in_for_the_kill')
    OR (`spell_id` = 198304 AND `ScriptName` = 'spell_warr_intercept')
    OR (`spell_id` = 203179 AND `ScriptName` = 'spell_warr_opportunity_strikes')
    OR (`spell_id` = 7384 AND `ScriptName` = 'spell_warr_overpower')
    OR (`spell_id` = 156287 AND `ScriptName` = 'spell_warr_ravager_damage')
    OR (`spell_id` = 6572 AND `ScriptName` = 'spell_warr_revenge')
    OR (`spell_id` = 202149 AND `ScriptName` = 'spell_warr_second_wind_damaged')
    OR (`spell_id` = 23922 AND `ScriptName` = 'spell_warr_shield_slam')
    OR (`spell_id` = 199658 AND `ScriptName` = 'spell_warr_whirlwind_damage_arms')
    OR (`spell_id` = 199850 AND `ScriptName` = 'spell_warr_whirlwind_damage_arms')
    OR (`spell_id` = 190411 AND `ScriptName` = 'spell_warr_whirlwind_fury');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(18499, 'spell_warr_berserker_rage'),          -- Berserker Rage: Enrage with Outburst
(12292, 'spell_warr_bloodbath'),               -- Bloodbath: bleed for 40% of damage dealt
(20243, 'spell_warr_devastate'),               -- Devastate: Shield Slam (Rank 2) reset roll
(100130, 'spell_warr_furious_slash'),          -- Furious Slash (Rank 2): Taste for Blood
(248621, 'spell_warr_in_for_the_kill'),        -- In For The Kill: only Colossus Smash / Warbreaker
(198304, 'spell_warr_intercept'),              -- Intercept (Protection's Charge): charge an enemy or intervene an ally
(203179, 'spell_warr_opportunity_strikes'),    -- Opportunity Strikes
(7384, 'spell_warr_overpower'),                -- Overpower: +60% critical strike chance
(156287, 'spell_warr_ravager_damage'),         -- Ravager damage: Rage for non-Protection
(6572, 'spell_warr_revenge'),                  -- Revenge: Vengeance, Best Served Cold, Shield Slam reset roll
(202149, 'spell_warr_second_wind_damaged'),    -- Second Wind "recently damaged" marker
(23922, 'spell_warr_shield_slam'),             -- Shield Slam: Heavy Repercussions
(199658, 'spell_warr_whirlwind_damage_arms'),  -- Whirlwind (Arms damage): Fervor of Battle
(199850, 'spell_warr_whirlwind_damage_arms'),
(190411, 'spell_warr_whirlwind_fury');         -- Whirlwind (Fury): consumes Wrecking Ball

-- Ravager is 152277 for Arms and 228920 for Protection (same effect layout); only 152277 was bound.
DELETE FROM `spell_script_names` WHERE `spell_id` = 228920 AND `ScriptName` = 'spell_warr_ravager_fury_prot';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(228920, 'spell_warr_ravager_fury_prot');

-- Scripts removed from spell_warrior.cpp (reasons are in the file next to each "Removed" note):
-- duplicate of the engine's own Rage-from-damage-taken for Protection
DELETE FROM `spell_script_names` WHERE `spell_id` = 71 AND `ScriptName` = 'spell_warr_defensive_stance';
-- SPELL_AURA_TRIGGER_SPELL_ON_POWER_AMOUNT is handled natively and never procs
DELETE FROM `spell_script_names` WHERE `spell_id` = 215571 AND `ScriptName` = 'spell_warr_frothing_berserker';
-- no proc data on the talent, now done from Shield Slam
DELETE FROM `spell_script_names` WHERE `spell_id` = 203177 AND `ScriptName` = 'spell_warr_heavy_repercussions';
-- SpellScript on a passive talent aura, now done from Intercept
DELETE FROM `spell_script_names` WHERE `spell_id` = 223657 AND `ScriptName` = 'spell_warr_safeguard';
-- OBS_MOD_HEALTH is already a percentage of max health
DELETE FROM `spell_script_names` WHERE `spell_id` = 202147 AND `ScriptName` = 'spell_warr_second_wind_heal';
-- the buff has no proc data, now consumed from Whirlwind
DELETE FROM `spell_script_names` WHERE `spell_id` = 215570 AND `ScriptName` = 'spell_warr_wrecking_ball_effect';
