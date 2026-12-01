-- creature_queststarter: Legion quests (id >= 38000) whose giver is missing.
--
-- What was wrong: 1725 (creature, quest) pairs that both 7.3.5 reference databases (AshamaneCore, DestinyCore) carry are
-- not in `creature_queststarter`, so the quest cannot be picked up.
-- Source of the rows: AshamaneCore ADB_world_735.02 and DestinyCore DB_world_735.02 (`creature_queststarter`: id, quest; the references have
-- no VerifiedBuild column here, ours gets 0). 4 of the rows are in only one of the two dumps.
-- Column mapping: id -> id, quest -> quest, VerifiedBuild = 0.
-- Evidence independent of the two cores, per row:
--   * the quest id is in the 7.3.5.26972 client (QuestV2.db2) and our own sniffed quest_template row has a 7.x build;
--   * the creature template is in our (TDB, sniffed) creature_template;
--   * the quest's page on warcraft.wiki.gg (matched by quest id in its Questbox) names this NPC, by name, as the one that
--     starts the quest: 1725 of 1725 rows. (The wiki confirms the name; which of several same-named templates
--     carries the quest comes from the references.)
-- Left out: 131 rows the wiki does not confirm (no page / no id match: 69, page has no
--   start field: 48, page names a different NPC: 14); 7 holiday quests (they belong in game_event_creature_quest);
--   7 rows for quests that already have a hand-written row of this project (ours kept); every pre-Legion quest.
-- UNIT_NPC_FLAG_QUESTGIVER (2) is set on 154 templates that lack it here and have it in both references (the loader
-- rejects a relation whose template is not a quest giver).
-- Validated by a rolled-back dry run on the test database.

UPDATE `creature_template` SET `npcflag`=`npcflag`|2 WHERE `entry` IN (91065,91731,92683,92742,93029,93326,93538,93624,93735,93743,93744,93774,93776,93777,94346,94434,96083,97305,97306,97667);
UPDATE `creature_template` SET `npcflag`=`npcflag`|2 WHERE `entry` IN (97925,98801,99065,99905,100053,100331,103415,104630,104745,105055,105594,106095,106312,107499,108358,108375,108411,110018,110768,110791);
UPDATE `creature_template` SET `npcflag`=`npcflag`|2 WHERE `entry` IN (110986,111903,112546,112548,112549,112653,113325,115492,115863,116128,116302,116576,116858,117246,117259,117262,117263,117305,117308,117331);
UPDATE `creature_template` SET `npcflag`=`npcflag`|2 WHERE `entry` IN (117622,117709,117715,117770,117810,117871,117873,117888,118105,118214,118306,118307,118314,118316,118376,118528,118536,118537,119097,119259);
UPDATE `creature_template` SET `npcflag`=`npcflag`|2 WHERE `entry` IN (119338,119388,119527,119539,119543,119765,119886,120070,120118,120183,120221,120268,120281,120372,120529,120533,120738,120760,120763,120953);
UPDATE `creature_template` SET `npcflag`=`npcflag`|2 WHERE `entry` IN (120978,121224,121226,121230,121237,121260,121263,121345,121517,121518,121519,121520,121521,121578,121597,122378,122621,123148,123149,123413);
UPDATE `creature_template` SET `npcflag`=`npcflag`|2 WHERE `entry` IN (123668,124070,124312,124595,124906,124972,124974,124975,124995,125246,125341,125343,125346,125349,125351,125443,125525,126160,126239,126307);
UPDATE `creature_template` SET `npcflag`=`npcflag`|2 WHERE `entry` IN (126408,126950,126954,127033,127051,127057,127083,128370,128722,128725,128735,129674,131326,133407);

DELETE FROM `creature_queststarter` WHERE (`id`,`quest`) IN (
(4311,44281),(6294,38345),(6294,38394),(6294,38396),(6294,38402),(6566,38346),(6566,38395),(6566,38397),(6566,38404),(10181,42987),(14347,43002),(32725,41638),
(32725,41644),(32725,41650),(32725,41656),(32725,41662),(32725,41668),(32725,41674),(32725,41680),(42465,41900),(42465,42068),(42465,42933),(42465,42935),(42465,42936),
(42465,42937),(42470,43003),(47684,40570),(47684,40634),(60968,43338),(73426,38143),(73426,38455),(89326,42692),(89398,39935),(89398,39936),(89398,39939),(89398,40058),
(89975,43521),(90250,39756),(90250,42848),(90250,42849),(90250,42850),(90250,42867),(90250,42886),(90250,43489),(90250,43493),(90250,43494),(90250,43534),(90250,43541),
(90250,43698),(90250,43699),(90259,42846),(90259,42885),(90259,42919),(90259,42966),(90259,42968),(90259,43424),(90259,43687),(90259,43697),(90259,44063),(90259,44370),
(90317,39877),(90317,39905),(90317,40048),(90369,38376),(90369,40408),(90369,42231),(90369,42770),(90417,39986),(90417,39987),(90417,40961),(90417,41804),(90417,41806),
(90417,43341),(90417,44009),(90417,44153),(90417,44412),(90417,44448),(90431,42423),(90463,39841),(90463,41778),(90738,42567),(90749,38052),(90783,38036),(90783,38057),
(90866,38053),(90866,38058),(90866,38558),(91029,38290),(91030,38243),(91031,38296),(91033,38287),(91034,38293),(91061,38203),(91065,38203),(91066,38225),(91066,38235),
(91066,38322),(91109,38377),(91109,38384),(91131,42756),(91144,42811),(91158,38360),(91158,38361),(91158,38362),(91190,43883),(91222,38312),(91223,38144),(91223,38145),
(91223,38147),(91223,38148),(91249,38413),(91249,38414),(91249,40568),(91462,40122),(91473,38332),(91481,38318),(91481,38405),(91531,38324),(91531,38339),(91531,38347),
(91553,38342),(91590,38357),(91590,38358),(91650,40573),(91731,39746),(91866,38933),(91866,39722),(92183,38499),(92183,38500),(92183,38505),(92183,38513),(92183,38515),
(92183,38522),(92183,38523),(92183,38524),(92183,38563),(92183,38564),(92183,39348),(92183,39349),(92183,39350),(92183,39351),(92183,39681),(92183,39702),(92183,42081),
(92183,44449),(92194,38506),(92195,38507),(92195,39847),(92195,39931),(92195,39932),(92195,39933),(92195,39934),(92195,39944),(92195,39948),(92195,39953),(92195,39954),
(92195,39955),(92195,39957),(92195,39959),(92218,38624),(92242,38514),(92242,38518),(92242,38531),(92242,38532),(92242,38559),(92242,39334),(92242,39699),(92243,38533),
(92243,38534),(92243,38536),(92243,38537),(92243,38538),(92243,38539),(92243,38540),(92243,38541),(92243,38542),(92243,38833),(92245,38519),(92264,38525),(92264,38526),
(92264,38527),(92264,38528),(92264,38530),(92264,38798),(92264,38799),(92414,38059),(92420,38582),(92458,39325),(92458,39326),(92458,39327),(92458,39328),(92458,39329),
(92458,39330),(92458,39331),(92458,39332),(92458,39335),(92458,39336),(92458,39337),(92458,39339),(92458,39340),(92458,39341),(92458,39344),(92458,39345),(92458,39346),
(92458,39347),(92458,39430),(92458,39645),(92464,40014),(92464,40016),(92464,40019),(92464,40026),(92464,40031),(92464,40035),(92464,40037),(92464,40039),(92464,40041),
(92464,40042),(92539,39796),(92539,39804),(92539,40001),(92539,40078),(92539,43596),(92561,38612),(92566,38613),(92566,38614),(92567,38615),(92569,38618),(92573,38617),
(92618,38646),(92618,38647),(92620,38645),(92620,38691),(92680,38662),(92680,38663),(92683,38644),(92697,38655),(92710,38753),(92738,39015),(92742,38595),(92783,38684),
(92783,41749),(92842,38717),(92842,38718),(92850,38714),(92850,38715),(92850,38724),(93027,38721),(93029,38719),(93189,38888),(93189,38901),(93231,38778),(93231,38808),
(93231,38810),(93231,38811),(93231,39791),(93234,38818),(93326,38834),(93354,38014),(93446,38816),(93446,38817),(93520,40855),(93520,40863),(93520,40864),(93520,40870),
(93520,40878),(93520,40879),(93520,40880),(93522,40178),(93522,40179),(93522,40184),(93522,40190),(93522,40198),(93522,40202),(93523,39958),(93523,40176),(93523,40177),
(93523,40180),(93523,40183),(93523,40196),(93523,40197),(93523,40200),(93523,40201),(93523,40211),(93523,40215),(93523,40241),(93523,41889),(93525,38958),(93526,40523),
(93526,40529),(93526,40530),(93526,40531),(93526,40535),(93526,40538),(93526,40540),(93527,40524),(93527,40559),(93527,40560),(93527,40561),(93530,39875),(93530,39876),
(93531,39874),(93531,39878),(93531,39881),(93531,39891),(93531,39903),(93531,39920),(93538,40857),(93538,41164),(93538,41167),(93538,41171),(93538,41174),(93538,41183),
(93538,41186),(93539,40545),(93539,40860),(93539,40865),(93539,40869),(93539,40871),(93539,40877),(93539,40882),(93541,40132),(93541,40137),(93541,40142),(93541,40144),
(93541,40146),(93541,40152),(93541,40157),(93541,40159),(93542,38946),(93542,38952),(93542,38954),(93542,38956),(93542,38962),(93542,38964),(93542,38966),(93542,38967),
(93542,39602),(93543,40562),(93550,44217),(93581,38246),(93600,40220),(93600,40221),(93603,38873),(93603,39153),(93603,39154),(93624,38872),(93677,38889),(93691,38786),
(93691,38787),(93735,38792),(93743,38793),(93744,38794),(93773,38904),(93774,38803),(93776,38804),(93777,38805),(93779,39063),(93805,38909),(93805,39025),(93805,39026),
(93826,38911),(93826,38912),(93826,38913),(93826,40515),(93826,49773),(93833,39491),(93833,39496),(93836,39860),(93841,38910),(93841,39318),(93846,39776),(93846,39781),
(93846,42088),(93846,42512),(93890,38922),(93967,38951),(93967,38953),(93967,38955),(93967,38957),(93967,38959),(93967,38960),(93967,38961),(93967,38963),(93969,38968),
(93969,38970),(93971,38969),(93974,39338),(93974,44112),(93976,38975),(93977,38974),(93978,38971),(94068,39305),(94068,40069),(94068,40070),(94068,40071),(94068,42425),
(94101,39178),(94117,39117),(94138,42501),(94138,42502),(94159,40847),(94159,43841),(94159,43852),(94179,38142),(94179,38381),(94179,38382),(94227,38878),(94228,38882),
(94318,39060),(94318,39061),(94318,39062),(94346,39059),(94409,39123),(94409,39124),(94409,39386),(94409,39392),(94409,40134),(94409,40135),(94409,40170),(94409,40216),
(94409,40228),(94409,40244),(94434,39859),(94522,39419),(94561,39133),(94561,39134),(94571,39575),(94863,38671),(94870,40792),(94977,38714),(94977,38715),(95117,41707),
(95186,39316),(95186,39614),(95191,39272),(95191,39490),(95202,39354),(95256,39372),(95256,39373),(95256,39374),(95256,39455),(95392,39456),(95392,40229),(95395,39383),
(95396,39384),(95410,39321),(95410,39322),(95410,39387),(95410,39429),(95421,39391),(95421,39425),(95421,39426),(95421,39588),(95438,39867),(95611,39155),(95799,39437),
(95799,39438),(95799,39439),(95799,39440),(95804,39122),(95921,39092),(95956,39277),(95956,39661),(96083,39323),(96084,42590),(96183,42815),(96254,38331),(96254,38473),
(96254,38611),(96254,39590),(96257,39594),(96258,39597),(96270,39579),(96444,38965),(96465,39652),(96469,40579),(96469,42918),(96513,39417),(96513,39656),(96513,39670),
(96520,39488),(96527,40224),(96527,41335),(96527,42932),(96528,40276),(96528,41510),(96530,40341),(96530,43644),(96530,43645),(96539,40225),(96539,42931),(96541,39771),
(96644,38206),(96663,39800),(96686,39698),(96686,39801),(96746,41740),(96746,41741),(96746,41772),(96746,41775));
INSERT INTO `creature_queststarter` (`id`,`quest`,`VerifiedBuild`) VALUES
(4311,44281,0), -- Holgar Stormaxe: To Be Prepared
(6294,38345,0), -- Krom Stoutarm: Numismatics
(6294,38394,0), -- Krom Stoutarm: Completionism
(6294,38396,0), -- Krom Stoutarm: A Curious Oddity
(6294,38402,0), -- Krom Stoutarm: The Same, But Different
(6566,38346,0), -- Estelle Gendry: Numismatics
(6566,38395,0), -- Estelle Gendry: Completionism
(6566,38397,0), -- Estelle Gendry: A Curious Oddity
(6566,38404,0), -- Estelle Gendry: The Same, But Different
(10181,42987,0), -- Lady Sylvanas Windrunner: The Victor's Spoils
(14347,43002,0), -- Highlord Demitrian: Blessed Blade of the Windseeker
(32725,41638,0), -- Warmage Silva: Work Order: Leystone Gauntlets
(32725,41644,0), -- Warmage Silva: Work Order: Warhide Gloves
(32725,41650,0), -- Warmage Silva: Work Order: Silkweave Hood
(32725,41656,0), -- Warmage Silva: Work Order: Azsunite Loop
(32725,41662,0), -- Warmage Silva: Work Order: Ancient Rejuvenation Potions
(32725,41668,0), -- Warmage Silva: Vantus Rune Work Order: Il'gynoth, The Heart of Corruption
(32725,41674,0), -- Warmage Silva: Work Order: Word of Intellect
(32725,41680,0), -- Warmage Silva: Work Order: Failure Detection Pylon
(42465,41900,0), -- Therazane: A Promise of Earth
(42465,42068,0), -- Therazane: The Return of Twilight
(42465,42933,0), -- Therazane: The Troggs that Fel to Earth
(42465,42935,0), -- Therazane: Stone Drake Rescue
(42465,42936,0), -- Therazane: Clutch Play
(42465,42937,0), -- Therazane: Needlerock Beatdown
(42470,43003,0), -- Ma'haat the Indomitable: Return to Janai
(47684,40570,0), -- King Phaoris: Into The Heavens
(47684,40634,0), -- King Phaoris: Thunder on the Sands
(60968,43338,0), -- Xuen: The Codex of Ra
(73426,38143,0), -- Rylissa Bearsong: Awakening the Archdruid
(73426,38455,0), -- Rylissa Bearsong: Frenzied Furbolgs
(89326,42692,0), -- Kallistia Starlance: Children of Nar'thalas
(89398,39935,0), -- Allari the Souleater: The Price of Power
(89398,39936,0), -- Allari the Souleater: Inscription of the Body
(89398,39939,0), -- Allari the Souleater: Scribal Knowledge
(89398,40058,0), -- Allari the Souleater: Defense Symbology
(89975,43521,0), -- Senegos: The Emerald Nightmare: Essence of Power
(90250,39756,0), -- Lord Grayson Shadowbreaker: A Sound Plan
(90250,42848,0), -- Lord Grayson Shadowbreaker: Recruiting the Troops
(90250,42849,0), -- Lord Grayson Shadowbreaker: Wrath and Justice
(90250,42850,0), -- Lord Grayson Shadowbreaker: Tech It Up a Notch
(90250,42867,0), -- Lord Grayson Shadowbreaker: Meeting of the Silver Hand
(90250,42886,0), -- Lord Grayson Shadowbreaker: To Faronaar
(90250,43489,0), -- Lord Grayson Shadowbreaker: To Felblaze Ingress
(90250,43493,0), -- Lord Grayson Shadowbreaker: Black Rook Hold: Lord Ravencrest
(90250,43494,0), -- Lord Grayson Shadowbreaker: Silver Hand Knights
(90250,43534,0), -- Lord Grayson Shadowbreaker: Blood of Sargeras
(90250,43541,0), -- Lord Grayson Shadowbreaker: United As One
(90250,43698,0), -- Lord Grayson Shadowbreaker: Lumenstone
(90250,43699,0), -- Lord Grayson Shadowbreaker: Defenders of the World
(90259,42846,0), -- Lord Maxwell Tyrosus: The Blood Matriarch
(90259,42885,0), -- Lord Maxwell Tyrosus: The Highlord's Command
(90259,42919,0), -- Lord Maxwell Tyrosus: The Scion's Legacy
(90259,42966,0), -- Lord Maxwell Tyrosus: The Highlord's Command
(90259,42968,0), -- Lord Maxwell Tyrosus: The Highlord's Command
(90259,43424,0), -- Lord Maxwell Tyrosus: A Hero's Weapon
(90259,43687,0), -- Lord Maxwell Tyrosus: Walking in Shadows
(90259,43697,0), -- Lord Maxwell Tyrosus: Warriors of Light
(90259,44063,0), -- Lord Maxwell Tyrosus: Bolstering Your Arsenal
(90259,44370,0), -- Lord Maxwell Tyrosus: Completing Your Arsenal
(90317,39877,0), -- Jace Darkweaver: In the Loop
(90317,39905,0), -- Jace Darkweaver: Ringing True
(90317,40048,0), -- Jace Darkweaver: Strings of the Puppet Masters
(90369,38376,0), -- Lord Maxwell Tyrosus: The Search for the Highlord
(90369,40408,0), -- Lord Maxwell Tyrosus: Weapons of Legend
(90369,42231,0), -- Lord Maxwell Tyrosus: The Mysterious Paladin
(90369,42770,0), -- Lord Maxwell Tyrosus: Seeking Guidance
(90417,39986,0), -- Archmage Khadgar: Magic Message
(90417,39987,0), -- Archmage Khadgar: Trail of Echoes
(90417,40961,0), -- Archmage Khadgar: The Dalaran Fountain
(90417,41804,0), -- Archmage Khadgar: Ask and You Shall Receive
(90417,41806,0), -- Archmage Khadgar: Return to Jace
(90417,43341,0), -- Archmage Khadgar: Uniting the Isles
(90417,44009,0), -- Archmage Khadgar: A Falling Star
(90417,44153,0), -- Archmage Khadgar: Light's Charge
(90417,44412,0), -- Archmage Khadgar: Enemies Everywhere
(90417,44448,0), -- Archmage Khadgar: In the House of Light and Shadow
(90431,42423,0), -- Archmage Ansirem Runeweaver: Archmage Vargoth's Retreat
(90463,39841,0), -- Archmage Karlain: Friends in Low Places
(90463,41778,0), -- Archmage Karlain: Firing Up the Forge
(90738,42567,0), -- Stellagosa: Cursed to Wither
(90749,38052,0), -- Sky Admiral Rogers: Boarded!
(90783,38036,0), -- Mishka: Supplies From the Skies
(90783,38057,0), -- Mishka: The Lost Legion
(90866,38053,0), -- Tinkmaster Overspark: Assault and Battery
(90866,38058,0), -- Tinkmaster Overspark: Lightning Rod
(90866,38558,0), -- Tinkmaster Overspark: See Ya Later, Oscillator
(91029,38290,0), -- Rath'thul Moonvale: Some Dust
(91030,38243,0), -- Trixxy Volt: A Bit of Ore
(91031,38296,0), -- Nicholas Mitrik: Herbs Galore
(91033,38287,0), -- Zeezu: Raw Beast Hides
(91034,38293,0), -- Calvo Klyne: Sumptuous Fur
(91061,38203,0), -- Cellarman Voodani: Challiane Vineyards
(91065,38203,0), -- Cellarman Voodani: Challiane Vineyards
(91066,38225,0), -- Elothir: Death to the Witchmother
(91066,38235,0), -- Elothir: Solid as a Rock
(91066,38322,0), -- Elothir: Return to the Grove
(91109,38377,0), -- Malfurion Stormrage: The Emerald Queen
(91109,38384,0), -- Malfurion Stormrage: Nature's Call
(91131,42756,0), -- Runas the Shamed: Hunger's End
(91144,42811,0), -- Lord Maxwell Tyrosus: We Meet at Light's Hope
(91158,38360,0), -- Nathanos Blightcaller: The Windrunner's Fate
(91158,38361,0), -- Nathanos Blightcaller: Wrath of the Blightcaller
(91158,38362,0), -- Nathanos Blightcaller: A Grim Trophy
(91190,43883,0), -- Sister Elda: Hitting the Books
(91222,38312,0), -- Commander Lorna Crowley: A Grapple a Day
(91223,38144,0), -- Koda Steelclaw: The Demons Below
(91223,38145,0), -- Koda Steelclaw: Out of the Dream
(91223,38147,0), -- Koda Steelclaw: Entangled Dreams
(91223,38148,0), -- Koda Steelclaw: Return to the Grove
(91249,38413,0), -- Vethir: Wings of Liberty
(91249,38414,0), -- Vethir: Heart of a Dragon
(91249,40568,0), -- Vethir: Fury of the Storm
(91462,40122,0), -- Malfurion Stormrage: Cenarius, Keeper of the Grove
(91473,38332,0), -- Dread-Rider Cullen: The Ranger Lord
(91481,38318,0), -- Commander Lorna Crowley: No Wings Required
(91481,38405,0), -- Commander Lorna Crowley: To Weather the Storm
(91531,38324,0), -- Colborn the Unworthy: Accessories of the Cursed
(91531,38339,0), -- Colborn the Unworthy: A Little Kelp From My Foes
(91531,38347,0), -- Colborn the Unworthy: Stealth by Seaweed
(91553,38342,0), -- Commander Lorna Crowley: Another Way
(91590,38357,0), -- Apothecary Withers: Side Effects May Include Mild Undeath
(91590,38358,0), -- Apothecary Withers: Pump it Up
(91650,40573,0), -- Evelle Nightwhisper: The Nightmare Lord
(91731,39746,0), -- Thrall: A Ring Unbroken
(91866,38933,0), -- Lord Maxwell Tyrosus: Logistical Matters
(91866,39722,0), -- Lord Maxwell Tyrosus: Forging New Strength
(92183,38499,0), -- Alard Schmied: Strange New Ores
(92183,38500,0), -- Alard Schmied: Leysmithing Mastery
(92183,38505,0), -- Alard Schmied: Engineers: Not COMPLETELY Useless
(92183,38513,0), -- Alard Schmied: The Highmountain Smiths
(92183,38515,0), -- Alard Schmied: Nature Provides
(92183,38522,0), -- Alard Schmied: Not Just Weapons and Armor
(92183,38523,0), -- Alard Schmied: Leystone Hoofplates
(92183,38524,0), -- Alard Schmied: Felsmith Nal'ryssa
(92183,38563,0), -- Alard Schmied: Flower-Pickers and Potion-Quaffers
(92183,38564,0), -- Alard Schmied: A Sweet Bargain
(92183,39348,0), -- Alard Schmied: Halls of Valor: The Prime Ingredient
(92183,39349,0), -- Alard Schmied: Black Rook Hold: Heavy, But Helpful
(92183,39350,0), -- Alard Schmied: Maw of Souls: A Hope in Helheim
(92183,39351,0), -- Alard Schmied: The Emerald Nightmare: Rage Fire
(92183,39681,0), -- Alard Schmied: The Properties of Leystone
(92183,39702,0), -- Alard Schmied: Legend of Black Rook Hold
(92183,42081,0), -- Alard Schmied: In With the New
(92183,44449,0), -- Alard Schmied: Advanced Quenching
(92194,38506,0), -- Timofey Oshenko: Chicken Scratch
(92195,38507,0), -- Professor Pallin: Secrets of Leysmithing
(92195,39847,0), -- Professor Pallin: Sign This
(92195,39931,0), -- Professor Pallin: Smashing Herbs
(92195,39932,0), -- Professor Pallin: Fish Ink
(92195,39933,0), -- Professor Pallin: The Card Shark
(92195,39934,0), -- Professor Pallin: Our New Allies
(92195,39944,0), -- Professor Pallin: Mysterious Messages
(92195,39948,0), -- Professor Pallin: The Ink Flows
(92195,39953,0), -- Professor Pallin: Halls of Valor: Vision of Valor
(92195,39954,0), -- Professor Pallin: Mass Milling Techniques
(92195,39955,0), -- Professor Pallin: The Plot Thickens
(92195,39957,0), -- Professor Pallin: Demon Ink
(92195,39959,0), -- Professor Pallin: The Plot Thickens
(92218,38624,0), -- Thrymjaris: Cry Thunder!
(92242,38514,0), -- Barm Stonebreaker: You Are Not Worthy
(92242,38518,0), -- Barm Stonebreaker: From One Master to Another
(92242,38531,0), -- Barm Stonebreaker: Leystone Mastery
(92242,38532,0), -- Barm Stonebreaker: Maw of Souls: Hammered By The Storm
(92242,38559,0), -- Barm Stonebreaker: Worthy of the Stone
(92242,39334,0), -- Barm Stonebreaker: Thanks for Flasking
(92242,39699,0), -- Barm Stonebreaker: Ironhorn Leysmithing
(92243,38533,0), -- Muirn Ironhorn: Tribal Knowledge
(92243,38534,0), -- Muirn Ironhorn: Demonsteel Armguards
(92243,38536,0), -- Muirn Ironhorn: Demonsteel Waistguard
(92243,38537,0), -- Muirn Ironhorn: Demonsteel Pauldrons
(92243,38538,0), -- Muirn Ironhorn: Demonsteel Boots
(92243,38539,0), -- Muirn Ironhorn: Demonsteel Gauntlets
(92243,38540,0), -- Muirn Ironhorn: Demonsteel Helm
(92243,38541,0), -- Muirn Ironhorn: Demonsteel Greaves
(92243,38542,0), -- Muirn Ironhorn: Demonsteel Breastplate
(92243,38833,0), -- Muirn Ironhorn: The Art of Demonsteel
(92245,38519,0), -- Thala Steeltotem: Grayheft
(92264,38525,0), -- Felsmith Nal'ryssa: Part of the Team
(92264,38526,0), -- Felsmith Nal'ryssa: Smith Under Fire
(92264,38527,0), -- Felsmith Nal'ryssa: Nal'ryssa's Technique
(92264,38528,0), -- Felsmith Nal'ryssa: Leystone's Potential
(92264,38530,0), -- Felsmith Nal'ryssa: The Firmament Stone
(92264,38798,0), -- Felsmith Nal'ryssa: A Shred of Your Humanity
(92264,38799,0), -- Felsmith Nal'ryssa: Darkheart Thicket: Nal'ryssa's Sisters
(92414,38059,0), -- Knight-Captain Rhodes: Pins and Needles
(92420,38582,0), -- Ysera: To Old Friends
(92458,39325,0), -- Deucus Valdera: Get Your Mix On
(92458,39326,0), -- Deucus Valdera: Missing Shipments
(92458,39327,0), -- Deucus Valdera: There's a Scribe for That
(92458,39328,0), -- Deucus Valdera: Ancient Knowledge
(92458,39329,0), -- Deucus Valdera: A Dormant Burner
(92458,39330,0), -- Deucus Valdera: Ley Hunting
(92458,39331,0), -- Deucus Valdera: Eye of Azshara: Put a Cork in It
(92458,39332,0), -- Deucus Valdera: Furbolg Firewater
(92458,39335,0), -- Deucus Valdera: Neltharion's Lair: Potent Powder
(92458,39336,0), -- Deucus Valdera: We Need More Powder!
(92458,39337,0), -- Deucus Valdera: Forlorn Filter
(92458,39339,0), -- Deucus Valdera: A Fragile Crucible
(92458,39340,0), -- Deucus Valdera: Lining the Crucible
(92458,39341,0), -- Deucus Valdera: Vault of the Wardens: Demon's Bile
(92458,39344,0), -- Deucus Valdera: Going Underground
(92458,39345,0), -- Deucus Valdera: Calibration Experts
(92458,39346,0), -- Deucus Valdera: Testing the Calibration
(92458,39347,0), -- Deucus Valdera: Channeling Our Efforts
(92458,39430,0), -- Deucus Valdera: Flasking for a Favor
(92458,39645,0), -- Deucus Valdera: Calibration Experts
(92464,40014,0), -- Kuhuine Tenderstride: Spayed by the Spade
(92464,40016,0), -- Kuhuine Tenderstride: Desperation Breeds Ingenuity
(92464,40019,0), -- Kuhuine Tenderstride: An Empathetic Herb
(92464,40026,0), -- Kuhuine Tenderstride: Chase the Culprit
(92464,40031,0), -- Kuhuine Tenderstride: Vrykul Herblore
(92464,40035,0), -- Kuhuine Tenderstride: The Gentlest Touch
(92464,40037,0), -- Kuhuine Tenderstride: The Spade's Blade
(92464,40039,0), -- Kuhuine Tenderstride: Tharillon's Fall
(92464,40041,0), -- Kuhuine Tenderstride: Felwort Analysis
(92464,40042,0), -- Kuhuine Tenderstride: The Emerald Nightmare: Felwort Mastery
(92539,39796,0), -- Havi: To Haustvald
(92539,39804,0), -- Havi: Speaking of Bones
(92539,40001,0), -- Havi: Knocking on Valor's Door
(92539,40078,0), -- Havi: A Heavy Burden
(92539,43596,0), -- Havi: Maw of Souls: Piercing the Mists
(92561,38612,0), -- Dread-Rider Cullen: A Grapple a Day
(92566,38613,0), -- Dread-Rider Cullen: No Wings Required
(92566,38614,0), -- Dread-Rider Cullen: To Weather the Storm
(92567,38615,0), -- Dread-Rider Cullen: Impalement Insurance
(92569,38618,0), -- Dread-Rider Cullen: Above the Winter Moonlight
(92573,38617,0), -- Dread-Rider Cullen: Another Way
(92618,38646,0), -- Granny Marl: A Sight For Sore Eyes
(92618,38647,0), -- Granny Marl: For the Corn!
(92620,38645,0), -- Commander Jarod Shadowsong: Children of the Night
(92620,38691,0), -- Commander Jarod Shadowsong: Jarod's Mission
(92680,38662,0), -- Lyanis Moonfall: Tears for Fears
(92680,38663,0), -- Lyanis Moonfall: The Die is Cast
(92683,38644,0), -- Emmeline: The Farmsteads
(92697,38655,0), -- Isoraen Nightstar: Root Cause
(92710,38753,0), -- Ysera: The Demon's Trail
(92738,39015,0), -- Grumpy: Grumpy
(92742,38595,0), -- Ysera: Malfurion's Fury
(92783,38684,0), -- Elothir: Reading the Leaves
(92783,41749,0), -- Elothir: Given to Corruption
(92842,38717,0), -- Commander Jarod Shadowsong: Black Rook Prison
(92842,38718,0), -- Commander Jarod Shadowsong: Kur'talos Ravencrest
(92850,38714,0), -- Commander Jarod Shadowsong: Maiev's Trail
(92850,38715,0), -- Commander Jarod Shadowsong: The Rook's Guard
(92850,38724,0), -- Commander Jarod Shadowsong: Brotherly Love
(93027,38721,0), -- Maiev Shadowsong: Lieutenant of the Tower
(93029,38719,0), -- Arduen Soulblade: Illidari Freedom
(93189,38888,0), -- Mama Diggs: The Highmountain Tauren
(93189,38901,0), -- Mama Diggs: The Felsmiths
(93231,38778,0), -- Vydhar: Turn the Keys
(93231,38808,0), -- Vydhar: Bjornharta
(93231,38810,0), -- Vydhar: The Dreaming Fungus
(93231,38811,0), -- Vydhar: Judgment Day
(93231,39791,0), -- Vydhar: Lay Them to Rest
(93234,38818,0), -- Ashildir: The Final Judgment
(93326,38834,0), -- Archmage Khadgar: Into the Fray
(93354,38014,0), -- Archmage Khadgar: Feasting on the Dragon
(93446,38816,0), -- Shieldmaiden Iounn: Breaking the Bonespeakers
(93446,38817,0), -- Shieldmaiden Iounn: Regal Remains
(93520,40855,0), -- Didi the Wrench: Our Man in Azsuna
(93520,40863,0), -- Didi the Wrench: Always the Last Thing
(93520,40864,0), -- Didi the Wrench: Modular Modifications
(93520,40870,0), -- Didi the Wrench: Here Comes the BOOM!
(93520,40878,0), -- Didi the Wrench: Assault on Violet Hold: Cheating Death
(93520,40879,0), -- Didi the Wrench: It's On With Automatons
(93520,40880,0), -- Didi the Wrench: Short Circuit
(93522,40178,0), -- Diane Cannings: Vestment Opportunity
(93522,40179,0), -- Diane Cannings: Stormheim Savagery
(93522,40184,0), -- Diane Cannings: Tauren Tanning
(93522,40190,0), -- Diane Cannings: Hardening the Hide
(93522,40198,0), -- Diane Cannings: Rats!
(93522,40202,0), -- Diane Cannings: The Final Lessons
(93523,39958,0), -- Namha Moonwater: Skin Deep
(93523,40176,0), -- Namha Moonwater: From Head to Toe
(93523,40177,0), -- Namha Moonwater: Leather Lady
(93523,40180,0), -- Namha Moonwater: Mail Men
(93523,40183,0), -- Namha Moonwater: Over Your Head
(93523,40196,0), -- Namha Moonwater: Adventuring Anxieties
(93523,40197,0), -- Namha Moonwater: The Necessary Materials
(93523,40200,0), -- Namha Moonwater: Battle Bonds
(93523,40201,0), -- Namha Moonwater: Playthings
(93523,40211,0), -- Namha Moonwater: Demon Flesh
(93523,40215,0), -- Namha Moonwater: Mounting Made Easy
(93523,40241,0), -- Namha Moonwater: Battle Bonds
(93523,41889,0), -- Namha Moonwater: Dazed of the Past
(93525,38958,0), -- Ainderu Summerleaf: The Right Color
(93526,40523,0), -- Tiffany Cartier: Facet-nating Friends
(93526,40529,0), -- Tiffany Cartier: Truly Outrageous
(93526,40530,0), -- Tiffany Cartier: An Eye for Detail
(93526,40531,0), -- Tiffany Cartier: Swift Vengeance
(93526,40535,0), -- Tiffany Cartier: Raising the Drogbar
(93526,40538,0), -- Tiffany Cartier: Lapidary Lessons
(93526,40540,0), -- Tiffany Cartier: Come at Me, Brul
(93527,40524,0), -- Timothy Jones: A Familiar Ring to It
(93527,40559,0), -- Timothy Jones: Black Rook Hold: The Raven's Wisdom
(93527,40560,0), -- Timothy Jones: Maw of Souls: Spiriting Away
(93527,40561,0), -- Timothy Jones: Halls of Valor: Jewel of the Heavens
(93530,39875,0), -- Ildine Sorrowspear: The Last Few
(93530,39876,0), -- Ildine Sorrowspear: Helping the Hunters
(93531,39874,0), -- Enchanter Nalthanis: Some Enchanted Evening
(93531,39878,0), -- Enchanter Nalthanis: Thunder Struck
(93531,39881,0), -- Enchanter Nalthanis: Fey Enchantments
(93531,39891,0), -- Enchanter Nalthanis: Cursed, But Convenient
(93531,39903,0), -- Enchanter Nalthanis: An Enchanting Home
(93531,39920,0), -- Enchanter Nalthanis: On Azure Wings
(93538,40857,0), -- Dariness the Learned: Bits and Pieces
(93538,41164,0), -- Dariness the Learned: One Step Closer
(93538,41167,0), -- Dariness the Learned: Fel Fragments
(93538,41171,0), -- Dariness the Learned: The Reliquary Calls
(93538,41174,0), -- Dariness the Learned: Worth Its Weight
(93538,41183,0), -- Dariness the Learned: Academic Exploration
(93538,41186,0), -- Dariness the Learned: History of Highmountain
(93539,40545,0), -- Hobart Grapplehammer: Aww Scrap!
(93539,40860,0), -- Hobart Grapplehammer: Resupplying the Line
(93539,40865,0), -- Hobart Grapplehammer: It's Not Rocket Science
(93539,40869,0), -- Hobart Grapplehammer: Fire and Forget
(93539,40871,0), -- Hobart Grapplehammer: 'Locke and Load
(93539,40877,0), -- Hobart Grapplehammer: Halls of Valor: Trigger Happy
(93539,40882,0), -- Hobart Grapplehammer: Court of Stars: Revamping the Recoil
(93541,40132,0), -- Kondal Huntsworn: In One Piece
(93541,40137,0), -- Kondal Huntsworn: Leather for Ske'rit
(93541,40142,0), -- Kondal Huntsworn: The Core of the Stormscale
(93541,40144,0), -- Kondal Huntsworn: Glielle
(93541,40146,0), -- Kondal Huntsworn: Seymour and Agnes
(93541,40152,0), -- Kondal Huntsworn: Scales for Ske'rit
(93541,40157,0), -- Kondal Huntsworn: An Unseemly Task
(93541,40159,0), -- Kondal Huntsworn: The Emerald Nightmare: The Pestilential Hide of Nythendra
(93542,38946,0), -- Tanithria: Consult the Locals
(93542,38952,0), -- Tanithria: Meticulous Precision
(93542,38954,0), -- Tanithria: Where's Lyndras?
(93542,38956,0), -- Tanithria: Where's Lyndras Again?
(93542,38962,0), -- Tanithria: The Path to Suramar City
(93542,38964,0), -- Tanithria: Where's Lyndras Now?
(93542,38966,0), -- Tanithria: Secret Silkweaving Methods
(93542,38967,0), -- Tanithria: The Nightborne Connection
(93542,39602,0), -- Tanithria: Where's Lyndras: Sewer Sleuthing
(93543,40562,0), -- Sminx Glasseye: A Personal Touch
(93550,44217,0), -- Quartermaster Ozorg: Armor Fit For A Deathlord
(93581,38246,0), -- Littlefur: Totemic Call
(93600,40220,0), -- Saylanna Riverbreeze: Thorny Dancing
(93600,40221,0), -- Saylanna Riverbreeze: Spread Your Lunarwings and Fly
(93603,38873,0), -- Nathanos Blightcaller: Clear the Deck!
(93603,39153,0), -- Nathanos Blightcaller: Dreadwake's Dilemma
(93603,39154,0), -- Nathanos Blightcaller: To Skold-Ashil
(93624,38872,0), -- Dread-Rider Cullen: The Dark Lady's Bidding
(93677,38889,0), -- Shivering Ashmaw Cub: Adopting the Adorable
(93691,38786,0), -- Ronos Ironhorn: Where Respect is Due
(93691,38787,0), -- Ronos Ironhorn: The Legend of Rethu Ironhorn
(93735,38792,0), -- Rethu Ironhorn: Rethu's Lesson
(93743,38793,0), -- Rethu Ironhorn: Rethu's Experience
(93744,38794,0), -- Rethu Ironhorn: Rethu's Sacrifice
(93773,38904,0), -- High Overlord Saurfang: Return to the Broken Shore
(93774,38803,0), -- Rin'thissa: Rin'thissa
(93776,38804,0), -- Lyrelle: Lyrelle
(93777,38805,0), -- Ondri: Ondri
(93779,39063,0), -- Commander Lorna Crowley: Shielded Secrets
(93805,38909,0), -- Spiritwalker Ebonhorn: Get to High Ground
(93805,39025,0), -- Spiritwalker Ebonhorn: Grasp of the Underking
(93805,39026,0), -- Spiritwalker Ebonhorn: The Drogbar
(93826,38911,0), -- Mayla Highmountain: The Rivermane Tribe
(93826,38912,0), -- Mayla Highmountain: The Bloodtotem Tribe
(93826,38913,0), -- Mayla Highmountain: The Skyhorn Tribe
(93826,40515,0), -- Mayla Highmountain: A Walk With the Spirits
(93826,49773,0), -- Mayla Highmountain: For the Horde
(93833,39491,0), -- Jale Rivermane: Ormgul the Pestilent
(93833,39496,0), -- Jale Rivermane: The Flow of the River
(93836,39860,0), -- Torok Bloodtotem: Rite of Blood
(93841,38910,0), -- Lasan Skyhorn: Rocs vs Eagles
(93841,39318,0), -- Lasan Skyhorn: Nursing the Wounds
(93846,39776,0), -- Mayla Highmountain: Battle Worms
(93846,39781,0), -- Mayla Highmountain: Neltharion's Lair: Death to the Underking
(93846,42088,0), -- Mayla Highmountain: Evacuate Snowmane
(93846,42512,0), -- Mayla Highmountain: Highmountain Stands
(93890,38922,0), -- Elder Sookh: Littlefur
(93967,38951,0), -- Lyndras: A Needle Need
(93967,38953,0), -- Lyndras: Advanced Needlework
(93967,38955,0), -- Lyndras: Sew Far, Sew Good
(93967,38957,0), -- Lyndras: Taking Inspiration
(93967,38959,0), -- Lyndras: Left Behind
(93967,38960,0), -- Lyndras: Lining Them Up
(93967,38961,0), -- Lyndras: Eye of Azshara: The Depraved Nightfallen
(93967,38963,0), -- Lyndras: The Final Lesson?
(93969,38968,0), -- Leyweaver Tytallo: Proof of Loyalty
(93969,38970,0), -- Leyweaver Tytallo: The Queen's Grace Loom
(93971,38969,0), -- Leyweaver Inondra: Master of Silkweave
(93974,39338,0), -- Leyweaver Erenyi: Return the Filter
(93974,44112,0), -- Leyweaver Erenyi: Trading for Dreams
(93976,38975,0), -- Leyweaver Mithrogane: Inspire Me!
(93977,38974,0), -- Leyweaver Tellumi: Halls of Valor: The Right Question
(93978,38971,0), -- Leyweaver Athystro: Exotic Textiles
(94068,39305,0), -- Oren Windstrider: Empty Nest
(94068,40069,0), -- Oren Windstrider: Fledgling Worm Guts
(94068,40070,0), -- Oren Windstrider: Eagle Egg Recovery
(94068,40071,0), -- Oren Windstrider: Tamer Takedown
(94068,42425,0), -- Oren Windstrider: Going Down, Going Up
(94101,39178,0), -- Laeni Silvershot: Moose on the Loose
(94117,39117,0), -- Cecily Radcliffe: Shriek No More
(94138,42501,0), -- Princess Tess Greymane: Finishing the Job
(94138,42502,0), -- Princess Tess Greymane: No Sanctuary
(94159,40847,0), -- Fleet Admiral Tethys: A Friendly Accord
(94159,43841,0), -- Fleet Admiral Tethys: Convincin' Old Yancey
(94159,43852,0), -- Fleet Admiral Tethys: Fancy Lads and Buccaneers
(94179,38142,0), -- Aranelle: Archdruid of the Claw
(94179,38381,0), -- Aranelle: Archdruid of Lore
(94179,38382,0), -- Aranelle: Archdruid of the Vale
(94227,38878,0), -- Lady Sylvanas Windrunner: Shielded Secrets
(94228,38882,0), -- Lady Sylvanas Windrunner: A New Life for Undeath
(94318,39060,0), -- Genn Greymane: Combustible Contagion
(94318,39061,0), -- Genn Greymane: Whispers from the Dark
(94318,39062,0), -- Genn Greymane: To Skold-Ashil
(94346,39059,0), -- Ensign Ward: To Catch a Banshee
(94409,39123,0), -- Hemet Nesingwary: Lion Stalkin'
(94409,39124,0), -- Hemet Nesingwary: Moose Shootin'
(94409,39386,0), -- Hemet Nesingwary: Procuring a Prototype
(94409,39392,0), -- Hemet Nesingwary: Bear Huntin'
(94409,40134,0), -- Hemet Nesingwary: Highmountain Hides
(94409,40135,0), -- Hemet Nesingwary: The Freedom to Roam
(94409,40170,0), -- Hemet Nesingwary: Amateur Hour
(94409,40216,0), -- Hemet Nesingwary: A Hunter at Heart
(94409,40228,0), -- Hemet Nesingwary: Scout It Out
(94409,40244,0), -- Hemet Nesingwary: That Guy in the Costume
(94434,39859,0), -- Addie Fizzlebog: Note-Eating Goats
(94522,39419,0), -- Maltha Silenthoof: Hex-a-Gone
(94561,39133,0), -- Warbrave Nava: No Time to Talk
(94561,39134,0), -- Warbrave Nava: Wrathshard
(94571,39575,0), -- Spiritwalker Ebonhorn: The Path of Huln
(94863,38671,0), -- Mender Onelle: Lost in Retreat
(94870,40792,0), -- Seer Kazal: A Shattered Path Through Time
(94977,38714,0), -- Commander Jarod Shadowsong: Maiev's Trail
(94977,38715,0), -- Commander Jarod Shadowsong: The Rook's Guard
(95117,41707,0), -- Aldos Duskwing: Wormtalon Wreckage
(95186,39316,0), -- Angler Creel: Trapped Tauren
(95186,39614,0), -- Angler Creel: Fish Out of Water
(95191,39272,0), -- Farmer Maya: Poisoned Crops
(95191,39490,0), -- Farmer Maya: Infestation
(95202,39354,0), -- Syndrelle: Wisp in the Willows
(95256,39372,0), -- Oakin Ironbull: Witch of the Wood
(95256,39373,0), -- Oakin Ironbull: Hags of a Feather
(95256,39374,0), -- Oakin Ironbull: An Audience with Torok
(95256,39455,0), -- Oakin Ironbull: Cave of the Blood Trial
(95392,39456,0), -- Navarrogg: Unexpected Allies
(95392,40229,0), -- Navarrogg: Step into the Dark
(95395,39383,0), -- Thaon Moonclaw: Dishonored
(95396,39384,0), -- Thaon Moonclaw: The Corruptor
(95410,39321,0), -- Lasan Skyhorn: The Three
(95410,39322,0), -- Lasan Skyhorn: The Witchqueen
(95410,39387,0), -- Lasan Skyhorn: The Skies of Highmountain
(95410,39429,0), -- Lasan Skyhorn: Assaulting the Haglands
(95421,39391,0), -- Navarrogg: Pet Rocks
(95421,39425,0), -- Navarrogg: Stonedark Crystal
(95421,39426,0), -- Navarrogg: Blood Debt
(95421,39588,0), -- Navarrogg: They Will Pay With Blood
(95438,39867,0), -- Ellias: I'm Not Lion!
(95611,39155,0), -- Lady Sylvanas Windrunner: Becoming the Ascendant
(95799,39437,0), -- Damrul the Stronk: Deep in the Cavern
(95799,39438,0), -- Damrul the Stronk: Guhruhlruhlruh
(95799,39439,0), -- Damrul the Stronk: Stonedark Relics
(95799,39440,0), -- Damrul the Stronk: You Lift, Brul?
(95804,39122,0), -- Genn Greymane: Ending the New Beginning
(95921,39092,0), -- Commander Lorna Crowley: Becoming the Ascendant
(95956,39277,0), -- Jale Rivermane: Spray and Prey
(95956,39661,0), -- Jale Rivermane: Lifespring Cavern
(96083,39323,0), -- Rordan Waterwise: Moozy's Sojourn
(96084,42590,0), -- Sella Waterwise: Moozy's Reunion
(96183,42815,0), -- Danath Trollbane: Return to the Broken Shore
(96254,38331,0), -- Havi: Havi's Test
(96254,38473,0), -- Havi: Will of the Thorignir
(96254,38611,0), -- Havi: Will of the Thorignir
(96254,39590,0), -- Havi: Ahead of the Game
(96257,39594,0), -- Yotnar: A Trial of Might
(96258,39597,0), -- Yotnar: The Blessing of the Watchers
(96270,39579,0), -- Ebyssian: The Backdoor
(96444,38965,0), -- Violet Hold Guard: Assault on Violet Hold: Into the Hold
(96465,39652,0), -- Vethir: Where Dragons Rule
(96469,40579,0), -- Odyn: Weapons of Legend
(96469,42918,0), -- Odyn: Demonic Runes
(96513,39417,0), -- Razik Gazbolt: Rating Razik
(96513,39656,0), -- Razik Gazbolt: Wolf Pack Attack
(96513,39670,0), -- Razik Gazbolt: Critter Scatter Shot
(96520,39488,0), -- Jale Rivermane: Balance of Elements
(96527,40224,0), -- Thrall: The Hammer in the Deep
(96527,41335,0), -- Thrall: The Elements Call...
(96527,42932,0), -- Thrall: What the Stonemother Knows
(96528,40276,0), -- Farseer Nobundo: The Maelstrom Beckons
(96528,41510,0), -- Farseer Nobundo: Azeroth Needs You
(96530,40341,0), -- Erunak Stonespeaker: Throne of the Tides: Azshara's Power
(96530,43644,0), -- Erunak Stonespeaker: To the Deeps
(96530,43645,0), -- Erunak Stonespeaker: Wavespeaker's Trail
(96539,40225,0), -- Stormcaller Mylra: A Ring Reforged
(96539,42931,0), -- Stormcaller Mylra: Where the Hammer Falls
(96541,39771,0), -- Rehgar Earthfury: The Voice of Thunder
(96644,38206,0), -- Sky Admiral Rogers: Making the Rounds
(96663,39800,0), -- Genn Greymane: Greymane's Gambit
(96686,39698,0), -- Lady Sylvanas Windrunner: Making the Rounds
(96686,39801,0), -- Lady Sylvanas Windrunner: The Splintered Fleet
(96746,41740,0), -- Advisor Sevel: Tech It Up A Notch
(96746,41741,0), -- Advisor Sevel: Troops in the Field
(96746,41772,0), -- Advisor Sevel: Ascendant of Flames
(96746,41775,0); -- Advisor Sevel: The Great Stonemother

DELETE FROM `creature_queststarter` WHERE (`id`,`quest`) IN (
(96746,42141),(96746,42142),(96746,42184),(96746,42188),(96746,42200),(96746,42208),(96746,42977),(96746,42986),(96746,42988),(96746,42996),(96746,42997),(96746,44465),
(96763,39680),(96763,39726),(96763,39729),(96984,39765),(96984,39768),(96984,39769),(97074,39803),(97094,39764),(97094,39773),(97130,39772),(97130,40339),(97130,40345),
(97140,40010),(97140,40011),(97140,40012),(97140,40125),(97140,40324),(97140,40325),(97140,41302),(97140,41303),(97140,41350),(97140,41637),(97140,41643),(97140,41649),
(97140,41655),(97140,41661),(97140,41673),(97140,41679),(97140,41760),(97140,41762),(97140,41877),(97140,42224),(97140,42488),(97140,42490),(97140,42829),(97140,42839),
(97140,43309),(97140,43314),(97140,43567),(97140,44636),(97140,44672),(97140,44691),(97258,39789),(97261,38501),(97261,38502),(97270,38815),(97296,40976),(97301,39862),
(97305,38459),(97306,38210),(97319,39837),(97344,39777),(97359,39949),(97359,39950),(97361,39842),(97361,39843),(97361,39844),(97361,39845),(97407,39780),(97419,39848),
(97419,39853),(97429,39838),(97480,39849),(97480,39850),(97480,39851),(97553,39027),(97553,39043),(97558,39855),(97662,42104),(97667,39873),(97718,39840),(97718,39863),
(97734,39940),(97734,39941),(97734,39943),(97748,39945),(97748,39946),(97748,39947),(97748,40052),(97762,39956),(97766,39960),(97846,39774),(97854,42596),(97891,40112),
(97892,39990),(97892,40388),(97903,39992),(97923,40651),(97923,41332),(97925,41094),(97973,40044),(97973,40046),(97973,43595),(97973,43596),(97974,40000),(97979,40002),
(97979,40003),(97979,40004),(97986,40005),(97988,40072),(98002,40653),(98002,42031),(98002,42032),(98002,42037),(98002,42584),(98002,42585),(98002,42586),(98002,42588),
(98008,42129),(98008,42719),(98008,43365),(98017,39879),(98017,39880),(98017,39883),(98026,39943),(98067,40045),(98067,40047),(98067,40049),(98067,40102),(98067,40230),
(98092,40997),(98092,42140),(98092,43013),(98092,43014),(98092,43015),(98100,43469),(98100,43470),(98100,43479),(98100,43485),(98102,41919),(98102,41921),(98102,41922),
(98102,42680),(98102,42684),(98102,42730),(98102,43249),(98102,43250),(98102,43253),(98102,43468),(98135,40021),(98135,40023),(98156,39882),(98156,39884),(98156,39889),
(98159,39906),(98159,39914),(98312,40008),(98312,40009),(98312,40123),(98312,42229),(98367,39904),(98367,40265),(98381,39910),(98489,40310),(98548,40956),(98548,43565),
(98584,38641),(98587,40120),(98675,39916),(98675,40130),(98698,39918),(98720,40138),(98720,40139),(98720,40140),(98720,40153),(98720,40154),(98720,40155),(98720,40158),
(98721,40147),(98721,40148),(98721,40149),(98737,43880),(98784,41413),(98791,40145),(98794,39988),(98801,40297),(98801,44489),(98825,38916),(98825,39983),(98825,40167),
(98825,40520),(98931,40181),(98931,40182),(98931,40187),(98931,40193),(98931,40199),(98931,40206),(98945,43054),(98948,40185),(98948,40186),(98948,40191),(98948,40192),
(98948,40203),(98948,40204),(98948,40205),(98948,40415),(98964,40188),(98964,40189),(98964,40194),(98964,40195),(98964,40207),(98964,40208),(98964,40209),(98964,40210),
(98969,40212),(98969,40213),(98969,40214),(99065,40266),(99065,40744),(99093,40227),(99093,40300),(99095,42414),(99153,39578),(99153,40219),(99179,40795),(99179,41945),
(99179,41946),(99179,42191),(99179,42210),(99180,40235),(99181,40236),(99183,40237),(99190,39577),(99254,41803),(99254,41863),(99262,41807),(99398,40270),(99420,39921),
(99420,39923),(99483,40306),(99483,40578),(99514,40307),(99514,40898),(99514,40901),(99531,43945),(99531,44006),(99544,40320),(99544,40331),(99559,40332),(99575,40315),
(99575,40319),(99575,40321),(99689,40327),(99788,40348),(99788,40368),(99788,40370),(99890,40328),(99890,40929),(99890,41097),(99890,41098),(99905,40217),(99948,40908),
(99948,40927),(100031,38566),(100053,40412),(100185,40401),(100185,40424),(100190,40400),(100190,40402),(100190,40419),(100192,40469),(100196,44250),(100323,40588),(100323,40834),
(100323,40931),(100331,40470),(100395,40517),(100438,40569),(100438,40636),(100438,40698),(100438,40793),(100438,41003),(100438,41038),(100438,41728),(100438,41849),(100438,41905),
(100438,42762),(100438,43319),(100438,43359),(100438,43973),(100438,44424),(100453,40522),(100475,40633),(100482,40668),(100482,43514),(100482,43517),(100482,43521),(100482,43581),
(100499,40541),(100499,40546),(100521,40547),(100538,40525),(100538,42214),(100573,38323),(100729,40604),(100729,40611),(100729,40835),(100729,40837),(100729,40932),(100729,40933),
(100775,40617),(100775,41230),(100776,40536),(100812,40900),(100823,40412),(100866,40760),(100873,40607),(100873,40983),(100939,40539),(101035,40605),(101035,41002),(101046,40704),
(101064,40644),(101076,40625),(101076,40642),(101076,40657),(101076,40683),(101076,40694),(101076,40713),(101076,40919),(101076,42366),(101097,40495),(101097,42128),(101097,42608),
(101097,43984),(101097,44089),(101195,40646),(101195,40654),(101195,41255),(101195,41468),(101195,42033),(101195,42051),(101195,42428),(101195,42432),(101195,42583),(101195,43409),
(101195,43980),(101195,44431),(101195,44443),(101195,46674),(101259,41782),(101282,40900),(101492,39333),(101492,39342),(101499,40747),(101499,40748),(101513,40839),(101513,40840),
(101513,40950),(101513,40994),(101513,42139),(101513,43829),(101513,43958),(101513,44034),(101513,44041),(101513,44116),(101513,44375),(101651,40785),(101656,40784),(101765,40970),
(101765,40971),(101766,40883),(101766,40972),(101767,40963),(101768,40965),(101768,40967),(101768,40969),(101768,41032),(101846,40990),(101846,40991),(101846,44581),(101848,40796),
(101848,40798),(102142,40830),(102193,40854),(102195,40856),(102195,40858),(102195,40859),(102196,40872),(102196,40873),(102196,40874),(102196,40875),(102197,40861),(102197,40862),
(102198,40866),(102198,40867),(102198,40868),(102309,40907),(102334,40334),(102390,41426),(102390,41709),(102410,40336),(102425,40964),(102425,40968),(102432,40962),(102478,40953),
(102478,41540),(102478,41542),(102570,40952),(102574,40955),(102574,41053),(102578,40954),(102594,40995),(102594,44178),(102600,41028),(102600,41138),(102641,43885),(102700,40267),
(102700,41085),(102700,41112),(102700,41124),(102700,41125),(102700,42001),(102700,42452),(102700,42476),(102700,42477),(102700,42479),(102700,42663),(102700,42703),(102700,43441),
(102700,44310),(102820,41086),(102820,41115),(102843,41039),(102845,41001),(102845,41499),(102938,41054),(102938,41056),(102940,41047),(102940,42519),(102988,38014),(103022,38675),
(103022,41708),(103022,41724),(103022,41890),(103023,40959),(103023,42134),(103023,42384),(103023,42403),(103023,42523),(103023,42524),(103023,42525),(103023,42526),(103092,41141),
(103131,41107),(103131,41256),(103131,41258),(103155,42491),(103155,43562),(103155,43563),(103155,43564),(103155,44492),(103155,44493),(103155,44495),(103175,41123),(103175,41146),
(103175,41307),(103175,41320),(103175,41465),(103175,41466),(103204,41139),(103204,41140),(103415,40392),(103482,41172),(103482,41173),(103482,41175),(103482,41176),(103482,41184),
(103484,41157),(103484,41165),(103484,41168),(103485,41187),(103485,41188),(103568,41452),(103568,41463),(103568,41473),(103569,41474),(103569,41475),(103569,41478),(103569,41494),
(103570,41197),(103570,41453),(103571,41469),(103571,41479),(103571,41480),(103571,41485),(103571,42223),(103693,44233));
INSERT INTO `creature_queststarter` (`id`,`quest`,`VerifiedBuild`) VALUES
(96746,42141,0), -- Advisor Sevel: Summoner Morn
(96746,42142,0), -- Advisor Sevel: Recruiting The Troops
(96746,42184,0), -- Advisor Sevel: Mission: Elemental Diplomacy
(96746,42188,0), -- Advisor Sevel: Nobundo Awaits
(96746,42200,0), -- Advisor Sevel: Mission: Investigating Deepholm
(96746,42208,0), -- Advisor Sevel: Return to the Firelands
(96746,42977,0), -- Advisor Sevel: Servant of the Windseeker
(96746,42986,0), -- Advisor Sevel: Enemies of Air
(96746,42988,0), -- Advisor Sevel: Worldmender
(96746,42996,0), -- Advisor Sevel: The Maelstrom Pillar: Air
(96746,42997,0), -- Advisor Sevel: The Maelstrom Pillar: Earth
(96746,44465,0), -- Advisor Sevel: Recruiting Earthcallers
(96763,39680,0), -- Saris Swifthammer: Between the Hammer...
(96763,39726,0), -- Saris Swifthammer: ...And the Anvil
(96763,39729,0), -- Saris Swifthammer: The Knowledge of Black Rook
(96984,39765,0), -- Oenia Skyhorn: Wax On, Wax Off
(96984,39768,0), -- Oenia Skyhorn: Candle to the Grave
(96984,39769,0), -- Oenia Skyhorn: The Gates of Wax
(97074,39803,0), -- Huginn: The Trials Continue
(97094,39764,0), -- Apprentice Rosalyn: Shiny, But Deadly
(97094,39773,0), -- Apprentice Rosalyn: The Soulkeeper's Fate
(97130,39772,0), -- Bluewax Gatekeeper: Can't Hold a Candle To You
(97130,40339,0), -- Bluewax Gatekeeper: Candle of Command
(97130,40345,0), -- Bluewax Gatekeeper: Burn the Candle at Both Ends
(97140,40010,0), -- First Arcanist Thalyssra: Tapping the Leylines
(97140,40011,0), -- First Arcanist Thalyssra: Oculeth's Workshop
(97140,40012,0), -- First Arcanist Thalyssra: An Old Ally
(97140,40125,0), -- First Arcanist Thalyssra: Branch of the Arcan'dor
(97140,40324,0), -- First Arcanist Thalyssra: Arcane Communion
(97140,40325,0), -- First Arcanist Thalyssra: Scenes from a Memory
(97140,41302,0), -- First Arcanist Thalyssra: Work Order: Starlight Roses
(97140,41303,0), -- First Arcanist Thalyssra: Supplies Needed: Starlight Roses
(97140,41350,0), -- First Arcanist Thalyssra: Work Order: Stonehide Leather
(97140,41637,0), -- First Arcanist Thalyssra: Work Order: Leystone Pauldrons
(97140,41643,0), -- First Arcanist Thalyssra: Work Order: Battlebound Leggings
(97140,41649,0), -- First Arcanist Thalyssra: Work Order: Silkweave Slippers
(97140,41655,0), -- First Arcanist Thalyssra: Work Order: Queen's Opal Pendant
(97140,41661,0), -- First Arcanist Thalyssra: Work Order: Skystep Potions
(97140,41673,0), -- First Arcanist Thalyssra: Work Order: Word of Mastery
(97140,41679,0), -- First Arcanist Thalyssra: Work Order: Deployable Bullet Dispenser
(97140,41760,0), -- First Arcanist Thalyssra: Kel'danath's Legacy
(97140,41762,0), -- First Arcanist Thalyssra: Sympathizers Among the Shal'dorei
(97140,41877,0), -- First Arcanist Thalyssra: Lady Lunastre
(97140,42224,0), -- First Arcanist Thalyssra: Cloaked in Moonshade
(97140,42488,0), -- First Arcanist Thalyssra: Thalyssra's Abode
(97140,42490,0), -- First Arcanist Thalyssra: The Arcway: Opening the Arcway
(97140,42829,0), -- First Arcanist Thalyssra: Make an Entrance
(97140,42839,0), -- First Arcanist Thalyssra: Seek the Unsavory
(97140,43309,0), -- First Arcanist Thalyssra: The Perfect Opportunity
(97140,43314,0), -- First Arcanist Thalyssra: Court of Stars: Beware the Fury of a Patient Elf
(97140,43567,0), -- First Arcanist Thalyssra: All In
(97140,44636,0), -- First Arcanist Thalyssra: Building an Army
(97140,44672,0), -- First Arcanist Thalyssra: Ancient Mana
(97140,44691,0), -- First Arcanist Thalyssra: Hungry Work
(97258,39789,0), -- Ootasa Galehoof: Eating Into Our Business
(97261,38501,0), -- Alard Schmied: Hatecoil Hammerwork
(97261,38502,0), -- Alard Schmied: The Methods of the Nightfallen
(97270,38815,0), -- Shieldmaiden Iounn: Waking the Shieldmaiden
(97296,40976,0), -- Archmage Khadgar: Audience with the Warchief
(97301,39862,0), -- Navarrogg: The Siegebrul
(97305,38459,0), -- Huginn: The Ancient Trials
(97306,38210,0), -- Muninn: The Ancient Trials
(97319,39837,0), -- Ashildir: An Unworthy Task
(97344,39777,0), -- Jale Rivermane: Buy Us Time
(97359,39949,0), -- Raethan: Once a Scribe Like You
(97359,39950,0), -- Raethan: An Odd Trinket
(97361,39842,0), -- Oxana Demonslay: One Mage's Trash
(97361,39843,0), -- Oxana Demonslay: The Muck Stops Here
(97361,39844,0), -- Oxana Demonslay: Cold Hard Coin
(97361,39845,0), -- Oxana Demonslay: The Obliterum Forge
(97407,39780,0), -- Lasan Skyhorn: The Underking
(97419,39848,0), -- Ashildir: A Desperate Bargain
(97419,39853,0), -- Ashildir: Victory is Eternal
(97429,39838,0), -- Camille Kleister: Fire!
(97480,39849,0), -- Ashildir: To Light the Way
(97480,39850,0), -- Ashildir: Sundered
(97480,39851,0), -- Ashildir: Allies in Death
(97553,39027,0), -- Warbrave Oro: Dargrul and the Hammer
(97553,39043,0), -- Warbrave Oro: Bitestone Enclave
(97558,39855,0), -- Ashildir: Paid in Lifeblood
(97662,42104,0), -- Jale Rivermane: The Underking Comes
(97667,39873,0), -- Navarrogg: I Have a Bad Feeling About This
(97718,39840,0), -- Vanessa Sellers: The Council's Approval
(97718,39863,0), -- Vanessa Sellers: Trial By Fel Fire
(97734,39940,0), -- Zaria Shadowheart: Runes of Power
(97734,39941,0), -- Zaria Shadowheart: Control is Key
(97734,39943,0), -- Zaria Shadowheart: The Burdens of Hunting
(97748,39945,0), -- Nicholo Swiftfuse: Runes Within the Ruins
(97748,39946,0), -- Nicholo Swiftfuse: Right Tool for the Job
(97748,39947,0), -- Nicholo Swiftfuse: Not So Complex?
(97748,40052,0), -- Nicholo Swiftfuse: Ancient Vrykul Mastered
(97762,39956,0), -- Bill Spearshaker: The Legacy Passed On
(97766,39960,0), -- Francis Serbacon: The Legacy Passed On
(97846,39774,0), -- Apprentice Rosalyn: Demon Detainment
(97854,42596,0), -- Liza Galestride: Mountainstrider Round-Up
(97891,40112,0), -- Unng Ak: Huln's War - Malorne's Favored
(97892,39990,0), -- Malfurion Stormrage: Huln's War - Reinforcements
(97892,40388,0), -- Malfurion Stormrage: Huln's War - Shadowsong
(97903,39992,0), -- Jarod Shadowsong: Huln's War - The Nathrezim
(97923,40651,0), -- Rensar Greathoof: The Seed of Ages
(97923,41332,0), -- Rensar Greathoof: Ascending The Circle
(97925,41094,0), -- Aviana: Hatchlings of the Talon
(97973,40044,0), -- Havi: Shadows in the Mists
(97973,40046,0), -- Havi: Scavenging the Shallows
(97973,43595,0), -- Havi: To Honor the Fallen
(97973,43596,0), -- Havi: Maw of Souls: Piercing the Mists
(97974,40000,0), -- Lorna Stoutfoot: A True Hunter
(97979,40002,0), -- Vethir: A Familiar Fate
(97979,40003,0), -- Vethir: Stem the Tide
(97979,40004,0), -- Vethir: Break the Spine
(97986,40005,0), -- Vethir: Stormheim's Salvation
(97988,40072,0), -- Havi: Halls of Valor: Securing the Aegis
(98002,40653,0), -- Skylord Omnuron: Making Trails
(98002,42031,0), -- Skylord Omnuron: Dire Growth
(98002,42032,0), -- Skylord Omnuron: Sampling the Nightmare
(98002,42037,0), -- Skylord Omnuron: Gathering the Dreamweavers
(98002,42584,0), -- Skylord Omnuron: Sister Lilith
(98002,42585,0), -- Skylord Omnuron: Recruiting the Troops
(98002,42586,0), -- Skylord Omnuron: A Glade Defense
(98002,42588,0), -- Skylord Omnuron: Branching Out
(98008,42129,0), -- Brightwing: The Pendant of Starlight
(98008,42719,0), -- Brightwing: Eye of Azshara: Cleansing the Dreamway
(98008,43365,0), -- Brightwing: The Cycle Continues
(98017,39879,0), -- Guron Twaintail: Strong Like the Earth
(98017,39880,0), -- Guron Twaintail: Waste Not
(98017,39883,0), -- Guron Twaintail: Cloaked in Tradition
(98026,39943,0), -- Baric Stormrunner: The Burdens of Hunting
(98067,40045,0), -- King Mrgl-Mrgl: Nature vs. Nurture
(98067,40047,0), -- King Mrgl-Mrgl: I'll Huff, I'll Puff...
(98067,40049,0), -- King Mrgl-Mrgl: Slime Time
(98067,40102,0), -- King Mrgl-Mrgl: Murlocs: The Next Generation
(98067,40230,0), -- King Mrgl-Mrgl: Oh, the Clawdacity!
(98092,40997,0), -- Nikki the Gossip: Lethal Efficiency
(98092,42140,0), -- Nikki the Gossip: A More Wretched Hive of Scum and Villainy
(98092,43013,0), -- Nikki the Gossip: The School of Roguery
(98092,43014,0), -- Nikki the Gossip: The Big Bad Wolfe
(98092,43015,0), -- Nikki the Gossip: What Winstone Suggests
(98100,43469,0), -- Taoshi: Where In the World is Mathias?
(98100,43470,0), -- Taoshi: Pruning the Garden
(98100,43479,0), -- Taoshi: The World is Not Enough
(98100,43485,0), -- Taoshi: A Burning Distraction
(98102,41919,0), -- Valeera Sanguinar: The Shadows Reveal
(98102,41921,0), -- Valeera Sanguinar: Closing In
(98102,41922,0), -- Valeera Sanguinar: Traitor!
(98102,42680,0), -- Valeera Sanguinar: Deciphering the Letter
(98102,42684,0), -- Valeera Sanguinar: Throwing SI:7 Off the Trail
(98102,42730,0), -- Valeera Sanguinar: Noggenfogger's Reasonable Request
(98102,43249,0), -- Valeera Sanguinar: The Raven's Eye
(98102,43250,0), -- Valeera Sanguinar: Off to Court
(98102,43253,0), -- Valeera Sanguinar: Maw of Souls: Ancient Vrykul Legends
(98102,43468,0), -- Valeera Sanguinar: Blood for the Wolfe
(98135,40021,0), -- Wildcrafter Osme: One Dead Plant is One Too Many
(98135,40023,0), -- Wildcrafter Osme: The Last Straw
(98156,39882,0), -- Nalamya: Darkheart Thicket: The Glamour Has Faded
(98156,39884,0), -- Nalamya: No Longer Worthy
(98156,39889,0), -- Nalamya: Led Astray
(98159,39906,0), -- Alynblaze: Prepping For Battle
(98159,39914,0), -- Alynblaze: Sentinel's Final Duty
(98312,40008,0), -- First Arcanist Thalyssra: The Only Way Out is Through
(98312,40009,0), -- First Arcanist Thalyssra: Arcane Thirst
(98312,40123,0), -- First Arcanist Thalyssra: The Nightborne Pact
(98312,42229,0), -- First Arcanist Thalyssra: Shal'Aran
(98367,39904,0), -- Tigrid the Charmer: Halls of Valor: Revenge of the Enchantress
(98367,40265,0), -- Tigrid the Charmer: A Touch of Magic
(98381,39910,0), -- Merrus Dawnwind: The Druid's Debt
(98489,40310,0), -- Shipwrecked Captive: Shipwrecked Captive
(98548,40956,0), -- Chief Telemancer Oculeth: Survey Says...
(98548,43565,0), -- Chief Telemancer Oculeth: Bring Home the Beacon
(98584,38641,0), -- Ysera: The Temple of Elune
(98587,40120,0), -- Morheim Ancestor: A Murky Fate
(98675,39916,0), -- Fallen Priestess: Turnabout Betrayal
(98675,40130,0), -- Fallen Priestess: Washed Clean
(98698,39918,0), -- Priestess Driana: The Absent Priestess
(98720,40138,0), -- Ske'rit: Trial of the Crusader: Hides of Legend
(98720,40139,0), -- Ske'rit: Halls of Valor: The Hide of Fenryr
(98720,40140,0), -- Ske'rit: Ske'rit's Leather Handbook
(98720,40153,0), -- Ske'rit: Return to Karazhan: Scales of Legend
(98720,40154,0), -- Ske'rit: Eye of Azshara: The Scales of Serpentrix
(98720,40155,0), -- Ske'rit: Ske'rit's Scale-Skinning Suggestions
(98720,40158,0), -- Ske'rit: Darkheart Thicket: Demons Be Different
(98721,40147,0), -- Seymour: Mother's Prized Knife
(98721,40148,0), -- Seymour: Red-Eyed Revenge
(98721,40149,0), -- Seymour: Drakol'nir Must Die
(98737,43880,0), -- Holt Thunderhorn: Hitting the Books
(98784,41413,0), -- Zen'kiki: What Could Go Wrong?
(98791,40145,0), -- Glielle: Under Down
(98794,39988,0), -- Eche'ro: Huln's War - Stormrage
(98801,40297,0), -- Lyana Darksorrow: Lyana Darksorrow
(98801,44489,0), -- Lyana Darksorrow: Lyana Darksorrow
(98825,38916,0), -- Spiritwalker Ebonhorn: Secrets of Highmountain
(98825,39983,0), -- Spiritwalker Ebonhorn: Huln's War - The Arrival
(98825,40167,0), -- Spiritwalker Ebonhorn: The Story of Huln
(98825,40520,0), -- Spiritwalker Ebonhorn: To See the Past
(98931,40181,0), -- Thanid Glowergold: Black Rook Bandit
(98931,40182,0), -- Thanid Glowergold: Too Good To Pass Up
(98931,40187,0), -- Thanid Glowergold: Links in the Chain
(98931,40193,0), -- Thanid Glowergold: Getting the Kinks Out
(98931,40199,0), -- Thanid Glowergold: Leather Legwork
(98931,40206,0), -- Thanid Glowergold: A Debt Paid
(98945,43054,0), -- Lao Shu: An Ample Stockpile
(98948,40185,0), -- Hrul Sharphoof: Shoulder the Burden
(98948,40186,0), -- Hrul Sharphoof: Drogbar Durability
(98948,40191,0), -- Hrul Sharphoof: Stamped Stories
(98948,40192,0), -- Hrul Sharphoof: Claw of the Land
(98948,40203,0), -- Hrul Sharphoof: Strength of the Past
(98948,40204,0), -- Hrul Sharphoof: Evolution of the Past
(98948,40205,0), -- Hrul Sharphoof: Respect for the Past
(98948,40415,0), -- Hrul Sharphoof: Well Spent Time
(98964,40188,0), -- Celea: Best Served Cold
(98964,40189,0), -- Celea: Naga Know-How
(98964,40194,0), -- Celea: Reclaimed Cargo
(98964,40195,0), -- Celea: A Daring Rescue
(98964,40207,0), -- Celea: Scales of the Arcane
(98964,40208,0), -- Celea: Eye of Azshara: Scales of the Sea
(98964,40209,0), -- Celea: Scales of the Earth
(98964,40210,0), -- Celea: Time Well Spent
(98969,40212,0), -- Stalriss Dawnrunner: Wrong End of the Knife
(98969,40213,0), -- Stalriss Dawnrunner: Hounds Abound
(98969,40214,0), -- Stalriss Dawnrunner: Fel Tanning
(99065,40266,0), -- Thaedris Feathersong: The Lost Advisor
(99065,40744,0), -- Thaedris Feathersong: An Ancient Recipe
(99093,40227,0), -- Thaedris Feathersong: Bad Intentions
(99093,40300,0), -- Thaedris Feathersong: Tools of the Trade
(99095,42414,0), -- Addie Fizzlebog: Champion: Addie Fizzlebog
(99153,39578,0), -- Spiritwalker Ebonhorn: Titanic Showdown
(99153,40219,0), -- Spiritwalker Ebonhorn: In Defiance of Deathwing
(99179,40795,0), -- Master Hsu: The Fight Begins
(99179,41945,0), -- Master Hsu: Tianji of the Ox
(99179,41946,0), -- Master Hsu: Building Our Troops
(99179,42191,0), -- Master Hsu: Tech It Up A Notch
(99179,42210,0), -- Master Hsu: Scrolls of Knowledge
(99180,40235,0), -- Kluk'kluk: Abrogator Arbitrator
(99181,40236,0), -- Fearsome Jang: The Dawning Light
(99183,40237,0), -- Renegade Ironworker: Work Work Stoppage
(99190,39577,0), -- Spiritwalker Ebonhorn: An Ancient Secret
(99254,41803,0), -- Altruis the Sufferer: Asking a Favor
(99254,41863,0), -- Altruis the Sufferer: Vengeance Will Be Ours
(99262,41807,0), -- Jace Darkweaver: Establishing a Connection
(99398,40270,0), -- Archmage Modera: The Path of Atonement
(99420,39921,0), -- Kharmeera: Neltharion's Lair: Rod of Azure
(99420,39923,0), -- Kharmeera: Down to the Core
(99483,40306,0), -- Thaedris Feathersong: The Last Chapter
(99483,40578,0), -- Thaedris Feathersong: Paying Respects
(99514,40307,0), -- Lyana Darksorrow: Glaive Circumstances
(99514,40898,0), -- Lyana Darksorrow: Fresh Meat
(99514,40901,0), -- Lyana Darksorrow: Grimwing the Devourer
(99531,43945,0), -- Aggra: Expanding Your Horizons
(99531,44006,0), -- Aggra: Your Fullest Potential
(99544,40320,0), -- Brandolf: Band of Blood Brothers
(99544,40331,0), -- Brandolf: Bite of the Sashj'tar
(99559,40332,0), -- Jarl Throndyr: Beach Bonfire
(99575,40315,0), -- Thaedris Feathersong: End of the Line
(99575,40319,0), -- Thaedris Feathersong: The Final Ingredient
(99575,40321,0), -- Thaedris Feathersong: Feathersong's Redemption
(99689,40327,0), -- Taldranis: Testing the Metal
(99788,40348,0), -- Morhun Rivertamer: Something in the Water
(99788,40368,0), -- Morhun Rivertamer: Turtle Powered
(99788,40370,0), -- Morhun Rivertamer: Purge the Unclean
(99890,40328,0), -- Lyana Darksorrow: A Fate Worse Than Dying
(99890,40929,0), -- Lyana Darksorrow: Symbols of Power
(99890,41097,0), -- Lyana Darksorrow: Shard of Vorgos
(99890,41098,0), -- Lyana Darksorrow: Shard of Kozak
(99905,40217,0), -- Shale Greyfeather: An Offering of Ammo
(99948,40908,0), -- Toryl: Jarl Come Back Now
(99948,40927,0), -- Toryl: Jandvik's Last Hope
(100031,38566,0), -- Lord Maxwell Tyrosus: A United Force
(100053,40412,0), -- Lyana Darksorrow: Azoran Must Die
(100185,40401,0), -- Iadreth: A Way Back In
(100185,40424,0), -- Iadreth: A Desperate Journey
(100190,40400,0), -- Vereesa Windrunner: Clandestine Operation
(100190,40402,0), -- Vereesa Windrunner: Clandestine Operation
(100190,40419,0), -- Vereesa Windrunner: Rescue Mission
(100192,40469,0), -- Astoril: Final Preparations
(100196,44250,0), -- Eadric the Pure: Champion of the Light
(100323,40588,0), -- Revil Kost: Following the Curse
(100323,40834,0), -- Revil Kost: Following the Curse
(100323,40931,0), -- Revil Kost: Following the Curse
(100331,40470,0), -- Iadreth: Quality of Life
(100395,40517,0), -- Genn Greymane: The Fallen Lion
(100438,40569,0), -- Iron-Body Ponshu: The Legend of the Sands
(100438,40636,0), -- Iron-Body Ponshu: Prepare To Strike
(100438,40698,0), -- Iron-Body Ponshu: Purity of Form
(100438,40793,0), -- Iron-Body Ponshu: A Matter of Planning
(100438,41003,0), -- Iron-Body Ponshu: The Emperor's Gift
(100438,41038,0), -- Iron-Body Ponshu: The Mead Master
(100438,41728,0), -- Iron-Body Ponshu: The Defense of Tian Monastery
(100438,41849,0), -- Iron-Body Ponshu: The Iron Fist
(100438,41905,0), -- Iron-Body Ponshu: Report from Tian Monastery
(100438,42762,0), -- Iron-Body Ponshu: The Wanderer's Companion
(100438,43319,0), -- Iron-Body Ponshu: The Way of the Tiger
(100438,43359,0), -- Iron-Body Ponshu: A Hero's Weapon
(100438,43973,0), -- Iron-Body Ponshu: Two Paths, Two Weapons
(100438,44424,0), -- Iron-Body Ponshu: Three Paths, Three Weapons
(100453,40522,0), -- Eitrigg: Fate of the Horde
(100475,40633,0), -- Li Li Stormstout: Off To Adventure!
(100482,40668,0), -- Senegos: Eye of Azshara: The Heart of Zin-Azshari
(100482,43514,0), -- Senegos: A Vainglorious Past
(100482,43517,0), -- Senegos: Darkheart Thicket: Fallen Power
(100482,43521,0), -- Senegos: The Emerald Nightmare: Essence of Power
(100482,43581,0), -- Senegos: The Wisdom of Patience
(100499,40541,0), -- Jabrul: The Charge Within
(100499,40546,0), -- Jabrul: Mysteries of Nature
(100521,40547,0), -- Jabrul: To Dalaran, With Love
(100538,40525,0), -- Timothy Jones: Getting the Band Back Together
(100538,42214,0), -- Timothy Jones: Knocked for a Loop
(100573,38323,0), -- Evelle Nightwhisper: Return to the Grove
(100729,40604,0), -- Revil Kost: Disturbing the Past
(100729,40611,0), -- Revil Kost: The Fate of Deadwind
(100729,40835,0), -- Revil Kost: Disturbing the Past
(100729,40837,0), -- Revil Kost: The Deadwind Hunt
(100729,40932,0), -- Revil Kost: Disturbing the Past
(100729,40933,0), -- Revil Kost: A Grisly Task
(100775,40617,0), -- Lilryia Dawnwind: Turn Around, Nighteyes
(100775,41230,0), -- Lilryia Dawnwind: Trapping Evolved
(100776,40536,0), -- Jabrul: Bruls Before Jewels
(100812,40900,0), -- Revil Kost: The Burden Borne
(100823,40412,0), -- Lyana Darksorrow: Azoran Must Die
(100866,40760,0), -- Lady Sylvanas Windrunner: Emissary
(100873,40607,0), -- Allari the Souleater: Demons Among Us
(100873,40983,0), -- Allari the Souleater: Demons Among Them
(100939,40539,0), -- Clive Cozen: Hidden Intentions
(101035,40605,0), -- Lady Sylvanas Windrunner: Keep Your Friends Close
(101035,41002,0), -- Lady Sylvanas Windrunner: A Weapon of the Horde
(101046,40704,0), -- Li Li Stormstout: Champion: Li Li Stormstout
(101064,40644,0), -- Archdruid Hamuul Runetotem: The Dreamway
(101076,40625,0), -- Kyrtos: A Different Source
(101076,40642,0), -- Kyrtos: Power! Get The Power!
(101076,40657,0), -- Kyrtos: The Road to Fel
(101076,40683,0), -- Kyrtos: Discovery Requires Experimentation
(101076,40694,0), -- Kyrtos: One Small Step for Magic
(101076,40713,0), -- Kyrtos: The Black Tome
(101076,40919,0), -- Kyrtos: Fel Bent for Leather
(101076,42366,0), -- Kyrtos: The Bigger They Are, The Harder They Fel
(101097,40495,0), -- Calydus: Ulthalesh, the Deadwind Harvester
(101097,42128,0), -- Calydus: Ritual Reagents
(101097,42608,0), -- Calydus: Rise, Champions
(101097,43984,0), -- Calydus: The Tome Opens Again
(101097,44089,0), -- Calydus: A Greater Arsenal
(101195,40646,0), -- Rensar Greathoof: Weapons of Legend
(101195,40654,0), -- Rensar Greathoof: Druids of the Claw
(101195,41255,0), -- Rensar Greathoof: Sowing The Seed
(101195,41468,0), -- Rensar Greathoof: Mistress of the Claw
(101195,42033,0), -- Rensar Greathoof: Malorne's Refuge
(101195,42051,0), -- Rensar Greathoof: Enter Nightmare
(101195,42428,0), -- Rensar Greathoof: The Shrine of Ashamane
(101195,42432,0), -- Rensar Greathoof: The Emerald Nightmare: The Emerald Nightmare
(101195,42583,0), -- Rensar Greathoof: Rise, Champions
(101195,43409,0), -- Rensar Greathoof: A Hero's Weapon
(101195,43980,0), -- Rensar Greathoof: Another Weapon of Old
(101195,44431,0), -- Rensar Greathoof: More Weapons of Old
(101195,44443,0), -- Rensar Greathoof: Weapons of the Ancients
(101195,46674,0), -- Rensar Greathoof: The Preservation of Nature
(101259,41782,0), -- Lea Stonepaw: To The Hills
(101282,40900,0), -- Revil Kost: The Burden Borne
(101492,39333,0), -- Ms. Xiulan: An Imprecise Burette
(101492,39342,0), -- Ms. Xiulan: The Price of the Black Market
(101499,40747,0), -- Chief Telemancer Oculeth: The Delicate Art of Telemancy
(101499,40748,0), -- Chief Telemancer Oculeth: Network Security
(101513,40839,0), -- Lord Jorach Ravenholdt: The Final Shadow
(101513,40840,0), -- Lord Jorach Ravenholdt: A Worthy Blade
(101513,40950,0), -- Lord Jorach Ravenholdt: Honoring Success
(101513,40994,0), -- Lord Jorach Ravenholdt: Right Tools for the Job
(101513,42139,0), -- Lord Jorach Ravenholdt: Rise, Champions
(101513,43829,0), -- Lord Jorach Ravenholdt: Spy vs. Spy
(101513,43958,0), -- Lord Jorach Ravenholdt: A Body of Evidence
(101513,44034,0), -- Lord Jorach Ravenholdt: Another Worthy Blade
(101513,44041,0), -- Lord Jorach Ravenholdt: The Bloody Truth
(101513,44116,0), -- Lord Jorach Ravenholdt: Mystery at Citrine Bay
(101513,44375,0), -- Lord Jorach Ravenholdt: The Final Blade
(101651,40785,0), -- Belysra Starbreeze: A Foe of the Dark
(101656,40784,0), -- Valorn Stillbough: Its Rightful Place
(101765,40970,0), -- Syrana Starweaver: The Orchestrator of Our Demise
(101765,40971,0), -- Syrana Starweaver: Overwhelming Distraction
(101766,40883,0), -- Thalrenus Rivertree: Fate of the Guard
(101766,40972,0), -- Thalrenus Rivertree: Last Stand of the Moon Guard
(101767,40963,0), -- Lyrea Windfeather: Take Them in Claw
(101768,40965,0), -- Lothrius Mooncaller: Lay Waste, Lay Mines
(101768,40967,0), -- Lothrius Mooncaller: Precious Little Left
(101768,40969,0), -- Lothrius Mooncaller: Starweaver's Fate
(101768,41032,0), -- Lothrius Mooncaller: Stop the Spell Seekers
(101846,40990,0), -- Nomi: A Good Recipe List
(101846,40991,0), -- Nomi: Opening the Test Kitchen
(101846,44581,0), -- Nomi: Spicing Things Up
(101848,40796,0), -- Absolon: Lingering on the Edge
(101848,40798,0), -- Absolon: Cling to Hope
(102142,40830,0), -- Chief Telemancer Oculeth: Close Enough
(102193,40854,0), -- Filgo Scrapbottom: Endless Possibilities
(102195,40856,0), -- Fargo Flintlocke: It'll Cost You
(102195,40858,0), -- Fargo Flintlocke: The Missing Pieces
(102195,40859,0), -- Fargo Flintlocke: The Latest Fashion: Headguns!
(102196,40872,0), -- Fargo Flintlocke: Going Out With a Bang
(102196,40873,0), -- Fargo Flintlocke: Keep Yer Powder Dry
(102196,40874,0), -- Fargo Flintlocke: I'd Do It Myself, But...
(102196,40875,0), -- Fargo Flintlocke: Going to Waste
(102197,40861,0), -- Fargo Flintlocke: In My Sights
(102197,40862,0), -- Fargo Flintlocke: All Charged Up
(102198,40866,0), -- Fargo Flintlocke: The Shell, You Say?
(102198,40867,0), -- Fargo Flintlocke: Bubble Baubles
(102198,40868,0), -- Fargo Flintlocke: Wibbly-Wobbly, Timey-Wimey
(102309,40907,0), -- Toryl: Removing Obstacles
(102334,40334,0), -- Brandolf: Fisherman's Tonic
(102390,41426,0), -- Toryl: Against Their Will
(102390,41709,0), -- Toryl: Breaking Down the Big Guns
(102410,40336,0), -- Toryl: Turning the Tidemistress
(102425,40964,0), -- Serena Windfeather: The Rift Between
(102425,40968,0), -- Serena Windfeather: Recovering Stolen Power
(102432,40962,0), -- Malfurion Stormrage: Dark Waters
(102478,40953,0), -- Emmarel Shadewarden: On Eagle's Wings
(102478,41540,0), -- Emmarel Shadewarden: Rendezvous with the Courier
(102478,41542,0), -- Emmarel Shadewarden: Preparation for the Hunt
(102570,40952,0), -- Vereesa Windrunner: Hunter to Hunter
(102574,40955,0), -- Emmarel Shadewarden: Oath of Service
(102574,41053,0), -- Emmarel Shadewarden: Altar of the Eternal Hunt
(102578,40954,0), -- Emmarel Shadewarden: The Unseen Path
(102594,40995,0), -- Marin Noggenfogger: Injection of Power
(102594,44178,0), -- Marin Noggenfogger: A Particularly Potent Potion
(102600,41028,0), -- Arcanist Valtrois: Power Grid
(102600,41138,0), -- Arcanist Valtrois: Feeding Shal'Aran
(102641,43885,0), -- Filius Sparkstache: Hitting the Books
(102700,40267,0), -- Meryl Felstorm: An Unexpected Message
(102700,41085,0), -- Meryl Felstorm: A Mage's Weapon
(102700,41112,0), -- Meryl Felstorm: The Great Akazamzarak
(102700,41124,0), -- Meryl Felstorm: The Tirisgarde Reborn
(102700,41125,0), -- Meryl Felstorm: Unlocked Potential
(102700,42001,0), -- Meryl Felstorm: Aluneth, Greatstaff of the Magna
(102700,42452,0), -- Meryl Felstorm: Finding Ebonchill
(102700,42476,0), -- Meryl Felstorm: The Deadwind Site
(102700,42477,0), -- Meryl Felstorm: Daio the Decrepit
(102700,42479,0), -- Meryl Felstorm: The Mage Hunter
(102700,42663,0), -- Meryl Felstorm: Rise, Champions
(102700,42703,0), -- Meryl Felstorm: Technical Wizardry
(102700,43441,0), -- Meryl Felstorm: A Second Weapon
(102700,44310,0), -- Meryl Felstorm: Thrice the Power
(102820,41086,0), -- Chen Stormstout: A Peaceful World
(102820,41115,0), -- Chen Stormstout: Champion: Chen Stormstout
(102843,41039,0), -- Aegira: Stolen Knowledge
(102845,41001,0), -- Brandolf: Shatter the Sashj'tar
(102845,41499,0), -- Brandolf: Squid Out of Water
(102938,41054,0), -- Tyrande Whisperwind: Love Lost
(102938,41056,0), -- Tyrande Whisperwind: Love Lost
(102940,41047,0), -- Altar Keeper Biehn: Infused with Power
(102940,42519,0), -- Altar Keeper Biehn: Rise, Champions
(102988,38014,0), -- Archmage Khadgar: Feasting on the Dragon
(103022,38675,0), -- Tyrande Whisperwind: Heart of the Nightmare
(103022,41708,0), -- Tyrande Whisperwind: Dark Side of the Moon
(103022,41724,0), -- Tyrande Whisperwind: Heart of the Nightmare
(103022,41890,0), -- Tyrande Whisperwind: Dark Side of the Moon
(103023,40959,0), -- Tactician Tinderfell: The Campaign Begins
(103023,42134,0), -- Tactician Tinderfell: Recruiting More Troops
(103023,42384,0), -- Tactician Tinderfell: Scouting Reports
(103023,42403,0), -- Tactician Tinderfell: Highmountain Hunters
(103023,42523,0), -- Tactician Tinderfell: Making Contact
(103023,42524,0), -- Tactician Tinderfell: Recruiting The Troops
(103023,42525,0), -- Tactician Tinderfell: Troops in the Field
(103023,42526,0), -- Tactician Tinderfell: Tech It Up A Notch
(103092,41141,0), -- The Great Akazamzarak: A Conjuror's Duty
(103131,41107,0), -- Keelay Moongrow: Bad Apples
(103131,41256,0), -- Keelay Moongrow: Blast of Spice Fish
(103131,41258,0), -- Keelay Moongrow: Fruit of the Doom
(103155,42491,0), -- Arcanist Valtrois: The Arcway: Long Buried Knowledge
(103155,43562,0), -- Arcanist Valtrois: Giving It All We've Got
(103155,43563,0), -- Arcanist Valtrois: Ephemeral Manastorm Projector
(103155,43564,0), -- Arcanist Valtrois: Flow Control
(103155,44492,0), -- Arcanist Valtrois: Leyline Apprentice
(103155,44493,0), -- Arcanist Valtrois: Leyline Proficiency
(103155,44495,0), -- Arcanist Valtrois: Leyline Master
(103175,41123,0), -- Lespin Silverleaf: An Artisan's Mark
(103175,41146,0), -- Lespin Silverleaf: Elegant Design
(103175,41307,0), -- Lespin Silverleaf: All That Glitters
(103175,41320,0), -- Lespin Silverleaf: Pry It From Their Cold, Feral Claws
(103175,41465,0), -- Lespin Silverleaf: Estate Jewelry: A Braggart's Brooch
(103175,41466,0), -- Lespin Silverleaf: Estate Jewelry: Haute Claw-ture
(103204,41139,0), -- Angus Stormbrew: The Key Is Around Here Somewhere...
(103204,41140,0), -- Angus Stormbrew: Search and Rescue!
(103415,40392,0), -- Courier Larkspur: Call of the Marksman
(103482,41172,0), -- Tae'thelan Bloodwatcher: Echoes of My Ancestors
(103482,41173,0), -- Tae'thelan Bloodwatcher: A Beacon of Hope
(103482,41175,0), -- Tae'thelan Bloodwatcher: Fit for an Elven Queen
(103482,41176,0), -- Tae'thelan Bloodwatcher: Sifting Through the Rubble
(103482,41184,0), -- Tae'thelan Bloodwatcher: Tried and True
(103484,41157,0), -- Brann Bronzebeard: Corrupted Studies
(103484,41165,0), -- Brann Bronzebeard: Deciphering Demonology
(103484,41168,0), -- Brann Bronzebeard: The Purple Hills of Mac'Aree
(103485,41187,0), -- Lessah Moonwater: Surveying Student
(103485,41188,0), -- Lessah Moonwater: Neltharion's Lair: Misdirected
(103568,41452,0), -- Mayruna Moonwing: Feline Frantic
(103568,41463,0), -- Mayruna Moonwing: Missing Along the Way
(103568,41473,0), -- Mayruna Moonwing: Redhoof the Ancient
(103569,41474,0), -- Mythandros Irongrove: Fertilizing the Future
(103569,41475,0), -- Mythandros Irongrove: Prongs and Fangs
(103569,41478,0), -- Mythandros Irongrove: The Final Blessing
(103569,41494,0), -- Mythandros Irongrove: Eminent Grow-main
(103570,41197,0), -- Mardranel Forestheart: You've Got to Be Kitten Me Right Meow
(103570,41453,0), -- Mardranel Forestheart: Homeward Bounding
(103571,41469,0), -- Solendra Featherdown: Return to Irongrove Retreat
(103571,41479,0), -- Solendra Featherdown: Natural Adversaries
(103571,41480,0), -- Solendra Featherdown: Managazer
(103571,41485,0), -- Solendra Featherdown: Moonwhisper Rescue
(103571,42223,0), -- Solendra Featherdown: Scouting the Crimson Thicket
(103693,44233,0); -- Outfitter Reynolds: Walk This Way

DELETE FROM `creature_queststarter` WHERE (`id`,`quest`) IN (
(103741,40392),(103778,40783),(103832,40649),(103832,42040),(103832,42049),(103832,42365),(103832,43403),(103832,43991),(103875,40645),(104241,40652),(104382,39427),(104385,41790),
(104385,41791),(104385,41792),(104394,41915),(104406,40364),(104406,41618),(104535,40647),(104535,41783),(104535,41918),(104577,41689),(104586,41409),(104586,41410),(104618,41704),
(104630,41425),(104630,41606),(104728,38687),(104728,41763),(104728,43702),(104732,42103),(104744,41733),(104744,41907),(104744,41909),(104744,43062),(104745,41729),(104784,41731),
(104795,41759),(104795,42097),(104799,38743),(104824,41780),(104824,41781),(104824,41784),(104850,41732),(104855,41787),(104855,41788),(104855,41793),(104885,43576),(104921,40567),
(105018,41767),(105018,41768),(105018,42100),(105045,41850),(105055,41773),(105071,41834),(105081,41626),(105081,41632),(105081,42006),(105102,41769),(105102,41785),(105102,42102),
(105120,41888),(105120,41934),(105342,41989),(105342,42079),(105342,42147),(105594,41888),(105602,41966),(105603,41967),(105684,41993),(105689,42002),(105813,42017),(105815,41795),
(105816,39142),(105816,39179),(105816,39389),(105816,40218),(105816,42406),(105816,42691),(105903,42034),(105926,45021),(105926,45027),(105928,41755),(105948,42035),(105986,44252),
(106011,42074),(106095,40949),(106135,42043),(106136,42042),(106199,41797),(106199,41798),(106199,42601),(106199,42602),(106199,42603),(106199,44682),(106204,42041),(106204,42044),
(106204,42045),(106228,41756),(106271,42202),(106271,42204),(106312,42198),(106316,42114),(106316,42383),(106337,42120),(106337,42377),(106517,41744),(106518,41746),(106519,41743),
(106519,45763),(106521,41742),(106524,41747),(106530,42166),(106530,42222),(106538,44239),(106610,42125),(106610,42168),(106649,41745),(106696,41464),(106696,41467),(106720,42194),
(106720,42650),(106720,42651),(106780,42213),(106879,41009),(106883,42036),(106897,41215),(106901,41292),(106901,41293),(106901,41312),(106901,41338),(106901,41339),(106901,41634),
(106901,41640),(106901,41646),(106901,41652),(106901,41658),(106901,41664),(106901,41670),(106901,41676),(106902,41206),(106902,41207),(106902,41223),(106902,41235),(106902,41237),
(106902,41240),(106902,41635),(106902,41641),(106902,41647),(106902,41653),(106902,41659),(106902,41665),(106902,41671),(106902,41677),(106905,42055),(106942,43881),(107126,42227),
(107126,42228),(107126,42828),(107126,43362),(107126,43502),(107126,43568),(107126,44152),(107126,44561),(107126,44562),(107126,44563),(107132,42053),(107132,42054),(107139,39907),
(107139,40169),(107163,42050),(107225,40727),(107225,40730),(107244,42369),(107244,42375),(107245,42367),(107245,42368),(107253,42792),(107253,42840),(107253,42841),(107253,43313),
(107253,43315),(107253,43352),(107302,42396),(107302,42688),(107302,42728),(107315,42409),(107316,42391),(107316,42393),(107317,41540),(107317,41542),(107317,42389),(107317,42390),
(107317,44043),(107317,44366),(107372,42386),(107372,42387),(107376,41267),(107376,41287),(107376,41288),(107376,41315),(107376,41326),(107376,41327),(107376,41633),(107376,41639),
(107376,41645),(107376,41651),(107376,41657),(107376,41669),(107376,41675),(107392,42430),(107392,42438),(107392,42439),(107392,42440),(107423,42424),(107425,42392),(107425,43335),
(107465,42508),(107498,42446),(107498,42447),(107499,42444),(107532,42435),(107574,42982),(107598,41148),(107598,41878),(107598,42487),(107598,43311),(107598,43569),(107598,43969),
(107598,44052),(107632,40746),(107632,43310),(107632,43317),(107632,43318),(107660,42630),(107674,39786),(107674,39787),(107674,42483),(107675,39792),(107675,39793),(107966,42401),
(107966,43182),(107968,42594),(107973,41542),(107973,42394),(107973,42395),(107973,42397),(107973,42400),(107973,42402),(107973,42405),(107973,42436),(107973,42659),(107973,42689),
(107973,44366),(107973,44680),(107981,42398),(107981,42399),(107997,40745),(108017,42622),(108063,42486),(108063,42722),(108072,42635),(108072,42639),(108072,42641),(108072,42645),
(108085,42493),(108085,42520),(108089,42404),(108101,42230),(108304,42747),(108304,42748),(108304,42751),(108305,39580),(108328,42693),(108328,42694),(108358,42750),(108375,42407),
(108389,41143),(108411,40947),(108434,38915),(108455,42408),(108455,42657),(108456,42654),(108456,42655),(108456,42656),(108492,42133),(108492,42658),(108504,44055),(108576,42749),
(108700,42766),(108700,42767),(108700,42768),(108776,42773),(108777,42772),(108778,42771),(108825,42911),(108870,42834),(108870,42835),(108870,42838),(108870,44084),(108872,42832),
(108872,42833),(108872,42837),(109187,42765),(109187,42868),(109356,42887),(109384,42888),(109384,43462),(109464,42983),(109464,42984),(109464,42989),(109464,42990),(109631,42865),
(109631,42883),(109631,42884),(109738,43151),(109829,44206),(110018,43331),(110164,42678),(110164,43251),(110164,43252),(110348,44195),(110408,44228),(110412,44211),(110424,43370),
(110434,44218),(110495,43418),(110505,43423),(110557,43373),(110557,43379),(110571,43384),(110571,43487),(110571,43488),(110571,43535),(110642,43473),(110642,43474),(110642,43475),
(110642,43476),(110642,43477),(110642,43478),(110679,43312),(110679,44040),(110683,43388),(110686,43375),(110687,43378),(110695,43705),(110714,43508),(110768,43496),(110773,43518),
(110773,43519),(110773,43520),(110791,45383),(110810,44235),(110816,44212),(110817,44238),(110820,44204),(110821,40385),(110986,40385),(110987,41216),(111019,41231),(111019,43582),
(111041,43391),(111243,43892),(111243,43894),(111243,43895),(111243,43896),(111243,43897),(111246,44164),(111246,44172),(111246,44175),(111480,43571),(111480,43572),(111480,43574),
(111553,42494),(111553,42521),(111634,44234),(111737,43879),(111739,43886),(111740,42517),(111740,43887),(111772,44220),(111786,44237),(111903,44053),(112130,44004),(112299,44205),
(112318,44253),(112323,44232),(112338,44249),(112434,44254),(112487,43376),(112546,44074),(112548,44077),(112549,44076),(112653,42836),(112959,44117),(112959,44155),(112959,44177),
(112967,43360),(112967,43361),(112967,44156),(112986,44219),(113213,44202),(113213,44203),(113325,42388),(113355,44416),(113361,44414),(113361,44415),(113362,43422),(113525,41422),
(113525,41449),(113547,40518),(113695,44775),(113695,45240),(113695,45243),(113813,44400),(115492,45769),(115863,45024),(115863,45025),(115863,45026),(115863,45028),(115863,45794),
(115863,46020),(116128,45103),(116302,46244),(116302,46249),(116302,46251),(116302,46253),(116302,46765),(116302,46769),(116302,47027),(116302,47031),(116302,47032),(116302,47035),
(116302,47069),(116302,47070),(116302,47071),(116302,47072),(116302,47073),(116302,47074),(116302,47075),(116302,47076),(116302,47077),(116302,47078),(116302,47079),(116576,46246),
(116576,46247),(116576,46250),(116576,46252),(116576,47137),(116858,45632),(116858,45634),(116858,45648),(116858,46267),(117246,45554),(117246,45555),(117246,45556),(117259,45573),
(117259,45576),(117259,46827),(117262,45628),(117263,45629),(117305,45449),(117305,45545),(117305,45574),(117305,46320),(117308,45553),(117331,45586),(117331,45614),(117622,46237),
(117709,45764),(117709,45798),(117709,46266),(117709,46725),(117715,45765),(117715,45767),(117715,45883),(117715,45971),(117770,45844),(117810,46336),(117871,44925),(117871,45416),
(117871,45526),(117871,45627),(117871,46035),(117871,46065),(117871,46127),(117873,47139),(117888,46791),(118105,46317),(118214,46353),(118306,46333),(118307,46333),(118314,46333),
(118316,46333),(118376,46069),(118528,45342),(118528,45344),(118528,45345),(118528,45346),(118528,45347),(118528,45348));
INSERT INTO `creature_queststarter` (`id`,`quest`,`VerifiedBuild`) VALUES
(103741,40392,0), -- Courier Larkspur: Call of the Marksman
(103778,40783,0), -- Naralex: The Scythe of Elune
(103832,40649,0), -- Keeper Remulos: Meet with Mylune
(103832,42040,0), -- Keeper Remulos: The Way to Nordrassil
(103832,42049,0), -- Keeper Remulos: Powering the Portal
(103832,42365,0), -- Keeper Remulos: Focusing the Energies
(103832,43403,0), -- Keeper Remulos: Defending the Isles
(103832,43991,0), -- Keeper Remulos: The Protectors
(103875,40645,0), -- Malfurion Stormrage: To The Dreamgrove
(104241,40652,0), -- Malfurion Stormrage: Word on the Winds
(104382,39427,0), -- Apata Highmountain: The Eagle Spirit's Blessing
(104385,41790,0), -- Ursol: The First Trial of Ursol
(104385,41791,0), -- Ursol: The Second Trial of Ursol
(104385,41792,0), -- Ursol: The Third Trial of Ursol
(104394,41915,0), -- Lady Anastae: The Master's Legacy
(104406,40364,0), -- Brytag: Bubble Trouble
(104406,41618,0), -- Brytag: The Seawarden
(104535,40647,0), -- Lea Stonepaw: When Dreams Become Nightmares
(104535,41783,0), -- Lea Stonepaw: Fallen Offerings
(104535,41918,0), -- Lea Stonepaw: The Dreamer Returns
(104577,41689,0), -- Lyessa Bloomwatcher: Cleansing the Mother Tree
(104586,41409,0), -- Fjolrik: Timing Is Everything
(104586,41410,0), -- Fjolrik: Dry Powder
(104618,41704,0), -- Theryn: Subject 16
(104630,41425,0), -- Kell: Sunken Foes
(104630,41606,0), -- Kell: Finding Brytag
(104728,38687,0), -- Tyrande Whisperwind: Close Enough to Touch
(104728,41763,0), -- Tyrande Whisperwind: Close Enough to Touch
(104728,43702,0), -- Tyrande Whisperwind: Softening the Target
(104732,42103,0), -- Kira Iresoul: Let it Feed
(104744,41733,0), -- High Elder Cloudfall: Rebuilding the Order
(104744,41907,0), -- High Elder Cloudfall: Appropriations
(104744,41909,0), -- High Elder Cloudfall: Tracking the Tideskorn
(104744,43062,0), -- High Elder Cloudfall: Further Training
(104745,41729,0), -- Instructor Myang: Slowing the Spread
(104784,41731,0), -- Taran Zhu: Storm, Earth, and Fire
(104795,41759,0), -- Ritssyn Flamescowl: An Unlikely Ally
(104795,42097,0), -- Ritssyn Flamescowl: Searching the Archives
(104799,38743,0), -- Tyrande Whisperwind: The Fate of Val'sharah
(104824,41780,0), -- Ernest Carlisle: Doom and Gloom
(104824,41781,0), -- Ernest Carlisle: Herding Goats
(104824,41784,0), -- Ernest Carlisle: Borrowed Time
(104850,41732,0), -- The Monkey King: The Hand of Keletress
(104855,41787,0), -- Lulubelle Fizzlebang: Someone Else's Mess
(104855,41788,0), -- Lulubelle Fizzlebang: Coercing a Confession
(104855,41793,0), -- Lulubelle Fizzlebang: Lulubelle on Loan
(104885,43576,0), -- Tyrande Whisperwind: Regroup at the Refuge
(104921,40567,0), -- Tyrande Whisperwind: Darkheart Thicket: Enter the Nightmare
(105018,41767,0), -- Ritssyn Flamescowl: A Daring Rescue
(105018,41768,0), -- Ritssyn Flamescowl: Soul Beacon
(105018,42100,0), -- Ritssyn Flamescowl: Empowering the Soul
(105045,41850,0), -- Angus Ironfist: The Master of Swords
(105055,41773,0), -- Baron Scaldius: The Firelord's Command
(105071,41834,0), -- Silgryn: The Masks We Wear
(105081,41626,0), -- Archmage Kalec: A New Threat
(105081,41632,0), -- Archmage Kalec: A Gift of Time
(105081,42006,0), -- Archmage Kalec: A New Threat
(105102,41769,0), -- Ritssyn Flamescowl: Mad Ernie the Alchemist
(105102,41785,0), -- Ritssyn Flamescowl: Finding Fizzlebang
(105102,42102,0), -- Ritssyn Flamescowl: One Who's Worthy
(105120,41888,0), -- Lord Smolderon: Allegiance of Flame
(105120,41934,0), -- Lord Smolderon: The Brand of Damnation
(105342,41989,0), -- Ly'leth Lunastre: Blood of My Blood
(105342,42079,0), -- Ly'leth Lunastre: Masquerade
(105342,42147,0), -- Ly'leth Lunastre: First Contact
(105594,41888,0), -- Firelord Smolderon: Allegiance of Flame
(105602,41966,0), -- Vindicator Boros: House Call
(105603,41967,0), -- Defender Barrem: Out of the Darkness
(105684,41993,0), -- Alora: Salvation From On High
(105689,42002,0), -- Orik Trueheart: To Northrend
(105813,42017,0), -- Orik Trueheart: Shrine of the Truthguard
(105815,41795,0), -- Ritssyn Flamescowl: Summoning the Sisters
(105816,39142,0), -- Kira Iresoul: Testing a Theory
(105816,39179,0), -- Kira Iresoul: Bloodstone Bandit
(105816,39389,0), -- Kira Iresoul: It Hungers for Blood
(105816,40218,0), -- Kira Iresoul: Debt Repaid
(105816,42406,0), -- Kira Iresoul: To Tame the Beast
(105816,42691,0), -- Kira Iresoul: Leyworm Lure
(105903,42034,0), -- Broll Bearmantle: Grip of Nightmare
(105926,45021,0), -- Shinfel Blightsworn: Answers Unknown
(105926,45027,0), -- Shinfel Blightsworn: To the Broken Shore
(105928,41755,0), -- Lulubelle Fizzlebang: Champion: Lulubelle Fizzlebang
(105948,42035,0), -- Sylendra Gladesong: Tracking the Enemy
(105986,44252,0), -- Kelsey Steelspark: A Sheath For Every Blade
(106011,42074,0), -- Jace Darkweaver: Return of the Light
(106095,40949,0), -- Ivanel Meadowsong: Not Their Last Stand
(106135,42043,0), -- Bashana Runetotem: Cleaning Up
(106136,42042,0), -- Mylune: Teensy Weensies!
(106199,41797,0), -- Gakin the Darkbinder: Recruiting The Troops
(106199,41798,0), -- Gakin the Darkbinder: Recruiting More Troops
(106199,42601,0), -- Gakin the Darkbinder: Tech It Up A Notch
(106199,42602,0), -- Gakin the Darkbinder: Troops in the Field
(106199,42603,0), -- Gakin the Darkbinder: Information at Any Cost
(106199,44682,0), -- Gakin the Darkbinder: Unparalleled Power
(106204,42041,0), -- Archdruid Hamuul Runetotem: Enduring the Nightmare
(106204,42044,0), -- Archdruid Hamuul Runetotem: A Dying Dream
(106204,42045,0), -- Archdruid Hamuul Runetotem: Communing With Malorne
(106228,41756,0), -- Grand Warlock Alythess: Champion: Eredar Twins
(106271,42202,0), -- Jarum Skymane: Revenge, Served Cold
(106271,42204,0), -- Jarum Skymane: Jorhuttam
(106312,42198,0), -- Stormcaller Mylra: Champion: Stormcaller Mylra
(106316,42114,0), -- Farseer Nobundo: The Ritual of Tides
(106316,42383,0), -- Farseer Nobundo: Rise, Champions
(106337,42120,0), -- Travard: The Silver Hand
(106337,42377,0), -- Travard: The Brother's Trail
(106517,41744,0), -- Rehgar Earthfury: Champion: Rehgar Earthfury
(106518,41746,0), -- Muln Earthfury: Champion: Muln Earthfury
(106519,41743,0), -- Farseer Nobundo: Champion: Nobundo
(106519,45763,0), -- Farseer Nobundo: Demonic Disruption
(106521,41742,0), -- Consular Celestos: Champion: Celestos
(106524,41747,0), -- Avalanchion the Unbroken: Champion: Avalanchion
(106530,42166,0), -- Ravandwyr: What Is Going On Here?
(106530,42222,0), -- Ravandwyr: Empyrean Society Report
(106538,44239,0), -- Tianili: Echo of a Celestial
(106610,42125,0), -- Calydus: Dark Whispers
(106610,42168,0), -- Calydus: Looking into the Darkness
(106649,41745,0), -- Baron Scaldius: Champion: Scaldius
(106696,41464,0), -- Kalendros Irongrove: Not Here, Not Now, Not Ever
(106696,41467,0), -- Kalendros Irongrove: The Only Choice We Can Make
(106720,42194,0), -- Svergan Stormcloak: Stolen Honor
(106720,42650,0), -- Svergan Stormcloak: Break the Bonds
(106720,42651,0), -- Svergan Stormcloak: Svergan's Promise
(106780,42213,0), -- Tidestone of Golganneth: Eye of Azshara: The Tidestone of Golganneth
(106879,41009,0), -- Grif Wildheart: Hunter to Hunter
(106883,42036,0), -- Sylendra Gladesong: Idol of the Wilds
(106897,41215,0), -- Nighteyes: They Become The Hunted
(106901,41292,0), -- Sylvia Hartshorn: Work Order: Dreamleaf
(106901,41293,0), -- Sylvia Hartshorn: Supplies Needed: Dreamleaf
(106901,41312,0), -- Sylvia Hartshorn: Work Order: Leystone
(106901,41338,0), -- Sylvia Hartshorn: Work Order: Stonehide Leather
(106901,41339,0), -- Sylvia Hartshorn: Supplies Needed: Stonehide Leather
(106901,41634,0), -- Sylvia Hartshorn: Work Order: Leystone Armguards
(106901,41640,0), -- Sylvia Hartshorn: Work Order: Warhide Mask
(106901,41646,0), -- Sylvia Hartshorn: Work Order: Silkweave Gloves
(106901,41652,0), -- Sylvia Hartshorn: Work Order: Deep Amber Loop
(106901,41658,0), -- Sylvia Hartshorn: Work Order: Sylvan Elixirs
(106901,41664,0), -- Sylvia Hartshorn: Vantus Rune Work Order: Dragons of Nightmare
(106901,41670,0), -- Sylvia Hartshorn: Work Order: Word of Agility
(106901,41676,0), -- Sylvia Hartshorn: Work Order: Pump-Action Bandage Gun
(106902,41206,0), -- Ransa Greyfeather: Work Order: Leystone
(106902,41207,0), -- Ransa Greyfeather: Supplies Needed: Leystone
(106902,41223,0), -- Ransa Greyfeather: Work Order: Foxflower
(106902,41235,0), -- Ransa Greyfeather: Work Order: Stonehide Leather
(106902,41237,0), -- Ransa Greyfeather: Supplies Needed: Stonehide Leather
(106902,41240,0), -- Ransa Greyfeather: Work Order: Highmountain Salmon
(106902,41635,0), -- Ransa Greyfeather: Work Order: Leystone Boots
(106902,41641,0), -- Ransa Greyfeather: Work Order: Battlebound Armbands
(106902,41647,0), -- Ransa Greyfeather: Work Order: Silkweave Robe
(106902,41653,0), -- Ransa Greyfeather: Work Order: Skystone Pendant
(106902,41659,0), -- Ransa Greyfeather: Work Order: Avalanche Elixirs
(106902,41665,0), -- Ransa Greyfeather: Vantus Rune Work Order: Ursoc
(106902,41671,0), -- Ransa Greyfeather: Work Order: Word of Strength
(106902,41677,0), -- Ransa Greyfeather: Work Order: Auto-Hammer
(106905,42055,0), -- Malorne: The Demi-God's Return
(106942,43881,0), -- Lorewalker Cho: Hitting the Books
(107126,42227,0), -- Valewalker Farodin: Into the Crevasse
(107126,42228,0), -- Valewalker Farodin: The Hidden City
(107126,42828,0), -- Valewalker Farodin: Moths to a Flame
(107126,43362,0), -- Valewalker Farodin: The Emerald Nightmare: The Stuff of Dreams
(107126,43502,0), -- Valewalker Farodin: A Change of Seasons
(107126,43568,0), -- Valewalker Farodin: Arcan'dor, Gift of the Ancient Magi
(107126,44152,0), -- Valewalker Farodin: A Growing Crisis
(107126,44561,0), -- Valewalker Farodin: Seed of Hope
(107126,44562,0), -- Valewalker Farodin: Growing Strong
(107126,44563,0), -- Valewalker Farodin: Redemption for the Fallen
(107132,42053,0), -- Keeper Remulos: The War of the Ancients
(107132,42054,0), -- Keeper Remulos: Archimonde, The Defiler
(107139,39907,0), -- Enchantress Ilanya: Elven Enchantments
(107139,40169,0), -- Enchantress Ilanya: Crossroads Rendezvous
(107163,42050,0), -- Archdruid Hamuul Runetotem: Defenders of the Dream
(107225,40727,0), -- Deline: All Along the Waterways
(107225,40730,0), -- Deline: Redistribution
(107244,42369,0), -- Tehd Shoemaker: They're Doing it Wrong
(107244,42375,0), -- Tehd Shoemaker: Eye See You
(107245,42367,0), -- Marius Felbane: Arkethrax
(107245,42368,0), -- Marius Felbane: Quantity Over Quality
(107253,42792,0), -- Arluin: Make Your Mark
(107253,42840,0), -- Arluin: If Words Don't Work...
(107253,42841,0), -- Arluin: A Big Score
(107253,43313,0), -- Arluin: Rumor Has It
(107253,43315,0), -- Arluin: Death Becomes Him
(107253,43352,0), -- Arluin: Asset Security
(107302,42396,0), -- Pearlhunter Phin: Do The Thing!
(107302,42688,0), -- Pearlhunter Phin: Mrgls of Endearment
(107302,42728,0), -- Pearlhunter Phin: A Mlrglrmg For Grlmrgl
(107315,42409,0), -- Loren Stormhoof: Champion: Loren Stormhoof
(107316,42391,0), -- Beastmaster Hilaire: Bite of the Beast
(107316,42393,0), -- Beastmaster Hilaire: Homecoming
(107317,41540,0), -- Emmarel Shadewarden: Rendezvous with the Courier
(107317,41542,0), -- Emmarel Shadewarden: Preparation for the Hunt
(107317,42389,0), -- Emmarel Shadewarden: Calling Hilaire Home
(107317,42390,0), -- Emmarel Shadewarden: Recruiting Rexxar
(107317,44043,0), -- Emmarel Shadewarden: Continuing the Legend
(107317,44366,0), -- Emmarel Shadewarden: One Last Adventure
(107372,42386,0), -- Hudson Crawford: Rising Troubles
(107372,42387,0), -- Hudson Crawford: Assassin Entrapment
(107376,41267,0), -- Veridis Fallon: Work Order: Cursed Queenfish
(107376,41287,0), -- Veridis Fallon: Work Order: Aethril
(107376,41288,0), -- Veridis Fallon: Supplies Needed: Aethril
(107376,41315,0), -- Veridis Fallon: Supplies Needed: Leystone
(107376,41326,0), -- Veridis Fallon: Work Order: Stormscales
(107376,41327,0), -- Veridis Fallon: Supplies Needed: Stormscales
(107376,41633,0), -- Veridis Fallon: Work Order: Leystone Greaves
(107376,41639,0), -- Veridis Fallon: Work Order: Battlebound Spaulders
(107376,41645,0), -- Veridis Fallon: Work Order: Silkweave Epaulets
(107376,41651,0), -- Veridis Fallon: Work Order: Azsunite Pendant
(107376,41657,0), -- Veridis Fallon: Work Order: Draughts of Raw Magic
(107376,41669,0), -- Veridis Fallon: Work Order: Word of Critical Strike
(107376,41675,0), -- Veridis Fallon: Work Order: Blink-Trigger Headgun
(107392,42430,0), -- Delandros Shimmermoon: The Fangs of Ashamane
(107392,42438,0), -- Delandros Shimmermoon: Seeds of Renewal
(107392,42439,0), -- Delandros Shimmermoon: Aid for the Ashen
(107392,42440,0), -- Delandros Shimmermoon: The Shrine in Peril
(107423,42424,0), -- Archmage Kalec: Following In His Footsteps
(107425,42392,0), -- Rexxar: Survive the Night
(107425,43335,0), -- Rexxar: Survival Skills
(107465,42508,0), -- Kalecgos: Not A Toothless Dragon
(107498,42446,0), -- Cukkaw: Singed Feathers
(107498,42447,0), -- Cukkaw: Dances With Ravenbears
(107499,42444,0), -- Frightened Ravenbear: Plight of the Blackfeather
(107532,42435,0), -- Ravandwyr: Prepare To Be Assimilated
(107574,42982,0), -- Anduin Wrynn: The Victor's Spoils
(107598,41148,0), -- Vanthir: Dispensing Compassion
(107598,41878,0), -- Vanthir: The Gondolier
(107598,42487,0), -- Vanthir: Friends On the Outside
(107598,43311,0), -- Vanthir: Or Against Us
(107598,43569,0), -- Vanthir: Arluin's Request
(107598,43969,0), -- Vanthir: Hired Help
(107598,44052,0), -- Vanthir: And They Will Tremble
(107632,40746,0), -- Ly'leth Lunastre: One of the People
(107632,43310,0), -- Ly'leth Lunastre: Either With Us
(107632,43317,0), -- Ly'leth Lunastre: In the Bag
(107632,43318,0), -- Ly'leth Lunastre: Ly'leth's Champion
(107660,42630,0), -- Bolas Skyfeather: Bolas Bastion
(107674,39786,0), -- Snaggle Sixtrigger: A Stone Cold Gamble
(107674,39787,0), -- Snaggle Sixtrigger: Rigging the Wager
(107674,42483,0), -- Snaggle Sixtrigger: Put It All on Red
(107675,39792,0), -- Rax Sixtrigger: A Stack of Racks
(107675,39793,0), -- Rax Sixtrigger: Only the Finest
(107966,42401,0), -- Archmage Khadgar: The Scent of Magic
(107966,43182,0), -- Archmage Khadgar: The Missing Vessel
(107968,42594,0), -- Archmage Lan'dalock: Move Like No Other
(107973,41542,0), -- Emmarel Shadewarden: Preparation for the Hunt
(107973,42394,0), -- Emmarel Shadewarden: Unseen Protection
(107973,42395,0), -- Emmarel Shadewarden: Signaling Trouble
(107973,42397,0), -- Emmarel Shadewarden: Baron and the Huntsman
(107973,42400,0), -- Emmarel Shadewarden: Missing Mages
(107973,42402,0), -- Emmarel Shadewarden: Requesting Reinforcements
(107973,42405,0), -- Emmarel Shadewarden: Informing Our Allies
(107973,42436,0), -- Emmarel Shadewarden: Aiding Our Allies
(107973,42659,0), -- Emmarel Shadewarden: In Defense of Dalaran
(107973,42689,0), -- Emmarel Shadewarden: Knowing Our Enemy
(107973,44366,0), -- Emmarel Shadewarden: One Last Adventure
(107973,44680,0), -- Emmarel Shadewarden: Leading by Example
(107981,42398,0), -- Huntsman Blake: Awakening the Senses
(107981,42399,0), -- Huntsman Blake: Ready to Work
(107997,40745,0), -- Silgryn: Shift Change
(108017,42622,0), -- Torv Dubstomp: Ceremonial Drums
(108063,42486,0), -- Korine: Little One Lost
(108063,42722,0), -- Korine: Friends in Cages
(108072,42635,0), -- Sir Finley Mrrgglton: The Mystery of Dreyrgrot
(108072,42639,0), -- Sir Finley Mrrgglton: A Stone of Blood
(108072,42641,0), -- Sir Finley Mrrgglton: What the Bonespeakers Buried
(108072,42645,0), -- Sir Finley Mrrgglton: Spilling Bad Blood
(108085,42493,0), -- Image of Kalec: Impending Dooooooom!
(108085,42520,0), -- Image of Kalec: A Terrible Loss
(108089,42404,0), -- Archmage Khadgar: Assisting the Archmage
(108101,42230,0), -- Ancient Seed: The Valewalker's Burden
(108304,42747,0), -- Guviena Bladesong: Where the Wildkin Are
(108304,42748,0), -- Guviena Bladesong: Emerald Sisters
(108304,42751,0), -- Guviena Bladesong: Moon Reaver
(108305,39580,0), -- Mayla Highmountain: The High Chieftain
(108328,42693,0), -- Olothil Starlance: You Never Know Until You Scry
(108328,42694,0), -- Olothil Starlance: Back from the Dead
(108358,42750,0), -- Leirana: Dreamcatcher
(108375,42407,0), -- Kira Iresoul: The Nature of the Beast
(108389,41143,0), -- Mrgrlilgrl: Mglrgrs Of Our Grmlgrlr
(108411,40947,0), -- Silgryn: Special Delivery
(108434,38915,0), -- Mayla Highmountain: Battle of Snowblind Mesa
(108455,42408,0), -- Shandris Feathermoon: Required Reagents
(108455,42657,0), -- Shandris Feathermoon: Meeting in Moonclaw Vale
(108456,42654,0), -- Halduron Brightwing: Darkheart Thicket: Nightmare Oak
(108456,42655,0), -- Halduron Brightwing: Ore Under the Sea
(108456,42656,0), -- Halduron Brightwing: Azure Weaponry
(108492,42133,0), -- Lyana Stardust: Same Day Delivery
(108492,42658,0), -- Lyana Stardust: Delicate Enchantments
(108504,44055,0), -- Marius Felbane: They Have A Pitlord
(108576,42749,0), -- Malace Shade: Strange Bedfellows
(108700,42766,0), -- The Monkey King: The Riddle of the Barrel
(108700,42767,0), -- The Monkey King: The Riddle of the Land
(108700,42768,0), -- The Monkey King: The Riddle of Purity
(108776,42773,0), -- Lord Maxwell Tyrosus: The Light Reveals
(108777,42772,0), -- High Priest Thel'danis: Sacred Ground
(108778,42771,0), -- Mehlar Dawnblade: Keeping the Peace
(108825,42911,0), -- Conjurer Margoss: Drowned Mana
(108870,42834,0), -- Sylverin: Intense Concentration
(108870,42835,0), -- Sylverin: The Old Fashioned Way
(108870,42838,0), -- Sylverin: Reversal
(108870,44084,0), -- Sylverin: Vengeance for Margaux
(108872,42832,0), -- Margaux: The Fruit of Our Efforts
(108872,42833,0), -- Margaux: How It's Made: Arcwine
(108872,42837,0), -- Margaux: Balance to Spare
(109187,42765,0), -- The Monkey King: The Trial at the Temple
(109187,42868,0), -- The Monkey King: The Monkey King's Challenge
(109356,42887,0), -- Vindicator Boros: This Is Retribution
(109384,42888,0), -- Justicar Julia Celeste: Communication Orbs
(109384,43462,0), -- Justicar Julia Celeste: Mother Ozram
(109464,42983,0), -- Elementalist Janai: Mistral Essence
(109464,42984,0), -- Elementalist Janai: Eye of Azshara: The Scepter of Storms
(109464,42989,0), -- Elementalist Janai: Ma'haat the Indomitable
(109464,42990,0), -- Elementalist Janai: Neltharion's Lair: The Earthen Amulet
(109631,42865,0), -- Old Grizzleback: Grell to Pay
(109631,42883,0), -- Old Grizzleback: All Grell Broke Loose
(109631,42884,0), -- Old Grizzleback: Grassroots Effort
(109738,43151,0), -- Fleuris Asterleaf: Making A Trade
(109829,44206,0), -- Alexor: The Ascended
(110018,43331,0), -- Gazrix Gearlock: Time to Collect
(110164,42678,0), -- Valeera Sanguinar: Black Rook Hold: Into Black Rook Hold
(110164,43251,0), -- Valeera Sanguinar: In Search of the Eye
(110164,43252,0), -- Valeera Sanguinar: Eternal Unrest
(110348,44195,0), -- Mal: Workorders for Armaments
(110408,44228,0), -- Murr: Champion Armaments
(110412,44211,0), -- Berger the Steadfast: Unseen Armaments
(110424,43370,0), -- Image of Mimiron: A New Invention
(110434,44218,0), -- Kristoff: Champion Armaments
(110495,43418,0), -- Farseer Nobundo: A Hero's Weapon
(110505,43423,0), -- Emmarel Shadewarden: A Hero's Weapon
(110557,43373,0), -- Prophet Velen: The Best and Brightest
(110557,43379,0), -- Prophet Velen: Velen's Vision
(110571,43384,0), -- Delas Moonfang: Demonic Runes
(110571,43487,0), -- Delas Moonfang: Assault on Violet Hold: The Fel Lexicon
(110571,43488,0), -- Delas Moonfang: Blood of Our Enemy
(110571,43535,0), -- Delas Moonfang: Translation: Danger!
(110642,43473,0), -- Fizzi Liverzapper: Experimental Potion: Test Subjects Needed
(110642,43474,0), -- Fizzi Liverzapper: Experimental Potion: Test Subjects Needed
(110642,43475,0), -- Fizzi Liverzapper: Experimental Potion: Test Subjects Needed
(110642,43476,0), -- Fizzi Liverzapper: Experimental Potion: Test Subjects Needed
(110642,43477,0), -- Fizzi Liverzapper: Experimental Potion: Test Subjects Needed
(110642,43478,0), -- Fizzi Liverzapper: Experimental Potion: Test Subjects Needed
(110679,43312,0), -- Aurore: Thinly Veiled Threats
(110679,44040,0), -- Aurore: Vote of Confidence
(110683,43388,0), -- Mariella the Heretic: Apostate Liberation
(110686,43375,0), -- Zabra Hexx: An Ample Supply
(110687,43378,0), -- Yalia Sagewhisper: Eye of Azshara: Looking Through the Lens
(110695,43705,0), -- Farseer Nobundo: Nobundo's Last Stand
(110714,43508,0), -- Taoshi: The Captive Spymaster
(110768,43496,0), -- Image of Kalec: The Power Within
(110773,43518,0), -- Archmage Kalec: Tempering Darkness
(110773,43519,0), -- Archmage Kalec: Lucid Strength
(110773,43520,0), -- Archmage Kalec: The Emerald Nightmare: In Nightmares
(110791,45383,0), -- First Arcanist Thalyssra: The Nighthold: Talisman of the Shal'dorei
(110810,44235,0), -- Almenis: Essence of Fate
(110816,44212,0), -- Tu'Las the Gifted: Unseen Fate
(110817,44238,0), -- Yushi: Meditations on Fate
(110820,44204,0), -- Scythe: Seal their Fates
(110821,40385,0), -- Apata Highmountain: The Spear in the Shadow
(110986,40385,0), -- Apata Highmountain: The Spear in the Shadow
(110987,41216,0), -- Nighteyes: Survival of the Fittest
(111019,41231,0), -- Nighteyes: Apex Predator
(111019,43582,0), -- Nighteyes: Shalassic Park
(111041,43391,0), -- Micah Belford: Secrets of the Void
(111243,43892,0), -- Archmage Lan'dalock: Sealing Fate: Order Resources
(111243,43894,0), -- Archmage Lan'dalock: Sealing Fate: Extraneous Order Resources
(111243,43895,0), -- Archmage Lan'dalock: Sealing Fate: Gold
(111243,43896,0), -- Archmage Lan'dalock: Sealing Fate: Piles of Gold
(111243,43897,0), -- Archmage Lan'dalock: Sealing Fate: Immense Fortune of Gold
(111246,44164,0), -- Archmage Timear: A Burning Path Through Time
(111246,44172,0), -- Archmage Timear: The Arena Calls
(111246,44175,0), -- Archmage Timear: The World Awaits
(111480,43571,0), -- Salanar the Horseman: Neltharion's Lair: Braid of the Underking
(111480,43572,0), -- Salanar the Horseman: Darkheart Thicket: The Nightmare Lash
(111480,43574,0), -- Salanar the Horseman: Maw of Souls: Maul of the Dead
(111553,42494,0), -- Kalecgos: More Than Just A Food Vendor
(111553,42521,0), -- Kalecgos: The Enemy of My Enemy...
(111634,44234,0), -- Winter Payne: Unleashing our Wrath
(111737,43879,0), -- Celadine the Fatekeeper: Hitting the Books
(111739,43886,0), -- Gorma Windspeaker: Speaking to the Wind
(111740,42517,0), -- Mile Raitheborne: Ritual of Doom
(111740,43887,0), -- Mile Raitheborne: Hitting the Books
(111772,44220,0), -- Terric the Illuminator: Blessing of the Order
(111786,44237,0), -- Treant Sapling: Ancients of War
(111903,44053,0), -- Lunastre Attendant: Friends With Benefits
(112130,44004,0), -- Archmage Khadgar: Bringer of the Light
(112299,44205,0), -- Bath'rah the Windwatcher: Shape Your Fate
(112318,44253,0), -- Flamesmith Lanying: A Vision of Triumph
(112323,44232,0), -- Amurra Thistledew: The Grove Provides
(112338,44249,0), -- Caydori Brightstar: Inner Sanctuary
(112434,44254,0), -- Gigi Gigavoid: Gazing Into Oblivion
(112487,43376,0), -- Yalia Sagewhisper: Problem Salver
(112546,44074,0), -- Son of Ursoc: Neltharion's Lair: Essence of Tenacity
(112548,44077,0), -- Avatar of Aviana: Eye of Azshara: Essence of Balance
(112549,44076,0), -- Glimmer of Aessina: Darkheart Thicket: Essence of Regrowth
(112653,42836,0), -- Sylverin: Silkwing Sabotage
(112959,44117,0), -- Fleet Admiral Tethys: Time Flies When Yer Havin' Rum!
(112959,44155,0), -- Fleet Admiral Tethys: Searching For Clues
(112959,44177,0), -- Fleet Admiral Tethys: Dark Secrets and Shady Deals
(112967,43360,0), -- Valewalker Farodin: The Shardmaidens
(112967,43361,0), -- Valewalker Farodin: Fragments of Disaster
(112967,44156,0), -- Valewalker Farodin: Another Arcan'dor Closes...
(112986,44219,0), -- Librarian Lightmorne: Fate's Blessing
(113213,44202,0), -- Master Mathias Shaw: For the Cause
(113213,44203,0), -- Master Mathias Shaw: For the Cause
(113325,42388,0), -- Snowfeather: Urgent Summons
(113355,44416,0), -- Broxigar the Red: Hunter of Night
(113361,44414,0), -- Captain Jarod Shadowsong: Felspawns of Lothros
(113361,44415,0), -- Captain Jarod Shadowsong: The Red Axe
(113362,43422,0), -- Lord Jorach Ravenholdt: A Hero's Weapon
(113525,41422,0), -- Mylune: Necessary Preparations
(113525,41449,0), -- Mylune: Join the Dreamer
(113547,40518,0), -- Stone Guard Mukar: The Battle for Broken Shore
(113695,44775,0), -- Highlord Darion Mograine: The Peak of Bones
(113695,45240,0), -- Highlord Darion Mograine: Making Preparations
(113695,45243,0), -- Highlord Darion Mograine: On Daumyr's Wings
(113813,44400,0), -- Lieutenant Sinclari: Assault on Violet Hold: Purple Pain
(115492,45769,0), -- Firelord Smolderon: Conflagration
(115863,45024,0), -- Jubeka Shadowbreaker: Cult Culling
(115863,45025,0), -- Jubeka Shadowbreaker: Stealing the Source of Power
(115863,45026,0), -- Jubeka Shadowbreaker: Expending Fel Energy
(115863,45028,0), -- Jubeka Shadowbreaker: The Fate of Kanrethad
(115863,45794,0), -- Jubeka Shadowbreaker: Informing the Council
(115863,46020,0), -- Jubeka Shadowbreaker: Crystal Containment
(116128,45103,0), -- Highlord Darion Mograine: We Ride!
(116302,46244,0), -- Archmage Khadgar: Cathedral of Eternal Night: Altar of the Aegis
(116302,46249,0), -- Archmage Khadgar: Championing Our Cause
(116302,46251,0), -- Archmage Khadgar: Shard Times
(116302,46253,0), -- Archmage Khadgar: Pillars of Creation
(116302,46765,0), -- Archmage Khadgar: The Broken Shore: Investigating the Legion
(116302,46769,0), -- Archmage Khadgar: Relieved of Their Valuables
(116302,47027,0), -- Archmage Khadgar: Legion Threat: Val'sharah
(116302,47031,0), -- Archmage Khadgar: Legion Threat: Highmountain
(116302,47032,0), -- Archmage Khadgar: Legion Threat: Azshara
(116302,47035,0), -- Archmage Khadgar: Legion Threat: The Missing Mage
(116302,47069,0), -- Archmage Khadgar: Delivering Lost Knowledge
(116302,47070,0), -- Archmage Khadgar: Delivering Lost Knowledge
(116302,47071,0), -- Archmage Khadgar: Delivering Lost Knowledge
(116302,47072,0), -- Archmage Khadgar: Delivering Lost Knowledge
(116302,47073,0), -- Archmage Khadgar: Delivering Lost Knowledge
(116302,47074,0), -- Archmage Khadgar: Delivering Lost Knowledge
(116302,47075,0), -- Archmage Khadgar: Delivering Lost Knowledge
(116302,47076,0), -- Archmage Khadgar: Delivering Lost Knowledge
(116302,47077,0), -- Archmage Khadgar: Delivering Lost Knowledge
(116302,47078,0), -- Archmage Khadgar: Delivering Lost Knowledge
(116302,47079,0), -- Archmage Khadgar: Delivering Lost Knowledge
(116576,46246,0), -- Maiev Shadowsong: Strike Them Down
(116576,46247,0), -- Maiev Shadowsong: Defending Broken Isles
(116576,46250,0), -- Maiev Shadowsong: Take Out the Head...
(116576,46252,0), -- Maiev Shadowsong: Intolerable Infestation
(116576,47137,0), -- Maiev Shadowsong: Champions of Legionfall
(116858,45632,0), -- Danica the Reclaimer: Missing in Action: Eitrigg
(116858,45634,0), -- Danica the Reclaimer: Kvaldir on Call
(116858,45648,0), -- Danica the Reclaimer: Missing in Action: Lord Darius Crowley
(116858,46267,0), -- Danica the Reclaimer: Return of the Battlelord
(117246,45554,0), -- Nighthuntress Syrenne: Taking Control
(117246,45555,0), -- Nighthuntress Syrenne: Felbound Beasts
(117246,45556,0), -- Nighthuntress Syrenne: Ready to Strike
(117259,45573,0), -- Lord Jorach Ravenholdt: Rise Up
(117259,45576,0), -- Lord Jorach Ravenholdt: Rise Up
(117259,46827,0), -- Lord Jorach Ravenholdt: Meld Into the Shadows
(117262,45628,0), -- Princess Tess Greymane: This Time, Leave a Trail
(117263,45629,0), -- Lilian Voss: This Time, Leave a Trail
(117305,45449,0), -- Brewer Almai: Alchemist Korlya
(117305,45545,0), -- Brewer Almai: Barrel Toss
(117305,45574,0), -- Brewer Almai: Fel Ingredients
(117305,46320,0), -- Brewer Almai: Hope For a Cure
(117308,45553,0), -- D'Bynn: The Nighthuntress Beckons
(117331,45586,0), -- Aethas Sunreaver: Shield Amplification
(117331,45614,0), -- Aethas Sunreaver: Lady Remor'za
(117622,46237,0), -- Elithys Firestorm: Bloodbringer's Missive
(117709,45764,0), -- Lady S'theno: Restoring Equilibrium
(117709,45798,0), -- Lady S'theno: War'zuul the Provoker
(117709,46266,0), -- Lady S'theno: Return of the Slayer
(117709,46725,0), -- Lady S'theno: Power Outage
(117715,45765,0), -- Therazane: Brothers and Sisters
(117715,45767,0), -- Therazane: Elemental Cores
(117715,45883,0), -- Therazane: The Firelord's Offense
(117715,45971,0), -- Therazane: Infernal Phenomena
(117770,45844,0), -- Invoker Threadgold: Avocation of Antonidas
(117810,46336,0), -- Nimi Brightcastle: A Golden Ticket
(117871,44925,0), -- War Councilor Victoria: Closing the Eye
(117871,45416,0), -- War Councilor Victoria: The Highlord's Return
(117871,45526,0), -- War Councilor Victoria: The God-Queen's Fury
(117871,45627,0), -- War Councilor Victoria: Feltotem's Fall
(117871,46035,0), -- War Councilor Victoria: End of the Risen Threat
(117871,46065,0), -- War Councilor Victoria: An Impossible Foe
(117871,46127,0), -- War Councilor Victoria: Thwarting the Twins
(117873,47139,0), -- Illidan Stormrage: Mark of the Sentinax
(117888,46791,0), -- Orono: Carried On the Wind
(118105,46317,0), -- Grovewarden Proudhorn: Talon's Call
(118214,46353,0), -- Yiska: Master Who?
(118306,46333,0), -- Illidari Enforcer: Livin' on the Ledge
(118307,46333,0), -- Illidari Enforcer: Livin' on the Ledge
(118314,46333,0), -- Illidari Enforcer: Livin' on the Ledge
(118316,46333,0), -- Illidari Enforcer: Livin' on the Ledge
(118376,46069,0), -- Champion Cyssa Dawnrose: Worthy of the Title
(118528,45342,0), -- Aelthalyste: Administering Aid
(118528,45344,0), -- Aelthalyste: Sampling the Source
(118528,45345,0), -- Aelthalyste: Mischievous Sprites
(118528,45346,0), -- Aelthalyste: Shambling Specimens
(118528,45347,0), -- Aelthalyste: Crafting a Cure
(118528,45348,0); -- Aelthalyste: Safekeeping

DELETE FROM `creature_queststarter` WHERE (`id`,`quest`) IN (
(118528,45350),(118528,46145),(118536,45788),(118537,45788),(119097,45557),(119097,46060),(119097,46235),(119259,46103),(119338,46274),(119388,48441),(119388,48442),(119388,48443),
(119388,48460),(119527,46208),(119539,45331),(119543,47589),(119543,47641),(119765,45459),(119886,46499),(119886,46501),(119886,46509),(119886,46510),(119886,46511),(119886,46666),
(120070,46675),(120070,46676),(120118,46845),(120183,46245),(120183,46286),(120183,46772),(120183,46773),(120183,46774),(120183,46832),(120221,46678),(120221,46679),(120221,46680),
(120221,46681),(120221,46682),(120221,46683),(120221,46684),(120221,46685),(120221,46686),(120221,46687),(120221,46688),(120221,46689),(120221,46690),(120221,46691),(120221,46692),
(120221,46693),(120221,46694),(120221,46695),(120221,46696),(120221,46697),(120221,46698),(120221,46699),(120221,46700),(120221,46701),(120221,46804),(120268,47202),(120281,46272),
(120372,46248),(120372,46805),(120529,46816),(120529,46839),(120533,46818),(120533,46834),(120533,46941),(120533,47066),(120533,47416),(120533,47686),(120533,47855),(120533,47856),
(120533,48345),(120533,49015),(120738,46843),(120760,46840),(120760,46841),(120763,47992),(120953,46842),(120978,48513),(120978,48605),(120978,49293),(121224,47097),(121226,47112),
(121230,40761),(121230,47180),(121230,47184),(121230,47203),(121230,47217),(121230,47220),(121230,48445),(121230,48446),(121230,48447),(121230,48654),(121237,46282),(121260,47102),
(121263,47134),(121263,47182),(121263,47287),(121345,46732),(121517,47526),(121518,47100),(121518,47183),(121519,46213),(121519,47104),(121519,47554),(121520,47541),(121521,40238),
(121578,47508),(121578,47771),(121597,47218),(121597,47219),(122378,47431),(122378,47743),(122621,47652),(122621,47653),(123148,47627),(123149,47641),(123252,47523),(123413,47688),
(123413,47882),(123413,47883),(123413,48107),(123668,47995),(123668,48864),(124070,47685),(124070,47687),(124070,47689),(124070,47690),(124312,47691),(124312,47853),(124312,47854),
(124312,47889),(124312,47892),(124312,48203),(124312,48273),(124312,48277),(124312,48344),(124312,48448),(124312,48600),(124312,48601),(124312,48799),(124312,49014),(124595,47890),
(124595,47891),(124595,48272),(124595,48280),(124906,47754),(124972,47988),(124972,47991),(124974,47987),(124975,47986),(124975,47990),(124995,46843),(125246,48231),(125246,48261),
(125246,48271),(125246,48803),(125341,48055),(125343,48075),(125343,48076),(125346,48002),(125346,48013),(125346,48016),(125346,48318),(125346,48323),(125346,48337),(125346,48338),
(125349,48078),(125351,48074),(125443,47989),(125525,48069),(126160,47967),(126160,48455),(126160,48544),(126239,48483),(126307,46938),(126307,48081),(126307,48199),(126307,48500),
(126307,48559),(126307,49143),(126389,49224),(126408,48461),(126408,48513),(126408,48605),(126408,49293),(126950,49015),(126954,47889),(126954,47892),(126954,48200),(126954,48201),
(126954,48202),(126954,48277),(126954,48344),(126954,48448),(126954,48600),(126954,48601),(126954,48799),(126954,49014),(127033,47473),(127051,48513),(127051,48605),(127051,48929),
(127051,49293),(127057,48513),(127057,48605),(127057,48929),(127057,49293),(127083,48668),(128370,48349),(128370,48358),(128370,48359),(128370,48360),(128370,48363),(128370,48364),
(128370,48373),(128370,48374),(128722,47654),(128722,48560),(128725,46815),(128735,47238),(129674,49445),(131326,49933),(133407,50303));
INSERT INTO `creature_queststarter` (`id`,`quest`,`VerifiedBuild`) VALUES
(118528,45350,0), -- Aelthalyste: Countering the Contagion
(118528,46145,0), -- Aelthalyste: Sterile Surroundings
(118536,45788,0), -- Grand Priest: The Speaker Awaits
(118537,45788,0), -- Grand Priestess: The Speaker Awaits
(119097,45557,0), -- Nighthuntress Syrenne: Unnatural Consequences
(119097,46060,0), -- Nighthuntress Syrenne: Salvation
(119097,46235,0), -- Nighthuntress Syrenne: Secured Surroundings
(119259,46103,0), -- Apothecary Keever: Dread Infiltrators
(119338,46274,0), -- Genn Greymane: Consoling the King
(119388,48441,0), -- Chieftain Hatuun: Remnants of Darkfall Ridge
(119388,48442,0), -- Chieftain Hatuun: Nath'raxas Hold: Preparations
(119388,48443,0), -- Chieftain Hatuun: Nath'raxas Hold: Rescue Mission
(119388,48460,0), -- Chieftain Hatuun: The Wranglers
(119527,46208,0), -- Valarjar Warsinger: A Godly Invitation
(119539,45331,0), -- Minerva Ravensorrow: Return to Acherus
(119543,47589,0), -- Prophet Velen: Righteous Fury
(119543,47641,0), -- Prophet Velen: Signs of Resistance
(119765,45459,0), -- Spirit of Brewmaster Blanche: Storming the Legion
(119886,46499,0), -- Excavator Karla: Spiders, Huh?
(119886,46501,0), -- Excavator Karla: Grave Robbin'
(119886,46509,0), -- Excavator Karla: Tomb Raidering
(119886,46510,0), -- Excavator Karla: Ship Graveyard
(119886,46511,0), -- Excavator Karla: We're Treasure Hunters
(119886,46666,0), -- Excavator Karla: The Motherlode
(120070,46675,0), -- Thisalee Crow: To Track a Demon
(120070,46676,0), -- Thisalee Crow: Nature's Touch
(120118,46845,0), -- Heidirk the Scalekeeper: Vengeance Point
(120183,46245,0), -- Commander Chambers: Begin Construction
(120183,46286,0), -- Commander Chambers: Legionfall Supplies
(120183,46772,0), -- Commander Chambers: The Mage Tower
(120183,46773,0), -- Commander Chambers: The Command Center
(120183,46774,0), -- Commander Chambers: The Nether Disruptor
(120183,46832,0), -- Commander Chambers: Aalgen Point
(120221,46678,0), -- Eliezer Hammerbeard: The Legend of the Threads
(120221,46679,0), -- Eliezer Hammerbeard: The Thread of Shadow
(120221,46680,0), -- Eliezer Hammerbeard: The Thread of Starlight
(120221,46681,0), -- Eliezer Hammerbeard: The Thread of Souls
(120221,46682,0), -- Eliezer Hammerbeard: Drapings of the Ancients
(120221,46683,0), -- Eliezer Hammerbeard: Starweave and Shadowcloth
(120221,46684,0), -- Eliezer Hammerbeard: The Legend of the Elderhide
(120221,46685,0), -- Eliezer Hammerbeard: The Wisp and the Shadow
(120221,46686,0), -- Eliezer Hammerbeard: The Wisp and the Sea
(120221,46687,0), -- Eliezer Hammerbeard: The Wisp and the Nightmare
(120221,46688,0), -- Eliezer Hammerbeard: Leather of the Ancients
(120221,46689,0), -- Eliezer Hammerbeard: Wisp-Touched Elderhide
(120221,46690,0), -- Eliezer Hammerbeard: The Legend of the Wardenscale
(120221,46691,0), -- Eliezer Hammerbeard: The Owl and the Traitor
(120221,46692,0), -- Eliezer Hammerbeard: The Owl and the Dreadlord
(120221,46693,0), -- Eliezer Hammerbeard: The Owl and the Observer
(120221,46694,0), -- Eliezer Hammerbeard: Mail of the Ancients
(120221,46695,0), -- Eliezer Hammerbeard: Prime Wardenscale
(120221,46696,0), -- Eliezer Hammerbeard: The Legend of the Four Hammers
(120221,46697,0), -- Eliezer Hammerbeard: The Godfighter
(120221,46698,0), -- Eliezer Hammerbeard: The Dragonhunter
(120221,46699,0), -- Eliezer Hammerbeard: The Hellslayer
(120221,46700,0), -- Eliezer Hammerbeard: Armor of the Ancients
(120221,46701,0), -- Eliezer Hammerbeard: Hammer of Forgotten Heroes
(120221,46804,0), -- Eliezer Hammerbeard: Fashion History and a Philosophy of Style
(120268,47202,0), -- Anduin Wrynn: A Personal Message
(120281,46272,0), -- Captain Shwayder: Summons to the Keep
(120372,46248,0), -- Prophet Velen: Self-Fulfilling Prophecy
(120372,46805,0), -- Prophet Velen: The Deceiver's Downfall
(120529,46816,0), -- High Exarch Turalyon: Rendezvous
(120529,46839,0), -- High Exarch Turalyon: From Darkness
(120533,46818,0), -- Prophet Velen: Defenseless and Afraid
(120533,46834,0), -- Prophet Velen: Khazaduum, First of His Name
(120533,46941,0), -- Prophet Velen: The Path Forward
(120533,47066,0), -- Prophet Velen: Consecrating Ground
(120533,47416,0), -- Prophet Velen: Shadow of the Triumvirate
(120533,47686,0), -- Prophet Velen: Not-So-Humble Beginnings
(120533,47855,0), -- Prophet Velen: What Might Have Been
(120533,47856,0), -- Prophet Velen: Across the Universe
(120533,48345,0), -- Prophet Velen: Talgath's Forces
(120533,49015,0), -- Prophet Velen: Antorus, the Burning Throne: The Death of a Titan
(120738,46843,0), -- High Exarch Turalyon: Return to the Vindicaar
(120760,46840,0), -- High Exarch Turalyon: Prisoners No More
(120760,46841,0), -- High Exarch Turalyon: Threat Reduction
(120763,47992,0), -- High Exarch Turalyon: Dawn of Justice
(120953,46842,0), -- High Exarch Turalyon: A Strike at the Heart
(120978,48513,0), -- Illidan Stormrage: Invasion Point Offensive
(120978,48605,0), -- Illidan Stormrage: Commander's Downfall
(120978,49293,0), -- Illidan Stormrage: Invasion Onslaught
(121224,47097,0), -- Anduin Wrynn: A Walk to Remember
(121226,47112,0), -- Anduin Wrynn: Lost Souls
(121230,40761,0), -- Alleria Windrunner: Whispers from Oronaar
(121230,47180,0), -- Alleria Windrunner: The Pulsing Madness
(121230,47184,0), -- Alleria Windrunner: Arkhaan's Peril
(121230,47203,0), -- Alleria Windrunner: Throwing Shade
(121230,47217,0), -- Alleria Windrunner: Sources of Darkness
(121230,47220,0), -- Alleria Windrunner: A Beacon in the Dark
(121230,48445,0), -- Alleria Windrunner: The Ruins of Oronaar
(121230,48446,0), -- Alleria Windrunner: Relics of the Ancient Eredar
(121230,48447,0), -- Alleria Windrunner: Shadowguard Dispersion
(121230,48654,0), -- Alleria Windrunner: Beneath Oronaar
(121237,46282,0), -- Anduin Wrynn: The King's Path
(121260,47102,0), -- Lightforged Courier: The Mysterious Missive
(121263,47134,0), -- Grand Artificer Romuul: Foiling the Legion's Jailbreak
(121263,47182,0), -- Grand Artificer Romuul: Long Overdue
(121263,47287,0), -- Grand Artificer Romuul: The Vindicaar Matrix Core
(121345,46732,0), -- Prophet Velen: The Prophet's Gambit
(121517,47526,0), -- Baraat the Longshot: Bringing the Big Guns
(121518,47100,0), -- Arkhaan: Arkhaan's Pain
(121518,47183,0), -- Arkhaan: Arkhaan's Plan
(121519,46213,0), -- Captain Fareeya: Crystals Not Included
(121519,47104,0), -- Captain Fareeya: Imprisoned Inquisitor
(121519,47554,0), -- Captain Fareeya: Intercepting the Legion's Plans
(121520,47541,0), -- Grand Lector Enaara: The Best Prevention
(121521,40238,0), -- Grand Vindicator Sorvos: A Grim Equation
(121578,47508,0), -- Archmage Y'mera: Fire At Will
(121578,47771,0), -- Archmage Y'mera: Locating the Longshot
(121597,47218,0), -- Locus-Walker: The Shadowguard Incursion
(121597,47219,0), -- Locus-Walker: A Vessel Made Ready
(122378,47431,0), -- High Exarch Turalyon: Gathering Light
(122378,47743,0), -- High Exarch Turalyon: The Child of Light and Shadow
(122621,47652,0), -- High Exarch Turalyon: The Light Mother
(122621,47653,0), -- High Exarch Turalyon: Light's Return
(123148,47627,0), -- Illidan Stormrage: Vengeance
(123149,47641,0), -- Prophet Velen: Signs of Resistance
(123252,47523,0), -- Vormu: Disturbance Detected: Black Temple
(123413,47688,0), -- Archmage Y'mera: Invasive Species
(123413,47882,0), -- Archmage Y'mera: Conservation of Magic
(123413,47883,0), -- Archmage Y'mera: The Longest Vigil
(123413,48107,0), -- Archmage Y'mera: The Sigil of Awakening
(123668,47995,0), -- Captain Fareeya: Overt Ops
(123668,48864,0), -- Captain Fareeya: The Broken Blacksmith
(124070,47685,0), -- Vigilant Quoram: Gatekeeper's Challenge: Cunning
(124070,47687,0), -- Vigilant Quoram: Gatekeeper's Challenge: Mastery
(124070,47689,0), -- Vigilant Quoram: Gatekeeper's Challenge: Tenacity
(124070,47690,0), -- Vigilant Quoram: The Defiler's Legacy
(124312,47691,0), -- High Exarch Turalyon: A Non-Prophet Organization
(124312,47853,0), -- High Exarch Turalyon: Flanking Maneuvers
(124312,47854,0), -- High Exarch Turalyon: Wrath of the High Exarch
(124312,47889,0), -- High Exarch Turalyon: The Speaker Calls
(124312,47892,0), -- High Exarch Turalyon: Storming the Citadel
(124312,48203,0), -- High Exarch Turalyon: The Burning Throne
(124312,48273,0), -- High Exarch Turalyon: The Speaker Listens
(124312,48277,0), -- High Exarch Turalyon: The Speaker Seeks
(124312,48344,0), -- High Exarch Turalyon: We Have a Problem
(124312,48448,0), -- High Exarch Turalyon: Hindering the Legion War Machine
(124312,48600,0), -- High Exarch Turalyon: Take the Edge Off
(124312,48601,0), -- High Exarch Turalyon: Felfire Shattering
(124312,48799,0), -- High Exarch Turalyon: Fuel of a Doomed World
(124312,49014,0), -- High Exarch Turalyon: The Burning Throne
(124595,47890,0), -- Magni Bronzebeard: Visions of Torment
(124595,47891,0), -- Magni Bronzebeard: Dire News
(124595,48272,0), -- Magni Bronzebeard: Visions of Fear
(124595,48280,0), -- Magni Bronzebeard: Visions of Another
(124906,47754,0), -- Image of Grand Artificer Romuul: Lightly Roasted
(124972,47988,0), -- Illidan Stormrage: Chaos Theory
(124972,47991,0), -- Illidan Stormrage: Dark Machinations
(124974,47987,0), -- Prophet Velen: Preventive Measures
(124975,47986,0), -- Image of Grand Artificer Romuul: Scars of the Past
(124975,47990,0), -- Image of Grand Artificer Romuul: A Touch of Fel
(124995,46843,0), -- High Exarch Turalyon: Return to the Vindicaar
(125246,48231,0), -- Gaal: The Seat of the Triumvirate: Armor of the Triumvirate
(125246,48261,0), -- Gaal: The Power to Reforge
(125246,48271,0), -- Gaal: Recovering the Pieces
(125246,48803,0), -- Gaal: Forging a Key to the Past
(125341,48055,0), -- Khamir: Empyrial Strength
(125343,48075,0), -- Vorel: A Colorful Key
(125343,48076,0), -- Vorel: A Crowning Achievement
(125346,48002,0), -- Alchemist Funen: Limited Supplies
(125346,48013,0), -- Alchemist Funen: Tracking the Trackers
(125346,48016,0), -- Alchemist Funen: Ascending Alchemy
(125346,48318,0), -- Alchemist Funen: Work Order: Lightblood Elixirs
(125346,48323,0), -- Alchemist Funen: Work Order: Tears of the Naaru
(125346,48337,0), -- Alchemist Funen: Work Order: Astral Glory
(125346,48338,0), -- Alchemist Funen: Supplies Needed: Astral Glory
(125349,48078,0), -- Enstraa: Counterbalancing
(125351,48074,0), -- Khaela: Looming Over Me
(125443,47989,0), -- Alleria Windrunner: Heralds of Apocalypse
(125525,48069,0), -- Durael: The Wrench Calls
(126160,47967,0), -- Lead Rider Jerek: An Argus Roper
(126160,48455,0), -- Lead Rider Jerek: Duskcloak Problem
(126160,48544,0), -- Lead Rider Jerek: Woah, Nelly!
(126239,48483,0), -- Chieftain Hatuun: A Stranger's Plea
(126307,46938,0), -- Prophet Velen: Alone in the Abyss
(126307,48081,0), -- Prophet Velen: A Floating Ruin
(126307,48199,0), -- Prophet Velen: The Burning Heart
(126307,48500,0), -- Prophet Velen: A Moment of Respite
(126307,48559,0), -- Prophet Velen: An Offering of Light
(126307,49143,0), -- Prophet Velen: Essence of the Light Mother
(126389,49224,0), -- Artificer Shela'na: The Netherlight Crucible
(126408,48461,0), -- Illidan Stormrage: Where They Least Expect It
(126408,48513,0), -- Illidan Stormrage: Invasion Point Offensive
(126408,48605,0), -- Illidan Stormrage: Commander's Downfall
(126408,49293,0), -- Illidan Stormrage: Invasion Onslaught
(126950,49015,0), -- Prophet Velen: Antorus, the Burning Throne: The Death of a Titan
(126954,47889,0), -- High Exarch Turalyon: The Speaker Calls
(126954,47892,0), -- High Exarch Turalyon: Storming the Citadel
(126954,48200,0), -- High Exarch Turalyon: Securing a Foothold
(126954,48201,0), -- High Exarch Turalyon: Reinforce Light's Purchase
(126954,48202,0), -- High Exarch Turalyon: Reinforce the Veiled Den
(126954,48277,0), -- High Exarch Turalyon: The Speaker Seeks
(126954,48344,0), -- High Exarch Turalyon: We Have a Problem
(126954,48448,0), -- High Exarch Turalyon: Hindering the Legion War Machine
(126954,48600,0), -- High Exarch Turalyon: Take the Edge Off
(126954,48601,0), -- High Exarch Turalyon: Felfire Shattering
(126954,48799,0), -- High Exarch Turalyon: Fuel of a Doomed World
(126954,49014,0), -- High Exarch Turalyon: The Burning Throne
(127033,47473,0), -- Alleria Windrunner: Sizing Up The Opposition
(127051,48513,0), -- Illidan Stormrage: Invasion Point Offensive
(127051,48605,0), -- Illidan Stormrage: Commander's Downfall
(127051,48929,0), -- Illidan Stormrage: Sizing Up The Opposition
(127051,49293,0), -- Illidan Stormrage: Invasion Onslaught
(127057,48513,0), -- Illidan Stormrage: Invasion Point Offensive
(127057,48605,0), -- Illidan Stormrage: Commander's Downfall
(127057,48929,0), -- Illidan Stormrage: Sizing Up The Opposition
(127057,49293,0), -- Illidan Stormrage: Invasion Onslaught
(127083,48668,0), -- Artificer Andaara: Lightforged Beacon: City Center
(128370,48349,0), -- Captain Fareeya: Work Order: Empyrium
(128370,48358,0), -- Captain Fareeya: Supplies Needed: Empyrium
(128370,48359,0), -- Captain Fareeya: Work Order: Fiendish Leather
(128370,48360,0), -- Captain Fareeya: Supplies Needed: Fiendish Leather
(128370,48363,0), -- Captain Fareeya: Work Order: Florid Malachite
(128370,48364,0), -- Captain Fareeya: Work Order: Hesselian
(128370,48373,0), -- Captain Fareeya: Work Order: Lightweave Cloth
(128370,48374,0), -- Captain Fareeya: Supplies Needed: Lightweave Cloth
(128722,47654,0), -- Prophet Velen: Seat of the Triumvirate: The Crest of Knowledge
(128722,48560,0), -- Prophet Velen: An Offering of Shadow
(128725,46815,0), -- Prophet Velen: Mac'Aree, Jewel of Argus
(128735,47238,0), -- Prophet Velen: The Seat of the Triumvirate
(129674,49445,0), -- Maras: The Prime Exchange
(131326,49933,0), -- First Arcanist Thalyssra: For the Horde
(133407,50303,0); -- Ambassador Blackguard: Stranger in a Strange Land

