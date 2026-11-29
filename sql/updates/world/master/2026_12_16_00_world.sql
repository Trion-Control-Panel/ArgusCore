-- Dragon Soul: Warmaster Blackhorn (with the Skyfire gunship) and Spine of Deathwing.
-- Both encounters summon all of their units; the instance script despawns the sniffed copies in the world dump.

-- Warmaster Blackhorn
UPDATE `creature_template` SET `ScriptName`='boss_warmaster_blackhorn' WHERE `entry`=56427;
UPDATE `creature_template` SET `ScriptName`='npc_warmaster_blackhorn_goriona' WHERE `entry`=56781;
UPDATE `creature_template` SET `ScriptName`='npc_warmaster_blackhorn_twilight_assault_drake' WHERE `entry` IN (56855, 56587);
UPDATE `creature_template` SET `ScriptName`='npc_warmaster_blackhorn_twilight_elite_dreadblade_slayer' WHERE `entry` IN (56854, 56848);
UPDATE `creature_template` SET `ScriptName`='npc_warmaster_blackhorn_skyfire_harpoon_gun' WHERE `entry`=56681;
UPDATE `creature_template` SET `ScriptName`='npc_warmaster_blackhorn_twilight_infiltrator' WHERE `entry`=56922;
UPDATE `creature_template` SET `ScriptName`='npc_warmaster_blackhorn_twilight_sapper' WHERE `entry`=56923;
UPDATE `creature_template` SET `ScriptName`='npc_warmaster_blackhorn_skyfire' WHERE `entry`=56598;
UPDATE `creature_template` SET `ScriptName`='npc_dragon_soul_sky_captain_swayze' WHERE `entry`=55870;

-- Spine of Deathwing
UPDATE `creature_template` SET `ScriptName`='npc_spine_of_deathwing_deathwing' WHERE `entry`=53879;
UPDATE `creature_template` SET `ScriptName`='npc_spine_of_deathwing_corruption' WHERE `entry`=53891;
UPDATE `creature_template` SET `ScriptName`='npc_spine_of_deathwing_hideous_amalgamation' WHERE `entry`=53890;
UPDATE `creature_template` SET `ScriptName`='npc_spine_of_deathwing_spawner' WHERE `entry`=53888;
UPDATE `creature_template` SET `ScriptName`='npc_spine_of_deathwing_corrupted_blood' WHERE `entry`=53889;
UPDATE `creature_template` SET `ScriptName`='npc_spine_of_deathwing_burning_tendons' WHERE `entry` IN (56341, 56575);

-- Spell scripts
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN (
(107439, 'spell_warmaster_blackhorn_twilight_barrage_dmg'),
(106401, 'spell_warmaster_blackhorn_twilight_onslaught_dmg'),
(107588, 'spell_warmaster_blackhorn_explicit_target'),
(108038, 'spell_warmaster_blackhorn_explicit_target'),
(107595, 'spell_warmaster_blackhorn_blade_rush_dmg'),
(110214, 'spell_warmaster_blackhorn_consuming_shroud'),
(108045, 'spell_warmaster_blackhorn_vengeance'),
(110137, 'spell_warmaster_blackhorn_shockwave_aoe'),
(110153, 'spell_warmaster_blackhorn_broadside'),
(104621, 'spell_spine_of_deathwing_roll_control_check'),
(105777, 'spell_spine_of_deathwing_roll_control'),
(109379, 'spell_spine_of_deathwing_searing_plasma_aoe'),
(105845, 'spell_spine_of_deathwing_nuclear_blast'),
(105846, 'spell_spine_of_deathwing_nuclear_blast_script'),
(105241, 'spell_spine_of_deathwing_absorb_blood'),
(106199, 'spell_spine_of_deathwing_blood_corruption_death'),
(106199, 'spell_spine_of_deathwing_blood_corruption'),
(106200, 'spell_spine_of_deathwing_blood_corruption'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(107439, 'spell_warmaster_blackhorn_twilight_barrage_dmg'),
(106401, 'spell_warmaster_blackhorn_twilight_onslaught_dmg'),
(107588, 'spell_warmaster_blackhorn_explicit_target'),
(108038, 'spell_warmaster_blackhorn_explicit_target'),
(107595, 'spell_warmaster_blackhorn_blade_rush_dmg'),
(110214, 'spell_warmaster_blackhorn_consuming_shroud'),
(108045, 'spell_warmaster_blackhorn_vengeance'),
(110137, 'spell_warmaster_blackhorn_shockwave_aoe'),
(110153, 'spell_warmaster_blackhorn_broadside'),
(104621, 'spell_spine_of_deathwing_roll_control_check'),
(105777, 'spell_spine_of_deathwing_roll_control'),
(109379, 'spell_spine_of_deathwing_searing_plasma_aoe'),
(105845, 'spell_spine_of_deathwing_nuclear_blast'),
(105846, 'spell_spine_of_deathwing_nuclear_blast_script'),
(105241, 'spell_spine_of_deathwing_absorb_blood'),
(106199, 'spell_spine_of_deathwing_blood_corruption_death'),
(106199, 'spell_spine_of_deathwing_blood_corruption'),
(106200, 'spell_spine_of_deathwing_blood_corruption');

-- Warmaster Blackhorn: the nearby-entry spells aim at the Skyfire, Goriona, the drakes and the Onslaught targets
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry` IN (107287, 107501, 107589, 107518, 108040, 108041, 110312, 110153, 110157, 107588, 108038)
AND `ConditionTypeOrReference`=31;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(13, 1, 107287, 0, 0, 31, 0, 3, 56598, 0, 0, 0, 0, '', 'Warmaster Blackhorn - Twilight Barrage dummy'),
(13, 1, 107501, 0, 0, 31, 0, 3, 56598, 0, 0, 0, 0, '', 'Warmaster Blackhorn - Twilight Barrage dmg 2'),
(13, 1, 107589, 0, 0, 31, 0, 3, 56598, 0, 0, 0, 0, '', 'Warmaster Blackhorn - Twilight Onslaught dmg 2'),
(13, 2, 107518, 0, 0, 31, 0, 3, 56598, 0, 0, 0, 0, '', 'Warmaster Blackhorn - Detonate'),
(13, 1, 108040, 0, 0, 31, 0, 3, 56781, 0, 0, 0, 0, '', 'Warmaster Blackhorn - Artillery Barrage'),
(13, 1, 108041, 0, 0, 31, 0, 3, 56781, 0, 0, 0, 0, '', 'Warmaster Blackhorn - Artillery Barrage dmg'),
(13, 1, 110312, 0, 0, 31, 0, 3, 56781, 0, 0, 0, 0, '', 'Warmaster Blackhorn - Siphon Vitality'),
(13, 1, 110153, 0, 0, 31, 0, 3, 56598, 0, 0, 0, 0, '', 'Warmaster Blackhorn - Broadside'),
(13, 1, 110157, 0, 0, 31, 0, 3, 56598, 0, 0, 0, 0, '', 'Warmaster Blackhorn - Broadside'),
(13, 1, 107588, 0, 0, 31, 0, 3, 57238, 0, 0, 0, 0, '', 'Warmaster Blackhorn - Twilight Onslaught targets Onslaught Target'),
(13, 1, 108038, 0, 0, 31, 0, 3, 56855, 0, 0, 0, 0, '', 'Warmaster Blackhorn - Harpoon targets Twilight Assault Drake'),
(13, 1, 108038, 0, 1, 31, 0, 3, 56587, 0, 0, 0, 0, '', 'Warmaster Blackhorn - Harpoon targets Twilight Assault Drake');

-- Achievements: Deck Defender (criteria 18444) and Maybe He'll Get Dizzy... (criteria 18502) are gated on these map world states
DELETE FROM `world_state` WHERE `ID` IN (6205, 6234);
INSERT INTO `world_state` (`ID`, `DefaultValue`, `MapIDs`, `Comment`) VALUES
(6205, 0, '967', 'Dragon Soul - Warmaster Blackhorn - Twilight Barrage damaged the Skyfire'),
(6234, 0, '967', 'Dragon Soul - Spine of Deathwing - roll sequence left, right, left, right');

DELETE FROM `criteria_data` WHERE `criteria_id`=18444 AND `type`=11;
INSERT INTO `criteria_data` (`criteria_id`, `type`, `value1`, `value2`, `ScriptName`) VALUES
(18444, 11, 0, 0, 'achievement_deck_defender');

-- Texts
DELETE FROM `creature_text` WHERE `CreatureID` IN (56427);
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(56427, 0, 0, 'You won''t get near the Master. Dragonriders, attack!', 14, 0, 100, 0, 0, 26210, 55443, 0, 'Warmaster Blackhorn - Aggro'),
(56427, 1, 0, 'Well... done, heh. But I wonder if you''re good enough... to best him.', 14, 0, 100, 0, 0, 26211, 55444, 0, 'Warmaster Blackhorn - Death'),
(56427, 2, 0, 'Looks like I''m doing this myself. Good!', 14, 0, 100, 0, 0, 26212, 55456, 0, 'Warmaster Blackhorn - Phase Two'),
(56427, 3, 0, 'We''re flying a little too close. It''s been a good fight, but I''m ending it, now.', 14, 0, 100, 0, 0, 26213, 55457, 0, 'Warmaster Blackhorn - Berserk'),
(56427, 4, 0, 'Hah! I was hoping you''d make it this far. You''d best be ready for a real fight.', 14, 0, 100, 0, 0, 26214, 55442, 0, 'Warmaster Blackhorn - Intro'),
(56427, 5, 0, 'Mess with the bull....', 14, 0, 100, 0, 0, 26215, 55446, 0, 'Warmaster Blackhorn - Slay'),
(56427, 5, 1, 'Down you go!', 14, 0, 100, 0, 0, 26217, 55447, 0, 'Warmaster Blackhorn - Slay'),
(56427, 5, 2, 'Get up! Oh... weakling!', 14, 0, 100, 0, 0, 26218, 55449, 0, 'Warmaster Blackhorn - Slay'),
(56427, 6, 0, 'How''s THIS?', 14, 0, 100, 0, 0, 26221, 55454, 0, 'Warmaster Blackhorn - Shockwave'),
(56427, 6, 1, 'COME ON!', 14, 0, 100, 0, 0, 26222, 55455, 0, 'Warmaster Blackhorn - Shockwave'),
(56427, 7, 0, '%s siphons vitality from Goriona and attacks with renewed vigor!', 41, 0, 100, 0, 0, 0, 57062, 0, 'Warmaster Blackhorn - Siphon Vitality');

DELETE FROM `creature_text` WHERE `CreatureID` IN (56781);
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(56781, 0, 0, '|Tinterface\\icons\\spell_fire_twilightrainoffire.blp:0|t%s fires a |cFF9900CC|Hspell:110153|h[Broadside]|h|r at the Skyfire!', 41, 0, 100, 0, 0, 0, 57050, 0, 'Goriona - Broadside');

DELETE FROM `creature_text` WHERE `CreatureID` IN (55870);
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(55870, 0, 0, 'All ahead full. Everything depends on our speed! We can''t let the Destroyer get away.', 14, 0, 100, 0, 0, 26292, 55430, 0, 'Sky Captain Swayze - Blackhorn Intro'),
(55870, 1, 0, 'All hands to battle stations; get those monsters away from the ship!', 14, 0, 100, 0, 0, 26294, 55431, 0, 'Sky Captain Swayze - Blackhorn Battle Stations'),
(55870, 2, 0, 'Concentrate everything on the armored drake!', 14, 0, 100, 0, 0, 26295, 55433, 0, 'Sky Captain Swayze - Blackhorn Phase Two'),
(55870, 3, 0, 'An enemy sapper''s breached the engine room!', 14, 0, 100, 0, 0, 26296, 55434, 0, 'Sky Captain Swayze - Blackhorn Sapper'),
(55870, 4, 0, 'The Skyfire can''t take much more of this!', 14, 0, 100, 0, 0, 26297, 55435, 0, 'Sky Captain Swayze - Skyfire Low Health'),
(55870, 5, 0, 'We''re going down. Abandon the ship!', 14, 0, 100, 0, 0, 26298, 55436, 0, 'Sky Captain Swayze - Skyfire Destroyed'),
(55870, 6, 0, 'The plates! He''s coming apart! Tear up the plates and we''ve got a shot at bringing him down!', 14, 0, 100, 0, 0, 26290, 56618, 3, 'Sky Captain Swayze - Spine Plate Removed');

DELETE FROM `creature_text` WHERE `CreatureID` IN (53879);
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(53879, 0, 0, '%s feels players on his left side. He''s about to roll left!', 41, 0, 100, 0, 0, 0, 54875, 0, 'Deathwing - Spine Roll Left Warning'),
(53879, 1, 0, '%s feels players on his right side. He''s about to roll right!', 41, 0, 100, 0, 0, 0, 54878, 0, 'Deathwing - Spine Roll Right Warning'),
(53879, 2, 0, '%s rolls left!', 41, 0, 100, 0, 0, 0, 54879, 0, 'Deathwing - Spine Roll Left'),
(53879, 3, 0, '%s rolls right!', 41, 0, 100, 0, 0, 0, 54880, 0, 'Deathwing - Spine Roll Right'),
(53879, 4, 0, 'You are less than dust, fit only to be brushed from my back.', 14, 0, 100, 0, 0, 26350, 55279, 0, 'Deathwing - Spine Taunt'),
(53879, 4, 1, 'Ha! I had not realized you fools were still there.', 14, 0, 100, 0, 0, 26351, 56623, 0, 'Deathwing - Spine Taunt'),
(53879, 4, 2, 'Your efforts are insignificant. I carry you to your deaths.', 14, 0, 100, 0, 0, 26352, 56624, 0, 'Deathwing - Spine Taunt'),
(53879, 4, 3, 'Cling while you can, \"heroes.\" You and your world are doomed.', 14, 0, 100, 0, 0, 26515, 56625, 0, 'Deathwing - Spine Taunt'),
(53879, 4, 4, 'Your tenacity is admirable, but pointless. You ride into the jaws of the apocalypse.', 14, 0, 100, 0, 0, 26346, 56626, 0, 'Deathwing - Spine Taunt');
