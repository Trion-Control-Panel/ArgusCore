-- creature_questender: Legion quests (id >= 38000) whose turn-in NPC is missing.
--
-- What was wrong: 340 (creature, quest) pairs that both 7.3.5 reference databases (AshamaneCore, DestinyCore) carry are
-- not in `creature_questender`, so the quest cannot be handed in.
-- Source of the rows: AshamaneCore ADB_world_735.02 and DestinyCore DB_world_735.02 (`creature_questender`: id, quest; the references have
-- no VerifiedBuild column here, ours gets 0). 3 of the rows are in only one of the two dumps.
-- Column mapping: id -> id, quest -> quest, VerifiedBuild = 0.
-- Evidence independent of the two cores, per row:
--   * the quest id is in the 7.3.5.26972 client (QuestV2.db2) and our own sniffed quest_template row has a 7.x build;
--   * the creature template is in our (TDB, sniffed) creature_template;
--   * the quest's page on warcraft.wiki.gg (matched by quest id in its Questbox) names this NPC, by name, as the one that
--     ends the quest: 340 of 340 rows. (The wiki confirms the name; which of several same-named templates
--     carries the quest comes from the references.)
-- Left out: 13 rows the wiki does not confirm (no page / no id match: 4, page has no
--   end field: 1, page names a different NPC: 8); 0 holiday quests (they belong in game_event_creature_quest);
--   3 rows for quests that already have a hand-written row of this project (ours kept); every pre-Legion quest.
-- UNIT_NPC_FLAG_QUESTGIVER (2) is set on 104 templates that lack it here and have it in both references (the loader
-- rejects a relation whose template is not a quest giver).
-- Validated by a rolled-back dry run on the test database.

UPDATE `creature_template` SET `npcflag`=`npcflag`|2 WHERE `entry` IN (93326,95900,102855,106091,106093,106299,106312,110791,111323,111900,115360,115492,115863,116128,116302,116576,116858,117246,117252,117259);
UPDATE `creature_template` SET `npcflag`=`npcflag`|2 WHERE `entry` IN (117262,117263,117305,117709,117715,117873,118528,119097,119166,119338,119340,119357,119388,119539,119543,119765,119886,120070,120118,120183);
UPDATE `creature_template` SET `npcflag`=`npcflag`|2 WHERE `entry` IN (120221,120288,120372,120414,120529,120533,120738,120758,120760,120763,120844,120898,120953,120978,121226,121230,121237,121263,121345,121517);
UPDATE `creature_template` SET `npcflag`=`npcflag`|2 WHERE `entry` IN (121518,121519,121578,121597,122378,122621,123148,123149,123413,123668,124070,124312,124595,124972,124974,124975,124995,125246,125247,125341);
UPDATE `creature_template` SET `npcflag`=`npcflag`|2 WHERE `entry` IN (125343,125346,125349,125351,125443,126160,126307,126408,126950,126954,127033,127037,127051,127057,127083,127120,127151,128370,128722,128725);
UPDATE `creature_template` SET `npcflag`=`npcflag`|2 WHERE `entry` IN (128735,129674,131328,133407);

DELETE FROM `creature_questender` WHERE (`id`,`quest`) IN (
(10181,42985),(10181,42987),(30490,49536),(30490,49554),(89975,42756),(89975,43521),(90250,46069),(90417,45420),(91190,47071),(92539,44720),(93326,41220),(93354,38014),
(93846,39580),(94159,44181),(95900,46050),(98737,47073),(101046,40704),(102855,41739),(104795,41748),(105085,41764),(105085,41799),(105085,41800),(105085,41884),(105213,41840),
(105213,41882),(105922,46020),(105926,45794),(106091,42038),(106093,42039),(106299,46317),(106312,42198),(106517,41744),(106519,45769),(106521,46791),(106942,47069),(107317,40957),
(107574,42978),(107574,42982),(107574,46268),(110686,42138),(110791,45383),(111323,46845),(111737,47075),(111739,47074),(111740,47076),(111900,44051),(113299,43933),(113695,44787),
(113695,45103),(113695,45331),(115360,44775),(115492,45883),(115863,45021),(115863,45024),(115863,45025),(115863,45026),(115863,45027),(115863,45028),(116128,45243),(116302,46244),
(116302,46249),(116302,46251),(116302,46253),(116302,46765),(116302,46769),(116576,46246),(116576,46247),(116576,46250),(116576,46252),(116576,47137),(116858,45634),(117246,45553),
(117246,45554),(117246,45555),(117246,46048),(117246,46235),(117252,44925),(117259,45628),(117259,45629),(117262,45573),(117263,45576),(117305,45449),(117305,45459),(117305,45545),
(117305,45574),(117709,45764),(117709,45798),(117709,46725),(117715,45763),(117715,45765),(117715,45767),(117715,45971),(117873,47139),(118528,45342),(118528,45344),(118528,45345),
(118528,45346),(118528,45347),(118528,45350),(119097,45556),(119097,45557),(119097,46060),(119166,46237),(119338,46272),(119340,47202),(119357,46274),(119388,48441),(119388,48442),
(119388,48443),(119388,48544),(119388,48910),(119539,45240),(119543,46938),(119765,46320),(119886,46499),(119886,46501),(119886,46509),(119886,46510),(119886,46511),(119886,46666),
(120070,46674),(120118,46832),(120183,46245),(120183,46286),(120183,46772),(120183,46773),(120183,46774),(120221,46678),(120221,46679),(120221,46680),(120221,46681),(120221,46682),
(120221,46683),(120221,46684),(120221,46685),(120221,46686),(120221,46687),(120221,46688),(120221,46689),(120221,46690),(120221,46691),(120221,46692),(120221,46693),(120221,46694),
(120221,46695),(120221,46696),(120221,46697),(120221,46698),(120221,46699),(120221,46700),(120221,46701),(120221,46804),(120288,46282),(120372,46248),(120372,46805),(120414,46802),
(120529,46816),(120533,46815),(120533,46818),(120533,46834),(120533,46941),(120533,47066),(120533,47238),(120533,47691),(120533,47853),(120533,47855),(120533,47856),(120533,48107),
(120533,48345),(120738,46842),(120758,46353),(120760,46839),(120763,47892),(120844,46843),(120898,46935),(120953,46840),(120953,46841),(120978,48513),(120978,48605),(120978,49293),
(121226,47097),(121230,40761),(121230,47101),(121230,47180),(121230,47183),(121230,47184),(121230,47203),(121230,47217),(121230,47219),(121230,48445),(121230,48446),(121230,48447),
(121237,47112),(121263,47104),(121263,47134),(121263,47182),(121263,47287),(121263,47994),(121345,46732),(121345,47641),(121517,47771),(121518,47100),(121519,47102),(121519,47554),
(121578,40238),(121578,46213),(121578,47508),(121578,47541),(121597,47218),(122378,47653),(122621,47431),(122621,47652),(122621,47754),(123148,46297),(123148,47627),(123149,47589),
(123149,48483),(123252,47523),(123413,47686),(123413,47688),(123413,47690),(123413,47882),(123668,48230),(124070,47685),(124070,47687),(124070,47689),(124070,47883),(124312,47473),
(124312,47854),(124312,47891),(124312,47993),(124312,47995),(124312,48344),(124312,48448),(124312,48600),(124312,48601),(124312,48799),(124312,48912),(124312,48929),(124595,47889),
(124595,47890),(124595,48272),(124595,48273),(124595,48277),(124595,48280),(124972,47988),(124972,47991),(124974,47987),(124975,47986),(124975,47990),(124995,46842),(125246,48261),
(125246,48271),(125246,48803),(125246,48864),(125247,48231),(125341,48034),(125341,48035),(125341,48036),(125341,48037),(125341,48038),(125341,48039),(125341,48055),(125343,48075),
(125343,48076),(125346,48002),(125346,48013),(125346,48016),(125346,48027),(125346,48028),(125346,48029),(125346,48318),(125346,48323),(125346,48337),(125346,48338),(125349,48040),
(125349,48041),(125349,48042),(125349,48078),(125351,48074),(125443,47989),(126160,47967),(126160,48455),(126160,48460),(126160,48542),(126307,47743),(126307,48440),(126307,48500),
(126307,48559),(126307,49143),(126389,48560),(126389,49224),(126408,48461),(126408,48513),(126408,48605),(126408,49293),(126950,48199),(126954,47473),(126954,47891),(126954,48200),
(126954,48203),(126954,48448),(126954,48600),(126954,48601),(126954,48799),(126954,48912),(126954,48929),(126954,49014),(127033,48201),(127037,48654),(127037,48911),(127051,48202),
(127051,48461),(127051,48513),(127051,48605),(127051,49293),(127057,48461),(127057,48513),(127057,48605),(127057,49293),(127083,48668),(127120,48639),(127120,48974),(127151,48642),
(128370,48349),(128370,48358),(128370,48359),(128370,48360),(128370,48363),(128370,48364),(128370,48373),(128370,48374),(128722,47654),(128725,48081),(128735,47416),(129674,49445),
(131328,50303),(131345,49928),(133407,49773),(133407,49933));
INSERT INTO `creature_questender` (`id`,`quest`,`VerifiedBuild`) VALUES
(10181,42985,0), -- Lady Sylvanas Windrunner: A Royal Audience
(10181,42987,0), -- Lady Sylvanas Windrunner: The Victor's Spoils
(30490,49536,0), -- Rin Duoctane: Warchief's Command: Storm Peaks!
(30490,49554,0), -- Rin Duoctane: Hero's Call: Storm Peaks!
(89975,42756,0), -- Senegos: Hunger's End
(89975,43521,0), -- Senegos: The Emerald Nightmare: Essence of Power
(90250,46069,0), -- Lord Grayson Shadowbreaker: Worthy of the Title
(90417,45420,0), -- Archmage Khadgar: The Nighthold: The Eye of Aman'Thul
(91190,47071,0), -- Sister Elda: Delivering Lost Knowledge
(92539,44720,0), -- Havi: A Call to Action
(93326,41220,0), -- Archmage Khadgar: Down to Azsuna
(93354,38014,0), -- Archmage Khadgar: Feasting on the Dragon
(93846,39580,0), -- Mayla Highmountain: The High Chieftain
(94159,44181,0), -- Fleet Admiral Tethys: Champion: Fleet Admiral Tethys
(95900,46050,0), -- Minerva Ravensorrow: Champion: Minerva Ravensorrow
(98737,47073,0), -- Holt Thunderhorn: Delivering Lost Knowledge
(101046,40704,0), -- Li Li Stormstout: Champion: Li Li Stormstout
(102855,41739,0), -- Aegira: Champion: Aegira
(104795,41748,0), -- Ritssyn Flamescowl: Champion: Ritssyn Flamescowl
(105085,41764,0), -- Spiritwalker Graysky: Walking in Their Footsteps
(105085,41799,0), -- Spiritwalker Graysky: Minions of the Darkness
(105085,41800,0), -- Spiritwalker Graysky: Servants of the Darkness
(105085,41884,0), -- Spiritwalker Graysky: Dark Tales
(105213,41840,0), -- Spiritwalker Ebonhorn: Ice and Shadow
(105213,41882,0), -- Spiritwalker Ebonhorn: Whispers of the Darkness
(105922,46020,0), -- Jubeka Shadowbreaker: Crystal Containment
(105926,45794,0), -- Shinfel Blightsworn: Informing the Council
(106091,42038,0), -- Broll Bearmantle: Champion: Broll Bearmantle
(106093,42039,0), -- Sylendra Gladesong: Champion: Sylendra Gladesong
(106299,46317,0), -- Thisalee Crow: Talon's Call
(106312,42198,0), -- Stormcaller Mylra: Champion: Stormcaller Mylra
(106517,41744,0), -- Rehgar Earthfury: Champion: Rehgar Earthfury
(106519,45769,0), -- Farseer Nobundo: Conflagration
(106521,46791,0), -- Consular Celestos: Carried On the Wind
(106942,47069,0), -- Lorewalker Cho: Delivering Lost Knowledge
(107317,40957,0), -- Emmarel Shadewarden: A Strong Right Hand
(107574,42978,0), -- Anduin Wrynn: A Royal Audience
(107574,42982,0), -- Anduin Wrynn: The Victor's Spoils
(107574,46268,0), -- Anduin Wrynn: A Found Memento
(110686,42138,0), -- Zabra Hexx: Champion: Zabra Hexx
(110791,45383,0), -- First Arcanist Thalyssra: The Nighthold: Talisman of the Shal'dorei
(111323,46845,0), -- Izal Whitemoon: Vengeance Point
(111737,47075,0), -- Celadine the Fatekeeper: Delivering Lost Knowledge
(111739,47074,0), -- Gorma Windspeaker: Delivering Lost Knowledge
(111740,47076,0), -- Mile Raitheborne: Delivering Lost Knowledge
(111900,44051,0), -- Rosaine: Wasted Potential
(113299,43933,0), -- Delas Moonfang: Champion: Delas Moonfang
(113695,44787,0), -- Highlord Darion Mograine: The Bonemother
(113695,45103,0), -- Highlord Darion Mograine: We Ride!
(113695,45331,0), -- Highlord Darion Mograine: Return to Acherus
(115360,44775,0), -- Minerva Ravensorrow: The Peak of Bones
(115492,45883,0), -- Firelord Smolderon: The Firelord's Offense
(115863,45021,0), -- Jubeka Shadowbreaker: Answers Unknown
(115863,45024,0), -- Jubeka Shadowbreaker: Cult Culling
(115863,45025,0), -- Jubeka Shadowbreaker: Stealing the Source of Power
(115863,45026,0), -- Jubeka Shadowbreaker: Expending Fel Energy
(115863,45027,0), -- Jubeka Shadowbreaker: To the Broken Shore
(115863,45028,0), -- Jubeka Shadowbreaker: The Fate of Kanrethad
(116128,45243,0), -- Highlord Darion Mograine: On Daumyr's Wings
(116302,46244,0), -- Archmage Khadgar: Cathedral of Eternal Night: Altar of the Aegis
(116302,46249,0), -- Archmage Khadgar: Championing Our Cause
(116302,46251,0), -- Archmage Khadgar: Shard Times
(116302,46253,0), -- Archmage Khadgar: Pillars of Creation
(116302,46765,0), -- Archmage Khadgar: The Broken Shore: Investigating the Legion
(116302,46769,0), -- Archmage Khadgar: Relieved of Their Valuables
(116576,46246,0), -- Maiev Shadowsong: Strike Them Down
(116576,46247,0), -- Maiev Shadowsong: Defending Broken Isles
(116576,46250,0), -- Maiev Shadowsong: Take Out the Head...
(116576,46252,0), -- Maiev Shadowsong: Intolerable Infestation
(116576,47137,0), -- Maiev Shadowsong: Champions of Legionfall
(116858,45634,0), -- Danica the Reclaimer: Kvaldir on Call
(117246,45553,0), -- Nighthuntress Syrenne: The Nighthuntress Beckons
(117246,45554,0), -- Nighthuntress Syrenne: Taking Control
(117246,45555,0), -- Nighthuntress Syrenne: Felbound Beasts
(117246,46048,0), -- Nighthuntress Syrenne: Champion: Nighthuntress Syrenne
(117246,46235,0), -- Nighthuntress Syrenne: Secured Surroundings
(117252,44925,0), -- Archmage Xylem: Closing the Eye
(117259,45628,0), -- Lord Jorach Ravenholdt: This Time, Leave a Trail
(117259,45629,0), -- Lord Jorach Ravenholdt: This Time, Leave a Trail
(117262,45573,0), -- Princess Tess Greymane: Rise Up
(117263,45576,0), -- Lilian Voss: Rise Up
(117305,45449,0), -- Brewer Almai: Alchemist Korlya
(117305,45459,0), -- Brewer Almai: Storming the Legion
(117305,45545,0), -- Brewer Almai: Barrel Toss
(117305,45574,0), -- Brewer Almai: Fel Ingredients
(117709,45764,0), -- Lady S'theno: Restoring Equilibrium
(117709,45798,0), -- Lady S'theno: War'zuul the Provoker
(117709,46725,0), -- Lady S'theno: Power Outage
(117715,45763,0), -- Therazane: Demonic Disruption
(117715,45765,0), -- Therazane: Brothers and Sisters
(117715,45767,0), -- Therazane: Elemental Cores
(117715,45971,0), -- Therazane: Infernal Phenomena
(117873,47139,0), -- Illidan Stormrage: Mark of the Sentinax
(118528,45342,0), -- Aelthalyste: Administering Aid
(118528,45344,0), -- Aelthalyste: Sampling the Source
(118528,45345,0), -- Aelthalyste: Mischievous Sprites
(118528,45346,0), -- Aelthalyste: Shambling Specimens
(118528,45347,0), -- Aelthalyste: Crafting a Cure
(118528,45350,0), -- Aelthalyste: Countering the Contagion
(119097,45556,0), -- Nighthuntress Syrenne: Ready to Strike
(119097,45557,0), -- Nighthuntress Syrenne: Unnatural Consequences
(119097,46060,0), -- Nighthuntress Syrenne: Salvation
(119166,46237,0), -- Mor'zul Bloodbringer: Bloodbringer's Missive
(119338,46272,0), -- Genn Greymane: Summons to the Keep
(119340,47202,0), -- Prophet Velen: A Personal Message
(119357,46274,0), -- Anduin Wrynn: Consoling the King
(119388,48441,0), -- Chieftain Hatuun: Remnants of Darkfall Ridge
(119388,48442,0), -- Chieftain Hatuun: Nath'raxas Hold: Preparations
(119388,48443,0), -- Chieftain Hatuun: Nath'raxas Hold: Rescue Mission
(119388,48544,0), -- Chieftain Hatuun: Woah, Nelly!
(119388,48910,0), -- Chieftain Hatuun: Supplying Krokuun
(119539,45240,0), -- Minerva Ravensorrow: Making Preparations
(119543,46938,0), -- Prophet Velen: Alone in the Abyss
(119765,46320,0), -- Spirit of Brewmaster Blanche: Hope For a Cure
(119886,46499,0), -- Excavator Karla: Spiders, Huh?
(119886,46501,0), -- Excavator Karla: Grave Robbin'
(119886,46509,0), -- Excavator Karla: Tomb Raidering
(119886,46510,0), -- Excavator Karla: Ship Graveyard
(119886,46511,0), -- Excavator Karla: We're Treasure Hunters
(119886,46666,0), -- Excavator Karla: The Motherlode
(120070,46674,0), -- Thisalee Crow: The Preservation of Nature
(120118,46832,0), -- Heidirk the Scalekeeper: Aalgen Point
(120183,46245,0), -- Commander Chambers: Begin Construction
(120183,46286,0), -- Commander Chambers: Legionfall Supplies
(120183,46772,0), -- Commander Chambers: The Mage Tower
(120183,46773,0), -- Commander Chambers: The Command Center
(120183,46774,0), -- Commander Chambers: The Nether Disruptor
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
(120288,46282,0), -- Anduin Wrynn: The King's Path
(120372,46248,0), -- Prophet Velen: Self-Fulfilling Prophecy
(120372,46805,0), -- Prophet Velen: The Deceiver's Downfall
(120414,46802,0), -- Captain Ruysantos: Paragon of the Legionfall Armies
(120529,46816,0), -- High Exarch Turalyon: Rendezvous
(120533,46815,0), -- Prophet Velen: Mac'Aree, Jewel of Argus
(120533,46818,0), -- Prophet Velen: Defenseless and Afraid
(120533,46834,0), -- Prophet Velen: Khazaduum, First of His Name
(120533,46941,0), -- Prophet Velen: The Path Forward
(120533,47066,0), -- Prophet Velen: Consecrating Ground
(120533,47238,0), -- Prophet Velen: The Seat of the Triumvirate
(120533,47691,0), -- Prophet Velen: A Non-Prophet Organization
(120533,47853,0), -- Prophet Velen: Flanking Maneuvers
(120533,47855,0), -- Prophet Velen: What Might Have Been
(120533,47856,0), -- Prophet Velen: Across the Universe
(120533,48107,0), -- Prophet Velen: The Sigil of Awakening
(120533,48345,0), -- Prophet Velen: Talgath's Forces
(120738,46842,0), -- High Exarch Turalyon: A Strike at the Heart
(120758,46353,0), -- Master Bu: Master Who?
(120760,46839,0), -- High Exarch Turalyon: From Darkness
(120763,47892,0), -- High Exarch Turalyon: Storming the Citadel
(120844,46843,0), -- Alleria Windrunner: Return to the Vindicaar
(120898,46935,0), -- Warmage Kath'leen: The Shadow of the Sentinax
(120953,46840,0), -- High Exarch Turalyon: Prisoners No More
(120953,46841,0), -- High Exarch Turalyon: Threat Reduction
(120978,48513,0), -- Illidan Stormrage: Invasion Point Offensive
(120978,48605,0), -- Illidan Stormrage: Commander's Downfall
(120978,49293,0), -- Illidan Stormrage: Invasion Onslaught
(121226,47097,0), -- Anduin Wrynn: A Walk to Remember
(121230,40761,0), -- Alleria Windrunner: Whispers from Oronaar
(121230,47101,0), -- Alleria Windrunner: Arkhaan's Prayers
(121230,47180,0), -- Alleria Windrunner: The Pulsing Madness
(121230,47183,0), -- Alleria Windrunner: Arkhaan's Plan
(121230,47184,0), -- Alleria Windrunner: Arkhaan's Peril
(121230,47203,0), -- Alleria Windrunner: Throwing Shade
(121230,47217,0), -- Alleria Windrunner: Sources of Darkness
(121230,47219,0), -- Alleria Windrunner: A Vessel Made Ready
(121230,48445,0), -- Alleria Windrunner: The Ruins of Oronaar
(121230,48446,0), -- Alleria Windrunner: Relics of the Ancient Eredar
(121230,48447,0), -- Alleria Windrunner: Shadowguard Dispersion
(121237,47112,0), -- Anduin Wrynn: Lost Souls
(121263,47104,0), -- Grand Artificer Romuul: Imprisoned Inquisitor
(121263,47134,0), -- Grand Artificer Romuul: Foiling the Legion's Jailbreak
(121263,47182,0), -- Grand Artificer Romuul: Long Overdue
(121263,47287,0), -- Grand Artificer Romuul: The Vindicaar Matrix Core
(121263,47994,0), -- Grand Artificer Romuul: Forming a Bond
(121345,46732,0), -- Prophet Velen: The Prophet's Gambit
(121345,47641,0), -- Prophet Velen: Signs of Resistance
(121517,47771,0), -- Baraat the Longshot: Locating the Longshot
(121518,47100,0), -- Arkhaan: Arkhaan's Pain
(121519,47102,0), -- Captain Fareeya: The Mysterious Missive
(121519,47554,0), -- Captain Fareeya: Intercepting the Legion's Plans
(121578,40238,0), -- Archmage Y'mera: A Grim Equation
(121578,46213,0), -- Archmage Y'mera: Crystals Not Included
(121578,47508,0), -- Archmage Y'mera: Fire At Will
(121578,47541,0), -- Archmage Y'mera: The Best Prevention
(121597,47218,0), -- Locus-Walker: The Shadowguard Incursion
(122378,47653,0), -- High Exarch Turalyon: Light's Return
(122621,47431,0), -- High Exarch Turalyon: Gathering Light
(122621,47652,0), -- High Exarch Turalyon: The Light Mother
(122621,47754,0), -- High Exarch Turalyon: Lightly Roasted
(123148,46297,0), -- Illidan Stormrage: Overwhelming Power
(123148,47627,0), -- Illidan Stormrage: Vengeance
(123149,47589,0), -- Prophet Velen: Righteous Fury
(123149,48483,0), -- Prophet Velen: A Stranger's Plea
(123252,47523,0), -- Vormu: Disturbance Detected: Black Temple
(123413,47686,0), -- Archmage Y'mera: Not-So-Humble Beginnings
(123413,47688,0), -- Archmage Y'mera: Invasive Species
(123413,47690,0), -- Archmage Y'mera: The Defiler's Legacy
(123413,47882,0), -- Archmage Y'mera: Conservation of Magic
(123668,48230,0), -- Captain Fareeya: Fragment of the Past
(124070,47685,0), -- Vigilant Quoram: Gatekeeper's Challenge: Cunning
(124070,47687,0), -- Vigilant Quoram: Gatekeeper's Challenge: Mastery
(124070,47689,0), -- Vigilant Quoram: Gatekeeper's Challenge: Tenacity
(124070,47883,0), -- Vigilant Quoram: The Longest Vigil
(124312,47473,0), -- High Exarch Turalyon: Sizing Up The Opposition
(124312,47854,0), -- High Exarch Turalyon: Wrath of the High Exarch
(124312,47891,0), -- High Exarch Turalyon: Dire News
(124312,47993,0), -- High Exarch Turalyon: Lord of the Spire
(124312,47995,0), -- High Exarch Turalyon: Overt Ops
(124312,48344,0), -- High Exarch Turalyon: We Have a Problem
(124312,48448,0), -- High Exarch Turalyon: Hindering the Legion War Machine
(124312,48600,0), -- High Exarch Turalyon: Take the Edge Off
(124312,48601,0), -- High Exarch Turalyon: Felfire Shattering
(124312,48799,0), -- High Exarch Turalyon: Fuel of a Doomed World
(124312,48912,0), -- High Exarch Turalyon: Supplying the Antoran Campaign
(124312,48929,0), -- High Exarch Turalyon: Sizing Up The Opposition
(124595,47889,0), -- Magni Bronzebeard: The Speaker Calls
(124595,47890,0), -- Magni Bronzebeard: Visions of Torment
(124595,48272,0), -- Magni Bronzebeard: Visions of Fear
(124595,48273,0), -- Magni Bronzebeard: The Speaker Listens
(124595,48277,0), -- Magni Bronzebeard: The Speaker Seeks
(124595,48280,0), -- Magni Bronzebeard: Visions of Another
(124972,47988,0), -- Illidan Stormrage: Chaos Theory
(124972,47991,0), -- Illidan Stormrage: Dark Machinations
(124974,47987,0), -- Prophet Velen: Preventive Measures
(124975,47986,0), -- Image of Grand Artificer Romuul: Scars of the Past
(124975,47990,0), -- Image of Grand Artificer Romuul: A Touch of Fel
(124995,46842,0), -- High Exarch Turalyon: A Strike at the Heart
(125246,48261,0), -- Gaal: The Power to Reforge
(125246,48271,0), -- Gaal: Recovering the Pieces
(125246,48803,0), -- Gaal: Forging a Key to the Past
(125246,48864,0), -- Gaal: The Broken Blacksmith
(125247,48231,0), -- Archivist Ionaa: The Seat of the Triumvirate: Armor of the Triumvirate
(125341,48034,0), -- Khamir: Empyrium Deposit Chunk
(125341,48035,0), -- Khamir: Angling For a Better Strike
(125341,48036,0), -- Khamir: Precision Perfected
(125341,48037,0), -- Khamir: Empyrium Seam Chunk
(125341,48038,0), -- Khamir: Don't Just Pick At It
(125341,48039,0), -- Khamir: Balancing the Break
(125341,48055,0), -- Khamir: Empyrial Strength
(125343,48075,0), -- Vorel: A Colorful Key
(125343,48076,0), -- Vorel: A Crowning Achievement
(125346,48002,0), -- Alchemist Funen: Limited Supplies
(125346,48013,0), -- Alchemist Funen: Tracking the Trackers
(125346,48016,0), -- Alchemist Funen: Ascending Alchemy
(125346,48027,0), -- Alchemist Funen: The Glory of Argus
(125346,48028,0), -- Alchemist Funen: Youthful Resistance
(125346,48029,0), -- Alchemist Funen: The Heart of It
(125346,48318,0), -- Alchemist Funen: Work Order: Lightblood Elixirs
(125346,48323,0), -- Alchemist Funen: Work Order: Tears of the Naaru
(125346,48337,0), -- Alchemist Funen: Work Order: Astral Glory
(125346,48338,0), -- Alchemist Funen: Supplies Needed: Astral Glory
(125349,48040,0), -- Enstraa: Tainted Scraps
(125349,48041,0), -- Enstraa: A Larger Cut
(125349,48042,0), -- Enstraa: Order of Operations
(125349,48078,0), -- Enstraa: Counterbalancing
(125351,48074,0), -- Khaela: Looming Over Me
(125443,47989,0), -- Alleria Windrunner: Heralds of Apocalypse
(126160,47967,0), -- Lead Rider Jerek: An Argus Roper
(126160,48455,0), -- Lead Rider Jerek: Duskcloak Problem
(126160,48460,0), -- Lead Rider Jerek: The Wranglers
(126160,48542,0), -- Lead Rider Jerek: Strike Back
(126307,47743,0), -- Prophet Velen: The Child of Light and Shadow
(126307,48440,0), -- Prophet Velen: Into the Night
(126307,48500,0), -- Prophet Velen: A Moment of Respite
(126307,48559,0), -- Prophet Velen: An Offering of Light
(126307,49143,0), -- Prophet Velen: Essence of the Light Mother
(126389,48560,0), -- Artificer Shela'na: An Offering of Shadow
(126389,49224,0), -- Artificer Shela'na: The Netherlight Crucible
(126408,48461,0), -- Illidan Stormrage: Where They Least Expect It
(126408,48513,0), -- Illidan Stormrage: Invasion Point Offensive
(126408,48605,0), -- Illidan Stormrage: Commander's Downfall
(126408,49293,0), -- Illidan Stormrage: Invasion Onslaught
(126950,48199,0), -- Prophet Velen: The Burning Heart
(126954,47473,0), -- High Exarch Turalyon: Sizing Up The Opposition
(126954,47891,0), -- High Exarch Turalyon: Dire News
(126954,48200,0), -- High Exarch Turalyon: Securing a Foothold
(126954,48203,0), -- High Exarch Turalyon: The Burning Throne
(126954,48448,0), -- High Exarch Turalyon: Hindering the Legion War Machine
(126954,48600,0), -- High Exarch Turalyon: Take the Edge Off
(126954,48601,0), -- High Exarch Turalyon: Felfire Shattering
(126954,48799,0), -- High Exarch Turalyon: Fuel of a Doomed World
(126954,48912,0), -- High Exarch Turalyon: Supplying the Antoran Campaign
(126954,48929,0), -- High Exarch Turalyon: Sizing Up The Opposition
(126954,49014,0), -- High Exarch Turalyon: The Burning Throne
(127033,48201,0), -- Alleria Windrunner: Reinforce Light's Purchase
(127037,48654,0), -- Nabiru: Beneath Oronaar
(127037,48911,0), -- Nabiru: Void Inoculation
(127051,48202,0), -- Illidan Stormrage: Reinforce the Veiled Den
(127051,48461,0), -- Illidan Stormrage: Where They Least Expect It
(127051,48513,0), -- Illidan Stormrage: Invasion Point Offensive
(127051,48605,0), -- Illidan Stormrage: Commander's Downfall
(127051,49293,0), -- Illidan Stormrage: Invasion Onslaught
(127057,48461,0), -- Illidan Stormrage: Where They Least Expect It
(127057,48513,0), -- Illidan Stormrage: Invasion Point Offensive
(127057,48605,0), -- Illidan Stormrage: Commander's Downfall
(127057,49293,0), -- Illidan Stormrage: Invasion Onslaught
(127083,48668,0), -- Artificer Andaara: Lightforged Beacon: City Center
(127120,48639,0), -- Vindicator Jaelaana: Army of the Light
(127120,48974,0), -- Vindicator Jaelaana: Paragon of the Army of the Light
(127151,48642,0), -- Toraan the Revered: Argussian Reach
(128370,48349,0), -- Captain Fareeya: Work Order: Empyrium
(128370,48358,0), -- Captain Fareeya: Supplies Needed: Empyrium
(128370,48359,0), -- Captain Fareeya: Work Order: Fiendish Leather
(128370,48360,0), -- Captain Fareeya: Supplies Needed: Fiendish Leather
(128370,48363,0), -- Captain Fareeya: Work Order: Florid Malachite
(128370,48364,0), -- Captain Fareeya: Work Order: Hesselian
(128370,48373,0), -- Captain Fareeya: Work Order: Lightweave Cloth
(128370,48374,0), -- Captain Fareeya: Supplies Needed: Lightweave Cloth
(128722,47654,0), -- Prophet Velen: Seat of the Triumvirate: The Crest of Knowledge
(128725,48081,0), -- Prophet Velen: A Floating Ruin
(128735,47416,0), -- Prophet Velen: Shadow of the Triumvirate
(129674,49445,0), -- Maras: The Prime Exchange
(131328,50303,0), -- Melitier Vahlouran: Stranger in a Strange Land
(131345,49928,0), -- Alleria Windrunner: Heritage of the Void
(133407,49773,0), -- Ambassador Blackguard: For the Horde
(133407,49933,0); -- Ambassador Blackguard: For the Horde

