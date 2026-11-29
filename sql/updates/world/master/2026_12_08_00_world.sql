-- Kezan (map 648, zone 4737): bind the goblin starting zone scripts (src/server/scripts/Maelstrom/kezan.cpp)

-- Rolling with my Homies: Hot Rod, the three homies and their summoned copies, the citizens it runs over
UPDATE `creature_template` SET `ScriptName`='npc_kezan_hot_rod' WHERE `entry`=34840;
UPDATE `creature_template` SET `ScriptName`='npc_kezan_homie' WHERE `entry` IN (34890, 34892, 34954);
UPDATE `creature_template` SET `ScriptName`='npc_kezan_homie_summon' WHERE `entry` IN (34957, 34958, 34959);
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_kezan_citizen' WHERE `entry`=35063;

-- The citizen's SmartAI only started its random movement, which the script now does
DELETE FROM `smart_scripts` WHERE `entryorguid`=35063 AND `source_type`=0 AND `id`=0;

-- Life of the Party, The Great Bank Heist, 447, Necessary Roughness, Fourth and Goal, Life Savings
UPDATE `creature_template` SET `ScriptName`='npc_kezan_partygoer' WHERE `entry`=35175;
UPDATE `creature_template` SET `ScriptName`='npc_kezan_first_bank_vault' WHERE `entry`=35486;
UPDATE `creature_template` SET `ScriptName`='npc_kezan_gasbot' WHERE `entry`=37598;
UPDATE `creature_template` SET `ScriptName`='npc_kezan_bilgewater_buccaneer' WHERE `entry` IN (37179, 37213);
UPDATE `creature_template` SET `ScriptName`='npc_kezan_steamwheedle_shark' WHERE `entry`=37114;
UPDATE `creature_template` SET `ScriptName`='npc_kezan_fourth_and_goal_target' WHERE `entry`=37203;
UPDATE `creature_template` SET `ScriptName`='npc_kezan_end_hot_rod' WHERE `entry`=37676;
UPDATE `quest_template_addon` SET `ScriptName`='quest_kezan_fourth_and_goal' WHERE `ID` IN (24503, 28414);

-- Vehicle ids (Vehicle.db2): Hot Rod, vault, both Bilgewater Buccaneers, Gasbot, Sassy's Hot Rod, the mook disguise
UPDATE `creature_template` SET `VehicleId`=448 WHERE `entry`=34840;
UPDATE `creature_template` SET `VehicleId`=476 WHERE `entry`=35486;
UPDATE `creature_template` SET `VehicleId`=582 WHERE `entry`=37179;
UPDATE `creature_template` SET `VehicleId`=579 WHERE `entry`=37213;
UPDATE `creature_template` SET `VehicleId`=590 WHERE `entry`=37598;
UPDATE `creature_template` SET `VehicleId`=592 WHERE `entry`=37676;
UPDATE `creature_template` SET `VehicleId`=1362 WHERE `entry`=48925;

-- Spell scripts
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN (
(66299, 'spell_kezan_hot_rod_radio'),
(66912, 'spell_kezan_fireworks'),
(67555, 'spell_kezan_great_bank_heist_vault_interact'),
(67435, 'spell_kezan_hobart_cap_of_mook_foolery'),
(67682, 'spell_kezan_kablooey_bombs'),
(70253, 'spell_kezan_summon_gasbot'),
(69987, 'spell_kezan_despawn_sharks'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(66299, 'spell_kezan_hot_rod_radio'),
(66912, 'spell_kezan_fireworks'),
(67555, 'spell_kezan_great_bank_heist_vault_interact'),
(67435, 'spell_kezan_hobart_cap_of_mook_foolery'),
(67682, 'spell_kezan_kablooey_bombs'),
(70253, 'spell_kezan_summon_gasbot'),
(69987, 'spell_kezan_despawn_sharks');

-- Texts: Kezan Citizen, Kezan Partygoer, First Bank of Kezan Vault, Sassy Hardwrench (Life Savings)
DELETE FROM `creature_text` WHERE `CreatureID` IN (35063, 35175, 35486, 37680);
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(35063, 0, 0, 'My neck! I''m gonna sue!', 14, 0, 100, 0, 0, 0, 35313, 0, 'Kezan Citizen to Player'),
(35063, 1, 0, 'I''ll get you, $n!', 14, 0, 100, 0, 0, 0, 35314, 0, 'Kezan Citizen to Player'),
(35063, 2, 0, 'The Trade Prince will hear about this, $n!', 14, 0, 100, 0, 0, 0, 35316, 0, 'Kezan Citizen to Player'),
(35063, 3, 0, 'Learn how to drive you maniac!', 14, 0, 100, 0, 0, 0, 35311, 0, 'Kezan Citizen to Player'),
(35063, 4, 0, 'Watch where you''re going!', 14, 0, 100, 0, 0, 0, 35310, 0, 'Kezan Citizen to Player'),
(35063, 5, 0, 'You''re a public nuisance, $n!', 14, 0, 100, 0, 0, 0, 35315, 0, 'Kezan Citizen to Player'),
(35063, 6, 0, 'You''re gonna hear from my lawyer!', 14, 0, 100, 0, 0, 0, 35309, 0, 'Kezan Citizen to Player'),
(35063, 7, 0, 'Ouch!', 14, 0, 100, 0, 0, 0, 35312, 0, 'Kezan Citizen to Player'),
(35175, 0, 0, 'If only I had someone to dance with.', 12, 0, 100, 0, 0, 0, 40224, 0, 'Kezan Partygoer - needs a dance'),
(35175, 1, 0, 'Ugh... I need a bucket!', 12, 0, 100, 0, 0, 0, 40223, 0, 'Kezan Partygoer - needs a bucket'),
(35175, 2, 0, 'I could really use a refill on my drink here.', 12, 0, 100, 0, 0, 0, 40222, 0, 'Kezan Partygoer - needs a drink'),
(35175, 3, 0, 'I love fireworks!', 12, 0, 100, 0, 0, 0, 40225, 0, 'Kezan Partygoer - needs fireworks'),
(35175, 4, 0, 'This is delicious! Are there more hors d''oeuvres?', 12, 0, 100, 0, 0, 0, 40226, 0, 'Kezan Partygoer - needs food'),
(35175, 5, 0, 'A fresh glass of bubbly. Just what the doctor ordered, $n.', 12, 0, 100, 0, 0, 0, 35417, 0, 'Kezan Partygoer - drink'),
(35175, 5, 1, 'Thanks for the refill, $g sir : ma''am;!', 12, 0, 100, 0, 0, 0, 35418, 0, 'Kezan Partygoer - drink'),
(35175, 5, 2, 'This sparkling white wine is delicious! Wherever did you get it?', 12, 0, 100, 0, 0, 0, 35419, 0, 'Kezan Partygoer - drink'),
(35175, 5, 3, 'I think this one will have to be my last. I''m driving home after the party.', 12, 0, 100, 0, 0, 0, 35420, 0, 'Kezan Partygoer - drink'),
(35175, 5, 4, 'Thanksh!', 12, 0, 100, 0, 0, 0, 35421, 0, 'Kezan Partygoer - drink'),
(35175, 6, 0, 'I feel much better now...hic!', 12, 0, 100, 0, 0, 0, 35422, 0, 'Kezan Partygoer - bucket'),
(35175, 6, 1, 'Oh, my head hurtsh.', 12, 0, 100, 0, 0, 0, 35423, 0, 'Kezan Partygoer - bucket'),
(35175, 6, 2, 'Shorry about your shoes.', 12, 0, 100, 0, 0, 0, 35424, 0, 'Kezan Partygoer - bucket'),
(35175, 7, 0, 'A disco ball?! Groovy!', 12, 0, 100, 0, 0, 0, 35425, 0, 'Kezan Partygoer - dance'),
(35175, 7, 1, 'How do you like my moves, $n?', 12, 0, 100, 0, 0, 0, 35426, 0, 'Kezan Partygoer - dance'),
(35175, 7, 2, 'We should totally have a pants-off dance-off!', 12, 0, 100, 0, 0, 0, 35427, 0, 'Kezan Partygoer - dance'),
(35175, 7, 3, 'Shake it like a goblinoid picture!', 12, 0, 100, 0, 0, 0, 35428, 0, 'Kezan Partygoer - dance'),
(35175, 8, 0, 'Wow! That sure beats this puny, little sparkler!', 12, 0, 100, 0, 0, 0, 35429, 0, 'Kezan Partygoer - fireworks'),
(35175, 8, 1, 'You really stop at no expense, $n! Amazing!', 12, 0, 100, 0, 0, 0, 35430, 0, 'Kezan Partygoer - fireworks'),
(35175, 8, 2, 'Best... Party... Evar!', 12, 0, 100, 0, 0, 0, 35431, 0, 'Kezan Partygoer - fireworks'),
(35175, 8, 3, 'Woo hoo, fireworks! More, more!', 12, 0, 100, 0, 0, 0, 35432, 0, 'Kezan Partygoer - fireworks'),
(35175, 9, 0, 'Thanks. I was almost out. So hungry!', 12, 0, 100, 0, 0, 0, 35433, 0, 'Kezan Partygoer - food'),
(35175, 9, 1, 'These are the most delicious hors d''oeurves I have ever tasted. You must share your recipe, $n!', 12, 0, 100, 0, 0, 0, 35434, 0, 'Kezan Partygoer - food'),
(35175, 9, 2, 'Finger licking good!', 12, 0, 100, 0, 0, 0, 35435, 0, 'Kezan Partygoer - food'),
(35175, 9, 3, 'Nom, nom, nom!', 12, 0, 100, 0, 0, 0, 35436, 0, 'Kezan Partygoer - food'),
(35486, 0, 0, '...', 42, 0, 100, 0, 0, 0, 38461, 0, 'First Bank of Kezan Vault to Player - clear'),
(35486, 1, 0, 'You are breaking into the vault to retrieve your Personal Riches!', 42, 0, 100, 0, 0, 0, 35566, 0, 'First Bank of Kezan Vault to Player - intro 1'),
(35486, 2, 0, 'Use what is called for in your Goblin All-In-1-Der Belt below to crack open the vault!$B|TInterface\\Icons\\INV_Misc_EngGizmos_20.blp:64|t |TInterface\\Icons\\INV_Misc_Bomb_07.blp:64|t |TInterface\\Icons\\INV_Misc_Ear_NightElf_02.blp:64|t |TInterface\\Icons\\INV_Misc_EngGizmos_swissArmy.blp:64|t |TInterface\\Icons\\INV_Weapon_ShortBlade_21.blp:64|t', 42, 0, 100, 0, 0, 0, 35567, 0, 'First Bank of Kezan Vault to Player - intro 2'),
(35486, 3, 0, 'The vault will be cracked once the |cFFFF2222Vault Breaking progress bar reaches 100 percent!|r$B|TInterface\\Icons\\INV_Misc_coin_02.blp:64|t$BDoing the wrong thing at the wrong time will reduce the progress of the bar.', 42, 0, 100, 0, 0, 0, 35568, 0, 'First Bank of Kezan Vault to Player - intro 3'),
(35486, 4, 0, 'Good luck!', 42, 0, 100, 0, 0, 0, 35569, 0, 'First Bank of Kezan Vault to Player - intro 4'),
(35486, 5, 0, 'Correct!', 42, 0, 100, 0, 0, 0, 35702, 0, 'First Bank of Kezan Vault to Player - correct'),
(35486, 6, 0, 'Timed Out!', 42, 0, 100, 0, 0, 0, 35773, 0, 'First Bank of Kezan Vault to Player - timed out'),
(35486, 7, 0, 'Incorrect!', 42, 0, 100, 0, 0, 0, 35704, 0, 'First Bank of Kezan Vault to Player - incorrect'),
(35486, 8, 0, 'Use your |cFFFF2222Blastcrackers!|r$B|TInterface\\Icons\\INV_Misc_Bomb_07.blp:64|t', 42, 0, 100, 0, 0, 0, 35577, 0, 'First Bank of Kezan Vault to Player - Blastcrackers'),
(35486, 9, 0, 'Use your |cFFFF2222Ear-O-Scope!|r$B|TInterface\\Icons\\INV_Misc_Ear_NightElf_02.blp:64|t', 42, 0, 100, 0, 0, 0, 35578, 0, 'First Bank of Kezan Vault to Player - Ear-O-Scope'),
(35486, 10, 0, 'Use your |cFFFF2222Infinifold Lockpick!|r$B|TInterface\\Icons\\INV_Misc_EngGizmos_swissArmy.blp:64|t', 42, 0, 100, 0, 0, 0, 35579, 0, 'First Bank of Kezan Vault to Player - Infinifold Lockpick'),
(35486, 11, 0, 'Use your |cFFFF2222Kaja''mite Drill!|r$B|TInterface\\Icons\\INV_Weapon_ShortBlade_21.blp:64|t', 42, 0, 100, 0, 0, 0, 35576, 0, 'First Bank of Kezan Vault to Player - Kaja''mite Drill'),
(35486, 12, 0, 'Use your |cFFFF2222Amazing G-Ray!|r$B|TInterface\\Icons\\INV_Misc_EngGizmos_20.blp:64|t', 42, 0, 100, 0, 0, 0, 35700, 0, 'First Bank of Kezan Vault to Player - Amazing G-Ray'),
(35486, 13, 0, 'Success! You have your Personal Riches!$B$B|TInterface\\Icons\\INV_Misc_coin_02.blp:64|t', 42, 0, 100, 0, 0, 0, 35852, 0, 'First Bank of Kezan Vault to Player - success'),
(37680, 0, 0, 'We''ll have to go around.', 12, 0, 100, 0, 0, 0, 37257, 0, 'Sassy Hardwrench to Player'),
(37680, 1, 0, 'OUT OF THE WAY!', 14, 0, 100, 0, 0, 0, 37258, 0, 'Sassy Hardwrench to Player'),
(37680, 2, 0, 'Here we are, safe and... OH NO! We''ve been double-crossed!', 12, 0, 100, 0, 0, 0, 37259, 0, 'Sassy Hardwrench to Player');

-- Implicit targets: homie summons at the homie, Hot Rod knockback, shark despawn, Buccaneer summon, Deathwing summon,
-- the Waltz Right In beams, and the two footbomb spells (credit now comes from the target being hit)
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry` IN (66597, 66599, 66600, 66301, 69987, 70015, 66322, 66999, 91234, 91235, 91236, 91237, 69993, 70052);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(13, 1, 66597, 0, 0, 31, 0, 3, 34892, 0, 0, 0, 0, '', 'Rolling with my Homies: Summon Ace - target Ace'),
(13, 1, 66599, 0, 0, 31, 0, 3, 34954, 0, 0, 0, 0, '', 'Rolling with my Homies: Summon Gobber - target Gobber'),
(13, 1, 66600, 0, 0, 31, 0, 3, 34890, 0, 0, 0, 0, '', 'Rolling with my Homies: Summon Izzy - target Izzy'),
(13, 1, 66301, 0, 1, 31, 0, 3, 35063, 0, 0, 0, 0, '', 'Hot Rod - Knockback - target Kezan Citizen'),
(13, 1, 66301, 0, 2, 31, 0, 3, 35075, 0, 0, 0, 0, '', 'Hot Rod - Knockback - target Kezan Citizen'),
(13, 1, 66301, 0, 3, 31, 0, 3, 35234, 0, 0, 0, 0, '', 'Hot Rod - Knockback - target Hired Looter'),
(13, 1, 69987, 0, 0, 31, 0, 3, 37114, 0, 0, 0, 0, '', 'Necessary Roughness: Despawn Summoned Steamwheedle Sharks - target Steamwheedle Shark'),
(13, 1, 70015, 0, 0, 31, 0, 3, 48526, 0, 0, 0, 0, '', 'Necessary Roughness: Summon Bilgewater Buccaneer - at Bilgewater Buccaneer'),
(13, 1, 66322, 0, 0, 31, 0, 3, 37490, 0, 0, 0, 0, '', 'Fourth and Goal: Summon Deathwing - at ELM General Purpose Bunny Infinite'),
(13, 1, 66999, 0, 0, 31, 0, 3, 48925, 0, 0, 0, 0, '', 'Waltz Right In: Beam to Right Hand - target mook disguise'),
(13, 1, 91234, 0, 0, 31, 0, 3, 48925, 0, 0, 0, 0, '', 'Waltz Right In: Beam to Left Hand - target mook disguise'),
(13, 1, 91235, 0, 0, 31, 0, 3, 48925, 0, 0, 0, 0, '', 'Waltz Right In: Beam to Breath - target mook disguise'),
(13, 1, 91236, 0, 0, 31, 0, 3, 48925, 0, 0, 0, 0, '', 'Waltz Right In: Beam to Chest - target mook disguise'),
(13, 1, 91237, 0, 0, 31, 0, 3, 48925, 0, 0, 0, 0, '', 'Waltz Right In: Beam to Base - target mook disguise'),
(13, 1, 69993, 0, 0, 31, 0, 3, 37114, 0, 0, 0, 0, '', 'Throw Footbomb - target Steamwheedle Shark'),
(13, 1, 70052, 0, 0, 31, 0, 3, 37203, 0, 0, 0, 0, '', 'Kick Footbomb - target Fourth And Goal Target');

-- Waltz Right In: the mook disguise while the quest is in progress
DELETE FROM `spell_area` WHERE `spell`=67435 AND `area`=4768;
INSERT INTO `spell_area` (`spell`, `area`, `quest_start`, `quest_end`, `aura_spell`, `racemask`, `gender`, `flags`, `quest_start_status`, `quest_end_status`) VALUES
(67435, 4768, 14123, 0, 0, 0, 2, 3, 10, 11);

-- Hot Rod can be boarded again after leaving it
DELETE FROM `npc_spellclick_spells` WHERE `npc_entry`=34840 AND `spell_id`=46598;
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`, `user_type`) VALUES
(34840, 46598, 1, 0);

-- Life Savings: Sassy drives the Hot Rod
DELETE FROM `vehicle_template_accessory` WHERE `entry`=37676 AND `seat_id`=0;
INSERT INTO `vehicle_template_accessory` (`entry`, `accessory_entry`, `seat_id`, `minion`, `description`, `summontype`, `summontimer`) VALUES
(37676, 37680, 0, 1, 'Hot Rod - Sassy Hardwrench', 5, 0);

-- Necessary Roughness: Coach Crosscheck puts the player in a Bilgewater Buccaneer;
-- Life Savings: Sassy Hardwrench summons the Hot Rod she drives to the docks
DELETE FROM `smart_scripts` WHERE `entryorguid`=37106 AND `source_type`=0 AND `id`=4;
DELETE FROM `smart_scripts` WHERE `entryorguid`=34668 AND `source_type`=0 AND `id`=17;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `action_type`, `action_param1`, `action_param2`, `target_type`, `comment`) VALUES
(37106, 0, 4, 0, 19, 0, 100, 0, 24502, 134, 70015, 0, 7, 'Coach Crosscheck - On Quest ''Necessary Roughness'' Taken - Invoker Cast ''Necessary Roughness: Summon Bilgewater Buccaneer'''),
(34668, 0, 17, 0, 19, 0, 100, 0, 14126, 11, 70319, 0, 7, 'Sassy Hardwrench - On Quest ''Life Savings'' Taken - Cast ''Life Savings: Force Cast Summon the Hot Rod''');
