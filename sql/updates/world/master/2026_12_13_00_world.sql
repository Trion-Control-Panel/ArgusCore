-- Mogu'shan Vaults (map 1008): instance, boss and trash scripts (src/server/scripts/Pandaria/MogushanVault)
INSERT INTO `instance_template` (`map`, `parent`, `script`) VALUES (1008, 870, 'instance_mogu_shan_vault') ON DUPLICATE KEY UPDATE `script`=VALUES(`script`);

-- ---- boss_stone_guard ----
-- Mogu'shan Vaults: The Stone Guard

-- Creature scripts (the reference left the Cobalt Guardian unbound)
UPDATE `creature_template` SET `ScriptName`='boss_stone_guard_controller' WHERE `entry`=60089;
UPDATE `creature_template` SET `ScriptName`='boss_stone_guard_guardian' WHERE `entry` IN (59915, 60043, 60047, 60051);
UPDATE `creature_template` SET `ScriptName`='npc_stone_guard_cobalt_mine' WHERE `entry`=65803;
UPDATE `creature_template` SET `ScriptName`='npc_stone_guard_living_crystal' WHERE `entry` IN (60304, 60306, 60307, 60308);
UPDATE `creature_template` SET `ScriptName`='npc_stone_guard_tiling_creature' WHERE `entry`=62026;

-- Spell scripts (also drop the reference core's names, which are not used here)
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN (
(115852, 'spell_petrification'),
(116006, 'spell_petrification'),
(116036, 'spell_petrification'),
(116057, 'spell_petrification'),
(130395, 'spell_jasper_chains'),
(130404, 'spell_jasper_chains_damage'),
(116541, 'spell_energized_tiles'),
(116235, 'at_amethyst_pool'),
(115852, 'spell_stone_guard_petrification'),
(116006, 'spell_stone_guard_petrification'),
(116036, 'spell_stone_guard_petrification'),
(116057, 'spell_stone_guard_petrification'),
(130395, 'spell_stone_guard_jasper_chains'),
(130404, 'spell_stone_guard_jasper_chains_damage'),
(116541, 'spell_stone_guard_energized_tiles'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(115852, 'spell_stone_guard_petrification'),
(116006, 'spell_stone_guard_petrification'),
(116036, 'spell_stone_guard_petrification'),
(116057, 'spell_stone_guard_petrification'),
(130395, 'spell_stone_guard_jasper_chains'),
(130404, 'spell_stone_guard_jasper_chains_damage'),
(116541, 'spell_stone_guard_energized_tiles');

-- Guardian emotes: petrification (one coloured line per guardian) and the Overload warning
DELETE FROM `creature_text` WHERE `CreatureID` IN (59915, 60043, 60047, 60051);
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `SoundPlayType`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(59915, 0, 0, '|TInterface\\Icons\\inv_misc_qirajicrystal_02.blp:20|t |c00F19C88%s|r begins to petrify all players!', 41, 0, 100, 0, 0, 0, 0, 59700, 3, 'Jasper Guardian - Jasper Petrification'),
(59915, 1, 0, '%s is about to Overload!', 41, 0, 100, 0, 0, 0, 0, 61726, 3, 'Jasper Guardian - 85 energy'),
(60043, 0, 0, '|TInterface\\Icons\\inv_misc_qirajicrystal_03.blp:20|t |c0093F8D1%s|r begins to petrify all players!', 41, 0, 100, 0, 0, 0, 0, 59699, 3, 'Jade Guardian - Jade Petrification'),
(60043, 1, 0, '%s is about to Overload!', 41, 0, 100, 0, 0, 0, 0, 61726, 3, 'Jade Guardian - 85 energy'),
(60047, 0, 0, '|TInterface\\Icons\\inv_misc_qirajicrystal_05.blp:20|t |c00C3B7EA%s|r begins to petrify all players!', 41, 0, 100, 0, 0, 0, 0, 59701, 3, 'Amethyst Guardian - Amethyst Petrification'),
(60047, 1, 0, '%s is about to Overload!', 41, 0, 100, 0, 0, 0, 0, 61726, 3, 'Amethyst Guardian - 85 energy'),
(60051, 0, 0, '|TInterface\\Icons\\inv_misc_qirajicrystal_04.blp:20|t |c0091D0F8%s|r begins to petrify all players!', 41, 0, 100, 0, 0, 0, 0, 59698, 3, 'Cobalt Guardian - Cobalt Petrification'),
(60051, 1, 0, '%s is about to Overload!', 41, 0, 100, 0, 0, 0, 0, 61726, 3, 'Cobalt Guardian - 85 energy');

-- Heroic Living Crystals: clicking one gives its Living aura (the script then tops it up to full stacks)
DELETE FROM `npc_spellclick_spells` WHERE (`npc_entry`, `spell_id`) IN ((60304, 116199), (60306, 116301), (60307, 116304), (60308, 116322));
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`, `user_type`) VALUES
(60304, 116199, 3, 0),
(60306, 116301, 3, 0),
(60307, 116304, 3, 0),
(60308, 116322, 3, 0);

-- Amethyst Pool (116235 creates areatrigger 465): sphere of 3.5 yards, the radius the reference script used
-- (the client has no shape data; calibrate in game). Custom template id = the spell id.
DELETE FROM `areatrigger_template` WHERE `Id`=116235 AND `IsCustom`=1;
INSERT INTO `areatrigger_template` (`Id`, `IsCustom`, `Flags`, `ActionSetId`, `ActionSetFlags`, `VerifiedBuild`) VALUES
(116235, 1, 0, 0, 0, 0);
-- 465 is the client's create-properties id of spell 116235: keep a recorded row if the DB already has one, only add it when missing
INSERT IGNORE INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `Flags`, `AnimId`, `Speed`, `DecalPropertiesId`, `SpellForVisuals`, `Shape`, `ShapeData0`, `ShapeData1`, `ScriptName`, `VerifiedBuild`) VALUES
(465, 0, 116235, 1, 0, -1, 1, 0, NULL, 0, 3.5, 3.5, 'at_stone_guard_amethyst_pool', 0);
UPDATE `areatrigger_create_properties` SET `ScriptName`='at_stone_guard_amethyst_pool' WHERE `Id`=465 AND `IsCustom`=0;

-- ---- boss_feng ----
-- Feng the Accursed and his adds
UPDATE `creature_template` SET `ScriptName`='boss_feng' WHERE `entry`=60009;
UPDATE `creature_template` SET `ScriptName`='npc_feng_lightning_charge' WHERE `entry`=60241;
UPDATE `creature_template` SET `ScriptName`='npc_feng_wildfire_spark' WHERE `entry`=60438;
UPDATE `creature_template` SET `ScriptName`='npc_feng_siphoning_shield' WHERE `entry`=60627;
UPDATE `creature_template` SET `ScriptName`='npc_feng_soul_fragment' WHERE `entry`=60781;

-- Feng spell scripts (also clears the reference core's names for the same spells)
DELETE FROM `spell_script_names` WHERE `spell_id` IN (115817, 116040, 116365, 116417, 116434, 116583, 116711, 116784, 116816, 116821, 118300, 118302, 118304, 118305, 118307, 118308, 118471, 118530, 132296, 132297, 132298) AND `ScriptName` IN ('spell_feng_nullification_barrier', 'spell_nullification_barrier', 'at_nullification_barrier', 'spell_feng_epicenter', 'spell_mogu_epicenter', 'spell_feng_arcane_velocity', 'spell_mogu_arcane_velocity', 'spell_feng_single_target', 'spell_feng_arcane_resonance', 'spell_mogu_arcane_resonance', 'spell_feng_wildfire_spark_explosion', 'spell_mogu_wildfire_spark', 'spell_draw_flame', 'spell_wildfire_spark', 'spell_feng_wildfire_infusion', 'spell_mogu_wildfire_infusion', 'spell_feng_wildfire_infusion_stacks', 'spell_wildfire_infusion_stacks', 'spell_feng_reversal', 'spell_mogu_inversion', 'spell_feng_spirit_bolt', 'spell_spirit_bolt');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(115817, 'spell_feng_nullification_barrier'),
(116040, 'spell_feng_epicenter'),
(116365, 'spell_feng_arcane_velocity'),
(116417, 'spell_feng_single_target'),
(116434, 'spell_feng_arcane_resonance'),
(116583, 'spell_feng_wildfire_spark_explosion'),
(116784, 'spell_feng_single_target'),
(116816, 'spell_feng_wildfire_infusion'),
(116821, 'spell_feng_wildfire_infusion_stacks'),
(118300, 'spell_feng_reversal'),
(118302, 'spell_feng_reversal'),
(118304, 'spell_feng_reversal'),
(118305, 'spell_feng_reversal'),
(118307, 'spell_feng_reversal'),
(118308, 'spell_feng_reversal'),
(118471, 'spell_feng_reversal'),
(118530, 'spell_feng_spirit_bolt'),
(132296, 'spell_feng_reversal'),
(132297, 'spell_feng_reversal'),
(132298, 'spell_feng_reversal');

-- Draw Flame (116711) effect 2 pulls the Wildfire Sparks only
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceGroup`=4 AND `SourceEntry`=116711;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `Comment`) VALUES
(13, 4, 116711, 0, 0, 31, 0, 3, 60438, 0, 0, 'Feng - Draw Flame targets Wildfire Spark');

-- ---- boss_garajal ----
-- Mogu'shan Vaults: Gara'jal the Spiritbinder

-- Creature scripts
UPDATE `creature_template` SET `ScriptName`='boss_garajal' WHERE `entry`=60143;
UPDATE `creature_template` SET `ScriptName`='npc_garajal_ghost' WHERE `entry`=61140;
UPDATE `creature_template` SET `ScriptName`='npc_garajal_spirit_totem' WHERE `entry`=60240;
UPDATE `creature_template` SET `ScriptName`='npc_garajal_shadowy_minion' WHERE `entry` IN (60184, 60940);
UPDATE `creature_template` SET `ScriptName`='npc_garajal_severer_of_souls' WHERE `entry`=62003;
UPDATE `creature_template` SET `ScriptName`='npc_garajal_player_mirror_image' WHERE `entry`=60266;
UPDATE `creature_template` SET `ScriptName`='npc_garajal_spirit_totem_intro' WHERE `entry` IN (60512, 60513);

-- Spell scripts (also drop the reference core's names, which are not used here)
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN (
(118469, 'spell_final_destination'),
(120715, 'spell_soul_back'),
(122151, 'spell_voodoo_doll'),
(116161, 'spell_garajal_crossed_over'),
(116161, 'spell_garajal_crossed_over_aura'),
(116260, 'spell_garajal_crossed_over_aura'),
(120715, 'spell_garajal_return_soul'),
(118469, 'spell_garajal_final_destination'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(116161, 'spell_garajal_crossed_over'),
(116161, 'spell_garajal_crossed_over_aura'),
(116260, 'spell_garajal_crossed_over_aura'),
(120715, 'spell_garajal_return_soul'),
(118469, 'spell_garajal_final_destination');

-- Gara'jal and his ghost
DELETE FROM `creature_text` WHERE `CreatureID` IN (60143, 61140);
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(60143, 0, 0, 'It be dyin'' time, now!', 14, 0, 100, 0, 0, 29080, 63317, 0, 'Garajal - Aggro'),
(60143, 1, 0, 'OH HO HO! Dat had ta hurt.', 14, 0, 100, 0, 0, 29090, 63318, 0, 'Garajal - Slay'),
(60143, 1, 1, 'OUCH! Eh-heheheh.', 14, 0, 100, 0, 0, 29091, 63319, 0, 'Garajal - Slay'),
(60143, 1, 2, 'Spirits be praised!', 14, 0, 100, 0, 0, 29092, 63320, 0, 'Garajal - Slay'),
(60143, 2, 0, 'Now you done made me angry!', 14, 0, 100, 14, 0, 29087, 59872, 0, 'Garajal - Frenzy'),
(60143, 3, 0, 'Enough! Off to de spirit world wit'' ya!', 14, 0, 100, 0, 0, 29089, 60598, 0, 'Garajal - Banishment'),
(60143, 4, 0, '|TInterface\\Icons\\inv_misc_idol_02.blp:20|tGara''jal selects random players to become |cFFFF0000|Hspell:122151|h[Voodoo Dolls]|h|r!', 41, 0, 100, 0, 0, 0, 65370, 0, 'Garajal - Voodoo Dolls emote'),
(60143, 5, 0, 'You are a |cFFFF0000|Hspell:122151|h[Voodoo Doll]|h|r! Damage you take is copied to the other Voodoo Dolls in your raid!', 42, 0, 100, 0, 0, 0, 65371, 0, 'Garajal - Voodoo Doll whisper'),
(60143, 6, 0, '|TInterface\\Icons\\spell_nature_agitatingtotem.blp:20|tGara''jal summons a Spirit Totem. Use it to |cFFFF0000|Hspell:116161|h[Cross Over]|h|r to the Spirit World!', 41, 0, 100, 0, 0, 0, 66277, 0, 'Garajal - Spirit Totem emote'),
(60143, 7, 0, '|TInterface\\Icons\\spell_nature_agitatingtotem.blp:20|tGara''jal summons a Spirit Totem. Use it to |cFFFF0000|Hspell:116260|h[Cross Over]|h|r to the Spirit World!', 41, 0, 100, 0, 0, 0, 66278, 0, 'Garajal - Spirit Totem emote (Raid Finder)'),
(60143, 8, 0, '|TInterface\\Icons\\ability_druid_challangingroar.blp:20|tGara''jal casts |cFFFF0000|Hspell:117752|h[Frenzy]|h|r!', 41, 0, 100, 0, 0, 0, 65382, 0, 'Garajal - Frenzy emote'),
(60143, 9, 0, '|TInterface\\Icons\\inv_enchant_voidsphere.blp:20|tGara''jal has |cFFFF0000|Hspell:116727|h[Banished]|h|r you to the Spirit World completely! You and your allies must defeat all Severers of Souls to return to the real world.', 42, 0, 100, 0, 0, 0, 65373, 0, 'Garajal - Banishment whisper'),
(60143, 10, 0, 'You have |cFFFF0000|Hspell:116161|h[Crossed Over]|h|r to the Spirit World! You or an ally must heal your spirit to 90% health within 30 seconds or else you will perish!', 42, 0, 100, 0, 0, 0, 65378, 0, 'Garajal - Crossed Over whisper'),
(60143, 11, 0, '|TInterface\\Icons\\ability_shaman_astralshift.blp:20|tYour spirit has been healed sufficiently to return to its body in the real world! Use your |cFFFF0000|Hspell:120715|h[Revitalized Spirit]|h|r action button to save your spirit!', 42, 0, 100, 0, 0, 0, 65376, 0, 'Garajal - Revitalized Spirit whisper'),
(61140, 0, 0, 'Bah! Bested by de likes of you! What a shame for a Zandalari Priest ta endure.', 14, 0, 100, 0, 0, 29082, 60653, 0, 'Garajal ghost - Death 1'),
(61140, 1, 0, 'But it ain''t no ting. Take your trinkets; you''ll be needin'' dem.', 14, 0, 100, 0, 0, 29083, 60654, 0, 'Garajal ghost - Death 2'),
(61140, 2, 0, 'I be goin'' now; time ta find a new home for me soul.', 14, 0, 100, 0, 0, 29084, 60655, 0, 'Garajal ghost - Death 3'),
(61140, 3, 0, 'Death be a doorway, an'' time a window; I''ll be back! AH-HAHAHAHAHAH!', 14, 0, 100, 0, 0, 29085, 60656, 0, 'Garajal ghost - Death 4');

-- ---- boss_spirit_kings ----
-- Mogu'shan Vaults - The Spirit Kings (boss_spirit_kings.cpp)

-- Controller, the four kings, Pinning Arrow and Undying Shadows (Flanking Mogu 60847 is driven by the controller, no script)
UPDATE `creature_template` SET `ScriptName`='boss_spirit_kings_controller' WHERE `entry`=60984;
UPDATE `creature_template` SET `ScriptName`='boss_spirit_kings' WHERE `entry` IN (60701, 60708, 60709, 60710);
UPDATE `creature_template` SET `ScriptName`='npc_spirit_kings_pinning_arrow' WHERE `entry`=60958;
UPDATE `creature_template` SET `ScriptName`='npc_spirit_kings_undying_shadow' WHERE `entry`=60731;

-- Spell scripts (reference names were generic: spell_massive_attacks, spell_volley, ...)
DELETE FROM `spell_script_names` WHERE `spell_id` IN (117921, 118094, 118105, 118106, 118145, 117708, 117558) AND `ScriptName` IN
('spell_massive_attacks', 'spell_volley', 'spell_pinned_down', 'spell_maddening_shout', 'spell_coalescing_shadow',
 'spell_spirit_kings_massive_attacks', 'spell_spirit_kings_volley', 'spell_spirit_kings_pinned_down', 'spell_spirit_kings_maddening_shout',
 'spell_spirit_kings_coalescing_shadows');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(117921, 'spell_spirit_kings_massive_attacks'),
(118094, 'spell_spirit_kings_volley'),
(118105, 'spell_spirit_kings_volley'),
(118106, 'spell_spirit_kings_volley'),
(118145, 'spell_spirit_kings_pinned_down'),
(117708, 'spell_spirit_kings_maddening_shout'),
(117558, 'spell_spirit_kings_coalescing_shadows');

-- ---- boss_elegon ----
-- Elegon: creature and gameobject scripts
UPDATE `creature_template` SET `ScriptName`='boss_elegon' WHERE `entry`=60410;
UPDATE `creature_template` SET `ScriptName`='npc_elegon_empyreal_focus' WHERE `entry`=60776;
UPDATE `creature_template` SET `ScriptName`='npc_elegon_celestial_protector' WHERE `entry`=60793;
UPDATE `creature_template` SET `ScriptName`='npc_elegon_cosmic_spark' WHERE `entry`=62618;
UPDATE `creature_template` SET `ScriptName`='npc_elegon_energy_charge' WHERE `entry`=60913;
UPDATE `creature_template` SET `ScriptName`='npc_elegon_infinite_energy' WHERE `entry`=65293;
UPDATE `gameobject_template` SET `ScriptName`='go_elegon_celestial_control_console' WHERE `entry`=211650;

-- Elegon: spell scripts
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN (
(127785, 'spell_elegon_spawn_flash'),
(127783, 'spell_elegon_spawn_flash'),
(127781, 'spell_elegon_spawn_flash'),
(118313, 'spell_elegon_radiating_energies'),
(122741, 'spell_elegon_radiating_energies'),
(119360, 'spell_elegon_draw_power'),
(124967, 'spell_elegon_draw_power'),
(116994, 'spell_elegon_unstable_energy'),
(129711, 'spell_elegon_total_annihilation'),
(117914, 'spell_elegon_total_annihilation_damage'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(127785, 'spell_elegon_spawn_flash'),
(127783, 'spell_elegon_spawn_flash'),
(127781, 'spell_elegon_spawn_flash'),
(118313, 'spell_elegon_radiating_energies'),
(122741, 'spell_elegon_radiating_energies'),
(119360, 'spell_elegon_draw_power'),
(124967, 'spell_elegon_draw_power'),
(116994, 'spell_elegon_unstable_energy'),
(129711, 'spell_elegon_total_annihilation'),
(117914, 'spell_elegon_total_annihilation_damage');

-- Elegon: implicit targets. Area "entry" effects are limited to players so they do not hit Elegon's own adds
-- (an Empyreal Focus hit by Unstable Energy would count as discharged); the grip jump and Overloaded go to Elegon.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry` IN (116997, 118299, 127362, 132222, 117945, 129724, 116989, 117220);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(13, 1, 116997, 0, 0, 31, 0, 4, 0, 0, 0, 0, 0, '', 'Unstable Energy - players'),
(13, 1, 118299, 0, 0, 31, 0, 4, 0, 0, 0, 0, 0, '', 'Discharge - players'),
(13, 3, 127362, 0, 0, 31, 0, 4, 0, 0, 0, 0, 0, '', 'Grasping Energy Tendrils - players'),
(13, 7, 132222, 0, 0, 31, 0, 4, 0, 0, 0, 0, 0, '', 'Destabilizing Energies - players'),
(13, 3, 117945, 0, 0, 31, 0, 4, 0, 0, 0, 0, 0, '', 'Arcing Energy - players'),
(13, 1, 129724, 0, 0, 31, 0, 3, 60410, 0, 0, 0, 0, '', 'Grasping Energy Tendrils jump - target Elegon'),
(13, 1, 116989, 0, 0, 31, 0, 3, 60410, 0, 0, 0, 0, '', 'Overloaded missile - target Elegon'),
(13, 1, 117220, 0, 0, 31, 0, 3, 60410, 0, 0, 0, 0, '', 'Overloaded - target Elegon');

-- ---- boss_will_of_emperor ----
-- Will of the Emperor: script bindings
UPDATE `creature_template` SET `ScriptName`='boss_jin_qin_xi' WHERE `entry` IN (60399, 60400);
UPDATE `creature_template` SET `ScriptName`='mob_woe_add_generic' WHERE `entry` IN (60396, 60397, 60398);
UPDATE `creature_template` SET `ScriptName`='mob_woe_titan_spark' WHERE `entry`=60480;
UPDATE `creature_template` SET `ScriptName`='mob_ancient_mogu_machine' WHERE `entry`=60648;
UPDATE `gameobject_template` SET `ScriptName`='go_ancient_control_console' WHERE `entry`=211584;

-- Will of the Emperor: drop the reference cores' bindings of spell scripts that were not ported (they only re-applied their own aura)
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN
((116550, 'spell_energizing_smash'), (116556, 'spell_energizing_visual'), (116605, 'spell_energized'), (116779, 'spell_titan_gas'),
(116818, 'spell_magnetized_qin'), (116968, 'spell_arc_visual'), (117006, 'spell_devastating_arc'), (117195, 'spell_magnetized_jan'),
(117485, 'spell_impeding_thrust'), (118165, 'spell_terracota_spawn'), (118327, 'spell_titan_gas2'), (127732, 'spell_cosmetic_lightning'));

-- Will of the Emperor: spell scripts
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN
((127732, 'spell_woe_cosmetic_lightning'), (116550, 'spell_woe_energizing_smash'), (116819, 'spell_woe_magnetic_pull'), (117194, 'spell_woe_magnetic_pull'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(127732, 'spell_woe_cosmetic_lightning'),
(116550, 'spell_woe_energizing_smash'),
(116819, 'spell_woe_magnetic_pull'),
(117194, 'spell_woe_magnetic_pull');

-- Will of the Emperor: Ancient Mogu Machine voice lines and raid boss emotes
DELETE FROM `creature_text` WHERE `CreatureID`=60648;
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(60648, 0, 0, 'The Endless Army will crush the Emperor''s foes.', 14, 0, 100, 0, 0, 29017, 61486, 3, 'Ancient Mogu Machine - activation'),
(60648, 1, 0, 'The Emperor''s Rage echoes through the hills.', 14, 0, 100, 0, 0, 29018, 61487, 3, 'Ancient Mogu Machine - Emperor''s Rage'),
(60648, 2, 0, 'The Emperor''s Strength grips this land with fists of iron.', 14, 0, 100, 0, 0, 29019, 61488, 3, 'Ancient Mogu Machine - Emperor''s Strength'),
(60648, 3, 0, 'The Emperor''s Courage burns everlasting.', 14, 0, 100, 0, 0, 29020, 61489, 3, 'Ancient Mogu Machine - Emperor''s Courage'),
(60648, 4, 0, 'The Emperor''s Breath abates.', 14, 0, 100, 0, 0, 29021, 61490, 3, 'Ancient Mogu Machine - Titan Gas starts'),
(60648, 5, 0, 'The Emperor''s Breath is regained.', 14, 0, 100, 0, 0, 29022, 61491, 3, 'Ancient Mogu Machine - Titan Gas ends'),
(60648, 6, 0, 'The Emperor''s Will dominates all it beholds.', 14, 0, 100, 0, 0, 29023, 61492, 3, 'Ancient Mogu Machine - Jan-xi and Qin-xi appear'),
(60648, 7, 0, 'The machine hums to life!  Get to the lower level!', 41, 0, 100, 0, 0, 0, 60536, 3, 'Ancient Mogu Machine - activation emote'),
(60648, 8, 0, 'Two titanic constructs appear in the large alcoves!', 41, 0, 100, 0, 0, 0, 66347, 3, 'Ancient Mogu Machine - Jan-xi and Qin-xi emote'),
(60648, 9, 0, 'The Emperor''s Strength appears in the alcoves!', 41, 0, 100, 0, 0, 0, 66158, 3, 'Ancient Mogu Machine - Emperor''s Strength emote'),
(60648, 10, 0, 'The Emperor''s Courage appears in the alcoves!', 41, 0, 100, 0, 0, 0, 66160, 3, 'Ancient Mogu Machine - Emperor''s Courage emote'),
(60648, 11, 0, 'The Ancient Mogu Machine breaks down! |cFFFF0000|Hspell:116779|h[Titan Gas]|h|r floods the room!', 41, 0, 100, 0, 0, 0, 60539, 3, 'Ancient Mogu Machine - Titan Gas emote'),
(60648, 12, 0, 'The Ancient Mogu Machine goes into overdrive! |cFFFF0000|Hspell:116779|h[Titan Gas]|h|r floods the room!', 41, 0, 100, 0, 0, 0, 60540, 3, 'Ancient Mogu Machine - Titan Gas emote (heroic)');

-- ---- mogu_shan_vault ----
-- Mogu'shan Vaults trash, Lorewalker Cho and the Spirit Kings pre-event (mogu_shan_vault.cpp)
UPDATE `creature_template` SET `ScriptName`='npc_msv_cursed_mogu_sculpture' WHERE `entry` IN (61334, 61989);
UPDATE `creature_template` SET `ScriptName`='npc_msv_enormous_stone_quilen' WHERE `entry`=64183;
UPDATE `creature_template` SET `ScriptName`='npc_msv_stone_quilen' WHERE `entry`=60576;
UPDATE `creature_template` SET `ScriptName`='npc_msv_zandalari_skullcharger' WHERE `entry`=60375;
UPDATE `creature_template` SET `ScriptName`='npc_msv_spirit_kings_intro' WHERE `entry` IN (61250, 61341, 61345, 61347, 61421, 61423, 61427, 61429);
UPDATE `creature_template` SET `ScriptName`='npc_msv_lorewalker_cho' WHERE `entry`=61348;
UPDATE `creature_template` SET `ScriptName`='npc_msv_mogu_secret_keeper' WHERE `entry`=61131;
UPDATE `creature_template` SET `ScriptName`='npc_msv_mogu_warden' WHERE `entry` IN (64061, 64947, 64063);
UPDATE `creature_template` SET `ScriptName`='npc_msv_mogu_engine_keeper' WHERE `entry`=64068;

-- Ghost Essence wakes the bronze sculptures, Petrification turns a target to stone at 100 stacks
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN (
(120764, 'spell_msv_ghost_essence'),
(125092, 'spell_msv_petrification'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(120764, 'spell_msv_ghost_essence'),
(125092, 'spell_msv_petrification');

-- Ghost Essence only hits the bronze Cursed Mogu Sculptures
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceGroup`=1 AND `SourceEntry`=120764;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(13, 1, 120764, 0, 0, 31, 0, 3, 61334, 0, 0, 0, 0, '', 'Ghost Essence - target Cursed Mogu Sculpture');

-- Lorewalker Cho (groups 9, 27 and 28 are said by boss_feng and boss_elegon; group 3 has no user)
DELETE FROM `creature_text` WHERE `CreatureID`=61348;
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(61348, 0, 0, 'The ancient vaults of the mogu, untouched by time for thousands of years, who knows what secrets await?', 12, 0, 100, 0, 0, 30198, 65168, 0, 'Lorewalker Cho - intro'),
(61348, 1, 0, 'Many young Pandaren warriors have vanished into this...tomb. Have your wits about you.', 12, 0, 100, 0, 0, 30199, 65170, 0, 'Lorewalker Cho - entrance'),
(61348, 2, 0, 'The mogu held considerable power over the stones of the earth. Their magic lingers on, even centuries later.', 12, 0, 100, 0, 0, 30178, 65171, 0, 'Lorewalker Cho - waiting for the Stone Guard'),
(61348, 4, 0, 'That was close!', 12, 0, 100, 0, 0, 30180, 65173, 0, 'Lorewalker Cho - Stone Guard defeated'),
(61348, 5, 0, 'The door mechanism seems to have activated with the demise of the guardians. I fear what we may find within.', 12, 0, 100, 0, 0, 30181, 65174, 0, 'Lorewalker Cho - leaving the Stone Guard room'),
(61348, 6, 0, 'We seem to have awakened a spirit of some kind.', 12, 0, 100, 0, 0, 30193, 65175, 0, 'Lorewalker Cho - bronze sculptures defeated'),
(61348, 7, 0, 'So the stories were true...', 12, 0, 100, 0, 0, 30194, 65176, 0, 'Lorewalker Cho - sculpture line defeated'),
(61348, 8, 0, 'We have disturbed what should not have been disturbed. He cannot be free to escape this prison! You must destroy him!', 12, 0, 100, 0, 0, 30195, 65177, 0, 'Lorewalker Cho - waiting for Feng'),
(61348, 9, 0, 'Feng the Accursed was betrayed by four emperors of the mogu, his body destroyed each time, only to rise again.', 12, 0, 100, 0, 0, 30196, 65178, 0, 'Lorewalker Cho - Feng defeated'),
(61348, 10, 0, 'This is not the last we have seen of Feng...', 12, 0, 100, 0, 0, 30197, 65180, 0, 'Lorewalker Cho - after Feng'),
(61348, 11, 0, 'The Zandalari, ancient allies of the mogu! They must seek the legendary weapon within the depths of the Vaults!', 12, 0, 100, 0, 0, 30209, 65181, 0, 'Lorewalker Cho - Zandalari engaged'),
(61348, 12, 0, 'I am sorry I did not tell you earlier! These vaults house a weapon of unimaginable power! Stop them!', 12, 0, 100, 0, 0, 30208, 65188, 0, 'Lorewalker Cho - Zandalari defeated'),
(61348, 13, 0, 'Ah, the ancient Vaults of the Kings of Mogu''shan. What might this button do...?', 12, 0, 100, 0, 0, 30176, 60833, 0, 'Lorewalker Cho - Spirit Kings pre-event'),
(61348, 14, 0, 'Look here! It''s the history of Zian of the Endless Shadow, a powerful sorcerer who kept the kingdoms in check through terror and darkness.', 12, 0, 100, 0, 0, 30207, 60728, 0, 'Lorewalker Cho - Zian'),
(61348, 15, 0, 'This looks to be the record of Qiang the Merciless, a great conqueror who ruled his vassals with an iron fist!', 12, 0, 100, 0, 0, 31529, 60857, 0, 'Lorewalker Cho - Qiang'),
(61348, 16, 0, 'I''ve heard tales of this one: Subetai the Swift, well known as a masterful archer and genius thief. He stole from the rich, and kept everything for himself.', 12, 0, 100, 0, 0, 30177, 60861, 0, 'Lorewalker Cho - Subetai'),
(61348, 17, 0, 'What is this? I''ve heard nothing of this emperor. Meng the Demented? According to these texts, Meng was the most foul and maniacal ruler to ever abuse the imperial throne.', 12, 0, 100, 0, 0, 31528, 60865, 0, 'Lorewalker Cho - Meng'),
(61348, 18, 0, 'A secret passage has opened beneath the platform, this way!', 12, 0, 100, 0, 0, 30200, 65190, 0, 'Lorewalker Cho - secret passage'),
(61348, 19, 0, 'Look at the dust along the floor, these dark halls have not seen footfalls for many centuries.', 12, 0, 100, 0, 0, 30201, 65191, 0, 'Lorewalker Cho - dusty halls'),
(61348, 20, 0, 'Once, the mogu enslaved all of the races of Pandaria, and bent them to their nefarious will.', 12, 0, 100, 0, 0, 30202, 65192, 0, 'Lorewalker Cho - Secret-Keepers ahead'),
(61348, 21, 0, 'These Jinyu have been locked in an eternity of servitude.', 12, 0, 100, 0, 0, 30203, 65193, 0, 'Lorewalker Cho - Secret-Keepers engaged'),
(61348, 22, 0, 'I hear a faint humming. It is coming from this direction!', 12, 0, 100, 0, 0, 30204, 65194, 0, 'Lorewalker Cho - Secret-Keepers defeated'),
(61348, 23, 0, 'This room pulses with energy, but feels unlike any we have seen so far.', 12, 0, 100, 0, 0, 30182, 65991, 0, 'Lorewalker Cho - Elegon guardians ahead'),
(61348, 24, 0, 'Fascinating, I have never heard tales of anything like this. The mogu hide their secrets well.', 12, 0, 100, 0, 0, 30183, 65992, 0, 'Lorewalker Cho - Elegon room'),
(61348, 25, 0, 'This seems to be a terminal controlling the device. Let''s see here...', 12, 0, 100, 0, 0, 30184, 65993, 0, 'Lorewalker Cho - console'),
(61348, 26, 0, 'Magnificent! It talks! This seems beyond what we thought the mogu were capable of.', 12, 0, 100, 0, 0, 30185, 66000, 0, 'Lorewalker Cho - Elegon intro'),
(61348, 27, 0, 'Oh dear...this could get messy. I will observe from a safer distance!', 12, 0, 100, 0, 0, 30186, 66001, 0, 'Lorewalker Cho - Elegon engaged'),
(61348, 28, 0, 'The machine has been destroyed, and so the mogu''s power weakens.', 12, 0, 100, 0, 0, 30187, 66005, 0, 'Lorewalker Cho - Elegon defeated'),
(61348, 29, 0, 'These discs look familiar, but I cannot place their origin.', 12, 0, 100, 0, 0, 30188, 66007, 0, 'Lorewalker Cho - discs 1'),
(61348, 30, 0, 'They call to me, the discs...I must...', 12, 0, 100, 0, 0, 30189, 66008, 0, 'Lorewalker Cho - discs 2'),
(61348, 31, 0, 'I...I see everything clearly now.', 12, 0, 100, 0, 0, 30190, 66009, 0, 'Lorewalker Cho - discs 3'),
(61348, 32, 0, 'The Titans! It would seem the mogu salvaged and repurposed ancient Titan technology to advance their empire!', 12, 0, 100, 0, 0, 30191, 66010, 0, 'Lorewalker Cho - discs 4'),
(61348, 33, 0, 'We must go, we are not done yet.', 12, 0, 100, 0, 0, 30192, 66011, 0, 'Lorewalker Cho - discs 5'),
(61348, 34, 0, 'Astounding! An actual, functional Mogu construct machine.', 12, 0, 100, 0, 0, 31809, 65197, 0, 'Lorewalker Cho - machine 1'),
(61348, 35, 0, 'We cannot allow this to fall into the wrong hands.', 12, 0, 100, 0, 0, 31810, 65198, 0, 'Lorewalker Cho - machine 2'),
(61348, 36, 0, 'An endless army of soulless abominations...I shudder to think of the violence that would erupt from such a machine.', 12, 0, 100, 0, 0, 31811, 65199, 0, 'Lorewalker Cho - machine 3'),
(61348, 37, 0, 'You must destroy it. Here, now, before any harm can come to Pandaria.', 12, 0, 100, 0, 0, 31812, 65200, 0, 'Lorewalker Cho - machine 4'),
(61348, 38, 0, 'Turn the machine on, I will lock the door behind you.', 12, 0, 100, 0, 0, 31813, 65201, 0, 'Lorewalker Cho - machine 5'),
(61348, 39, 0, 'May the great crane guide your steps.', 12, 0, 100, 0, 0, 31814, 65202, 0, 'Lorewalker Cho - Will of the Emperor started'),
(61348, 40, 0, 'It is done, then. Yet...how many of these machines are hidden beneath the earth? How much do we not know about the dark secrets of the mogu?', 12, 0, 100, 0, 0, 30205, 65195, 0, 'Lorewalker Cho - epilogue 1'),
(61348, 41, 0, 'I fear that our war against our ancient enemies is still far from over.', 12, 0, 100, 0, 0, 30206, 65196, 0, 'Lorewalker Cho - epilogue 2');
