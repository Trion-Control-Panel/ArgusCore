-- Paladin spell pass, round 2: spell_script_names.
-- Last Defender (203791, 'spell_pal_last_defender') and the Blessed Hammer passive (229976,
-- 'spell_pal_blessed_hammer_absorb') keep the bindings of 2026_12_25_00: the scripts behind those names now do the work.

-- Open items of round 1.
DELETE FROM `spell_script_names` WHERE `spell_id` = 183425 AND `ScriptName` = 'spell_pal_devotion_aura';
DELETE FROM `spell_script_names` WHERE `spell_id` = 210320 AND `ScriptName` = 'spell_pal_devotion_aura_buff';
DELETE FROM `spell_script_names` WHERE `spell_id` = 204150 AND `ScriptName` = 'spell_pal_aegis_of_light';
DELETE FROM `spell_script_names` WHERE `spell_id` = 204335 AND `ScriptName` = 'spell_pal_aegis_of_light_buff';
DELETE FROM `spell_script_names` WHERE `spell_id` = 199448 AND `ScriptName` = 'spell_pal_ultimate_sacrifice';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(183425, 'spell_pal_devotion_aura'),                -- Devotion Aura (talent, on the paladin)
(210320, 'spell_pal_devotion_aura_buff'),           -- Devotion Aura (damage reduction on the allies)
(204150, 'spell_pal_aegis_of_light'),               -- Aegis of Light (channel)
(204335, 'spell_pal_aegis_of_light_buff'),          -- Aegis of Light (damage reduction on the allies)
(199448, 'spell_pal_ultimate_sacrifice');           -- Blessing of Sacrifice (Ultimate Sacrifice)

-- Baseline spells and talents.
DELETE FROM `spell_script_names` WHERE `spell_id` IN (19750, 82326) AND `ScriptName` = 'spell_pal_beacon_mana_refund';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(19750, 'spell_pal_beacon_mana_refund'),            -- Flash of Light: Beacon of Light (Rank 2)
(82326, 'spell_pal_beacon_mana_refund');            -- Holy Light: Beacon of Light (Rank 2)

-- Honor talents.
DELETE FROM `spell_script_names` WHERE `spell_id` = 246867 AND `ScriptName` = 'spell_pal_lawbringer_damage';
DELETE FROM `spell_script_names` WHERE `spell_id` = 210256 AND `ScriptName` = 'spell_pal_blessing_of_sanctuary';
DELETE FROM `spell_script_names` WHERE `spell_id` = 210378 AND `ScriptName` = 'spell_pal_darkest_before_the_dawn';
DELETE FROM `spell_script_names` WHERE `spell_id` = 199428 AND `ScriptName` = 'spell_pal_luminescence';
DELETE FROM `spell_script_names` WHERE `spell_id` = 199435 AND `ScriptName` = 'spell_pal_luminescence_heal';
DELETE FROM `spell_script_names` WHERE `spell_id` = 199441 AND `ScriptName` = 'spell_pal_avenging_light';
DELETE FROM `spell_script_names` WHERE `spell_id` = 216331 AND `ScriptName` = 'spell_pal_avenging_crusader';
DELETE FROM `spell_script_names` WHERE `spell_id` = 216371 AND `ScriptName` = 'spell_pal_avenging_crusader_heal';
DELETE FROM `spell_script_names` WHERE `spell_id` = 204914 AND `ScriptName` = 'spell_pal_divine_punisher';
DELETE FROM `spell_script_names` WHERE `spell_id` = 216855 AND `ScriptName` = 'spell_pal_guarded_by_the_light';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(246867, 'spell_pal_lawbringer_damage'),            -- Lawbringer (damage)
(210256, 'spell_pal_blessing_of_sanctuary'),        -- Blessing of Sanctuary
(210378, 'spell_pal_darkest_before_the_dawn'),      -- Darkest before the Dawn
(199428, 'spell_pal_luminescence'),                 -- Luminescence
(199435, 'spell_pal_luminescence_heal'),            -- Luminescence (heal)
(199441, 'spell_pal_avenging_light'),               -- Avenging Light
(216331, 'spell_pal_avenging_crusader'),            -- Avenging Crusader
(216371, 'spell_pal_avenging_crusader_heal'),       -- Avenging Crusader (heal of the allies)
(204914, 'spell_pal_divine_punisher'),              -- Divine Punisher
(216855, 'spell_pal_guarded_by_the_light');         -- Guarded by the Light: Flash of Light only

-- Artifact abilities and traits.
DELETE FROM `spell_script_names` WHERE `spell_id` = 205273 AND `ScriptName` = 'spell_pal_wake_of_ashes';
DELETE FROM `spell_script_names` WHERE `spell_id` = 200302 AND `ScriptName` = 'spell_pal_knight_of_the_silver_hand';
DELETE FROM `spell_script_names` WHERE `spell_id` = 200482 AND `ScriptName` = 'spell_pal_second_sunrise';
DELETE FROM `spell_script_names` WHERE `spell_id` = 200653 AND `ScriptName` = 'spell_pal_tyrs_deliverance';
DELETE FROM `spell_script_names` WHERE `spell_id` = 209341 AND `ScriptName` = 'spell_pal_painful_truths';
DELETE FROM `spell_script_names` WHERE `spell_id` = 209539 AND `ScriptName` = 'spell_pal_light_of_the_titans';
DELETE FROM `spell_script_names` WHERE `spell_id` = 209474 AND `ScriptName` = 'spell_pal_tyrs_enforcer';
DELETE FROM `spell_script_names` WHERE `spell_id` = 238133 AND `ScriptName` = 'spell_pal_blessed_stalwart';
DELETE FROM `spell_script_names` WHERE `spell_id` = 200373 AND `ScriptName` = 'spell_pal_vindicator';
DELETE FROM `spell_script_names` WHERE `spell_id` = 200430 AND `ScriptName` = 'spell_pal_protection_of_tyr';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(205273, 'spell_pal_wake_of_ashes'),                -- Wake of Ashes (stun, Ashes to Ashes)
(200302, 'spell_pal_knight_of_the_silver_hand'),    -- Knight of the Silver Hand
(200482, 'spell_pal_second_sunrise'),               -- Second Sunrise
(200653, 'spell_pal_tyrs_deliverance'),             -- Tyr's Deliverance (target selection)
(209341, 'spell_pal_painful_truths'),               -- Painful Truths: Ardent Defender only
(209539, 'spell_pal_light_of_the_titans'),          -- Light of the Titans: Light / Hand of the Protector only
(209474, 'spell_pal_tyrs_enforcer'),                -- Tyr's Enforcer: Avenger's Shield only
(238133, 'spell_pal_blessed_stalwart'),             -- Blessed Stalwart: Judgment only
(200373, 'spell_pal_vindicator'),                   -- Vindicator: Avenging Wrath only
(200430, 'spell_pal_protection_of_tyr');            -- Protection of Tyr: Aura Mastery only
