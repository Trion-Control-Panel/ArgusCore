-- Grim Batol: bind the boss, add and spell scripts of the four encounters

-- Instance script
UPDATE `instance_template` SET `script`='instance_grim_batol' WHERE `map`=670;

-- General Umbriss and his Malignant Trogg / Trogg Dwellers (the old names have no script in this core)
UPDATE `creature_template` SET `ScriptName`='boss_general_umbriss' WHERE `entry`=39625;
UPDATE `creature_template` SET `ScriptName`='npc_umbriss_skardyn' WHERE `entry` IN (39984, 45467);

-- Forgemaster Throngus
UPDATE `creature_template` SET `ScriptName`='boss_forgemaster_throngus' WHERE `entry`=40177;

-- Drahga Shadowburner, Valiona and the Invoked Flaming Spirit
UPDATE `creature_template` SET `ScriptName`='boss_drahga_shadowburner' WHERE `entry`=40319;
UPDATE `creature_template` SET `ScriptName`='npc_drahga_valiona' WHERE `entry`=40320;
UPDATE `creature_template` SET `ScriptName`='npc_drahga_invoked_flaming_spirit' WHERE `entry`=40357;

-- Erudax and the Faceless Corruptors; Alexstrasza's Egg needs no script of its own
UPDATE `creature_template` SET `ScriptName`='boss_erudax' WHERE `entry`=40484;
UPDATE `creature_template` SET `ScriptName`='npc_erudax_faceless_corruptor' WHERE `entry` IN (40600, 48844);
UPDATE `creature_template` SET `ScriptName`='' WHERE `entry`=40486 AND `ScriptName`='mob_alexstraszas_eggs';

-- Spell scripts (the first three pairs are bindings to scripts that do not exist in this core)
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN (
(74846, 'spell_bleeding_wound'),
(74976, 'spell_disoriented_roar'),
(75071, 'spell_effect_fix'),
(74668, 'spell_umbriss_summon_blitz_trigger'),
(74640, 'spell_umbriss_summon_ground_siege_trigger'),
(74846, 'spell_umbriss_bleeding_wound'),
(74984, 'spell_throngus_force_cast_on_random_target'),
(74914, 'spell_throngus_force_cast_on_random_target'),
(74908, 'spell_throngus_personal_phalanx'),
(74981, 'spell_throngus_burning_dual_blades'),
(74976, 'spell_throngus_disorienting_roar'),
(75007, 'spell_throngus_encumbered'),
(75056, 'spell_throngus_impaling_slam'),
(75245, 'spell_drahga_burning_shadowbolt'),
(90945, 'spell_drahga_devouring_flames_aoe'),
(90949, 'spell_drahga_devouring_flames'),
(75656, 'spell_erudax_shadow_gale_trigger'),
(75692, 'spell_erudax_shadow_gale'),
(75694, 'spell_erudax_shadow_gale_aura'),
(75520, 'spell_erudax_twilight_corruption'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(74668, 'spell_umbriss_summon_blitz_trigger'),
(74640, 'spell_umbriss_summon_ground_siege_trigger'),
(74846, 'spell_umbriss_bleeding_wound'),
(74984, 'spell_throngus_force_cast_on_random_target'),
(74914, 'spell_throngus_force_cast_on_random_target'),
(74908, 'spell_throngus_personal_phalanx'),
(74981, 'spell_throngus_burning_dual_blades'),
(74976, 'spell_throngus_disorienting_roar'),
(75007, 'spell_throngus_encumbered'),
(75056, 'spell_throngus_impaling_slam'),
(75245, 'spell_drahga_burning_shadowbolt'),
(90945, 'spell_drahga_devouring_flames_aoe'),
(90949, 'spell_drahga_devouring_flames'),
(75656, 'spell_erudax_shadow_gale_trigger'),
(75692, 'spell_erudax_shadow_gale'),
(75694, 'spell_erudax_shadow_gale_aura'),
(75520, 'spell_erudax_twilight_corruption');

-- Implicit targets of the stalker, egg and corruptor spells; Modgud's Malice spreads to Umbriss and the Trogg Dwellers
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry` IN (74634, 74670, 75071, 75520, 75656, 75664, 75763, 75809, 90170, 90950);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(13, 1, 74634, 0, 0, 31, 0, 3, 40030, 0, 0, 0, 0, '', 'Ground Siege - Ground Siege Stalker'),
(13, 1, 74670, 0, 0, 31, 0, 3, 40040, 0, 0, 0, 0, '', 'Blitz - Blitz Stalker'),
(13, 1, 75071, 0, 0, 31, 0, 3, 40255, 0, 0, 0, 0, '', 'Fixate Effect - Fixate Stalker'),
(13, 1, 75520, 0, 0, 31, 0, 3, 40486, 0, 0, 0, 0, '', 'Twilight Corruption - Alexstrasza''s Egg'),
(13, 1, 75656, 0, 0, 31, 0, 3, 40566, 0, 0, 0, 0, '', 'Shadow Gale Trigger - Shadow Gale Controller Stalker'),
(13, 1, 75664, 0, 0, 31, 0, 3, 40567, 0, 0, 0, 0, '', 'Shadow Gale - Shadow Gale Stalker'),
(13, 1, 75763, 0, 0, 31, 0, 3, 40484, 0, 0, 0, 0, '', 'Umbral Mending - Erudax'),
(13, 1, 75809, 0, 0, 31, 0, 3, 40600, 0, 0, 0, 0, '', 'Shield of Nightmares - Faceless Corruptor'),
(13, 1, 75809, 0, 1, 31, 0, 3, 48844, 0, 0, 0, 0, '', 'Shield of Nightmares - Faceless Corruptor'),
(13, 1, 90170, 0, 0, 31, 0, 3, 39625, 0, 0, 0, 0, '', 'Modgud''s Malice - General Umbriss'),
(13, 2, 90170, 0, 0, 31, 0, 3, 39625, 0, 0, 0, 0, '', 'Modgud''s Malice - General Umbriss'),
(13, 4, 90170, 0, 0, 31, 0, 3, 45467, 0, 0, 0, 0, '', 'Modgud''s Malice - Trogg Dweller'),
(13, 1, 90950, 0, 0, 31, 0, 3, 48798, 0, 0, 0, 0, '', 'Devouring Flames - Devouring Flames Stalker');

-- Boss lines
DELETE FROM `creature_text` WHERE `CreatureID` IN (39625, 40177, 40319, 40320, 40484);
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(39625, 0, 0, 'Cover the rear! Alexstrasza''s brood decimate our ranks!', 14, 0, 100, 0, 0, 0, 40642, 0, 'General Umbriss - Bombardment'),
(39625, 0, 1, 'Reinforce the front! We are being invaded!', 14, 0, 100, 0, 0, 0, 40640, 0, 'General Umbriss - Bombardment'),
(39625, 1, 0, 'A million more await my orders. What chance do you have?', 14, 0, 100, 0, 0, 0, 47784, 0, 'General Umbriss - Aggro'),
(39625, 2, 0, 'Attack you cowardly vermin!', 14, 0, 100, 0, 0, 0, 47799, 0, 'General Umbriss - Summon Skardyn'),
(39625, 2, 1, 'Vermin, your dinner awaits!', 14, 0, 100, 0, 0, 0, 47785, 0, 'General Umbriss - Summon Skardyn'),
(39625, 3, 0, 'Messy...', 14, 0, 100, 0, 0, 0, 47786, 0, 'General Umbriss - Slay'),
(39625, 4, 0, '|TInterface\\Icons\\ability_warrior_charge.blp:20|tGeneral Umbriss sets his eyes on |cFFFF0000$n|r and begins to cast |cFFFF0000|Hspell:74670|h[Blitz]|h|r!', 41, 0, 100, 0, 0, 0, 39994, 0, 'General Umbriss - Announce Blitz'),
(39625, 5, 0, '|TInterface\\Icons\\spell_nature_earthquake.blp:20|tGeneral Umbriss begins to cast |cFFFF0000|Hspell:74634|h[Ground Siege]|h|r!', 41, 0, 100, 0, 0, 0, 50666, 0, 'General Umbriss - Announce Ground Siege'),
(39625, 6, 0, '%s goes into a frenzy!', 41, 0, 100, 0, 0, 0, 10645, 0, 'General Umbriss - Announce Frenzy'),
(40177, 0, 0, 'NO! Throngus get whipped again if he no finish!', 14, 0, 100, 0, 0, 0, 47777, 0, 'Forgemaster Throngus - Aggro'),
(40177, 1, 0, 'You not get through defenses!', 14, 0, 100, 0, 0, 0, 47781, 0, 'Forgemaster Throngus - Personal Phalanx'),
(40177, 2, 0, 'Oh, this gonna HURT!', 14, 0, 100, 53, 0, 0, 47782, 0, 'Forgemaster Throngus - Mace'),
(40177, 3, 0, 'Throngus SLICE you up!', 14, 0, 100, 0, 0, 0, 47783, 0, 'Forgemaster Throngus - Swords'),
(40177, 4, 0, '|TInterface\\Icons\\inv_shield_76.blp:20|t%s equips his |cFFFF0000Shield|r and gains |cFFFF0000|Hspell:74908|h[Personal Phalanx]|h|r!', 41, 0, 100, 0, 0, 0, 40747, 0, 'Forgemaster Throngus - Announce Personal Phalanx'),
(40177, 5, 0, '|TInterface\\Icons\\inv_mace_15.blp:20|t%s equips his |cFFFF0000Mace|r and is |cFFFF0000|Hspell:75007|h[Encumbered]|h|r!', 41, 0, 100, 0, 0, 0, 40239, 0, 'Forgemaster Throngus - Announce Mace'),
(40177, 6, 0, '|TInterface\\Icons\\ability_dualwield.blp:20|t%s equips his |cFFFF0000Swords|r and gains |cFFFF0000|Hspell:74981|h[Dual Blades]|h|r!', 41, 0, 100, 0, 0, 0, 40746, 0, 'Forgemaster Throngus - Announce Swords'),
(40177, 7, 0, '$n is impaled!', 41, 0, 100, 0, 0, 0, 30718, 0, 'Forgemaster Throngus - Announce Impaled'),
(40177, 8, 0, 'Throngus use your corpse on body. Somewhere...', 14, 0, 100, 0, 0, 0, 47778, 0, 'Forgemaster Throngus - Slay'),
(40177, 8, 1, 'You break easy!', 14, 0, 100, 0, 0, 0, 47779, 0, 'Forgemaster Throngus - Slay'),
(40177, 9, 0, 'Death... Good choice. Not best choice maybe, but better than fail and live.', 14, 0, 100, 0, 0, 0, 47780, 0, 'Forgemaster Throngus - Death'),
(40319, 0, 0, 'I will burn you from the inside out!', 14, 0, 100, 0, 0, 0, 47760, 0, 'Drahga Shadowburner - Aggro'),
(40319, 1, 0, '|TInterface\\Icons\\spell_fire_elemental_totem.blp:20|t%s Summons an |cFFFF6F00|Hspell:75218|h[Invocation of Flame]|h|r!', 41, 0, 100, 0, 0, 0, 40465, 0, 'Drahga Shadowburner - Announce Invocation of Flame'),
(40319, 2, 0, 'BY FIRE BE... BURNED!', 14, 0, 100, 0, 0, 0, 47766, 0, 'Drahga Shadowburner - Invocation of Flame'),
(40319, 2, 1, 'INCINERATE THEM, MINIONS!', 14, 0, 100, 0, 0, 0, 47765, 0, 'Drahga Shadowburner - Invocation of Flame'),
(40319, 3, 0, 'Dragon, you will do as I command! Catch me!', 14, 0, 100, 22, 0, 0, 47767, 0, 'Drahga Shadowburner - Valiona Intro'),
(40319, 4, 0, 'You should have come better prepared!', 14, 0, 100, 0, 0, 0, 47762, 0, 'Drahga Shadowburner - Slay'),
(40319, 4, 1, 'An easy kill!', 14, 0, 100, 0, 0, 0, 47761, 0, 'Drahga Shadowburner - Slay'),
(40319, 5, 0, 'Valiona, finish them! Avenge me!', 14, 0, 100, 0, 0, 0, 47764, 0, 'Drahga Shadowburner - Death'),
(40320, 0, 0, 'If they do not kill you, I will do it myself!', 14, 0, 100, 0, 0, 0, 47769, 0, 'Valiona - Aggro'),
(40320, 1, 0, '|TInterface\\Icons\\spell_fire_twilightflamebreath.blp:20|t%s begins to cast |cFFFF0000|Hspell:90949|h[Devouring Flames]|h|r!', 41, 0, 100, 0, 0, 0, 48982, 0, 'Valiona - Announce Devouring Flames'),
(40320, 2, 0, 'I will not die for you, Drahga.', 14, 0, 100, 0, 0, 0, 47768, 0, 'Valiona - Flee'),
(40484, 0, 0, 'The darkest days are still ahead!', 14, 0, 100, 0, 0, 0, 47770, 0, 'Erudax - Aggro'),
(40484, 1, 0, '|TInterface\\Icons\\spell_shadow_shadowfury.blp:20|t%s begins to cast |cFFA043E7|Hspell:75694|h[Shadow Gale]|h|r!', 41, 0, 100, 0, 0, 0, 40609, 0, 'Erudax - Announce Shadow Gale'),
(40484, 2, 0, 'F''lakh ghet! The shadow''s hunger cannot be sated!', 14, 0, 100, 0, 0, 0, 47774, 0, 'Erudax - Shadow Gale'),
(40484, 3, 0, 'Come, suffering... enter, chaos!', 14, 0, 100, 0, 0, 0, 40612, 0, 'Erudax - Faceless Corruptors'),
(40484, 4, 0, '|TInterface\\Icons\\spell_shadow_sacrificialshield.blp:20|t%s begins to cast |cFF006EFD|Hspell:75809|h[Shield of Nightmares]|h|r on the |cFF006EFDFaceless Corruptor!|r', 41, 0, 100, 0, 0, 0, 40610, 0, 'Erudax - Announce Shield of Nightmares'),
(40484, 5, 0, 'Flesh for the offering.', 14, 0, 100, 0, 0, 0, 47772, 0, 'Erudax - Slay'),
(40484, 5, 1, 'Ahahaha!', 16, 0, 100, 0, 0, 0, 47771, 0, 'Erudax - Slay'),
(40484, 6, 0, 'Ywaq maq oou; ywaq maq ssaggh. Ywaq ma shg''fhn.', 14, 0, 100, 0, 0, 0, 47773, 0, 'Erudax - Death');
