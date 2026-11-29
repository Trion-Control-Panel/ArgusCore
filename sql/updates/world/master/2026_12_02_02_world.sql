-- The Vortex Pinnacle: bind Grand Vizier Ertan, Altairus and Asaad

-- Grand Vizier Ertan
UPDATE `creature_template` SET `AIName`='', `ScriptName`='boss_grand_vizier_ertan' WHERE `entry`=43878;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_ertan_ertans_vortex' WHERE `entry`=46007;

-- Altairus
UPDATE `creature_template` SET `AIName`='', `ScriptName`='boss_altairus' WHERE `entry`=43873;

-- Asaad
UPDATE `creature_template` SET `AIName`='', `ScriptName`='boss_asaad' WHERE `entry`=43875;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_asaad_unstable_grounding_field' WHERE `entry`=46492;

-- Spell scripts
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN (
(86284, 'spell_ertan_storms_edge'),
(86311, 'spell_ertan_storms_edge'),
(86299, 'spell_ertan_storms_edge_script'),
(88276, 'spell_altairus_call_the_wind'),
(88282, 'spell_altairus_upwind_of_altairus'),
(88772, 'spell_altairus_call_the_wind_channel'),
(88322, 'spell_altairus_chilling_breath'),
(88350, 'spell_altairus_safe_area'),
(86632, 'spell_asaad_sots_targeting'),
(86926, 'spell_asaad_sots_trigger'),
(86921, 'spell_asaad_storm_rune_beam'),
(86923, 'spell_asaad_storm_rune_beam'),
(86925, 'spell_asaad_storm_rune_beam'),
(87517, 'spell_asaad_grounding_field_visual_beams'),
(87474, 'spell_asaad_grounding_field'),
(87618, 'spell_asaad_static_cling'),
(86715, 'spell_asaad_supremacy_of_the_storm_visual'),
(87553, 'spell_asaad_supremacy_of_the_storm_damage'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(86284, 'spell_ertan_storms_edge'),
(86311, 'spell_ertan_storms_edge'),
(86299, 'spell_ertan_storms_edge_script'),
(88276, 'spell_altairus_call_the_wind'),
(88282, 'spell_altairus_upwind_of_altairus'),
(88772, 'spell_altairus_call_the_wind_channel'),
(88322, 'spell_altairus_chilling_breath'),
(88350, 'spell_altairus_safe_area'),
(86632, 'spell_asaad_sots_targeting'),
(86926, 'spell_asaad_sots_trigger'),
(86921, 'spell_asaad_storm_rune_beam'),
(86923, 'spell_asaad_storm_rune_beam'),
(86925, 'spell_asaad_storm_rune_beam'),
(87517, 'spell_asaad_grounding_field_visual_beams'),
(87474, 'spell_asaad_grounding_field'),
(87618, 'spell_asaad_static_cling'),
(86715, 'spell_asaad_supremacy_of_the_storm_visual'),
(87553, 'spell_asaad_supremacy_of_the_storm_damage');

-- Implicit targets of entry-restricted spells
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry` IN (86284, 86299, 86632, 86715, 86911, 86921, 86923, 86925, 86926, 86981, 87328, 88276, 88772, 96260, 87517);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(13, 1, 86284, 0, 0, 35, 0, 1, 25, 3, 0, 0, 0, '', 'Storm''s Edge - Target must be further than 25 yards'),
(13, 1, 86299, 0, 0, 31, 0, 3, 46007, 0, 0, 0, 0, '', 'Storm''s Edge - Target Ertan''s Vortex'),
(13, 1, 86632, 0, 0, 31, 0, 3, 46387, 0, 0, 0, 0, '', 'SOTS Targeting - Target Storm Target'),
(13, 1, 86715, 0, 0, 31, 0, 3, 46387, 0, 0, 0, 0, '', 'Supremacy of the Storm - Target Storm Target'),
(13, 1, 86911, 0, 0, 31, 0, 3, 46492, 0, 0, 0, 0, '', 'Unstable Grounding Field - Target Unstable Grounding Field'),
(13, 1, 86921, 0, 0, 31, 0, 3, 46387, 0, 0, 0, 0, '', 'Storm Rune Beam A - Target Storm Target'),
(13, 1, 86923, 0, 0, 31, 0, 3, 46387, 0, 0, 0, 0, '', 'Storm Rune Beam B - Target Storm Target'),
(13, 1, 86925, 0, 0, 31, 0, 3, 46387, 0, 0, 0, 0, '', 'Storm Rune Beam C - Target Storm Target'),
(13, 1, 86926, 0, 0, 31, 0, 3, 43875, 0, 0, 0, 0, '', 'SOTS Trigger - Target Asaad'),
(13, 1, 86981, 0, 0, 31, 0, 3, 46387, 0, 0, 0, 0, '', 'Storm Rune Beam AA - Target Storm Target'),
(13, 1, 87328, 0, 0, 31, 0, 3, 47000, 0, 0, 0, 0, '', 'Supremacy of the Storm - Target Grounding Field'),
(13, 1, 88276, 0, 0, 31, 0, 3, 47305, 0, 0, 0, 0, '', 'Call the Wind - Target Air Current'),
(13, 1, 88772, 0, 0, 1, 0, 88244, 0, 0, 0, 0, 0, '', 'Call the Wind - Target must have Call the Wind'),
(13, 1, 88772, 0, 0, 31, 0, 3, 47305, 0, 0, 0, 0, '', 'Call the Wind - Target Air Current'),
(13, 1, 96260, 0, 0, 31, 0, 3, 43875, 0, 0, 0, 0, '', 'Summon Skyfall Star - Target Asaad'),
(13, 7, 87517, 0, 0, 31, 0, 3, 46387, 0, 0, 0, 0, '', 'Grounding Field Visual Beams - Target Storm Target');

-- Boss lines. The Asaad lines have no BroadcastTextId in any reference.
DELETE FROM `creature_text` WHERE `CreatureID` IN (43878, 43873, 43875);
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(43878, 0, 0, 'Filthy beasts! Your presence in Skywall will not be tolerated!', 14, 0, 100, 0, 0, 20876, 49570, 0, 'Grand Vizier Ertan - Aggro'),
(43878, 1, 0, '%s retracts her cyclone shield!', 41, 0, 100, 0, 0, 0, 47800, 0, 'Grand Vizier Ertan - Announce Storm''s Edge'),
(43873, 0, 0, 'The wind abruptly shifts direction at %s'' command!', 41, 0, 100, 0, 0, 0, 47549, 0, 'Altairus - Announce Call the Wind'),
(43873, 1, 0, '%s senses $n''s cowardice and unleashes a blast of lightning!', 16, 0, 100, 0, 0, 0, 47548, 0, 'Altairus - Announce Lightning Blast'),
(43875, 0, 0, 'YOU tread upon the sacrosanct! Mortals have no place amidst the clouds.', 14, 0, 100, 0, 0, 20867, 0, 0, 'Asaad - Aggro'),
(43875, 1, 0, 'Al''Akir, your servant calls for aid!', 14, 0, 100, 0, 0, 20869, 0, 0, 'Asaad - Supremacy of the Storm'),
(43875, 2, 0, '%s conjures a temporary grounding field!', 41, 0, 100, 0, 0, 0, 0, 0, 'Asaad - Announce Unstable Grounding Field'),
(43875, 3, 0, 'The winds take me!', 14, 0, 100, 0, 0, 20870, 0, 0, 'Asaad - Death');
