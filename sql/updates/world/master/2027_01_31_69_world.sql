-- creature_loot_template: quest-item drops of Legion creatures (entries 88000-133934) - 349 rows on 297 creatures.
--
-- REFERENCE ESTIMATES: loot tables are not client data. The drop chances below are player-collected estimates taken
-- from AshamaneCore; only the fact "this creature drops this quest item" is checked against independent sources.
--
-- What was wrong: 297 Legion creatures that have no loot here drop an item some quest asks for; without the row the quest
-- cannot be completed.
-- Source: AshamaneCore ADB_world_735.02 `creature_loot_template`, rows with QuestRequired = 1; a row is taken only if
-- DestinyCore DB_world_735.02 has the same (creature, item) quest row. Chance / counts / group are AshamaneCore's.
-- Column mapping: Entry -> Entry; Item -> Item with ItemType 0 (all rows are plain items, none is a reference);
-- Chance, QuestRequired, LootMode, GroupId, MinCount, MaxCount 1:1; Comment NULL.
-- Loot link: the references store creature_template.lootid = entry; here that is creature_template_difficulty.LootID,
-- set to the entry on the DifficultyID 0 row (the way the 7,768 existing links of the base dump are stored), only where
-- it is 0.
-- Evidence independent of the two cores, per row:
--   * the item is in ItemSparse 7.3.5.26972 and is an item objective (quest_objectives Type 1, sniffed) of a quest that
--     is in QuestV2 7.3.5: 349 of 349;
--   * the drop itself: 341 rows - the item's page on warcraft.wiki.gg names the creature; 8 rows - the page of
--     the quest that asks for the item names the creature.
-- Left out: 1603 reference quest rows (creature already has loot here: 48; no wiki page names the creature: 766;
--   item is not an objective of a 7.3.5 quest: 788; other: 1) and ALL non-quest loot of Legion creatures
--   (about 91,000 reference rows on 3,038 loot lists: no independent source for them, see the import report).
-- `creature_loot_template` has no primary key: the DELETE removes exactly the (Entry, ItemType 0, Item) rows re-inserted.
-- Validated by a rolled-back dry run on the test database.

UPDATE `creature_template_difficulty` SET `LootID`=`Entry` WHERE `DifficultyID`=0 AND `LootID`=0 AND `Entry` IN (88084,88086,88087,88089,88358,88363,88365,88859,89024,89025,89053,89286,89653,89801,89823,89827,89850,89865,90070,90134,90318,90379,90380,90389,90390);
UPDATE `creature_template_difficulty` SET `LootID`=`Entry` WHERE `DifficultyID`=0 AND `LootID`=0 AND `Entry` IN (90537,90541,90547,90616,90734,90747,90902,91003,91007,91074,91121,91122,91202,91331,91354,91459,91472,91474,91486,91517,91537,91571,91575,91598,91657);
UPDATE `creature_template_difficulty` SET `LootID`=`Entry` WHERE `DifficultyID`=0 AND `LootID`=0 AND `Entry` IN (91832,91860,92191,92383,92954,92963,92966,93021,93066,93070,93071,93095,93155,93377,93444,94207,94208,94282,94337,94338,94383,94507,94694,94856,95123);
UPDATE `creature_template_difficulty` SET `LootID`=`Entry` WHERE `DifficultyID`=0 AND `LootID`=0 AND `Entry` IN (95138,95152,95247,95290,95310,95748,95833,95866,95881,95887,95888,95916,95935,96015,96146,96423,96512,96615,96800,96853,97064,97103,97124,97337,97338);
UPDATE `creature_template_difficulty` SET `LootID`=`Entry` WHERE `DifficultyID`=0 AND `LootID`=0 AND `Entry` IN (97380,97381,97384,97387,97388,97390,97454,97516,97587,97661,97750,97755,97756,97812,97813,97828,98037,98038,98214,98306,98411,98412,98542,98808,99070);
UPDATE `creature_template_difficulty` SET `LootID`=`Entry` WHERE `DifficultyID`=0 AND `LootID`=0 AND `Entry` IN (99075,99192,99200,99223,99224,99402,99481,99571,99598,99611,99765,99868,100058,100100,100445,100556,100595,100671,100780,100838,100841,100846,100947,100949,100950);
UPDATE `creature_template_difficulty` SET `LootID`=`Entry` WHERE `DifficultyID`=0 AND `LootID`=0 AND `Entry` IN (101130,101434,101577,101580,101581,101624,101625,101868,101900,102231,102282,102292,102385,102387,102446,102495,102672,102777,102778,102796,102828,103089,103344,103681,103784);
UPDATE `creature_template_difficulty` SET `LootID`=`Entry` WHERE `DifficultyID`=0 AND `LootID`=0 AND `Entry` IN (103785,103786,103787,103807,103876,103886,104218,104243,104244,104248,104323,104328,104344,104585,104638,104640,104751,104815,104878,105014,105216,105232,105292,105480,105481);
UPDATE `creature_template_difficulty` SET `LootID`=`Entry` WHERE `DifficultyID`=0 AND `LootID`=0 AND `Entry` IN (105746,105748,105749,105750,105838,106042,106339,106348,106919,107105,107135,107258,107439,107440,107441,107469,107525,107683,107736,107738,107778,107803,107852,107914,107917);
UPDATE `creature_template_difficulty` SET `LootID`=`Entry` WHERE `DifficultyID`=0 AND `LootID`=0 AND `Entry` IN (108029,108030,108032,108185,108314,108578,108579,108580,108848,108939,108950,109045,109174,109349,109351,109427,109473,109639,109640,109670,109826,110039,110536,110949,110981);
UPDATE `creature_template_difficulty` SET `LootID`=`Entry` WHERE `DifficultyID`=0 AND `LootID`=0 AND `Entry` IN (111273,111284,111326,111619,112067,112140,112477,113124,113125,113189,113573,113850,113866,113987,114442,114468,114470,114926,115470,115607,119749,120764,121250,121251,121544);
UPDATE `creature_template_difficulty` SET `LootID`=`Entry` WHERE `DifficultyID`=0 AND `LootID`=0 AND `Entry` IN (121563,122010,122014,122353,122368,122815,122838,122950,123301,123302,123474,123504,123508,123514,123565,124452,124670,124677,124687,125109,127103,127109);

DELETE FROM `creature_loot_template` WHERE `ItemType`=0 AND (`Entry`,`Item`) IN (
(88084,127039),(88084,139385),(88086,129980),(88086,138296),(88086,139385),(88087,129980),(88087,138296),(88087,139385),(88089,127039),(88358,119184),(88363,119184),(88365,119184),
(88859,120169),(89024,127039),(89024,139185),(89025,127039),(89025,139185),(89025,139385),(89053,129060),(89286,129060),(89653,120940),(89801,127038),(89801,129153),(89823,122133),
(89827,122134),(89850,136833),(89865,136838),(90070,122132),(90134,127047),(90134,136859),(90318,127038),(90318,129153),(90379,127038),(90379,129153),(90380,127038),(90380,129153),
(90389,127038),(90389,129153),(90390,129153),(90537,122394),(90541,122393),(90547,122395),(90616,127038),(90616,129153),(90734,128509),(90747,128508),(90902,122295),(91003,140311),
(91007,128765),(91007,136615),(91007,138999),(91007,139537),(91074,136832),(91121,139384),(91122,139384),(91202,122609),(91331,133762),(91354,123980),(91354,127042),(91459,129980),
(91459,138296),(91459,139385),(91472,123980),(91472,127042),(91474,123980),(91474,127042),(91486,122609),(91517,124038),(91537,127046),(91571,122746),(91575,122619),(91598,139384),
(91657,128854),(91832,128429),(91860,128751),(92191,123867),(92383,128330),(92954,128751),(92963,128751),(92966,128751),(93021,124004),(93066,127044),(93070,127044),(93071,127044),
(93071,129169),(93095,124503),(93155,136391),(93377,122619),(93444,123980),(93444,127042),(94207,139384),(94208,139384),(94282,127281),(94337,127285),(94338,127285),(94383,127411),
(94507,137193),(94694,127767),(94856,126946),(95123,136785),(95138,136785),(95152,136785),(95247,128751),(95290,128343),(95310,128380),(95748,128345),(95833,139485),(95866,128393),
(95881,134094),(95887,141308),(95888,138397),(95888,138989),(95888,141309),(95916,128393),(95935,128397),(96015,141307),(96146,128286),(96146,134131),(96423,128343),(96512,137211),
(96615,128343),(96800,128753),(96853,128756),(97064,128752),(97103,128752),(97124,138022),(97337,136391),(97338,136391),(97380,128921),(97381,128921),(97384,128921),(97387,128921),
(97388,128921),(97390,128921),(97454,128933),(97516,137610),(97587,128921),(97661,128752),(97750,130255),(97755,137611),(97756,129292),(97812,128752),(97813,128752),(97828,138021),
(98037,129183),(98038,137569),(98214,129209),(98306,132881),(98411,127044),(98412,127044),(98542,138988),(98808,128864),(99070,132244),(99075,132244),(99192,126940),(99192,134090),
(99192,134091),(99192,139538),(99200,136578),(99223,136369),(99223,139349),(99224,129911),(99402,129974),(99481,130070),(99571,134131),(99598,130110),(99611,139319),(99765,132472),
(99868,139469),(100058,136271),(100100,133960),(100445,132246),(100556,132560),(100595,130210),(100671,132259),(100780,134120),(100838,132462),(100841,132463),(100846,132464),(100947,132244),
(100949,133961),(100950,133961),(101130,132751),(101434,132860),(101577,130212),(101580,130212),(101581,130212),(101624,132838),(101625,132840),(101868,133743),(101868,133793),(101900,133780),
(102231,139386),(102282,139445),(102292,134065),(102385,128286),(102387,135556),(102446,135556),(102495,136623),(102672,136820),(102672,140654),(102777,134114),(102777,134117),(102778,134082),
(102778,134085),(102796,133962),(102828,133961),(103089,134027),(103344,138270),(103344,139633),(103344,140313),(103681,135511),(103784,135511),(103785,135511),(103786,135511),(103787,135511),
(103807,134041),(103876,134837),(103886,134837),(104218,140757),(104243,134837),(104244,134837),(104248,134837),(104323,128343),(104328,128343),(104344,135502),(104585,135583),(104638,133926),
(104640,123976),(104751,135589),(104815,137628),(104878,127710),(105014,134549),(105216,129971),(105232,136622),(105232,142244),(105292,135508),(105480,136624),(105481,136625),(105746,139539),
(105748,139539),(105749,139539),(105750,139539),(105838,122445),(106042,136804),(106339,132472),(106348,132472),(106919,137601),(107105,137335),(107135,137330),(107258,136369),(107258,139349),
(107439,136838),(107440,137335),(107441,137572),(107469,136369),(107469,139349),(107525,137598),(107683,137676),(107736,137678),(107738,137659),(107778,128921),(107803,134812),(107852,138020),
(107914,138023),(107917,138024),(108029,140277),(108029,140730),(108030,140277),(108032,138150),(108032,140277),(108185,130100),(108314,130129),(108314,134819),(108578,130082),(108579,127284),
(108580,130083),(108848,138477),(108939,127044),(108950,132839),(109045,138788),(109174,136838),(109349,122446),(109351,122445),(109427,139388),(109473,132867),(109639,127285),(109640,127285),
(109670,139689),(109826,122153),(109826,127038),(109826,129153),(110039,139276),(110536,139374),(110949,134821),(110981,127046),(111273,130942),(111284,139772),(111326,139539),(111619,132867),
(112067,140318),(112140,140317),(112477,140574),(113124,134821),(113125,130942),(113189,130942),(113573,132881),(113850,132472),(113866,136838),(113987,137335),(114442,128751),(114468,132867),
(114470,132867),(114926,142244),(115470,134115),(115607,142281),(119749,152200),(120764,152407),(121250,147763),(121250,151555),(121250,152200),(121251,147763),(121251,151555),(121251,152200),
(121544,147906),(121563,152200),(121563,152415),(122010,152415),(122014,152415),(122353,152689),(122368,152689),(122815,151061),(122838,151555),(122950,150993),(123301,152200),(123302,152200),
(123474,152200),(123504,152200),(123508,151366),(123508,152411),(123514,151188),(123565,151188),(124452,151061),(124670,151188),(124677,151476),(124687,151188),(125109,151851),(127103,152465),
(127109,152465));
INSERT INTO `creature_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES
(88084,0,127039,1,1,1,0,1,1,NULL), -- Hatecoil Raider: Hatecoil Wristwraps
(88084,0,139385,0.442478,1,1,0,1,1,NULL), -- Hatecoil Raider: Reflective Scale
(88086,0,129980,12,1,1,0,1,1,NULL), -- Hatecoil Riptail: Naga Shoulderguard
(88086,0,138296,34,1,1,0,1,1,NULL), -- Hatecoil Riptail: Hatecoil Glyptic
(88086,0,139385,0.282353,1,1,0,1,1,NULL), -- Hatecoil Riptail: Reflective Scale
(88087,0,129980,14,1,1,0,1,1,NULL), -- Hatecoil Stormcaller: Naga Shoulderguard
(88087,0,138296,39,1,1,0,1,1,NULL), -- Hatecoil Stormcaller: Hatecoil Glyptic
(88087,0,139385,0.341191,1,1,0,1,1,NULL), -- Hatecoil Stormcaller: Reflective Scale
(88089,0,127039,0.484262,1,1,0,1,1,NULL), -- Hatecoil Enchantress: Hatecoil Wristwraps
(88358,0,119184,0.523029,1,1,0,1,1,NULL), -- Snarlpaw Razortooth: Ancient Snarlpaw Skull
(88363,0,119184,0.527328,1,1,0,1,1,NULL), -- Snarlpaw Shadowfang: Ancient Snarlpaw Skull
(88365,0,119184,0.65362,1,1,0,1,1,NULL), -- Snarlpaw Bloodtracker: Ancient Snarlpaw Skull
(88859,0,120169,100,1,1,0,1,1,NULL), -- Elya Azuremoon: Tidestone Vault Key
(89024,0,127039,6,1,1,0,1,1,NULL), -- Hatecoil Fathom-Stalker: Hatecoil Wristwraps
(89024,0,139185,16,1,1,0,1,1,NULL), -- Hatecoil Fathom-Stalker: Nar'thalas Scroll
(89025,0,127039,5,1,1,0,1,1,NULL), -- Hatecoil Spitespeaker: Hatecoil Wristwraps
(89025,0,139185,21,1,1,0,1,1,NULL), -- Hatecoil Spitespeaker: Nar'thalas Scroll
(89025,0,139385,2,1,1,0,1,1,NULL), -- Hatecoil Spitespeaker: Reflective Scale
(89053,0,129060,5,1,1,0,1,1,NULL), -- Mak'rana Warrior: Oily Mak'rana Chunk
(89286,0,129060,6,1,1,0,1,1,NULL), -- Mak'rana Elder: Oily Mak'rana Chunk
(89653,0,120940,59,1,1,0,1,1,NULL), -- Gangamesh: The Six Eyes of Gangamesh
(89801,0,127038,0.261677,1,1,0,1,1,NULL), -- Withered Scavenger: Stained Silken Robe
(89801,0,129153,2,1,1,0,1,1,NULL), -- Withered Scavenger: Chewed Aethril Stem
(89823,0,122133,100,1,1,0,1,1,NULL), -- Amethon: Humming Draenite Spike
(89827,0,122134,100,1,1,0,1,1,NULL), -- Hivelord Ik'rix: Iceshatter Carapace
(89850,0,136833,76,1,1,0,1,1,NULL), -- The Oracle: Oracle's Scrying Orb
(89865,0,136838,24,1,1,0,1,2,NULL), -- Mrrgrl the Tide Reaver: Intact Murloc Eye
(90070,0,122132,100,1,1,0,1,1,NULL), -- Tremor: Pile of Partially Digested Lobstrok Meat
(90134,0,127047,4,1,1,0,1,1,NULL), -- Llothien Grizzly: Bear Fur
(90134,0,136859,44,1,1,0,1,1,NULL), -- Llothien Grizzly: Fat Bear Liver
(90318,0,127038,0.364868,1,1,0,1,1,NULL), -- Withered Fanatic: Stained Silken Robe
(90318,0,129153,1,1,1,0,1,1,NULL), -- Withered Fanatic: Chewed Aethril Stem
(90379,0,127038,0.236392,1,1,0,1,1,NULL), -- Withered Exile: Stained Silken Robe
(90379,0,129153,1,1,1,0,1,1,NULL), -- Withered Exile: Chewed Aethril Stem
(90380,0,127038,0.0595948,1,1,0,1,1,NULL), -- Withered Mana-Rager: Stained Silken Robe
(90380,0,129153,2,1,1,0,1,1,NULL), -- Withered Mana-Rager: Chewed Aethril Stem
(90389,0,127038,0.392542,1,1,0,1,1,NULL), -- Ishkaneth: Stained Silken Robe
(90389,0,129153,0.392542,1,1,0,1,1,NULL), -- Ishkaneth: Chewed Aethril Stem
(90390,0,129153,0.366684,1,1,0,1,1,NULL), -- Tyndrissen: Chewed Aethril Stem
(90537,0,122394,51,1,1,0,1,1,NULL), -- Vintner Liastrin: Nightrose Recipe: Part 2, Preparation
(90541,0,122393,90,1,1,0,1,1,NULL), -- Vintner Shalrala: Nightrose Recipe: Part 1, Ingredients
(90547,0,122395,43,1,1,0,1,1,NULL), -- Grand Vintner Valiana: Nightrose Recipe: Part 3, Instructions
(90616,0,127038,1,1,1,0,1,1,NULL), -- Nightfallen Overseer: Stained Silken Robe
(90616,0,129153,3,1,1,0,1,1,NULL), -- Nightfallen Overseer: Chewed Aethril Stem
(90734,0,128509,100,1,1,0,1,1,NULL), -- Gro Rumblehoof: Rumblehoof's Head
(90747,0,128508,100,1,1,0,1,1,NULL), -- Slash Gutspill: Gutspill's Head
(90902,0,122295,99,1,1,0,1,1,NULL), -- Dread-Rider Malwick: Transponder Battery
(91003,0,140311,4,1,1,0,1,1,NULL), -- Rokmora: Essence of Tenacity
(91007,0,128765,7,1,1,0,1,1,NULL), -- Dargrul: Hammer of Khaz'goroth
(91007,0,136615,1,1,1,0,1,1,NULL), -- Dargrul: Skystone Rod
(91007,0,138999,0.332163,1,1,0,1,1,NULL), -- Dargrul: Earthen Amulet
(91007,0,139537,1,1,1,0,1,1,NULL), -- Dargrul: Braid of the Underking
(91074,0,136832,24,1,1,0,1,1,NULL), -- Fallen Priestess: Illegible Writings
(91121,0,139384,2,1,1,0,1,1,NULL), -- Stoneblood Ravager: Pristine Harpy Feather
(91122,0,139384,1,1,1,0,1,1,NULL), -- Stoneblood Elderwitch: Pristine Harpy Feather
(91202,0,122609,52,1,1,0,5,15,NULL), -- Stormwing Drake: Storm Drake Scale
(91331,0,133762,7,1,1,0,1,1,NULL), -- Archimonde: Remnant of Chaos
(91354,0,123980,13,1,1,0,1,1,NULL), -- Thistleleaf Ruffian: Lunarwing Egg
(91354,0,127042,8,1,1,0,4,15,NULL), -- Thistleleaf Ruffian: Spritethorn
(91459,0,129980,15,1,1,0,1,1,NULL), -- Naga Brute: Naga Shoulderguard
(91459,0,138296,100,1,1,0,1,1,NULL), -- Naga Brute: Hatecoil Glyptic
(91459,0,139385,1,1,1,0,1,1,NULL), -- Naga Brute: Reflective Scale
(91472,0,123980,17,1,1,0,1,1,NULL), -- Thistleleaf Menace: Lunarwing Egg
(91472,0,127042,11,1,1,0,4,15,NULL), -- Thistleleaf Menace: Spritethorn
(91474,0,123980,13,1,1,0,1,1,NULL), -- Thistleleaf Ruffian: Lunarwing Egg
(91474,0,127042,8,1,1,0,4,15,NULL), -- Thistleleaf Ruffian: Spritethorn
(91486,0,122609,48,1,1,0,5,15,NULL), -- Stormwing Drake: Storm Drake Scale
(91517,0,124038,97,1,1,0,1,1,NULL), -- Stormbreaker Reykir: Enchanted Lodestone
(91537,0,127046,3,1,1,0,1,1,NULL), -- Bleakwater Helsquid: Helsquid Ink
(91571,0,122746,100,1,1,0,1,1,NULL), -- Thane Wildsky: Head of Thane Wildsky
(91575,0,122619,73,1,1,0,1,5,NULL), -- Kvaldir Soulflayer: Kvaldir Seaweed
(91598,0,139384,2,1,1,0,1,1,NULL), -- Stoneblood Temptress: Pristine Harpy Feather
(91657,0,128854,100,1,1,0,1,1,NULL), -- Bloodbeard: Helheim Waylight
(91832,0,128429,4,1,1,0,1,1,NULL), -- Grom'kar Warrior: Iron Horde Naval Manifest
(91860,0,128751,4,1,1,0,1,1,NULL), -- Reanimated Archer: Black Rook Breastplate
(92191,0,123867,95,1,1,0,1,1,NULL), -- Admiral Knar: Roark's Shipyard Blueprints
(92383,0,128330,2,1,1,0,1,1,NULL), -- Rotwood Creeper: Rotwood Root
(92954,0,128751,7,1,1,0,1,1,NULL), -- Risen Soldier: Black Rook Breastplate
(92963,0,128751,1,1,1,0,1,1,NULL), -- Starlys Strongbow: Black Rook Breastplate
(92966,0,128751,1,1,1,0,1,1,NULL), -- Trelan Shieldbreaker: Black Rook Breastplate
(93021,0,124004,95,1,1,0,1,1,NULL), -- Kubrul: Grayheft, Ancient Hammer of the Highmountain Tauren
(93066,0,127044,17,1,1,0,1,1,NULL), -- Bonespeaker Runeaxe: Runed Breeches
(93070,0,127044,8,1,1,0,1,1,NULL), -- Bonespeaker Carver: Runed Breeches
(93071,0,127044,0.287908,1,1,0,1,1,NULL), -- Bonespeaker Mystic: Runed Breeches
(93071,0,129169,6,1,1,0,1,1,NULL), -- Bonespeaker Mystic: Runic Bone Knife
(93095,0,124503,44,1,1,0,1,1,NULL), -- Voracious Bear: Engorged Bear Heart
(93155,0,136391,39,1,1,0,1,2,NULL), -- Tormented Dryad: Corrupted Petals
(93377,0,122619,69,1,1,0,1,5,NULL), -- Kvaldir Mistcaller: Kvaldir Seaweed
(93444,0,123980,11,1,1,0,1,1,NULL), -- Thistleleaf Thorndancer: Lunarwing Egg
(93444,0,127042,6,1,1,0,4,15,NULL), -- Thistleleaf Thorndancer: Spritethorn
(94207,0,139384,4,1,1,0,1,1,NULL), -- Stoneblood Ravager: Pristine Harpy Feather
(94208,0,139384,1,1,1,0,1,1,NULL), -- Stoneblood Elderwitch: Pristine Harpy Feather
(94282,0,127281,14,1,1,0,1,1,NULL), -- Djin'zal: Fel Inscribed Shroud
(94337,0,127285,17,1,1,0,1,1,NULL), -- Dread-Rider Plaguebringer: Forsaken Scouting Orders
(94338,0,127285,12,1,1,0,1,1,NULL), -- Dread-Rider Stalker: Forsaken Scouting Orders
(94383,0,127411,89,1,1,0,1,1,NULL), -- Rotbeak: Rotbeak's Head
(94507,0,137193,11,1,1,0,1,1,NULL), -- Enraged Ambershard: Empowered Ambershard Crystal
(94694,0,127767,91,1,1,0,1,1,NULL), -- Morashu: Morashu's Antlers
(94856,0,126946,92,1,1,0,1,1,NULL), -- Priestess of Eyir: Verse of Ashilvara
(95123,0,136785,43,1,1,0,1,1,NULL), -- Grelda the Hag: Shadowfen Valuables
(95138,0,136785,74,1,1,0,1,1,NULL), -- Wormtalon Witch: Shadowfen Valuables
(95152,0,136785,72,1,1,0,1,1,NULL), -- Wormtalon Huntress: Shadowfen Valuables
(95247,0,128751,0.0504605,1,1,0,1,1,NULL), -- Black Rook Spectral Officer: Black Rook Breastplate
(95290,0,128343,15,1,1,0,1,1,NULL), -- Feltotem Warmonger: Stonedark Focus
(95310,0,128380,71,1,1,0,3,7,NULL), -- Witchwood Hag: Hag Feather
(95748,0,128345,98,1,1,0,1,1,NULL), -- Katterin the Blistered: Katterin's Alchemy Kit
(95833,0,139485,2,1,1,0,1,1,NULL), -- Hyrja: Spark of Light
(95866,0,128393,29,1,1,0,1,1,NULL), -- Drogbar Manathirster: Empowered Crystal
(95881,0,134094,2,1,1,0,1,1,NULL), -- Gelmogg: Ancient Highmountain Necklace
(95887,0,141308,0.480307,1,1,0,1,1,NULL), -- Glazer: Demonic Entrails
(95888,0,138397,0.412234,1,1,0,1,1,NULL), -- Cordana Felsong: Sargerite Keystone
(95888,0,138989,2,1,1,0,1,1,NULL), -- Cordana Felsong: Felsworn Heart
(95888,0,141309,0.325238,1,1,0,1,1,NULL), -- Cordana Felsong: Eye of the Warden
(95916,0,128393,15,1,1,0,1,1,NULL), -- Violent Crageater: Empowered Crystal
(95935,0,128397,96,1,1,0,1,1,NULL), -- Ormgul the Pestilent: Bug Sprayer
(96015,0,141307,0.412201,1,1,0,1,1,NULL), -- Inquisitor Tormentorum: Beating Fel-Heart
(96146,0,128286,25,1,1,0,1,1,NULL), -- Bristlefur Bear: Bristlefur Pelt
(96146,0,134131,0.105374,1,1,0,1,1,NULL), -- Bristlefur Bear: Bristled Bear Skin
(96423,0,128343,30,1,1,0,1,1,NULL), -- Feltotem Bloodsinger: Stonedark Focus
(96512,0,137211,4,1,1,0,1,1,NULL), -- Archdruid Glaidalis: Nalamya's Book of Enchantments
(96615,0,128343,8,1,1,0,1,1,NULL), -- Feltotem Demonkindre: Stonedark Focus
(96800,0,128753,100,1,1,0,1,1,NULL), -- Bluewax Skullcaptain: Skull of Bossing Around
(96853,0,128756,99,1,1,0,1,1,NULL), -- The Candleking: Oenia's Skull
(97064,0,128752,65,1,1,0,1,1,NULL), -- Mucksnout Scavenger: Soul Chamber
(97103,0,128752,68,1,1,0,1,1,NULL), -- Mucksnout Collector: Soul Chamber
(97124,0,138022,100,1,1,0,1,1,NULL), -- Spitefeather: Spitefeather's Beak
(97337,0,136391,28,1,1,0,1,2,NULL), -- Twisted Keeper: Corrupted Petals
(97338,0,136391,24,1,1,0,1,1,NULL), -- Terrorvine Lasher: Corrupted Petals
(97380,0,128921,2,1,1,0,4,6,NULL), -- Splint: Spellsludge
(97381,0,128921,1,1,1,0,5,5,NULL), -- Screek: Spellsludge
(97384,0,128921,2,1,1,0,4,6,NULL), -- Segacedi: Spellsludge
(97387,0,128921,3,1,1,0,4,5,NULL), -- Mana Seeper: Spellsludge
(97388,0,128921,1,1,1,0,6,6,NULL), -- Xullorax: Spellsludge
(97390,0,128921,2,1,1,0,4,6,NULL), -- Thieving Scoundrel: Spellsludge
(97454,0,128933,83,1,1,0,1,1,NULL), -- Rashar: Rashar's Right Eye
(97516,0,137610,100,1,1,0,1,2,NULL), -- Foothills Greatstag: Intact Greatstag Antler
(97587,0,128921,2,1,1,0,4,6,NULL), -- Crazed Mage: Spellsludge
(97661,0,128752,72,1,1,0,1,1,NULL), -- Mucksnout Aggressor: Soul Chamber
(97750,0,130255,100,1,1,0,1,1,NULL), -- Latara: Latara's Bow
(97755,0,137611,100,1,1,0,1,4,NULL), -- Galecrested Eagle: Pristine Eagle Tailfeather
(97756,0,129292,12,1,1,0,1,1,NULL), -- Inkrot: Stolen Shadowruby
(97812,0,128752,95,1,1,0,1,1,NULL), -- Mucksnout Hoarder: Soul Chamber
(97813,0,128752,98,1,1,0,1,1,NULL), -- Mucksnout Hoarder: Soul Chamber
(97828,0,138021,86,1,1,0,1,3,NULL), -- Silvertail Mountain Goat: Patch of Fine Goat Hair
(98037,0,129183,78,1,1,0,1,1,NULL), -- Pufferfish: Pufferfish Egg
(98038,0,137569,88,1,1,0,1,1,NULL), -- Fledgling Rockcrawler: Worm Guts
(98214,0,129209,100,1,1,0,1,1,NULL), -- Herbalist Tharillon: Tharillon's Notebook
(98306,0,132881,50,1,1,0,1,1,NULL), -- Cliffclutch Screecher: Harpy Talon
(98411,0,127044,3,1,1,0,1,1,NULL), -- Bonespeaker Inkbinder: Runed Breeches
(98412,0,127044,2,1,1,0,1,1,NULL), -- Runeaxe Initiate: Runed Breeches
(98542,0,138988,3,1,1,0,1,1,NULL), -- Amalgam of Souls: Unclaimed Soul
(98808,0,128864,26,1,1,0,1,1,NULL), -- Sated Hillstrider: The Rocky Hills of Highmountain
(99070,0,132244,39,1,1,0,1,1,NULL), -- Sashj'tar Reef Runner: Sashj'tar Fang
(99075,0,132244,44,1,1,0,1,1,NULL), -- Sashj'tar Stormcaller: Sashj'tar Fang
(99192,0,126940,8,1,1,0,1,1,NULL), -- Shade of Xavius: Lyrelle's Signet Ring
(99192,0,134090,0.220113,1,1,0,1,1,NULL), -- Shade of Xavius: Final Chapter of The Purple Hills of Mac'Aree
(99192,0,134091,0.205546,1,1,0,1,1,NULL), -- Shade of Xavius: Crumbling Titan Disc Piece
(99192,0,139538,4,1,1,0,1,1,NULL), -- Shade of Xavius: Nightmare Lash
(99200,0,136578,5,1,1,0,1,1,NULL), -- Dresaron: Hide of Dresaron
(99223,0,136369,29,1,1,0,3,6,NULL), -- Adult Squallhunter: Stormwing Scale
(99223,0,139349,0.178356,1,1,0,1,1,NULL), -- Adult Squallhunter: Stormy Gland
(99224,0,129911,100,1,1,0,1,1,NULL), -- Drakol'nir: Scale of Drakol'nir
(99402,0,129974,57,1,1,0,1,1,NULL), -- Quartermaster Talastis: Black Rook Hauberk
(99481,0,130070,12,1,1,0,6,10,NULL), -- Pinerock Stalker: Stalker Claw
(99571,0,134131,0.290065,1,1,0,1,1,NULL), -- Insatiable Bristlefur: Bristled Bear Skin
(99598,0,130110,100,1,1,0,1,1,NULL), -- Axetail Basilisk Matriarch: Axetail Basilisk Matriarch Scales
(99611,0,139319,3.32188,1,1,0,1,1,NULL), -- Dantalionax: The Raven's Eye
(99765,0,132472,2,1,1,0,1,1,NULL), -- Wyrmtongue Toady: Fel Deconstructor
(99868,0,139469,3,1,1,0,1,1,NULL), -- Fenryr: Essence of Ferocity
(100058,0,136271,88,1,1,0,1,1,NULL), -- Arcanist Kel'danath: Spellstone of Kel'danath
(100100,0,133960,47,1,1,0,1,1,NULL), -- Axetail Basilisk: Axetail Eyeball
(100445,0,132246,100,1,1,0,1,1,NULL), -- Darkshard Crystal: Darkshard Crystal
(100556,0,132560,26,1,1,0,1,1,NULL), -- Nader: Essence of the Whirlwind
(100595,0,130210,86,1,1,0,1,1,NULL), -- Baelbug: Lyana's Wrathful Warglaive
(100671,0,132259,19,1,1,0,1,1,NULL), -- Harold Winston: Bag of Real Jewels
(100780,0,134120,85,1,1,0,1,1,NULL), -- Trapper Rodoon: Collar of Domination
(100838,0,132462,80,1,1,0,1,1,NULL), -- Thunderhorn: Thunderhorn Flank
(100841,0,132463,33,1,1,0,1,1,NULL), -- Spinesever: Spinesever's Spine
(100846,0,132464,36,1,1,0,1,1,NULL), -- Leytusk: Leytusk Steak
(100947,0,132244,62,1,1,0,1,1,NULL), -- Sashj'tar Reef Runner: Sashj'tar Fang
(100949,0,133961,14,1,1,0,1,1,NULL), -- Sashj'tar Lancer: Sashj'tar Air Bladder
(100950,0,133961,9,1,1,0,1,1,NULL), -- Sashj'tar Enchantress: Sashj'tar Air Bladder
(101130,0,132751,71,1,1,0,1,1,NULL), -- Vizuul the Twisted: Twisted Runebindings
(101434,0,132860,100,1,1,0,1,1,NULL), -- Grand Summoner Abraxeton: The Black Tome
(101577,0,130212,75,1,1,0,1,1,NULL), -- Tanzanite Shatterer: Tel'anor Memento
(101580,0,130212,55,1,1,0,1,1,NULL), -- Tanzanite Skitterer: Tel'anor Memento
(101581,0,130212,80,1,1,0,1,1,NULL), -- Tanzanite Borer: Tel'anor Memento
(101624,0,132838,9,1,1,0,1,1,NULL), -- Adult Truesilver Crab: Crystal Shell
(101625,0,132840,10,1,1,0,1,1,NULL), -- Lost Netherwhelp: Crystal Scale
(101868,0,133743,16,1,1,0,1,1,NULL), -- Felfire Basilisk: Fresh Fel-Flesh
(101868,0,133793,18,1,1,0,1,1,NULL), -- Felfire Basilisk: Felfire Spine
(101900,0,133780,29,1,1,0,8,12,NULL), -- Sinister Shrieker: Felbat Hide Scraps
(102231,0,139386,12,1,1,0,1,1,NULL), -- Seabound Mystic: Essence of Pure Spirit
(102282,0,139445,7,1,1,0,1,1,NULL), -- Lord Malgath: Fel Lexicon
(102292,0,134065,92,1,1,0,1,1,NULL), -- Grimwing the Devourer: Grimwing's Head
(102385,0,128286,10,1,1,0,1,1,NULL), -- Bristlefur Bear: Bristlefur Pelt
(102387,0,135556,3,1,1,0,1,1,NULL), -- Sael'orn: Violet Hold Prison Key
(102446,0,135556,3,1,1,0,1,1,NULL), -- Fel Lord Betrug: Violet Hold Prison Key
(102495,0,136623,98,1,1,0,1,1,NULL), -- Or'ell: Or'ell's Power Core
(102672,0,136820,4.32169,1,1,0,1,1,NULL), -- Nythendra: Nythendra's Heart
(102672,0,140654,2.14035,1,1,0,1,1,NULL), -- Nythendra: Pestilential Hide of Nythendra
(102777,0,134114,11,1,1,0,1,1,NULL), -- Angry Highborne Spirit: Jewel of Aellis
(102777,0,134117,1,1,1,0,1,1,NULL), -- Angry Highborne Spirit: Azsunian Key Mold Piece
(102778,0,134082,42,1,1,0,4,10,NULL), -- Wyrmtongue Collector: War of the Ancients Fragment
(102778,0,134085,0.436872,1,1,0,2,2,NULL), -- Wyrmtongue Collector: Chamber Key Fragment
(102796,0,133962,100,1,1,0,1,1,NULL), -- Siren Naz'jul: Siren Blood
(102828,0,133961,12,1,1,0,1,1,NULL), -- Sashj'tar Sandcrusher: Sashj'tar Air Bladder
(103089,0,134027,81,1,1,0,1,1,NULL), -- Vorgos: Shard of Vorgos
(103344,0,138270,2,1,1,0,1,1,NULL), -- Oakheart: Nightmare Oak
(103344,0,139633,27,1,1,0,1,1,NULL), -- Oakheart: Corrupted Essence
(103344,0,140313,5,1,1,0,1,1,NULL), -- Oakheart: Essence of Regrowth
(103681,0,135511,96,1,1,0,1,1,NULL), -- Well-Fed Ironhorn Bull: Thick Slab of Bacon
(103784,0,135511,97,1,1,0,1,1,NULL), -- Well-Fed Lion Seal: Thick Slab of Bacon
(103785,0,135511,98,1,1,0,1,1,NULL), -- Well-Fed Bear: Thick Slab of Bacon
(103786,0,135511,98,1,1,0,1,1,NULL), -- Well-Fed Musken: Thick Slab of Bacon
(103787,0,135511,98,1,1,0,1,1,NULL), -- Baconlisk: Thick Slab of Bacon
(103807,0,134041,16,1,1,0,1,1,NULL), -- Daelar Swiftmeadow: Bloodspattered Signet Ring
(103876,0,134837,58,1,1,0,3,5,NULL), -- Twilight Shardkeeper: Impure Elementium Ore
(103886,0,134837,45,1,1,0,8,10,NULL), -- Twilight Orelifter: Impure Elementium Ore
(104218,0,140757,2,1,1,0,1,1,NULL), -- Advisor Melandrus: Melandrus' Spellstone
(104243,0,134837,67,1,1,0,3,5,NULL), -- Bound Elemental: Impure Elementium Ore
(104244,0,134837,100,1,1,0,3,5,NULL), -- Uzgarogg the Seer: Impure Elementium Ore
(104248,0,134837,66,1,1,0,3,5,NULL), -- Gazarogg the Stonespeaker: Impure Elementium Ore
(104323,0,128343,11,1,1,0,1,1,NULL), -- Feltotem Bonehound: Stonedark Focus
(104328,0,128343,24,1,1,0,1,1,NULL), -- Feltotem Bloodbinder: Stonedark Focus
(104344,0,135502,100,1,1,0,1,1,NULL), -- Gloryndel: Gloryndel's Satchel
(104585,0,135583,100,1,1,0,4,8,NULL), -- Brinescuttle Crab: Brinescuttle Crab Meat
(104638,0,133926,86,1,1,0,10,15,NULL), -- Sashj'tar Harpooner: Harpoon Parts
(104640,0,123976,24,1,1,0,1,1,NULL), -- Ancient Sentry Construct: Ancient Sentry Construct Memory Core
(104751,0,135589,9,1,1,0,1,1,NULL), -- Vortos: Heart of Skywall
(104815,0,137628,3,1,1,0,1,1,NULL), -- Jojo the Palestrider: Smooth Sunrunner Hide
(104878,0,127710,100,1,1,0,1,1,NULL), -- Narashi Spitescale: Bloodstone
(105014,0,134549,49,1,1,0,1,1,NULL), -- Territorial Croaker: Toad Gizzard
(105216,0,129971,79,1,1,0,1,1,NULL), -- Jann Harnelor: Hideshaper's Vestment
(105232,0,136622,97,1,1,0,1,1,NULL), -- Oldus: Oldus' Power Core
(105232,0,142244,3,1,1,0,1,1,NULL), -- Oldus: Volatile Construct Core
(105292,0,135508,69,1,1,0,1,1,NULL), -- Venlis Swiftsea: Lespin's Brooch
(105480,0,136624,100,1,1,0,1,1,NULL), -- Olmoore: Olmoore's Power Core
(105481,0,136625,100,1,1,0,1,1,NULL), -- Oll'ison: Oll'ison's Power Core
(105746,0,139539,73,1,1,0,1,1,NULL), -- Helarjar Berserker: Ancient Tideskorn Blade
(105748,0,139539,79,1,1,0,1,1,NULL), -- Helarjar Mistcaller: Ancient Tideskorn Blade
(105749,0,139539,75,1,1,0,1,1,NULL), -- Helmouth Soulhunter: Ancient Tideskorn Blade
(105750,0,139539,81,1,1,0,1,1,NULL), -- Drowned Priest: Ancient Tideskorn Blade
(105838,0,122445,92,1,1,0,2,5,NULL), -- Redcrested Heron: Fistful of Feathers
(106042,0,136804,100,1,1,0,1,1,NULL), -- Kalazzius the Guileful: Idol of the Wild
(106339,0,132472,2,1,1,0,1,1,NULL), -- Abhorrent Artificer: Fel Deconstructor
(106348,0,132472,2,1,1,0,1,1,NULL), -- Overburdened Taskmaster: Fel Deconstructor
(106919,0,137601,90,1,1,0,1,1,NULL), -- Nightborne Courier: Stack of Letters
(107105,0,137335,24,1,1,0,2,3,NULL), -- Broodmother Lizax: Felsurge Spider Egg
(107135,0,137330,22,1,1,0,6,12,NULL), -- Manastalker: Manastalker Tendril
(107258,0,136369,35,1,1,0,3,6,NULL), -- Juvenile Squallhunter: Stormwing Scale
(107258,0,139349,0.31386,1,1,0,1,1,NULL), -- Juvenile Squallhunter: Stormy Gland
(107439,0,136838,51,1,1,0,1,2,NULL), -- Salteye Beastfeeder: Intact Murloc Eye
(107440,0,137335,4,1,1,0,1,1,NULL), -- Felsurge Hunter: Felsurge Spider Egg
(107441,0,137572,100,1,1,0,1,1,NULL), -- Zoarg: Zoarg's Head
(107469,0,136369,19,1,1,0,3,6,NULL), -- Rampaging Squallhunter: Stormwing Scale
(107469,0,139349,1,1,1,0,1,1,NULL), -- Rampaging Squallhunter: Stormy Gland
(107525,0,137598,64,1,1,0,1,1,NULL), -- Spitespeaker Lir'kess: Pearl of Arcane Wisdom
(107683,0,137676,37,1,1,0,1,1,NULL), -- Caden Shadowgaze: Coded Message
(107736,0,137678,35,1,1,0,1,1,NULL), -- Felcaller Whitley: Fel Cipher
(107738,0,137659,43,1,1,0,1,1,NULL), -- Inquisitor Norvir: Rusty Key
(107778,0,128921,0.407498,1,1,0,1,1,NULL), -- Mana-Engorged Spiderling: Spellsludge
(107803,0,134812,7,1,1,0,1,1,NULL), -- Wild Plains Runehorn: Bristly Musken Hide
(107852,0,138020,47,1,1,0,1,1,NULL), -- Stout Highlands Runehorn: Meaty Rack of Musken Ribs
(107914,0,138023,100,1,1,0,1,1,NULL), -- Stonefang: Stonefang's Jaw
(107917,0,138024,100,1,1,0,1,1,NULL), -- Steelscale: Steelscale's Fin
(108029,0,140277,32,1,1,0,1,1,NULL), -- Plundering Corsair: Empowered Runestone
(108029,0,140730,2,1,1,0,1,1,NULL), -- Plundering Corsair: SI:7 Orders
(108030,0,140277,43,1,1,0,1,1,NULL), -- Blood-Crazed Swashbuckler: Empowered Runestone
(108032,0,138150,81,1,1,0,1,1,NULL), -- Captain Broketooth: Broketooth's Ruby Amulet
(108032,0,140277,12,1,1,0,1,1,NULL), -- Captain Broketooth: Empowered Runestone
(108185,0,130100,4,1,1,0,1,1,NULL), -- Coldscale Gazecrawler: Basilisk Hide
(108314,0,130129,11,1,1,0,1,1,NULL), -- Felsoul Ravener: Fel Hound Corpse
(108314,0,134819,0.0957549,1,1,0,1,1,NULL), -- Felsoul Ravener: Extra-Rancid Felhound Hide
(108578,0,130082,82,1,1,0,1,1,NULL), -- Runeskeld Rollo: Rollo's Rune
(108579,0,127284,79,1,1,0,1,1,NULL), -- Runelord Ragnar: Ragnar's Rune
(108580,0,130083,97,1,1,0,1,1,NULL), -- Runesage Floki: Floki's Rune
(108848,0,138477,21,1,1,0,1,1,NULL), -- Water Spirit: Pure Water Core
(108939,0,127044,0.178492,1,1,0,1,1,NULL), -- Bonespeaker Cleaver: Runed Breeches
(108950,0,132839,10,1,1,0,1,1,NULL), -- Crimson Geode: Crystal Core
(109045,0,138788,5,1,1,0,1,1,NULL), -- Wildeyed Undergrell: Moist Grizzlecomb
(109174,0,136838,42,1,1,0,1,2,NULL), -- Salteye Spearguard: Intact Murloc Eye
(109349,0,122446,44,1,1,0,1,1,NULL), -- Veil Shadowrunner: Shadowhorn
(109351,0,122445,78,1,1,0,2,5,NULL), -- Veil Prowler: Fistful of Feathers
(109427,0,139388,79,1,1,0,1,1,NULL), -- Jarvox: Codex of Command
(109473,0,132867,2,1,1,0,1,1,NULL), -- Duskwatch Shroud: Nightborne Loupe
(109639,0,127285,14,1,1,0,1,1,NULL), -- Dread-Rider Stalker: Forsaken Scouting Orders
(109640,0,127285,18,1,1,0,1,1,NULL), -- Dread-Rider Plaguebringer: Forsaken Scouting Orders
(109670,0,139689,48,1,1,0,1,1,NULL), -- Chronarch Defender: Warp-Resistant Plating
(109826,0,122153,80,1,1,0,1,1,NULL), -- Nightfallen Hungerer: Charged Mana Jewel
(109826,0,127038,1,1,1,0,1,1,NULL), -- Nightfallen Hungerer: Stained Silken Robe
(109826,0,129153,6,1,1,0,1,1,NULL), -- Nightfallen Hungerer: Chewed Aethril Stem
(110039,0,139276,100,1,1,0,1,1,NULL), -- Rax Sixtrigger: Sixtriggers' Key
(110536,0,139374,100,1,1,0,1,1,NULL), -- Abyssal Queen Sha'rathra: Pendant of Starlight
(110949,0,134821,49,1,1,0,1,1,NULL), -- Screeching Harridan: Harpy Necklace
(110981,0,127046,44,1,1,0,1,1,NULL), -- Fleshripper Helsquid: Helsquid Ink
(111273,0,130942,37,1,1,0,1,1,NULL), -- Lowland Manashell: Shimmering Snapper Scale
(111284,0,139772,15,1,1,0,1,1,NULL), -- Twilight Lord Urgrok: Natalie's Journal
(111326,0,139539,11,1,1,0,1,1,NULL), -- Helarjar Priest: Ancient Tideskorn Blade
(111619,0,132867,5,1,1,0,1,1,NULL), -- Duskwatch Shroud: Nightborne Loupe
(112067,0,140318,36,1,1,0,1,1,NULL), -- Volatile Leywraith: Leyline Feed Fragment
(112140,0,140317,76,1,1,0,1,1,NULL), -- Thudchop Trunksmasher: Broken Leydar Dish
(112477,0,140574,100,1,1,0,1,1,NULL), -- Yorg Murkmouth: Mysterious Lightbound Object
(113124,0,134821,44,1,1,0,1,1,NULL), -- Screeching Hag-Sister: Harpy Necklace
(113125,0,130942,38,1,1,0,1,1,NULL), -- Lowland Hardshell: Shimmering Snapper Scale
(113189,0,130942,2,1,1,0,1,1,NULL), -- Coastal Snapper: Shimmering Snapper Scale
(113573,0,132881,45,1,1,0,1,1,NULL), -- Cliffclutch Thornwitch: Harpy Talon
(113850,0,132472,2,1,1,0,1,1,NULL), -- Wyrmtongue Gorger: Fel Deconstructor
(113866,0,136838,50,1,1,0,1,2,NULL), -- Salteye Clam Vanquisher: Intact Murloc Eye
(113987,0,137335,100,1,1,0,1,4,NULL), -- Felsurge Broodmother: Felsurge Spider Egg
(114442,0,128751,9,1,1,0,1,1,NULL), -- Risen Soldier: Black Rook Breastplate
(114468,0,132867,1,1,1,0,1,1,NULL), -- Duskwatch Orbitist: Nightborne Loupe
(114470,0,132867,2,1,1,0,1,1,NULL), -- Duskwatch Orbitist: Nightborne Loupe
(114926,0,142244,18,1,1,0,1,1,NULL), -- Arcane Sentinel: Volatile Construct Core
(115470,0,134115,100,1,1,0,3,5,NULL), -- Disturbed Fragment Eater: Freed Artifact Fragment
(115607,0,142281,100,1,1,0,1,1,NULL), -- Thoramir: Thoramir's Control Orb
(119749,0,152200,8,1,1,0,1,1,NULL), -- Voidscarred Krokul: Dendrite Cluster
(120764,0,152407,99,1,1,0,1,1,NULL), -- Echo of Khazaduum: Argunite Keystone
(121250,0,147763,11,1,1,0,1,1,NULL), -- Shadow-Touched Krokul: Fragmented Prayers
(121250,0,151555,81,1,1,0,1,1,NULL), -- Shadow-Touched Krokul: Crystallized Memory
(121250,0,152200,2,1,1,0,1,1,NULL), -- Shadow-Touched Krokul: Dendrite Cluster
(121251,0,147763,11,1,1,0,1,1,NULL), -- Void-Addled Krokul: Fragmented Prayers
(121251,0,151555,83,1,1,0,1,1,NULL), -- Void-Addled Krokul: Crystallized Memory
(121251,0,152200,2,1,1,0,1,1,NULL), -- Void-Addled Krokul: Dendrite Cluster
(121544,0,147906,94,1,1,0,1,1,NULL), -- High Inquisitor Raalgar: Fel Heart of Argus
(121563,0,152200,8,1,1,0,1,1,NULL), -- Darklost Krokul: Dendrite Cluster
(121563,0,152415,72,1,1,0,2,3,NULL), -- Darklost Krokul: Clotted Void Crystal
(122010,0,152415,48,1,1,0,4,6,NULL), -- Panthara Shadowfang: Clotted Void Crystal
(122014,0,152415,46,1,1,0,2,3,NULL), -- Creeping Gloom: Clotted Void Crystal
(122353,0,152689,62,1,1,0,1,1,NULL), -- Ancient Argus Construct: Crystalline Construct Core
(122368,0,152689,50,1,1,0,1,1,NULL), -- Haywire Argus Construct: Crystalline Construct Core
(122815,0,151061,11,1,1,0,1,1,NULL), -- Ur'zul Devourer: Chewed Eredar Bones
(122838,0,151555,19,1,1,0,1,1,NULL), -- Shadowcaster Voruun: Crystallized Memory
(122950,0,150993,100,1,1,0,1,1,NULL), -- Codebreaker Brae: Army of the Light Code Book
(123301,0,152200,9,1,1,0,1,1,NULL), -- Shadow-Touched Krokul: Dendrite Cluster
(123302,0,152200,12,1,1,0,1,1,NULL), -- Void-Addled Krokul: Dendrite Cluster
(123474,0,152200,12,1,1,0,1,1,NULL), -- Augari Consul: Dendrite Cluster
(123504,0,152200,13,1,1,0,1,1,NULL), -- Augari Wakener: Dendrite Cluster
(123508,0,151366,36,1,1,0,5,5,NULL), -- Manafeeder Panthara: Partially Digested Arcana
(123508,0,152411,21,1,1,0,1,1,NULL), -- Manafeeder Panthara: Delicate Panthara Scales
(123514,0,151188,5,1,1,0,3,3,NULL), -- Gorrexus: Devastator Energy Cell
(123565,0,151188,22,1,1,0,1,1,NULL), -- Legion Laborer: Devastator Energy Cell
(124452,0,151061,42,1,1,0,1,1,NULL), -- Zul'cur the Ravenous: Chewed Eredar Bones
(124670,0,151188,64,1,1,0,1,1,NULL), -- Eredar Overseer: Devastator Energy Cell
(124677,0,151476,100,1,1,0,1,1,NULL), -- Archimonde: Sigil of Awakening
(124687,0,151188,62,1,1,0,1,2,NULL), -- Mo'arg Pit Boss: Devastator Energy Cell
(125109,0,151851,3,1,1,0,1,1,NULL), -- Blazing Felshard: Immaculate Felcore
(127103,0,152465,94,1,1,0,1,1,NULL), -- Nether Acolyte: Banishment Stone Shard
(127109,0,152465,73,1,1,0,1,1,NULL); -- Wrathguard Overseer: Banishment Stone Shard

