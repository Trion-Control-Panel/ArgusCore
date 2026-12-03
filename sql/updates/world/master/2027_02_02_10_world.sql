-- Battle Pay: promotional and trading-card vanity items in the shop.
--
-- CUSTOM CONTENT, added at the explicit wish of the server owner (2026-12-03): "all not in game obtainable items ...
-- given from events ... nothing that gives you a bonus in game ... just vanity". NONE of these were sold in the
-- Legion shop. They came from Collector's Editions, BlizzCon tickets, Recruit-a-Friend, Scroll of Resurrection,
-- regional promotions and Trading Card Game loot cards. A server that wants only what the Legion shop had skips this
-- file (and deletes the id range 1201-1399 below).
--
-- Selection, from 7.3.5.26972 client data only: every Mount and BattlePetSpecies row with SourceTypeEnum 7
-- (Promotion) or 8 (Trading Card Game), and every Toy row with SourceTypeEnum 7, that has an item of the right class
-- teaching it. Mounts, companion pets and toys only: nothing with stats.
-- Left out: rows without an item in the client data (unreleased or internal species, Magic Rooster variants), Ruby
-- Panther (flagged Promotion in the client but a Jewelcrafting mount), second items of the same mount or pet, and
-- what the Legion-era catalogue (2027_02_02_09) already has. Trading Card Game items could still be bought from other
-- players or the Black Market in Legion; they are included because the owner asked for all of them.
-- Also 13 cosmetic transmog items named by the owner (8 Trading Card Game tabards, Epic Purple Shirt, the 4 Warcraft
-- movie replica weapons): all item level 1 without stats in the client data, in the Appearances tab at 15.
-- Prices follow the shop's usual levels (mount 25, pet 10, toy 10). Scene 10 for every model, not tuned per model.

DELETE FROM `battlepay_shop_entry` WHERE `EntryID` BETWEEN 1201 AND 1399;
DELETE FROM `battlepay_product_item` WHERE `ID` BETWEEN 1201 AND 1399;
DELETE FROM `battlepay_product` WHERE `ProductID` BETWEEN 1201 AND 1399;
DELETE FROM `battlepay_display_info_visuals` WHERE `DisplayInfoId` BETWEEN 1201 AND 1399;
DELETE FROM `battlepay_display_info` WHERE `DisplayInfoId` BETWEEN 1201 AND 1399;
DELETE FROM `battlepay_product_group` WHERE `GroupID` = 10;

INSERT INTO `battlepay_product_group` (`GroupID`, `Name`, `IconFileDataID`, `DisplayType`, `Ordering`) VALUES
(10, 'Toys', 134444, 0, 4);

INSERT INTO `battlepay_display_info` (`DisplayInfoId`, `FileDataID`, `Name1`, `Name3`) VALUES
(1201, 132199, 'Riding Turtle', ''),
(1202, 298591, 'Spectral Tiger', ''),
(1203, 298591, 'Swift Spectral Tiger', ''),
(1204, 132263, 'X-51 Nether-Rocket', ''),
(1205, 132262, 'X-51 Nether-Rocket X-TREME', ''),
(1206, 132226, 'Swift Zhevra', ''),
(1207, 132117, 'Big Battle Bear', ''),
(1208, 298586, 'Big Blizzard Bear', ''),
(1209, 132834, 'Magic Rooster', ''),
(1210, 132265, 'Blazing Hippogryph', ''),
(1211, 236194, 'Wooly White Rhino', ''),
(1212, 370664, 'X-53 Touring Rocket', ''),
(1213, 236232, 'Mottled Drake', ''),
(1214, 132188, 'Amani Dragonhawk', ''),
(1215, 132253, 'Savage Raptor', ''),
(1216, 132198, 'Swift Shorestrider', ''),
(1217, 454772, 'White Riding Camel', ''),
(1218, 132265, 'Corrupted Hippogryph', ''),
(1219, 537515, 'Spectral Gryphon', ''),
(1220, 537531, 'Spectral Wind Rider', ''),
(1221, 587740, 'Feldrake', ''),
(1222, 1085933, 'Cindermane Charger', ''),
(1223, 399041, 'Obsidian Nightwing', ''),
(1224, 644374, 'Imperial Quilen', ''),
(1225, 796703, 'Ghastly Charger', ''),
(1226, 853211, 'Hearthsteed', ''),
(1227, 929300, 'Emerald Hippogryph', ''),
(1228, 952015, 'Dread Raven', ''),
(1229, 1113192, 'Illidari Felstalker', ''),
(1230, 1530249, 'Primal Flamesaber', ''),
(1231, 1634245, 'Stormwind Skychaser', ''),
(1232, 1634246, 'Orgrimmar Interceptor', ''),
(1233, 132494, 'Panda Collar', ''),
(1234, 132787, 'Diablo Stone', ''),
(1235, 136217, 'Zergling Leash', ''),
(1236, 132834, 'Blue Murloc Egg', ''),
(1237, 132834, 'Lurky''s Egg', ''),
(1238, 294479, 'Pink Murloc Egg', ''),
(1239, 132498, 'Polar Bear Collar', ''),
(1240, 656241, 'Hippogryph Hatchling', ''),
(1241, 134539, 'Netherwhelp''s Collar', ''),
(1242, 133858, 'Fortune Coin', ''),
(1243, 133980, 'Banana Charm', ''),
(1244, 133883, 'Rocket Chicken', ''),
(1245, 133838, 'Dragon Kite', ''),
(1246, 133784, 'Golden Pig Coin', ''),
(1247, 133786, 'Silver Pig Coin', ''),
(1248, 133278, 'Gold Medallion', ''),
(1249, 133443, 'Competitor''s Souvenir', ''),
(1250, 136039, 'Soul-Trader Beacon', ''),
(1251, 237441, 'Frosty''s Collar', ''),
(1252, 135277, 'Tyrael''s Hilt', ''),
(1253, 327502, 'Unhatched Mr. Chilly', ''),
(1254, 135128, 'Murkimus'' Little Spear', ''),
(1255, 134239, 'Warbot Ignition Key', ''),
(1256, 132834, 'Heavy Murloc Egg', ''),
(1257, 134134, 'Enchanted Jade', ''),
(1258, 134399, 'Enchanted Onyx', ''),
(1259, 318523, 'Tuskarr Kite', ''),
(1260, 298591, 'Spectral Tiger Cub', ''),
(1261, 236191, 'Core Hound Pup', ''),
(1262, 387415, 'Mini Thor', ''),
(1263, 441880, 'Lil'' Deathwing', ''),
(1264, 254104, 'Landro''s Lil'' XT', ''),
(1265, 134430, 'Smoldering Murloc Egg', ''),
(1266, 134514, 'Landro''s Lichling', ''),
(1267, 132242, 'Nightsaber Cub', ''),
(1268, 133920, 'Purple Puffer', ''),
(1269, 237200, 'Murky''s Little Soulstone', ''),
(1270, 134186, 'Grell Moss', ''),
(1271, 135128, 'Fetish Shaman''s Spear', ''),
(1272, 136155, 'Eye of the Legion', ''),
(1273, 134931, 'Sand Scarab', ''),
(1274, 656128, 'Lucky Quilen Cub', ''),
(1275, 134333, 'Green Dragon Orb', ''),
(1276, 134337, 'Red Dragon Orb', ''),
(1277, 656595, 'Baneling', ''),
(1278, 298591, 'Spectral Cub', ''),
(1279, 132834, 'Orange Murloc Egg', ''),
(1280, 355498, 'Gusting Grimoire', ''),
(1281, 135129, 'Murkimus'' Tyrannical Spear', ''),
(1282, 615479, 'Murkalot''s Flail', ''),
(1283, 370211, 'Treasure Goblin''s Pack', ''),
(1284, 952507, 'Dread Hatchling', ''),
(1285, 1129435, 'Murkidan', ''),
(1286, 1044791, 'Grommloc', ''),
(1287, 1065381, 'Graves', ''),
(1288, 1129035, 'Nibbles', ''),
(1289, 1303199, 'Baby Winston', ''),
(1290, 1411890, 'Legionnaire Murky', ''),
(1291, 1411878, 'Knight-Captain Murky', ''),
(1292, 425951, 'Grim Campfire', ''),
(1293, 454069, 'Spurious Sarcophagus', ''),
(1294, 134169, 'Murloc Costume', ''),
(1295, 133836, 'D.I.S.C.O.', ''),
(1296, 134284, 'Perpetual Purple Firework', ''),
(1297, 134230, 'Carved Ogre Idol', ''),
(1298, 134230, 'Magical Ogre Idol', ''),
(1299, 236415, 'Demon Hunter''s Aspect', ''),
(1300, 134112, 'Fool''s Gold', ''),
(1301, 134444, 'Instant Statue Pedestal', ''),
(1302, 133639, 'Sack of Starfish', ''),
(1303, 132261, 'War Party Hitching Post', ''),
(1304, 134473, 'Tabard of Flame', ''),
(1305, 134472, 'Tabard of Frost', ''),
(1306, 135026, 'Tabard of Brilliance', ''),
(1307, 135026, 'Tabard of Fury', ''),
(1308, 135026, 'Tabard of Nature', ''),
(1309, 135026, 'Tabard of the Arcane', ''),
(1310, 135026, 'Tabard of the Defender', ''),
(1311, 135026, 'Tabard of the Void', ''),
(1312, 135028, 'Epic Purple Shirt', ''),
(1313, 1447596, 'Replica Lion''s Fang', ''),
(1314, 1447594, 'Replica Lion''s Heart', ''),
(1315, 1447599, 'Replica Blood Guard''s Cleaver', ''),
(1316, 1448835, 'Replica Staff of Gul''dan', '');

INSERT INTO `battlepay_product` (`ProductID`, `Type`, `WebsiteType`, `DisplayInfoID`, `ShopPointsPrice`) VALUES
(1201, 0, 21, 1201, 25), -- Riding Turtle - Vendor: Landro Longshot Location: Booty Bay
(1202, 0, 21, 1202, 25), -- Spectral Tiger - Vendor: Landro Longshot Location: Booty Bay
(1203, 0, 21, 1203, 25), -- Swift Spectral Tiger - Vendor: Landro Longshot Location: Booty Bay
(1204, 0, 21, 1204, 25), -- X-51 Nether-Rocket - Vendor: Landro Longshot Location: Booty Bay
(1205, 0, 21, 1205, 25), -- X-51 Nether-Rocket X-TREME - Vendor: Landro Longshot Location: Booty Bay
(1206, 0, 21, 1206, 25), -- Swift Zhevra - Recruit-a-Friend
(1207, 0, 21, 1207, 25), -- Big Battle Bear - Vendor: Landro Longshot Location: Booty Bay
(1208, 0, 21, 1208, 25), -- Big Blizzard Bear - Promotion: BlizzCon
(1209, 0, 21, 1209, 25), -- Magic Rooster - Vendor: Landro Longshot Location: Booty Bay
(1210, 0, 21, 1210, 25), -- Blazing Hippogryph - Vendor: Landro Longshot Location: Booty Bay
(1211, 0, 21, 1211, 25), -- Wooly White Rhino - Vendor: Landro Longshot Location: Booty Bay
(1212, 0, 21, 1212, 25), -- X-53 Touring Rocket - Recruit-a-Friend
(1213, 0, 21, 1213, 25), -- Mottled Drake - Vendor: Landro Longshot Location: Booty Bay
(1214, 0, 21, 1214, 25), -- Amani Dragonhawk - Vendor: Landro Longshot Location: Booty Bay
(1215, 0, 21, 1215, 25), -- Savage Raptor - Vendor: Landro Longshot Location: Booty Bay
(1216, 0, 21, 1216, 25), -- Swift Shorestrider - Vendor: Landro Longshot Location: Booty Bay
(1217, 0, 21, 1217, 25), -- White Riding Camel - Vendor: Landro Longshot Location: Booty Bay
(1218, 0, 21, 1218, 25), -- Corrupted Hippogryph - Vendor: Landro Longshot Location: Booty Bay
(1219, 0, 21, 1219, 25), -- Spectral Gryphon - Promotion: Scroll of Resurrection
(1220, 0, 21, 1220, 25), -- Spectral Wind Rider - Promotion: Scroll of Resurrection
(1221, 0, 21, 1221, 25), -- Feldrake - Vendor: Landro Longshot Location: Booty Bay
(1222, 0, 21, 1222, 25), -- Cindermane Charger - Recruit-a-Friend
(1223, 0, 21, 1223, 25), -- Obsidian Nightwing - Recruit-a-Friend
(1224, 0, 21, 1224, 25), -- Imperial Quilen - Promotion: Mists of Pandaria Collector's Edition
(1225, 0, 21, 1225, 25), -- Ghastly Charger - Vendor: Landro Longshot Location: Booty Bay
(1226, 0, 21, 1226, 25), -- Hearthsteed - Promotion: Hearthstone
(1227, 0, 21, 1227, 25), -- Emerald Hippogryph - Recruit-a-Friend
(1228, 0, 21, 1228, 25), -- Dread Raven - Promotion: Warlords of Draenor Collector's Edition
(1229, 0, 21, 1229, 25), -- Illidari Felstalker - Promotion: Legion Collector's Edition
(1230, 0, 21, 1230, 25), -- Primal Flamesaber - Promotion Heroes of the Storm
(1231, 0, 21, 1231, 25), -- Stormwind Skychaser - Blizzcon 2017
(1232, 0, 21, 1232, 25), -- Orgrimmar Interceptor - Blizzcon 2017
(1233, 0, 30, 1233, 10), -- Panda Collar - Promotion: World of Warcraft Collector's Edition
(1234, 0, 30, 1234, 10), -- Diablo Stone - Promotion: World of Warcraft Collectors Edition
(1235, 0, 30, 1235, 10), -- Zergling Leash - Promotion: World of Warcraft Collectors Edition
(1236, 0, 30, 1236, 10), -- Blue Murloc Egg - Promotion: BlizzCon 2005
(1237, 0, 30, 1237, 10), -- Lurky's Egg - Promotion: Burning Crusade Collector's Edition (EU only)
(1238, 0, 30, 1238, 10), -- Pink Murloc Egg - Promotion: EU Fansite Promotion
(1239, 0, 30, 1239, 10), -- Polar Bear Collar - Promotion: iCoke
(1240, 0, 30, 1240, 10), -- Hippogryph Hatchling - Trading Card Game: Heroes of Azeroth
(1241, 0, 30, 1241, 10), -- Netherwhelp's Collar - Promotion: Burning Crusade Collector's Edition
(1242, 0, 30, 1242, 10), -- Fortune Coin - Promotion: World Wide Invitational 2007
(1243, 0, 30, 1243, 10), -- Banana Charm - Trading Card Game: Through the Dark Portal
(1244, 0, 30, 1244, 10), -- Rocket Chicken - Trading Card Game: March of the Legion
(1245, 0, 30, 1245, 10), -- Dragon Kite - Trading Card Game: March of the Legion
(1246, 0, 30, 1246, 10), -- Golden Pig Coin - Promotion: Recruit-A-Friend
(1247, 0, 30, 1247, 10), -- Silver Pig Coin - Promotion: Recruit-A-Friend
(1248, 0, 30, 1248, 10), -- Gold Medallion - Promotion: Battleground Event
(1249, 0, 30, 1249, 10), -- Competitor's Souvenir - Promotion: China PVP Event
(1250, 0, 30, 1250, 10), -- Soul-Trader Beacon - Trading Card Game: The Hunt for Illidan
(1251, 0, 30, 1251, 10), -- Frosty's Collar - Promotion: Wrath of the Lich King Collector's Edition
(1252, 0, 30, 1252, 10), -- Tyrael's Hilt - Promotion: World Wide Invitational 2008
(1253, 0, 30, 1253, 10), -- Unhatched Mr. Chilly - Promotion: WoW/Blizzard Account Merger
(1254, 0, 30, 1254, 10), -- Murkimus' Little Spear - Promotion: Arena Tournament
(1255, 0, 30, 1255, 10), -- Warbot Ignition Key - Promotion: Mountain Dew Promotion
(1256, 0, 30, 1256, 10), -- Heavy Murloc Egg - Promotion: BlizzCon 2009
(1257, 0, 30, 1257, 10), -- Enchanted Jade - Promotion: Recruit-A-Friend
(1258, 0, 30, 1258, 10), -- Enchanted Onyx - Promotion: Korea World Event
(1259, 0, 30, 1259, 10), -- Tuskarr Kite - Trading Card Game: Scourgewar
(1260, 0, 30, 1260, 10), -- Spectral Tiger Cub - Trading Card Game: Scourgewar
(1261, 0, 30, 1261, 10), -- Core Hound Pup - Promotion: Authenticator Account Link
(1262, 0, 30, 1262, 10), -- Mini Thor - Promotion: StarCraft II: Wings of Liberty Collector's Edition
(1263, 0, 30, 1263, 10), -- Lil' Deathwing - Promotion: Cataclysm Collector's Edition
(1264, 0, 30, 1264, 10), -- Landro's Lil' XT - Trading Card Game: Worldbreaker
(1265, 0, 30, 1265, 10), -- Smoldering Murloc Egg - Promotion: BlizzCon 2010
(1266, 0, 30, 1266, 10), -- Landro's Lichling - Trading Card Game: Worldbreaker
(1267, 0, 30, 1267, 10), -- Nightsaber Cub - Trading Card Game: Twilight of the Dragons
(1268, 0, 30, 1268, 10), -- Purple Puffer - Trading Card Game: Throne of the Tides
(1269, 0, 30, 1269, 10), -- Murky's Little Soulstone - Promotion: BlizzCon 2011
(1270, 0, 30, 1270, 10), -- Grell Moss - Trading Card Game: Crown of the Heavens
(1271, 0, 30, 1271, 10), -- Fetish Shaman's Spear - Promotion: Diablo 3 Collector's Edition
(1272, 0, 30, 1272, 10), -- Eye of the Legion - Trading Card Game: Timewalkers: War of the Anicents
(1273, 0, 30, 1273, 10), -- Sand Scarab - Trading Card Game: Tomb of the Forgotten
(1274, 0, 30, 1274, 10), -- Lucky Quilen Cub - Promotion: Mists of Pandaria Collector's Edition Pet
(1275, 0, 30, 1275, 10), -- Green Dragon Orb - Promotion: iCoke China
(1276, 0, 30, 1276, 10), -- Red Dragon Orb - Promotion: iCoke China
(1277, 0, 30, 1277, 10), -- Baneling - Promotion: StarCraft II: Heart of the Swarm Collector's Edition
(1278, 0, 30, 1278, 10), -- Spectral Cub - Promotion: Battle.net World Championship Shanghai 2012
(1279, 0, 30, 1279, 10), -- Orange Murloc Egg - Promotion: Korean Promotional Event
(1280, 0, 30, 1280, 10), -- Gusting Grimoire - Trading Card Game: Betrayal of the Guardian
(1281, 0, 30, 1281, 10), -- Murkimus' Tyrannical Spear - Promotion: StarCraft II: Legacy of the Void Collector's Edition
(1282, 0, 30, 1282, 10), -- Murkalot's Flail - Promotion: BlizzCon 2013
(1283, 0, 30, 1283, 10), -- Treasure Goblin's Pack - Promotion: Diablo 3: Reaper of Souls Collector's Edition
(1284, 0, 30, 1284, 10), -- Dread Hatchling - Promotion: Warlords of Draenor Collector's Edition
(1285, 0, 30, 1285, 10), -- Murkidan - Promotion: Blizzcon 2015
(1286, 0, 30, 1286, 10), -- Grommloc - Promotion: BlizzCon 2014
(1287, 0, 30, 1287, 10), -- Graves - Promotion: Heroes of the Storm
(1288, 0, 30, 1288, 10), -- Nibbles - Promotion: Legion Collector's Edition
(1289, 0, 30, 1289, 10), -- Baby Winston - Promotion: Overwatch Origins Edition or Collector's Edition
(1290, 0, 30, 1290, 10), -- Legionnaire Murky - Promotion: Blizzcon 2016
(1291, 0, 30, 1291, 10), -- Knight-Captain Murky - Promotion: Blizzcon 2016
(1292, 0, 3, 1292, 10), -- Grim Campfire - Promotion
(1293, 0, 3, 1293, 10), -- Spurious Sarcophagus - Promotion
(1294, 0, 3, 1294, 10), -- Murloc Costume - Promo
(1295, 0, 3, 1295, 10), -- D.I.S.C.O. - Promotion
(1296, 0, 3, 1296, 10), -- Perpetual Purple Firework - Promotion
(1297, 0, 3, 1297, 10), -- Carved Ogre Idol - Promotion
(1298, 0, 3, 1298, 10), -- Magical Ogre Idol - Promotion
(1299, 0, 3, 1299, 10), -- Demon Hunter's Aspect - Promotion
(1300, 0, 3, 1300, 10), -- Fool's Gold - Promotion
(1301, 0, 3, 1301, 10), -- Instant Statue Pedestal - Promotion
(1302, 0, 3, 1302, 10), -- Sack of Starfish - Promotion
(1303, 0, 3, 1303, 10), -- War Party Hitching Post - Promotion
(1304, 0, 3, 1304, 15), -- Tabard of Flame - Trading Card Game
(1305, 0, 3, 1305, 15), -- Tabard of Frost - Trading Card Game
(1306, 0, 3, 1306, 15), -- Tabard of Brilliance - Trading Card Game
(1307, 0, 3, 1307, 15), -- Tabard of Fury - Trading Card Game
(1308, 0, 3, 1308, 15), -- Tabard of Nature - Trading Card Game
(1309, 0, 3, 1309, 15), -- Tabard of the Arcane - Trading Card Game
(1310, 0, 3, 1310, 15), -- Tabard of the Defender - Trading Card Game
(1311, 0, 3, 1311, 15), -- Tabard of the Void - Trading Card Game
(1312, 0, 3, 1312, 15), -- Epic Purple Shirt - Trading Card Game
(1313, 0, 3, 1313, 15), -- Replica Lion's Fang - Warcraft movie promotion
(1314, 0, 3, 1314, 15), -- Replica Lion's Heart - Warcraft movie promotion
(1315, 0, 3, 1315, 15), -- Replica Blood Guard's Cleaver - Warcraft movie promotion
(1316, 0, 3, 1316, 15); -- Replica Staff of Gul'dan - Warcraft movie promotion

INSERT INTO `battlepay_product_item` (`ID`, `ProductID`, `ItemID`, `Quantity`) VALUES
(1201, 1201, 23720, 1),
(1202, 1202, 33224, 1),
(1203, 1203, 33225, 1),
(1204, 1204, 35225, 1),
(1205, 1205, 35226, 1),
(1206, 1206, 37598, 1),
(1207, 1207, 38576, 1),
(1208, 1208, 43599, 1),
(1209, 1209, 46778, 1),
(1210, 1210, 54069, 1),
(1211, 1211, 54068, 1),
(1212, 1212, 54860, 1),
(1213, 1213, 68008, 1),
(1214, 1214, 68825, 1),
(1215, 1215, 69228, 1),
(1216, 1216, 71718, 1),
(1217, 1217, 72575, 1),
(1218, 1218, 72582, 1),
(1219, 1219, 76889, 1),
(1220, 1220, 76902, 1),
(1221, 1221, 79771, 1),
(1222, 1222, 118515, 1),
(1223, 1223, 83086, 1),
(1224, 1224, 85870, 1),
(1225, 1225, 93671, 1),
(1226, 1226, 98618, 1),
(1227, 1227, 106246, 1),
(1228, 1228, 109013, 1),
(1229, 1229, 128425, 1),
(1230, 1230, 143631, 1),
(1231, 1231, 151618, 1),
(1232, 1232, 151617, 1),
(1233, 1233, 13583, 1),
(1234, 1234, 13584, 1),
(1235, 1235, 13582, 1),
(1236, 1236, 20371, 1),
(1237, 1237, 30360, 1),
(1238, 1238, 22114, 1),
(1239, 1239, 22781, 1),
(1240, 1240, 23713, 1),
(1241, 1241, 25535, 1),
(1242, 1242, 32498, 1),
(1243, 1243, 32588, 1),
(1244, 1244, 34492, 1),
(1245, 1245, 34493, 1),
(1246, 1246, 34518, 1),
(1247, 1247, 34519, 1),
(1248, 1248, 37297, 1),
(1249, 1249, 37298, 1),
(1250, 1250, 38050, 1),
(1251, 1251, 39286, 1),
(1252, 1252, 39656, 1),
(1253, 1253, 41133, 1),
(1254, 1254, 45180, 1),
(1255, 1255, 46767, 1),
(1256, 1256, 46802, 1),
(1257, 1257, 46894, 1),
(1258, 1258, 48527, 1),
(1259, 1259, 49287, 1),
(1260, 1260, 49343, 1),
(1261, 1261, 49646, 1),
(1262, 1262, 56806, 1),
(1263, 1263, 62540, 1),
(1264, 1264, 67128, 1),
(1265, 1265, 67418, 1),
(1266, 1266, 68840, 1),
(1267, 1267, 68841, 1),
(1268, 1268, 71624, 1),
(1269, 1269, 71726, 1),
(1270, 1270, 72134, 1),
(1271, 1271, 76062, 1),
(1272, 1272, 79744, 1),
(1273, 1273, 72153, 1),
(1274, 1274, 85871, 1),
(1275, 1275, 19055, 1),
(1276, 1276, 19054, 1),
(1277, 1277, 90177, 1),
(1278, 1278, 90953, 1),
(1279, 1279, 20651, 1),
(1280, 1280, 93669, 1),
(1281, 1281, 100870, 1),
(1282, 1282, 106244, 1),
(1283, 1283, 106256, 1),
(1284, 1284, 109014, 1),
(1285, 1285, 128427, 1),
(1286, 1286, 118517, 1),
(1287, 1287, 118518, 1),
(1288, 1288, 128426, 1),
(1289, 1289, 134047, 1),
(1290, 1290, 141895, 1),
(1291, 1291, 141894, 1),
(1292, 1292, 67097, 1),
(1293, 1293, 72161, 1),
(1294, 1294, 33079, 1),
(1295, 1295, 38301, 1),
(1296, 1296, 49703, 1),
(1297, 1297, 49704, 1),
(1298, 1298, 72159, 1),
(1299, 1299, 79769, 1),
(1300, 1300, 69227, 1),
(1301, 1301, 54212, 1),
(1302, 1302, 71628, 1),
(1303, 1303, 69215, 1),
(1304, 1304, 23705, 1),
(1305, 1305, 23709, 1),
(1306, 1306, 38312, 1),
(1307, 1307, 38313, 1),
(1308, 1308, 38309, 1),
(1309, 1309, 38310, 1),
(1310, 1310, 38314, 1),
(1311, 1311, 38311, 1),
(1312, 1312, 45037, 1),
(1313, 1313, 140999, 1),
(1314, 1314, 141000, 1),
(1315, 1315, 141001, 1),
(1316, 1316, 141002, 1);

INSERT INTO `battlepay_display_info_visuals` (`DisplayInfoId`, `DisplayId`, `VisualId`, `ProductName`) VALUES
(1201, 17158, 10, 'Riding Turtle'),
(1202, 21973, 10, 'Spectral Tiger'),
(1203, 21974, 10, 'Swift Spectral Tiger'),
(1204, 23656, 10, 'X-51 Nether-Rocket'),
(1205, 23647, 10, 'X-51 Nether-Rocket X-TREME'),
(1206, 24693, 10, 'Swift Zhevra'),
(1207, 25335, 10, 'Big Battle Bear'),
(1208, 27567, 10, 'Big Blizzard Bear'),
(1209, 29344, 10, 'Magic Rooster'),
(1210, 31803, 10, 'Blazing Hippogryph'),
(1211, 31721, 10, 'Wooly White Rhino'),
(1212, 31992, 10, 'X-53 Touring Rocket'),
(1213, 37231, 10, 'Mottled Drake'),
(1214, 37800, 10, 'Amani Dragonhawk'),
(1215, 38048, 10, 'Savage Raptor'),
(1216, 17011, 10, 'Swift Shorestrider'),
(1217, 37204, 10, 'White Riding Camel'),
(1218, 38972, 10, 'Corrupted Hippogryph'),
(1219, 39546, 10, 'Spectral Gryphon'),
(1220, 39547, 10, 'Spectral Wind Rider'),
(1221, 40568, 10, 'Feldrake'),
(1222, 61363, 10, 'Cindermane Charger'),
(1223, 42498, 10, 'Obsidian Nightwing'),
(1224, 43254, 10, 'Imperial Quilen'),
(1225, 48014, 10, 'Ghastly Charger'),
(1226, 48931, 10, 'Hearthsteed'),
(1227, 51993, 10, 'Emerald Hippogryph'),
(1228, 53774, 10, 'Dread Raven'),
(1229, 64582, 10, 'Illidari Felstalker'),
(1230, 74298, 10, 'Primal Flamesaber'),
(1231, 77297, 10, 'Stormwind Skychaser'),
(1232, 77298, 10, 'Orgrimmar Interceptor'),
(1233, 10990, 10, 'Panda Collar'),
(1234, 10992, 10, 'Diablo Stone'),
(1235, 10993, 10, 'Zergling Leash'),
(1236, 15369, 10, 'Blue Murloc Egg'),
(1237, 15398, 10, 'Lurky''s Egg'),
(1238, 15984, 10, 'Pink Murloc Egg'),
(1239, 16189, 10, 'Polar Bear Collar'),
(1240, 16943, 10, 'Hippogryph Hatchling'),
(1241, 17723, 10, 'Netherwhelp''s Collar'),
(1242, 21328, 10, 'Fortune Coin'),
(1243, 21362, 10, 'Banana Charm'),
(1244, 22903, 10, 'Rocket Chicken'),
(1245, 22966, 10, 'Dragon Kite'),
(1246, 21304, 10, 'Golden Pig Coin'),
(1247, 22938, 10, 'Silver Pig Coin'),
(1248, 24393, 10, 'Gold Medallion'),
(1249, 24620, 10, 'Competitor''s Souvenir'),
(1250, 25002, 10, 'Soul-Trader Beacon'),
(1251, 28456, 10, 'Frosty''s Collar'),
(1252, 25900, 10, 'Tyrael''s Hilt'),
(1253, 26452, 10, 'Unhatched Mr. Chilly'),
(1254, 28734, 10, 'Murkimus'' Little Spear'),
(1255, 29279, 10, 'Warbot Ignition Key'),
(1256, 29348, 10, 'Heavy Murloc Egg'),
(1257, 29605, 10, 'Enchanted Jade'),
(1258, 29819, 10, 'Enchanted Onyx'),
(1259, 30157, 10, 'Tuskarr Kite'),
(1260, 30409, 10, 'Spectral Tiger Cub'),
(1261, 30462, 10, 'Core Hound Pup'),
(1262, 32670, 10, 'Mini Thor'),
(1263, 35338, 10, 'Lil'' Deathwing'),
(1264, 32031, 10, 'Landro''s Lil'' XT'),
(1265, 36896, 10, 'Smoldering Murloc Egg'),
(1266, 30507, 10, 'Landro''s Lichling'),
(1267, 37846, 10, 'Nightsaber Cub'),
(1268, 38777, 10, 'Purple Puffer'),
(1269, 38803, 10, 'Murky''s Little Soulstone'),
(1270, 38919, 10, 'Grell Moss'),
(1271, 39380, 10, 'Fetish Shaman''s Spear'),
(1272, 40538, 10, 'Eye of the Legion'),
(1273, 39694, 10, 'Sand Scarab'),
(1274, 43255, 10, 'Lucky Quilen Cub'),
(1275, 14778, 10, 'Green Dragon Orb'),
(1276, 14779, 10, 'Red Dragon Orb'),
(1277, 45527, 10, 'Baneling'),
(1278, 30409, 10, 'Spectral Cub'),
(1279, 15395, 10, 'Orange Murloc Egg'),
(1280, 47348, 10, 'Gusting Grimoire'),
(1281, 64587, 10, 'Murkimus'' Tyrannical Spear'),
(1282, 51990, 10, 'Murkalot''s Flail'),
(1283, 51994, 10, 'Treasure Goblin''s Pack'),
(1284, 53719, 10, 'Dread Hatchling'),
(1285, 64589, 10, 'Murkidan'),
(1286, 61127, 10, 'Grommloc'),
(1287, 62354, 10, 'Graves'),
(1288, 64585, 10, 'Nibbles'),
(1289, 68067, 10, 'Baby Winston'),
(1290, 73352, 10, 'Legionnaire Murky'),
(1291, 73351, 10, 'Knight-Captain Murky');

INSERT INTO `battlepay_shop_entry` (`EntryID`, `GroupID`, `ProductID`, `Ordering`, `DisplayInfoID`) VALUES
(1201, 1, 1201, 20, 1201),
(1202, 1, 1202, 21, 1202),
(1203, 1, 1203, 22, 1203),
(1204, 1, 1204, 23, 1204),
(1205, 1, 1205, 24, 1205),
(1206, 1, 1206, 25, 1206),
(1207, 1, 1207, 26, 1207),
(1208, 1, 1208, 27, 1208),
(1209, 1, 1209, 28, 1209),
(1210, 1, 1210, 29, 1210),
(1211, 1, 1211, 30, 1211),
(1212, 1, 1212, 31, 1212),
(1213, 1, 1213, 32, 1213),
(1214, 1, 1214, 33, 1214),
(1215, 1, 1215, 34, 1215),
(1216, 1, 1216, 35, 1216),
(1217, 1, 1217, 36, 1217),
(1218, 1, 1218, 37, 1218),
(1219, 1, 1219, 38, 1219),
(1220, 1, 1220, 39, 1220),
(1221, 1, 1221, 40, 1221),
(1222, 1, 1222, 41, 1222),
(1223, 1, 1223, 42, 1223),
(1224, 1, 1224, 43, 1224),
(1225, 1, 1225, 44, 1225),
(1226, 1, 1226, 45, 1226),
(1227, 1, 1227, 46, 1227),
(1228, 1, 1228, 47, 1228),
(1229, 1, 1229, 48, 1229),
(1230, 1, 1230, 49, 1230),
(1231, 1, 1231, 50, 1231),
(1232, 1, 1232, 51, 1232),
(1233, 2, 1233, 20, 1233),
(1234, 2, 1234, 21, 1234),
(1235, 2, 1235, 22, 1235),
(1236, 2, 1236, 23, 1236),
(1237, 2, 1237, 24, 1237),
(1238, 2, 1238, 25, 1238),
(1239, 2, 1239, 26, 1239),
(1240, 2, 1240, 27, 1240),
(1241, 2, 1241, 28, 1241),
(1242, 2, 1242, 29, 1242),
(1243, 2, 1243, 30, 1243),
(1244, 2, 1244, 31, 1244),
(1245, 2, 1245, 32, 1245),
(1246, 2, 1246, 33, 1246),
(1247, 2, 1247, 34, 1247),
(1248, 2, 1248, 35, 1248),
(1249, 2, 1249, 36, 1249),
(1250, 2, 1250, 37, 1250),
(1251, 2, 1251, 38, 1251),
(1252, 2, 1252, 39, 1252),
(1253, 2, 1253, 40, 1253),
(1254, 2, 1254, 41, 1254),
(1255, 2, 1255, 42, 1255),
(1256, 2, 1256, 43, 1256),
(1257, 2, 1257, 44, 1257),
(1258, 2, 1258, 45, 1258),
(1259, 2, 1259, 46, 1259),
(1260, 2, 1260, 47, 1260),
(1261, 2, 1261, 48, 1261),
(1262, 2, 1262, 49, 1262),
(1263, 2, 1263, 50, 1263),
(1264, 2, 1264, 51, 1264),
(1265, 2, 1265, 52, 1265),
(1266, 2, 1266, 53, 1266),
(1267, 2, 1267, 54, 1267),
(1268, 2, 1268, 55, 1268),
(1269, 2, 1269, 56, 1269),
(1270, 2, 1270, 57, 1270),
(1271, 2, 1271, 58, 1271),
(1272, 2, 1272, 59, 1272),
(1273, 2, 1273, 60, 1273),
(1274, 2, 1274, 61, 1274),
(1275, 2, 1275, 62, 1275),
(1276, 2, 1276, 63, 1276),
(1277, 2, 1277, 64, 1277),
(1278, 2, 1278, 65, 1278),
(1279, 2, 1279, 66, 1279),
(1280, 2, 1280, 67, 1280),
(1281, 2, 1281, 68, 1281),
(1282, 2, 1282, 69, 1282),
(1283, 2, 1283, 70, 1283),
(1284, 2, 1284, 71, 1284),
(1285, 2, 1285, 72, 1285),
(1286, 2, 1286, 73, 1286),
(1287, 2, 1287, 74, 1287),
(1288, 2, 1288, 75, 1288),
(1289, 2, 1289, 76, 1289),
(1290, 2, 1290, 77, 1290),
(1291, 2, 1291, 78, 1291),
(1292, 10, 1292, 0, 1292),
(1293, 10, 1293, 1, 1293),
(1294, 10, 1294, 2, 1294),
(1295, 10, 1295, 3, 1295),
(1296, 10, 1296, 4, 1296),
(1297, 10, 1297, 5, 1297),
(1298, 10, 1298, 6, 1298),
(1299, 10, 1299, 7, 1299),
(1300, 10, 1300, 8, 1300),
(1301, 10, 1301, 9, 1301),
(1302, 10, 1302, 10, 1302),
(1303, 10, 1303, 11, 1303),
(1304, 15, 1304, 10, 1304),
(1305, 15, 1305, 11, 1305),
(1306, 15, 1306, 12, 1306),
(1307, 15, 1307, 13, 1307),
(1308, 15, 1308, 14, 1308),
(1309, 15, 1309, 15, 1309),
(1310, 15, 1310, 16, 1310),
(1311, 15, 1311, 17, 1311),
(1312, 15, 1312, 18, 1312),
(1313, 15, 1313, 19, 1313),
(1314, 15, 1314, 20, 1314),
(1315, 15, 1315, 21, 1315),
(1316, 15, 1316, 22, 1316);
