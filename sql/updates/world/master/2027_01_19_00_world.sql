-- Rogue, second pass: abilities, artifact traits and honor talents that had no script (7.3.5 client data)

-- Open items of the first pass
DELETE FROM `spell_script_names` WHERE (`spell_id`=22482 AND `ScriptName`='spell_rog_blade_flurry_damage')
    OR (`spell_id`=703 AND `ScriptName`='spell_rog_garrote')
    OR (`spell_id` IN (703, 1943, 154953) AND `ScriptName`='spell_rog_bleed')
    OR (`spell_id`=154953 AND `ScriptName`='spell_rog_internal_bleeding')
    OR (`spell_id`=200806 AND `ScriptName`='spell_rog_exsanguinate')
    OR (`spell_id`=137619 AND `ScriptName`='spell_rog_marked_for_death')
    OR (`spell_id`=152150 AND `ScriptName`='spell_rog_death_from_above')
    OR (`spell_id`=178070 AND `ScriptName`='spell_rog_death_from_above_strike')
    OR (`spell_id`=2983 AND `ScriptName`='spell_rog_sprint')
    OR (`spell_id`=245751 AND `ScriptName`='spell_rog_sprint_rank_2')
    OR (`spell_id`=245752 AND `ScriptName`='spell_rog_sprint_water_walk');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(22482, 'spell_rog_blade_flurry_damage'), -- Blade Flurry copy: do not chain back to the enemy that was struck
(703, 'spell_rog_garrote'), -- Garrote: silence from Stealth (rank 2, 231719 -> 1330), Thuggee (196861)
(703, 'spell_rog_bleed'), -- Bleeds that Exsanguinate speeds up
(1943, 'spell_rog_bleed'),
(154953, 'spell_rog_bleed'),
(154953, 'spell_rog_internal_bleeding'), -- Internal Bleeding: damage per combo point of the Kidney Shot
(200806, 'spell_rog_exsanguinate'), -- Exsanguinate
(137619, 'spell_rog_marked_for_death'), -- Marked for Death: cooldown reset when the target dies
(152150, 'spell_rog_death_from_above'), -- Death from Above: finishing move after the whirl
(178070, 'spell_rog_death_from_above_strike'),
(2983, 'spell_rog_sprint'), -- Sprint: Maneuverability (honor talent 197000)
(245751, 'spell_rog_sprint_rank_2'), -- Sprint (Rank 2): the water walking aura is only cast by Sprint
(245752, 'spell_rog_sprint_water_walk');

-- Abilities that cast what a passive adds to them
DELETE FROM `spell_script_names` WHERE (`spell_id`=36554 AND `ScriptName`='spell_rog_shadowstep')
    OR (`spell_id`=79140 AND `ScriptName`='spell_rog_vendetta')
    OR (`spell_id`=192432 AND `ScriptName`='spell_rog_from_the_shadows')
    OR (`spell_id`=13750 AND `ScriptName`='spell_rog_adrenaline_rush')
    OR (`spell_id`=202895 AND `ScriptName`='spell_rog_blunderbuss')
    OR (`spell_id`=202822 AND `ScriptName`='spell_rog_greed_damage')
    OR (`spell_id`=198097 AND `ScriptName`='spell_rog_creeping_venom')
    OR (`spell_id`=197051 AND `ScriptName`='spell_rog_mind_numbing_poison')
    OR (`spell_id` IN (2094, 199743) AND `ScriptName`='spell_rog_cheap_tricks');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(36554, 'spell_rog_shadowstep'), -- Shadowstep: Shadow Swiftness (192422), Intent to Kill (197007), Silhouette (197899)
(79140, 'spell_rog_vendetta'), -- Vendetta: Urge to Kill (192384), From the Shadows (192428)
(192432, 'spell_rog_from_the_shadows'),
(13750, 'spell_rog_adrenaline_rush'), -- Adrenaline Rush: Blurred Time (202769), Loaded Dice (238139)
(202895, 'spell_rog_blunderbuss'), -- Blunderbuss: ends the Pistol Shot override 202848
(202822, 'spell_rog_greed_damage'), -- Greed: heal per target hit
(198097, 'spell_rog_creeping_venom'), -- Creeping Venom: refreshed while the target moves
(197051, 'spell_rog_mind_numbing_poison'), -- Mind-numbing Poison: damage when the victim casts
(2094, 'spell_rog_cheap_tricks'), -- Cheap Tricks (212035): miss chance debuff after Blind / Parley
(199743, 'spell_rog_cheap_tricks');

-- Artifact traits and honor talents: proc auras with their own handler
DELETE FROM `spell_script_names` WHERE (`spell_id`=192424 AND `ScriptName`='spell_rog_surge_of_toxins')
    OR (`spell_id`=238138 AND `ScriptName`='spell_rog_sinister_circulation')
    OR (`spell_id`=202665 AND `ScriptName`='spell_rog_curse_of_the_dreadblades')
    OR (`spell_id`=202755 AND `ScriptName`='spell_rog_deception')
    OR (`spell_id`=202820 AND `ScriptName`='spell_rog_greed')
    OR (`spell_id`=197604 AND `ScriptName`='spell_rog_embrace_of_darkness')
    OR (`spell_id`=209781 AND `ScriptName`='spell_rog_shadow_nova')
    OR (`spell_id`=209835 AND `ScriptName`='spell_rog_akaaris_soul')
    OR (`spell_id`=213981 AND `ScriptName`='spell_rog_cold_blood')
    OR (`spell_id`=206317 AND `ScriptName`='spell_rog_unfair_advantage');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(192424, 'spell_rog_surge_of_toxins'),
(238138, 'spell_rog_sinister_circulation'),
(202665, 'spell_rog_curse_of_the_dreadblades'),
(202755, 'spell_rog_deception'),
(202820, 'spell_rog_greed'),
(197604, 'spell_rog_embrace_of_darkness'),
(209781, 'spell_rog_shadow_nova'),
(209835, 'spell_rog_akaaris_soul'),
(213981, 'spell_rog_cold_blood'),
(206317, 'spell_rog_unfair_advantage');

-- Artifact traits and honor talents: proc auras restricted to the ability their tooltip names
-- (client data gives proc flags and the triggered spell only, so they fired for every ability with those flags)
DELETE FROM `spell_script_names` WHERE (`spell_id`=202628 AND `ScriptName`='spell_rog_blademaster')
    OR (`spell_id`=192923 AND `ScriptName`='spell_rog_blood_of_the_assassinated')
    OR (`spell_id`=209752 AND `ScriptName`='spell_rog_boarding_party')
    OR (`spell_id`=212035 AND `ScriptName`='spell_rog_cheap_tricks_pistol_shot')
    OR (`spell_id`=238102 AND `ScriptName`='spell_rog_dense_concoction')
    OR (`spell_id`=197239 AND `ScriptName`='spell_rog_energetic_stabbing')
    OR (`spell_id`=238140 AND `ScriptName`='spell_rog_feeding_frenzy')
    OR (`spell_id`=202533 AND `ScriptName`='spell_rog_ghostly_shell')
    OR (`spell_id`=202753 AND `ScriptName`='spell_rog_hidden_blade')
    OR (`spell_id`=197610 AND `ScriptName`='spell_rog_second_shuriken')
    OR (`spell_id`=198265 AND `ScriptName`='spell_rog_take_your_cut');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(202628, 'spell_rog_blademaster'), -- Riposte
(192923, 'spell_rog_blood_of_the_assassinated'), -- Rupture
(209752, 'spell_rog_boarding_party'), -- Between the Eyes
(212035, 'spell_rog_cheap_tricks_pistol_shot'), -- Between the Eyes
(238102, 'spell_rog_dense_concoction'), -- Crimson Vial
(197239, 'spell_rog_energetic_stabbing'), -- Backstab, Gloomblade, Shadowstrike, Cheap Shot
(238140, 'spell_rog_feeding_frenzy'), -- Goremaw's Bite
(202533, 'spell_rog_ghostly_shell'), -- Cloak of Shadows
(202753, 'spell_rog_hidden_blade'), -- Ambush
(197610, 'spell_rog_second_shuriken'), -- Shuriken Storm
(198265, 'spell_rog_take_your_cut'); -- Roll the Bones, Slice and Dice

-- Proc flags that do not fit the damage class of the ability (Vendetta, Adrenaline Rush): the ability's script
-- casts the triggered spell, the passive itself must not proc from anything else
DELETE FROM `spell_script_names` WHERE (`spell_id` IN (192384, 192428, 202769, 238139) AND `ScriptName`='spell_rog_no_proc');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(192384, 'spell_rog_no_proc'), -- Urge to Kill
(192428, 'spell_rog_no_proc'), -- From the Shadows
(202769, 'spell_rog_no_proc'), -- Blurred Time
(238139, 'spell_rog_no_proc'); -- Loaded Dice
