-- Warrior, missing abilities: script bindings.

-- New scripts.
DELETE FROM `spell_script_names` WHERE (`spell_id` = 184362 AND `ScriptName` = 'spell_warr_battle_scars')
    OR (`spell_id` = 213857 AND `ScriptName` = 'spell_warr_battle_trance')
    OR (`spell_id` = 213871 AND `ScriptName` = 'spell_warr_bodyguard')
    OR (`spell_id` = 845 AND `ScriptName` = 'spell_warr_cleave')
    OR (`spell_id` = 209567 AND `ScriptName` = 'spell_warr_corrupted_blood_of_zakajz')
    OR (`spell_id` = 5308 AND `ScriptName` = 'spell_warr_execute_fury')
    OR (`spell_id` = 217956 AND `ScriptName` = 'spell_warr_execute_fury')
    OR (`spell_id` = 52174 AND `ScriptName` = 'spell_warr_heroic_leap_damage')
    OR (`spell_id` = 222944 AND `ScriptName` = 'spell_warr_inspiring_presence_heal')
    OR (`spell_id` = 188778 AND `ScriptName` = 'spell_warr_might_of_the_vrykul')
    OR (`spell_id` = 200986 AND `ScriptName` = 'spell_warr_odyns_champion')
    OR (`spell_id` = 205545 AND `ScriptName` = 'spell_warr_odyns_fury_cast')
    OR (`spell_id` = 119938 AND `ScriptName` = 'spell_warr_overpower_driver')
    OR (`spell_id` = 238076 AND `ScriptName` = 'spell_warr_pulse_of_battle')
    OR (`spell_id` = 85288 AND `ScriptName` = 'spell_warr_raging_blow')
    OR (`spell_id` = 198912 AND `ScriptName` = 'spell_warr_shield_bash')
    OR (`spell_id` = 23920 AND `ScriptName` = 'spell_warr_spell_reflection')
    OR (`spell_id` = 209541 AND `ScriptName` = 'spell_warr_touch_of_zakajz')
    OR (`spell_id` = 1680 AND `ScriptName` = 'spell_warr_whirlwind_arms');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(184362, 'spell_warr_battle_scars'),               -- Enrage: Battle Scars (Fury artifact trait) health buff
(213857, 'spell_warr_battle_trance'),              -- Battle Trance (honor talent)
(213871, 'spell_warr_bodyguard'),                  -- Bodyguard (honor talent): range check, Shield Slam reset
(845, 'spell_warr_cleave'),                        -- Cleave: Rank 2 Whirlwind buff, One Against Many, Void Cleave
(209567, 'spell_warr_corrupted_blood_of_zakajz'),  -- Corrupted Blood of Zakajz buff: Shadow damage over time
(5308, 'spell_warr_execute_fury'),                 -- Execute (Fury): off-hand strike
(217956, 'spell_warr_execute_fury'),               -- Execute (Fury, Death Row honor talent)
(52174, 'spell_warr_heroic_leap_damage'),          -- Heroic Leap landing: Warpath stun, Tactical Advance
(222944, 'spell_warr_inspiring_presence_heal'),    -- Inspiring Presence heal: only the member it was cast for
(188778, 'spell_warr_might_of_the_vrykul'),        -- Might of the Vrykul (Protection artifact trait)
(200986, 'spell_warr_odyns_champion'),             -- Odyn's Champion buff: abilities shorten cooldowns
(205545, 'spell_warr_odyns_fury_cast'),            -- Odyn's Fury: Death and Glory (Fury artifact trait)
(119938, 'spell_warr_overpower_driver'),           -- Overpower driver: not from Overpower itself
(238076, 'spell_warr_pulse_of_battle'),            -- Pulse of Battle (Fury artifact trait)
(85288, 'spell_warr_raging_blow'),                 -- Raging Blow: Endless Rage (honor talent) refreshes Enrage
(198912, 'spell_warr_shield_bash'),                -- Shield Bash (honor talent): reset against a casting target
(23920, 'spell_warr_spell_reflection'),            -- Spell Reflection: Reflective Plating (Protection artifact trait)
(209541, 'spell_warr_touch_of_zakajz'),            -- Touch of Zakajz (Arms artifact trait)
(1680, 'spell_warr_whirlwind_arms');               -- Whirlwind (Arms): spends the Cleave buff

-- Bladestorm 227847 is a native periodic trigger of 50622; the two scripts that redirected it through 222634
-- were removed from spell_warrior.cpp.
DELETE FROM `spell_script_names` WHERE `spell_id` = 227847 AND `ScriptName` = 'spell_warr_bladestorm';
DELETE FROM `spell_script_names` WHERE `spell_id` = 222634 AND `ScriptName` = 'spell_warr_bladestorm_new';
