-- Rogue spell script bindings (7.3.5 client data pass)

-- Run Through (2098) is Outlaw's Eviscerate: same "damage per combo point" script, it was only bound to 196819
-- True Bearing (193359) is Restless Blades with a bigger amount ("an additional 1 sec per combo point")
-- Stealth 115191 replaces 1784 for rogues with Subterfuge (108208, SPELL_AURA_OVERRIDE_ACTIONBAR_SPELLS) and
-- needs the same scripts; 115192 is the Subterfuge grace period that 115191 leaves behind
DELETE FROM `spell_script_names` WHERE (`spell_id`=2098 AND `ScriptName`='spell_rog_eviscerate')
    OR (`spell_id`=193359 AND `ScriptName`='spell_rog_restless_blades')
    OR (`spell_id`=115191 AND `ScriptName` IN ('spell_rog_stealth', 'spell_rog_shadow_focus'))
    OR (`spell_id`=115192 AND `ScriptName`='spell_rog_subterfuge');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(2098, 'spell_rog_eviscerate'),
(193359, 'spell_rog_restless_blades'),
(115191, 'spell_rog_stealth'),
(115191, 'spell_rog_shadow_focus'),
(115192, 'spell_rog_subterfuge');

-- New scripts: Combat Potency, Seal Fate, Elaborate Planning, Nightblade
DELETE FROM `spell_script_names` WHERE (`spell_id`=35551 AND `ScriptName`='spell_rog_combat_potency')
    OR (`spell_id`=14190 AND `ScriptName`='spell_rog_seal_fate')
    OR (`spell_id`=193640 AND `ScriptName`='spell_rog_elaborate_planning')
    OR (`spell_id`=195452 AND `ScriptName`='spell_rog_nightblade');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(35551, 'spell_rog_combat_potency'),
(14190, 'spell_rog_seal_fate'),
(193640, 'spell_rog_elaborate_planning'),
(195452, 'spell_rog_nightblade');

-- Scripts removed from spell_rogue.cpp:
-- spell_rog_night_terrors was a later-expansion talent (Shuriken Storm snare) keyed on 206760, which in 7.3.5 is
--   the snare of Nightblade itself (now cast by spell_rog_nightblade)
-- spell_rog_prey_on_the_weak cast the passive talent 131511 on the stunned enemy; in 7.3.5 the talent is three
--   SPELL_AURA_ADD_FLAT_MODIFIER effects on the damage taken effect of Kidney Shot / Cheap Shot / Gouge, no script
DELETE FROM `spell_script_names` WHERE (`spell_id`=197835 AND `ScriptName`='spell_rog_night_terrors')
    OR (`spell_id` IN (408, 1833) AND `ScriptName`='spell_rog_prey_on_the_weak');

-- Bindings these fixes rely on that predate the 7.x update history (only visible in the 3.3.5/4.3.4/6.x archives):
-- asserted again so the scripts are certain to run
DELETE FROM `spell_script_names` WHERE (`spell_id`=1784 AND `ScriptName`='spell_rog_stealth')
    OR (`spell_id`=11327 AND `ScriptName`='spell_rog_vanish_aura')
    OR (`spell_id`=32645 AND `ScriptName`='spell_rog_envenom')
    OR (`spell_id`=196819 AND `ScriptName`='spell_rog_eviscerate');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(1784, 'spell_rog_stealth'),
(11327, 'spell_rog_vanish_aura'),
(32645, 'spell_rog_envenom'),
(196819, 'spell_rog_eviscerate');
