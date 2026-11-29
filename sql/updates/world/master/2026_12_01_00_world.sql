-- Shadowfang Keep: bind the boss, add and spell scripts of the Cataclysm encounters

-- Instance script
UPDATE `instance_template` SET `script`='instance_shadowfang_keep' WHERE `map`=33;

-- Bosses
UPDATE `creature_template` SET `ScriptName`='boss_baron_ashbury' WHERE `entry`=46962;
UPDATE `creature_template` SET `ScriptName`='boss_baron_silverlaine' WHERE `entry`=3887;
UPDATE `creature_template` SET `ScriptName`='boss_commander_springvale' WHERE `entry`=4278;
UPDATE `creature_template` SET `ScriptName`='boss_lord_walden' WHERE `entry`=46963;
UPDATE `creature_template` SET `ScriptName`='boss_lord_godfrey' WHERE `entry`=46964;

-- Baron Silverlaine: Wolf Master Nandos, Odo the Blindwatcher, Razorclaw the Butcher, Rethilgore (worgen spirits)
UPDATE `creature_template` SET `ScriptName`='npc_sfk_worgen_spirit' WHERE `entry` IN (50851, 50857, 50869, 50834);

-- Commander Springvale: Desecration Stalker, Wailing Guardsman, Tormented Officer
UPDATE `creature_template` SET `ScriptName`='npc_sfk_desecration_stalker' WHERE `entry`=50503;
UPDATE `creature_template` SET `ScriptName`='npc_sfk_wailing_guardsman' WHERE `entry`=50613;
UPDATE `creature_template` SET `ScriptName`='npc_sfk_tormented_officer' WHERE `entry`=50615;

-- Spell scripts (the old pairs are bindings to scripts that do not exist in this core)
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN (
(93423, 'spell_ashbury_asphyxoate_periodic'),
(93520, 'spell_pistol_barrage_trigger'),
(93707, 'spell_godfrey_summon_ghouls'),
(93757, 'spell_ashbury_archangel'),
(93857, 'spell_summon_worgen_spirits'),
(93423, 'spell_ashbury_asphyxiate'),
(93581, 'spell_ashbury_pain_and_suffering'),
(93757, 'spell_ashbury_dark_archangel_form'),
(93857, 'spell_sfk_summon_worgen_spirit'),
(7054, 'spell_sfk_forsaken_ability'),
(93686, 'spell_sfk_unholy_power'),
(93844, 'spell_sfk_unholy_empowerment'),
(93617, 'spell_walden_toxic_coagulant'),
(93543, 'spell_walden_ice_shards'),
(93695, 'spell_walden_conjure_mystery_toxin'),
(93689, 'spell_walden_toxic_catalyst'),
(93707, 'spell_godfrey_summon_bloodthirsty_ghouls'),
(93520, 'spell_godfrey_pistol_barrage'),
(96344, 'spell_godfrey_pistol_barrage_aoe'),
(93629, 'spell_godfrey_cursed_bullets'),
(91629, 'spell_sfk_shield_of_bones'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(93423, 'spell_ashbury_asphyxiate'),
(93581, 'spell_ashbury_pain_and_suffering'),
(93757, 'spell_ashbury_dark_archangel_form'),
(93857, 'spell_sfk_summon_worgen_spirit'),
(7054, 'spell_sfk_forsaken_ability'),
(93686, 'spell_sfk_unholy_power'),
(93844, 'spell_sfk_unholy_empowerment'),
(93617, 'spell_walden_toxic_coagulant'),
(93543, 'spell_walden_ice_shards'),
(93695, 'spell_walden_conjure_mystery_toxin'),
(93689, 'spell_walden_toxic_catalyst'),
(93707, 'spell_godfrey_summon_bloodthirsty_ghouls'),
(93520, 'spell_godfrey_pistol_barrage'),
(96344, 'spell_godfrey_pistol_barrage_aoe'),
(93629, 'spell_godfrey_cursed_bullets'),
(91629, 'spell_sfk_shield_of_bones');

-- Implicit targets: Dark Archangel Form only transforms Baron Ashbury; the Bullet Time credit and reset only hit players
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry` IN (93766, 95929, 95930);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(13, 1, 93766, 0, 0, 31, 0, 3, 46962, 0, 0, 0, 0, '', 'Dark Archangel Form - Baron Ashbury'),
(13, 1, 95929, 0, 0, 31, 0, 4, 0, 0, 0, 0, 0, '', 'Bullet Time Credit - players'),
(13, 1, 95930, 0, 0, 31, 0, 4, 0, 0, 0, 0, 0, '', 'Bullet Time Reset - players');

-- Boss lines
DELETE FROM `creature_text` WHERE `CreatureID` IN (46962, 3887, 4278, 46963, 46964);
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(46962, 0, 0, 'Tally ho! The hunt begins!', 14, 0, 100, 0, 0, 0, 48817, 0, 'Baron Ashbury - Aggro'),
(46962, 1, 0, 'This is just too easy...', 14, 0, 100, 0, 0, 0, 50178, 0, 'Baron Ashbury - Asphyxiate'),
(46962, 2, 0, '|TInterface\\Icons\\spell_holy_healingaura.blp:20|tBaron Ashbury begins to cast |cFFFF0000|Hspell:93468|h[Stay of Execution]|h|r!', 41, 0, 100, 0, 0, 0, 50412, 0, 'Baron Ashbury - Announce Stay of Execution'),
(46962, 3, 0, 'HA! Let''s at least keep it interesting.', 14, 0, 100, 0, 0, 0, 50174, 0, 'Baron Ashbury - Stay of Execution'),
(46962, 4, 0, 'I grow tired of this hunt... Time to die!', 14, 0, 100, 0, 0, 0, 50414, 0, 'Baron Ashbury - Dark Archangel Form'),
(46962, 5, 0, 'Killed by lowly commoners. How droll...', 14, 0, 100, 0, 0, 0, 48820, 0, 'Baron Ashbury - Death'),
(3887, 0, 0, 'Leave this accursed place at once!', 14, 0, 100, 0, 0, 0, 48821, 0, 'Baron Silverlaine - Aggro'),
(3887, 1, 0, 'This death is only a temporary respite from my curse.', 14, 0, 100, 0, 0, 0, 48823, 0, 'Baron Silverlaine - Death'),
(3887, 2, 0, 'I hope your spirit finds solace.', 14, 0, 100, 0, 0, 0, 48825, 0, 'Baron Silverlaine - Slay'),
(4278, 0, 0, 'Intruders in the keep! To arms!', 14, 0, 100, 0, 0, 0, 48826, 0, 'Commander Springvale - Aggro'),
(4278, 1, 0, 'Repel the intruders!', 14, 0, 100, 0, 0, 0, 50323, 0, 'Commander Springvale - Summon Adds'),
(4278, 2, 0, 'The attackers weaken!', 14, 0, 100, 0, 0, 0, 48828, 0, 'Commander Springvale - Slay'),
(4278, 2, 1, 'One step closer to victory!', 14, 0, 100, 0, 0, 0, 48827, 0, 'Commander Springvale - Slay'),
(4278, 3, 0, 'Our vigilance is eternal...', 14, 0, 100, 0, 0, 0, 48829, 0, 'Commander Springvale - Death'),
(46963, 0, 0, 'Even here I find myself beset by fools!', 14, 0, 100, 0, 0, 0, 48830, 0, 'Lord Walden - Aggro'),
(46963, 1, 0, 'This childish effort ends now!', 14, 0, 100, 0, 0, 0, 48832, 0, 'Lord Walden - Slay'),
(46963, 1, 1, 'You shall annoy me no longer!', 14, 0, 100, 0, 0, 0, 48831, 0, 'Lord Walden - Slay'),
(46963, 2, 0, 'My new life was just beginning...', 14, 0, 100, 0, 0, 0, 48833, 0, 'Lord Walden - Death'),
(46964, 0, 0, 'Ivar''s pack failed horribly, so now he sends mercenaries. No matter, your journey ends in agony.', 14, 0, 100, 0, 0, 0, 48834, 0, 'Lord Godfrey - Aggro (Alliance)'),
(46964, 1, 0, 'That bitch Sylvanas sent you too, did she? No matter, your journey ends in agony.', 14, 0, 100, 0, 0, 0, 48835, 0, 'Lord Godfrey - Aggro (Horde)'),
(46964, 2, 0, 'Murder never gets old.', 14, 0, 100, 0, 0, 0, 48837, 0, 'Lord Godfrey - Slay'),
(46964, 2, 1, 'This is the quality of assassin sent to kill me? Laughable.', 14, 0, 100, 0, 0, 0, 48836, 0, 'Lord Godfrey - Slay'),
(46964, 3, 0, '|TInterface\\Icons\\INV_FIREARM_2H_RIFLE_CATACLYSM_B_01.BLP:20|t%s begins to cast |cFFFF0000|Hspell:93520|h[Pistol Barrage]|h|r!', 41, 0, 100, 0, 0, 0, 50242, 0, 'Lord Godfrey - Announce Pistol Barrage'),
(46964, 4, 0, 'I thank you for the clean death. I would not have done the same...', 14, 0, 100, 0, 0, 0, 48838, 0, 'Lord Godfrey - Death');
