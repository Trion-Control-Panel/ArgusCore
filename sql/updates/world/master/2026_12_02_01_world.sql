-- Lost City of the Tol'vir: bind High Prophet Barim, Siamat, Augh (pre-fight) and the Siamat wind tunnels

-- High Prophet Barim
UPDATE `creature_template` SET `AIName`='', `ScriptName`='boss_high_prophet_barim' WHERE `entry`=43612;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_barim_repentance' WHERE `entry`=43817;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_barim_phoenix_summoner' WHERE `entry` IN (48904, 43926);
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_barim_harbinger_of_darkness' WHERE `entry`=43927;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_barim_blaze_of_the_heavens' WHERE `entry`=48906;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_barim_soul_fragment' WHERE `entry`=43934;

-- Siamat
UPDATE `creature_template` SET `AIName`='', `ScriptName`='boss_siamat' WHERE `entry`=44819;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_siamat_servant_of_siamat' WHERE `entry` IN (45259, 45268, 45269);
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_siamat_minion_of_siamat' WHERE `entry`=44704;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_siamat_tempest_storm' WHERE `entry`=44713;

-- Augh (pre-fight) and the wind tunnels to Siamat
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_lct_augh' WHERE `entry`=45377;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_lct_wind_tunnel' WHERE `entry`=48092;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_lct_wind_tunnel_landing_zone' WHERE `entry`=48097;

-- Spell scripts
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN (
(82637, 'spell_barim_plague_of_ages_first'),
(82640, 'spell_barim_plague_of_ages_second'),
(81960, 'spell_barim_repentance_script'),
(82009, 'spell_barim_repentance_script'),
(82220, 'spell_barim_repentance_script'),
(82168, 'spell_barim_repentance_pull'),
(81947, 'spell_barim_repentance_stun'),
(84521, 'spell_siamat_thunder_crash'),
(83066, 'spell_siamat_wailing_winds'),
(83089, 'spell_siamat_wailing_winds_player'),
(83566, 'spell_siamat_wailing_winds_knockback'),
(84987, 'spell_siamat_gathered_storms'),
(83151, 'spell_siamat_absorb_storms'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(82637, 'spell_barim_plague_of_ages_first'),
(82640, 'spell_barim_plague_of_ages_second'),
(81960, 'spell_barim_repentance_script'),
(82009, 'spell_barim_repentance_script'),
(82220, 'spell_barim_repentance_script'),
(82168, 'spell_barim_repentance_pull'),
(81947, 'spell_barim_repentance_stun'),
(84521, 'spell_siamat_thunder_crash'),
(83066, 'spell_siamat_wailing_winds'),
(83089, 'spell_siamat_wailing_winds_player'),
(83566, 'spell_siamat_wailing_winds_knockback'),
(84987, 'spell_siamat_gathered_storms'),
(83151, 'spell_siamat_absorb_storms');

-- Implicit targets of entry-restricted spells
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry` IN (82224, 82263, 83151);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(13, 1, 82224, 0, 0, 31, 0, 3, 43927, 0, 0, 0, 0, '', 'Soul Fragment - Target Harbinger of Darkness'),
(13, 7, 82263, 0, 0, 31, 0, 3, 43927, 0, 0, 0, 0, '', 'Merged Souls - Target Harbinger of Darkness'),
(13, 1, 83151, 0, 0, 31, 0, 3, 44713, 0, 0, 0, 0, '', 'Absorb Storms - Target Minion of Siamat (Tempest Storm)');

-- Barim, Soul Fragment, Siamat and Augh lines
DELETE FROM `creature_text` WHERE `CreatureID` IN (43612, 43934, 44819, 45377);
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(43612, 0, 0, 'Begone infidels, you are not welcome here!', 14, 0, 100, 0, 0, 19735, 44791, 0, 'High Prophet Barim - Aggro'),
(43612, 1, 0, 'May peace find you now.', 14, 0, 100, 0, 0, 19738, 44793, 0, 'High Prophet Barim - Slay'),
(43612, 1, 1, 'The heavens take you!', 14, 0, 100, 0, 0, 19736, 44794, 0, 'High Prophet Barim - Slay'),
(43612, 2, 0, 'Kneel before me and repent!', 14, 0, 100, 0, 0, 19737, 44795, 0, 'High Prophet Barim - Repentance'),
(43612, 3, 0, 'Death is only the beginning!', 14, 0, 100, 0, 0, 19733, 44792, 0, 'High Prophet Barim - Death'),
(43934, 0, 0, 'A soul fragment merges souls with the Harbinger of Darkness!', 41, 0, 100, 0, 0, 0, 52151, 0, 'Soul Fragment - Merge'),
(44819, 0, 0, 'I. AM. UNLEASHED!', 14, 0, 100, 0, 0, 20231, 45481, 2, 'Siamat - Unleashed'),
(44819, 1, 0, 'Winds of the south, rise and come to your master''s aid!', 14, 0, 100, 0, 0, 20227, 45483, 0, 'Siamat - Aggro'),
(44819, 2, 0, 'Cower before the tempest storm!', 14, 0, 100, 0, 0, 20228, 45487, 0, 'Siamat - Wailing Winds'),
(44819, 3, 0, 'Nothing more than dust in the wind.', 14, 0, 100, 0, 0, 20232, 45482, 0, 'Siamat - Slay'),
(44819, 4, 0, 'The sky... Beckons...', 14, 0, 100, 0, 0, 20226, 45484, 0, 'Siamat - Death'),
(45377, 0, 0, 'Bwaaaah! You no take da treasure!!!', 12, 0, 100, 0, 0, 0, 45529, 0, 'Augh - Aggro'),
(45377, 1, 0, 'Bwagauugh!!! Augh feed you to da crocs!!!', 12, 0, 100, 0, 0, 0, 45544, 0, 'Augh - Smoke Bomb');
