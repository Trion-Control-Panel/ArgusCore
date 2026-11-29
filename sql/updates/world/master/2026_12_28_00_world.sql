-- Shaman spell scripts (spell_shaman.cpp): bindings for the 7.3.5 spell ids.

-- Scripts removed from the core. Each of them either doubled something the client data already does or could never run:
--   spell_sha_fury_of_air (197211): SpellPower.db2 drains 3 Maelstrom per second (ManaPerSecond), the script drained 5 more
--   spell_sha_resonance_effect (202192): the aura is a native SPELL_AURA_PERIODIC_ENERGIZE, the script added 1 more per tick
--   spell_sha_chain_lightning_crash_lightning (188443): needs Crash Lightning, which no spec with this Chain Lightning has
--   spell_sha_molten_assault (60103): gated on talent 334033, which is not a 7.3.5 spell
--   spell_sha_lava_lash (60103): Flametongue bonus that 7.3.5 Lava Lash does not have (tested 160098, a creature aura)
DELETE FROM `spell_script_names` WHERE `spell_id`=197211 AND `ScriptName`='spell_sha_fury_of_air';
DELETE FROM `spell_script_names` WHERE `spell_id`=202192 AND `ScriptName`='spell_sha_resonance_effect';
DELETE FROM `spell_script_names` WHERE `spell_id`=188443 AND `ScriptName`='spell_sha_chain_lightning_crash_lightning';
DELETE FROM `spell_script_names` WHERE `spell_id`=60103 AND `ScriptName`='spell_sha_molten_assault';
DELETE FROM `spell_script_names` WHERE `spell_id`=60103 AND `ScriptName`='spell_sha_lava_lash';

-- Deluge (200076): "Chain Heal heals for an additional $s1% ..." - not Healing Wave (77472) or Healing Surge (8004)
DELETE FROM `spell_script_names` WHERE `spell_id`=77472 AND `ScriptName`='spell_sha_deluge';
DELETE FROM `spell_script_names` WHERE `spell_id`=8004 AND `ScriptName`='spell_sha_deluge';

-- Earthgrab: the script belongs on the root pulse (64695, the spell that hits units), not on the totem summon (51485),
-- whose EFFECT_0 is a dummy at a destination
DELETE FROM `spell_script_names` WHERE `spell_id`=51485 AND `ScriptName`='spell_sha_earthgrab';
DELETE FROM `spell_script_names` WHERE `spell_id`=64695 AND `ScriptName`='spell_sha_earthgrab';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(64695, 'spell_sha_earthgrab');

-- Scripts that were bound to ids of later expansions only (285452/285466 do not exist in 7.3.5): Lava Burst always
-- crits on a Flame Shocked target, and Lava Burst Overload deals the reduced Elemental Overload damage
DELETE FROM `spell_script_names` WHERE `spell_id` IN (51505, 77451) AND `ScriptName`='spell_sha_lava_crit_chance';
DELETE FROM `spell_script_names` WHERE `spell_id`=77451 AND `ScriptName`='spell_sha_mastery_elemental_overload_proc';
DELETE FROM `spell_script_names` WHERE `spell_id`=117014 AND `ScriptName`='spell_sha_elemental_blast';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(51505, 'spell_sha_lava_crit_chance'),
(77451, 'spell_sha_lava_crit_chance'),
(77451, 'spell_sha_mastery_elemental_overload_proc'),
(117014, 'spell_sha_elemental_blast');

-- New scripts
DELETE FROM `spell_script_names` WHERE `spell_id`=8042 AND `ScriptName`='spell_sha_earth_shock';
DELETE FROM `spell_script_names` WHERE `spell_id`=187837 AND `ScriptName`='spell_sha_enhancement_lightning_bolt';
DELETE FROM `spell_script_names` WHERE `spell_id`=188389 AND `ScriptName`='spell_sha_flame_shock';
DELETE FROM `spell_script_names` WHERE `spell_id`=194084 AND `ScriptName`='spell_sha_flametongue';
DELETE FROM `spell_script_names` WHERE `spell_id`=196840 AND `ScriptName`='spell_sha_frost_shock';
DELETE FROM `spell_script_names` WHERE `spell_id`=215864 AND `ScriptName`='spell_sha_rainfall';
DELETE FROM `spell_script_names` WHERE `spell_id` IN (17364, 60103) AND `ScriptName`='spell_sha_rainfall_extend';
DELETE FROM `spell_script_names` WHERE `spell_id`=215871 AND `ScriptName`='spell_sha_healing_rain_target_limit';
DELETE FROM `spell_script_names` WHERE `spell_id`=16196 AND `ScriptName`='spell_sha_resurgence';
DELETE FROM `spell_script_names` WHERE `spell_id`=192249 AND `ScriptName`='spell_sha_storm_elemental';
DELETE FROM `spell_script_names` WHERE `spell_id`=197995 AND `ScriptName`='spell_sha_wellspring';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(8042, 'spell_sha_earth_shock'),                   -- Earth Shock: damage follows the Maelstrom spent
(187837, 'spell_sha_enhancement_lightning_bolt'),  -- Lightning Bolt (Enhancement): Overcharge
(188389, 'spell_sha_flame_shock'),                 -- Flame Shock (Elemental): duration follows the Maelstrom spent
(194084, 'spell_sha_flametongue'),                 -- Flametongue: extra Fire damage on weapon attacks
(196840, 'spell_sha_frost_shock'),                 -- Frost Shock: damage and duration follow the Maelstrom spent
(215864, 'spell_sha_rainfall'),                    -- Rainfall: periodic heal at the target location
(17364, 'spell_sha_rainfall_extend'),              -- Stormstrike extends Rainfall
(60103, 'spell_sha_rainfall_extend'),              -- Lava Lash extends Rainfall
(215871, 'spell_sha_healing_rain_target_limit'),   -- Rainfall heal: up to 6 injured allies, like Healing Rain
(16196, 'spell_sha_resurgence'),                   -- Resurgence: mana back on direct heal crits
(192249, 'spell_sha_storm_elemental'),             -- Storm Elemental: the cast is a dummy, 157299 summons
(197995, 'spell_sha_wellspring');                  -- Wellspring: the cast is a dummy, 198117 heals each ally hit
