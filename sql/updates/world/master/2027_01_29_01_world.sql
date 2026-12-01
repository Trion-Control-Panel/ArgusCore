-- spell_loot_template: 284 spells whose created item is not in the client data (EffectItemType = 0).
--
-- Startup error: "Table 'spell_loot_template' Entry N does not exist but it is used by Spell N".
--
-- Source: spell_loot_template of the AshamaneCore and DestinyCore 7.3.5 world dumps (identical for every row taken),
-- converted from (Item, Reference) to (ItemType, Item). Only rows where the item plainly belongs to the spell were taken
-- (same or matching name, see the comment on each row). Left out and still reported at startup: the spells for which both
-- dumps only hold item 128630 "Raw Scrap", a placeholder that silences the error, and 5 rows with an unrelated item.
--
-- Validation: every spell is in Spell.db2 7.3.5.26972 and had no spell_loot_template row, every item is in Item.db2 and
-- ItemSparse.db2.

DELETE FROM `spell_loot_template` WHERE `Entry` IN (
    102923,108448,111123,113968,113971,113972,113973,113974,113975,113976,113977,113978,113979,113982,113983,113984,113985,113986,113987,113988,113989,
    113990,113991,115063,115067,123353,123355,123356,123375,123380,123445,123451,123516,123522,123524,123548,123549,123570,123571,124964,125055,125134,
    125264,125424,125479,126578,127068,127070,127071,127072,127075,127076,127077,127078,127079,127080,127081,127082,127083,127084,127085,127086,127087,
    127088,127089,127090,127091,127092,127093,127094,127095,127096,127097,127098,127099,127100,127101,127102,127105,127106,127107,127108,127109,128769,
    129673,129674,129675,129676,129687,129705,129757,129796,129814,129843,129887,129983,129984,130025,130026,130042,130043,130109,130140,130168,133106,
    134281,134282,134283,134284,134285,134286,134287,134288,134289,134290,134291,134292,134293,134294,134295,134296,134297,134298,134299,134300,134301,
    134302,134303,139773,139775,139776,139779,139780,139781,139782,139783,139784,139785,152666,152675,155089,161131,161225,161226,161230,161231,161232,
    161234,161237,161241,161261,161266,161267,161269,161270,161272,161273,161274,161275,161276,161277,161279,161281,161283,161284,168290,168291,168292,
    168293,168294,168295,168296,168297,168298,168299,168300,168301,168302,168303,168304,168305,168306,168307,168308,168309,168310,168311,168312,168313,
    168314,168315,168316,168317,168318,168319,168320,168321,168322,168323,168324,168325,168326,168327,168328,168329,168330,168331,170552,172459,172460,
    172466,173844,174308,174309,174310,174311,174312,174313,174314,174315,174316,174317,174318,174319,174320,174321,174322,174323,174324,174325,174326,
    174327,175024,176482,176483,176484,176485,176486,176487,176488,176489,176490,176491,178444,178445,179185,185412,186202,188068,193570,193745,194199,
    196021,196069,196267,196470,196471,196472,196473,196474,196475,196476,196477,196478,196479,196480,196481,196482,196483,196484,197650,199500,199827,
    199860,199953,200136,201776,202241,202436,211981,212000,212810,223570,240860);

INSERT INTO `spell_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES
(102923,0,16885,100,0,1,0,1,1,NULL), -- Heavy Junkbox -> Heavy Junkbox
(108448,0,77456,100,0,1,0,1,1,NULL), -- Raw Silk -> Raw Silk
(111123,0,74840,100,0,1,0,1,1,NULL), -- Harvest Green Cabbage -> Green Cabbage
(113968,0,79896,100,0,1,0,1,1,NULL), -- Pandaren Tea Set -> Pandaren Tea Set
(113971,0,79897,100,0,1,0,1,1,NULL), -- Pandaren Game Board -> Pandaren Game Board
(113972,0,79898,100,0,1,0,1,1,NULL), -- Twin Stein Set of Brewfather Quan Tou Kuo -> Twin Stein Set
(113973,0,79899,100,0,1,0,1,1,NULL), -- Walking Cane of Brewfather Ren Yun -> Walking Cane
(113974,0,79900,100,0,1,0,1,1,NULL), -- Empty Keg of Brewfather Xin Wo Yin -> Empty Keg
(113975,0,79901,100,0,1,0,1,1,NULL), -- Carved Bronze Mirror -> Carved Bronze Mirror
(113976,0,79902,100,0,1,0,1,1,NULL), -- Gold-Inlaid Porcelain Funerary Figurine -> Gold-Inlaid Figurine
(113977,0,79903,100,0,1,0,1,1,NULL), -- Apothecary Tins -> Apothecary Tins
(113978,0,79904,100,0,1,0,1,1,NULL), -- Pearl of Yu'lon -> Pearl of Yu'lon
(113979,0,79905,100,0,1,0,1,1,NULL), -- Standard of Niuzao -> Standard of Niuzao
(113982,0,79908,100,0,1,0,1,1,NULL), -- Manacles of Rebellion -> Manacles of Rebellion
(113983,0,79909,100,0,1,0,1,1,NULL), -- Cracked Mogu Runestone -> Cracked Mogu Runestone
(113984,0,79910,100,0,1,0,1,1,NULL), -- Terracotta Arm -> Terracotta Arm
(113985,0,79911,100,0,1,0,1,1,NULL), -- Petrified Bone Whip -> Petrified Bone Whip
(113986,0,79912,100,0,1,0,1,1,NULL), -- Thunder King Insignia -> Thunder King Insignia
(113987,0,79913,100,0,1,0,1,1,NULL), -- Edicts of the Thunder King -> Edicts of the Thunder King
(113988,0,79914,100,0,1,0,1,1,NULL), -- Iron Amulet -> Iron Amulet
(113989,0,79915,100,0,1,0,1,1,NULL), -- Warlord's Branding Iron -> Warlord's Branding Iron
(113990,0,79916,100,0,1,0,1,1,NULL), -- Mogu Coin -> Mogu Coin
(113991,0,79917,100,0,1,0,1,1,NULL), -- Worn Monument Ledger -> Worn Monument Ledger
(115063,0,80314,100,0,1,0,1,1,NULL), -- Harvest EZ-Gro Green Cabbage -> EZ-Gro Green Cabbage
(115067,0,87706,100,0,1,0,1,1,NULL), -- Player Farm - Tutorial Crop Loot - Tutorial Cabbage -> Sack of Green Cabbages
(123353,0,74841,100,0,1,0,1,1,NULL), -- Harvest Juicycrunch Carrot -> Juicycrunch Carrot
(123355,0,74840,100,0,1,0,1,1,NULL), -- Harvest Plump Green Cabbage -> Green Cabbage
(123356,0,74841,100,0,1,0,1,1,NULL), -- Harvest Plump Juicycrunch Carrot -> Juicycrunch Carrot
(123375,0,74843,100,0,1,0,1,1,NULL), -- Harvest Scallions -> Scallions
(123380,0,74843,100,0,1,0,1,1,NULL), -- Harvest Plump Scallions -> Scallions
(123445,0,74842,100,0,1,0,1,1,NULL), -- Harvest Mogu Pumpkin -> Mogu Pumpkin
(123451,0,74842,100,0,1,0,1,1,NULL), -- Harvest Plump Mogu Pumpkin -> Mogu Pumpkin
(123516,0,85266,100,0,1,0,1,1,NULL), -- Harvest Winter Blossom Tree -> Winter Blossom Tree
(123522,0,74844,100,0,1,0,1,1,NULL), -- Harvest Plump Red Blossom Leek -> Red Blossom Leek
(123524,0,74844,100,0,1,0,1,1,NULL), -- Harvest Red Blossom Leek -> Red Blossom Leek
(123548,0,74849,100,0,1,0,1,1,NULL), -- Harvest Pink Turnip -> Pink Turnip
(123549,0,74849,100,0,1,0,1,1,NULL), -- Harvest Plump Pink Turnip -> Pink Turnip
(123570,0,74850,100,0,1,0,1,1,NULL), -- Harvest White Turnip -> White Turnip
(123571,0,74850,100,0,1,0,1,1,NULL), -- Harvest Plump White Turnip -> White Turnip
(124964,0,84660,100,0,1,0,1,1,NULL), -- Give Ancient Pandaren Fishing Pole -> Pandaren Fishing Pole
(125055,0,85999,100,0,1,0,1,1,NULL), -- Pull Thresher Teeth -> Thresher Teeth
(125134,0,86079,100,0,1,0,1,1,NULL), -- Give Ancient Pandaren Woodcutter -> Ancient Pandaren Woodcutter
(125264,0,86125,100,0,1,0,1,1,NULL), -- Give Kafa Press -> Kafa Press
(125424,0,86199,100,0,1,0,1,1,NULL), -- Give Jade Infused Blade -> Jade Infused Blade
(125479,0,79268,100,0,1,0,1,1,NULL), -- Pick Marsh Lily -> Marsh Lily
(126578,0,136846,100,0,1,0,1,1,NULL), -- Conjure Familiar -> Familiar Stone
(127068,0,23215,100,0,1,0,1,1,NULL), -- Ingredient Bag -> Bag of Smorc Ingredients
(127070,0,74660,100,0,1,0,1,1,NULL), -- Open Bag of Pandaren Peach -> Pandaren Peach
(127071,0,74661,100,0,1,0,1,1,NULL), -- Open Bag of Black Pepper -> Black Pepper
(127072,0,74662,100,0,1,0,1,1,NULL), -- Open Bag of Rice Flour -> Rice Flour
(127075,0,75275,100,0,1,0,1,1,NULL), -- Open Bag of Mushan Steak -> Mushan Shoulder Steak
(127076,0,74837,100,0,1,0,1,1,NULL), -- Open Bag of Raw Turtle Meat -> Raw Turtle Meat
(127077,0,74838,100,0,1,0,1,1,NULL), -- Open Bag of Raw Crab Meat -> Raw Crab Meat
(127078,0,74839,100,0,1,0,1,1,NULL), -- Open Bag of Wildfowl Breast -> Wildfowl Breast
(127079,0,74840,100,0,1,0,1,1,NULL), -- Open Bag of Green Cabbage -> Green Cabbage
(127080,0,74841,100,0,1,0,1,1,NULL), -- Open Bag of Juicycrunch Carrot -> Juicycrunch Carrot
(127081,0,74842,100,0,1,0,1,1,NULL), -- Open Bag of Mogu Pumpkin -> Mogu Pumpkin
(127082,0,74843,100,0,1,0,1,1,NULL), -- Open Bag of Scallions -> Scallions
(127083,0,74844,100,0,1,0,1,1,NULL), -- Open Bag of Red Blossom Leek -> Red Blossom Leek
(127084,0,74845,100,0,1,0,1,1,NULL), -- Open Bag of Ginseng -> Ginseng
(127085,0,74846,100,0,1,0,1,1,NULL), -- Open Bag of Witchberries -> Witchberries
(127086,0,74847,100,0,1,0,1,1,NULL), -- Open Bag of Jade Squash -> Jade Squash
(127087,0,74848,100,0,1,0,1,1,NULL), -- Open Bag of Striped Melon -> Striped Melon
(127088,0,74849,100,0,1,0,1,1,NULL), -- Open Bag of Pink Turnip -> Pink Turnip
(127089,0,74850,100,0,1,0,1,1,NULL), -- Open Bag of White Turnip -> White Turnip
(127090,0,74851,100,0,1,0,1,1,NULL), -- Open Bag of Rice -> Rice
(127091,0,74852,100,0,1,0,1,1,NULL), -- Open Bag of Yak Milk -> Yak Milk
(127092,0,74853,100,0,1,0,1,1,NULL), -- Open Bag of 100 Year Soy Sauce -> 100 Year Soy Sauce
(127093,0,74854,100,0,1,0,1,1,NULL), -- Open Bag of Instant Noodles -> Instant Noodles
(127094,0,74856,100,0,1,0,1,1,NULL), -- Open Bag of Jade Lungfish -> Jade Lungfish
(127095,0,74857,100,0,1,0,1,1,NULL), -- Open Bag of Giant Mantis Shrimp -> Giant Mantis Shrimp
(127096,0,74859,100,0,1,0,1,1,NULL), -- Open Bag of Emperor Salmon -> Emperor Salmon
(127097,0,74860,100,0,1,0,1,1,NULL), -- Open Bag of Redbelly Mandarin -> Redbelly Mandarin
(127098,0,74861,100,0,1,0,1,1,NULL), -- Open Bag of Tiger Gourami -> Tiger Gourami
(127099,0,74863,100,0,1,0,1,1,NULL), -- Open Bag of Jewel Danio -> Jewel Danio
(127100,0,74864,100,0,1,0,1,1,NULL), -- Open Bag of Reef Octopus -> Reef Octopus
(127101,0,74865,100,0,1,0,1,1,NULL), -- Open Bag of Krasarang Paddlefish -> Krasarang Paddlefish
(127102,0,74866,100,0,1,0,1,1,NULL), -- Open Bag of Golden Carp -> Golden Carp
(127105,0,83064,100,0,1,0,1,1,NULL), -- Open Bag of Spinefish -> Spinefish
(127106,0,85506,100,0,1,0,1,1,NULL), -- Open Bag of Viseclaw Meat -> Viseclaw Meat
(127107,0,85583,100,0,1,0,1,1,NULL), -- Open Bag of Needle Mushrooms -> Needle Mushrooms
(127108,0,85584,100,0,1,0,1,1,NULL), -- Open Bag of Silkworm Pupa -> Silkworm Pupa
(127109,0,85585,100,0,1,0,1,1,NULL), -- Open Bag of Red Beans -> Red Beans
(128769,0,86529,100,0,1,0,1,1,NULL), -- Give Manipulator's Talisman -> Manipulator's Talisman
(129673,0,72238,100,0,1,0,1,1,NULL), -- Harvest Golden Lotus -> Golden Lotus
(129674,0,79011,100,0,1,0,1,1,NULL), -- Harvest Fool's Cap -> Fool's Cap
(129675,0,79010,100,0,1,0,1,1,NULL), -- Harvest Snow Lily -> Snow Lily
(129676,0,72235,100,0,1,0,1,1,NULL), -- Harvest Silkweed -> Silkweed
(129687,0,72234,100,0,1,0,1,1,NULL), -- Harvest Green Tea Leaf -> Green Tea Leaf
(129705,0,72237,100,0,1,0,1,1,NULL), -- Harvest Rain Poppy -> Rain Poppy
(129757,0,85215,100,0,1,0,1,1,NULL), -- Harvest Snakeroot -> Snakeroot Seed
(129796,0,85217,100,0,1,0,1,1,NULL), -- Harvest Magebulb -> Magebulb Seed
(129814,0,89197,100,0,1,0,1,1,NULL), -- Harvest Windshear Cactus -> Windshear Cactus Seed
(129843,0,89202,100,0,1,0,1,1,NULL), -- Harvest Raptorleaf -> Raptorleaf Seed
(129887,0,89233,100,0,1,0,1,1,NULL), -- Harvest Songbell -> Songbell Seed
(129983,0,74846,100,0,1,0,1,1,NULL), -- Harvest Witchberries -> Witchberries
(129984,0,74846,100,0,1,0,1,1,NULL), -- Harvest Plump Witchberries -> Witchberries
(130025,0,74847,100,0,1,0,1,1,NULL), -- Harvest Jade Squash -> Jade Squash
(130026,0,74847,100,0,1,0,1,1,NULL), -- Harvest Plump Jade Squash -> Jade Squash
(130042,0,74848,100,0,1,0,1,1,NULL), -- Harvest Striped Melon -> Striped Melon
(130043,0,74848,100,0,1,0,1,1,NULL), -- Harvest Plump Striped Melon -> Striped Melon
(130109,0,85220,100,0,1,0,1,1,NULL), -- Harvest Terrible Turnip -> Terrible Turnip
(130140,0,85264,100,0,1,0,1,1,NULL), -- Harvest Autumn Blossom Tree -> Autumn Blossom Tree
(130168,0,85265,100,0,1,0,1,1,NULL), -- Harvest Spring Blossom Tree -> Spring Blossom Tree
(133106,0,132749,100,0,1,0,1,1,NULL), -- Harvest Portal Shard -> Legion Portal Fragment
(134281,0,92581,100,0,1,0,1,1,NULL), -- Fragrant Perfume -> Fragrant Perfume
(134282,0,92583,100,0,1,0,1,1,NULL), -- Cheap Cologne -> Cheap Cologne
(134283,0,92585,100,0,1,0,1,1,NULL), -- Expensive Ruby -> Expensive Ruby
(134284,0,92587,100,0,1,0,1,1,NULL), -- Sparkling Sapphire -> Sparkling Sapphire
(134285,0,92589,100,0,1,0,1,1,NULL), -- Jade Kitten -> Jade Kitten Figurine
(134286,0,92591,100,0,1,0,1,1,NULL), -- Ruby Necklace -> Ruby Necklace
(134287,0,92593,100,0,1,0,1,1,NULL), -- Spellstone Necklace -> Spellstone Necklace
(134288,0,92595,100,0,1,0,1,1,NULL), -- Diamond Ring -> Diamond Ring
(134289,0,92597,100,0,1,0,1,1,NULL), -- Ruby Ring -> Ruby Ring
(134290,0,92599,100,0,1,0,1,1,NULL), -- Gold Ring -> Gold Ring
(134291,0,92601,100,0,1,0,1,1,NULL), -- Small Pile of Gold -> Small Pile of Gold Coins
(134292,0,92603,100,0,1,0,1,1,NULL), -- Large Pile of Gold -> Large Pile of Gold Coins
(134293,0,92605,100,0,1,0,1,1,NULL), -- Golden Goblet -> Golden Goblet
(134294,0,92607,100,0,1,0,1,1,NULL), -- High Elf Statue -> Golden High Elf Statuette
(134295,0,92609,100,0,1,0,1,1,NULL), -- Golden Potion -> Golden Potion
(134296,0,92611,100,0,1,0,1,1,NULL), -- Golden Platter -> Golden Platter
(134297,0,92613,100,0,1,0,1,1,NULL), -- Yarn -> Zena's Ridiculously Rich Yarnball
(134298,0,92615,100,0,1,0,1,1,NULL), -- Family Jewels -> Taric's Family Jewels
(134299,0,92617,100,0,1,0,1,1,NULL), -- Fruit Bowl -> Golden Fruit Bowl
(134300,0,92619,100,0,1,0,1,1,NULL), -- Ornate Portrait -> Ornate Portrait
(134301,0,92621,100,0,1,0,1,1,NULL), -- Rope Bindings -> Elysia's Bindings
(134302,0,92623,100,0,1,0,1,1,NULL), -- Ancient Orc Shield -> Ancient Orcish Shield
(134303,0,92625,100,0,1,0,1,1,NULL), -- Runeblade -> Theldren's Rusted Runeblade
(139773,0,95375,100,0,1,0,1,1,NULL), -- Banner of the Mantid Empire -> Banner of the Mantid Empire
(139775,0,95375,100,0,1,0,1,1,NULL), -- Banner of the Mantid Empire -> Banner of the Mantid Empire
(139776,0,95375,100,0,1,0,1,1,NULL), -- Banner of the Mantid Empire -> Banner of the Mantid Empire
(139779,0,95376,100,0,1,0,1,1,NULL), -- Ancient Sap Feeder -> Ancient Sap Feeder
(139780,0,95377,100,0,1,0,1,1,NULL), -- The Praying Mantid -> The Praying Mantid
(139781,0,95378,100,0,1,0,1,1,NULL), -- Inert Sound Beacon -> Inert Sound Beacon
(139782,0,95379,100,0,1,0,1,1,NULL), -- Remains of a Paragon -> Remains of a Paragon
(139783,0,95380,100,0,1,0,1,1,NULL), -- Mantid Lamp -> Mantid Lamp
(139784,0,95381,100,0,1,0,1,1,NULL), -- Pollen Collector -> Pollen Collector
(139785,0,95382,100,0,1,0,1,1,NULL), -- Kypari Sap Container -> Kypari Sap Container
(152666,0,107645,100,0,1,0,1,1,NULL), -- Iron Horde Weapons -> Iron Horde Weapon Cache
(152675,0,107645,100,0,1,0,1,1,NULL), -- Iron Horde Weapons -> Iron Horde Weapon Cache
(155089,0,108739,100,0,1,0,1,1,NULL), -- Giant Draenor Clam -> Pretty Draenor Pearl
(161131,0,109137,100,0,1,0,1,1,NULL), -- Small Crescent Saberfish -> Crescent Saberfish Flesh
(161225,0,109137,100,0,1,0,1,1,NULL), -- Crescent Saberfish -> Crescent Saberfish Flesh
(161226,0,109137,100,0,1,0,1,1,NULL), -- Enormous Crescent Saberfish -> Crescent Saberfish Flesh
(161230,0,109138,100,0,1,0,1,1,NULL), -- Small Jawless Skulker -> Jawless Skulker Flesh
(161231,0,109140,100,0,1,0,1,1,NULL), -- Small Blind Lake Sturgeon -> Blind Lake Sturgeon Flesh
(161232,0,109139,100,0,1,0,1,1,NULL), -- Small Fat Sleeper -> Fat Sleeper Flesh
(161234,0,109141,100,0,1,0,1,1,NULL), -- Small Fire Ammonite -> Fire Ammonite Tentacle
(161237,0,109142,100,0,1,0,1,1,NULL), -- Small Sea Scorpion -> Sea Scorpion Segment
(161241,0,109143,100,0,1,0,1,1,NULL), -- Small Abyssal Gulper Eel -> Abyssal Gulper Eel Flesh
(161261,0,109144,100,0,1,0,1,1,NULL), -- Small Blackwater Whiptail -> Blackwater Whiptail Flesh
(161266,0,109144,100,0,1,0,1,1,NULL), -- Blackwater Whiptail -> Blackwater Whiptail Flesh
(161267,0,109143,100,0,1,0,1,1,NULL), -- Abyssal Gulper Eel -> Abyssal Gulper Eel Flesh
(161269,0,109142,100,0,1,0,1,1,NULL), -- Sea Scorpion -> Sea Scorpion Segment
(161270,0,109141,100,0,1,0,1,1,NULL), -- Fire Ammonite -> Fire Ammonite Tentacle
(161272,0,109140,100,0,1,0,1,1,NULL), -- Blind Lake Sturgeon -> Blind Lake Sturgeon Flesh
(161273,0,109139,100,0,1,0,1,1,NULL), -- Fat Sleeper -> Fat Sleeper Flesh
(161274,0,109138,100,0,1,0,1,1,NULL), -- Jawless Skulker -> Jawless Skulker Flesh
(161275,0,109144,100,0,1,0,1,1,NULL), -- Enormous Blackwater Whiptail -> Blackwater Whiptail Flesh
(161276,0,109143,100,0,1,0,1,1,NULL), -- Enormous Abyssal Gulper Eel -> Abyssal Gulper Eel Flesh
(161277,0,109142,100,0,1,0,1,1,NULL), -- Enormous Sea Scorpion -> Sea Scorpion Segment
(161279,0,109141,100,0,1,0,1,1,NULL), -- Enormous Fire Ammonite -> Fire Ammonite Tentacle
(161281,0,109140,100,0,1,0,1,1,NULL), -- Enormous Blind Lake Sturgeon -> Blind Lake Sturgeon Flesh
(161283,0,109139,100,0,1,0,1,1,NULL), -- Enormous Fat Sleeper -> Fat Sleeper Flesh
(161284,0,109138,100,0,1,0,1,1,NULL), -- Enormous Jawless Skulker -> Jawless Skulker Flesh
(168290,0,114141,100,0,1,0,1,1,NULL), -- Fang-Scarred Frostwolf Axe -> Fang-Scarred Frostwolf Axe
(168291,0,114143,100,0,1,0,1,1,NULL), -- Frostwolf Ancestry Scrimshaw -> Frostwolf Ancestry Scrimshaw
(168292,0,114145,100,0,1,0,1,1,NULL), -- Wolfskin Snowshoes -> Wolfskin Snowshoes
(168293,0,114147,100,0,1,0,1,1,NULL), -- Warsinger's Drums -> Warsinger's Drums
(168294,0,114149,100,0,1,0,1,1,NULL), -- Screaming Bullroarer -> Screaming Bullroarer
(168295,0,114151,100,0,1,0,1,1,NULL), -- Warsong Ceremonial Pike -> Warsong Ceremonial Pike
(168296,0,114153,100,0,1,0,1,1,NULL), -- Metalworker's Hammer -> Metalworker's Hammer
(168297,0,114155,100,0,1,0,1,1,NULL), -- Elemental Bellows -> Elemental Bellows
(168298,0,114157,100,0,1,0,1,1,NULL), -- Blackrock Razor -> Blackrock Razor
(168299,0,114159,100,0,1,0,1,1,NULL), -- Weighted Chopping Axe -> Weighted Chopping Axe
(168300,0,114161,100,0,1,0,1,1,NULL), -- Hooked Dagger -> Hooked Dagger
(168301,0,114163,100,0,1,0,1,1,NULL), -- Barbed Fishing Hook -> Barbed Fishing Hook
(168302,0,114165,100,0,1,0,1,1,NULL), -- Calcified Eye In a Jar -> Calcified Eye In a Jar
(168303,0,114167,100,0,1,0,1,1,NULL), -- Ceremonial Tattoo Needles -> Ceremonial Tattoo Needles
(168304,0,114169,100,0,1,0,1,1,NULL), -- Cracked Ivory Idol -> Cracked Ivory Idol
(168305,0,114171,100,0,1,0,1,1,NULL), -- Ancestral Talisman -> Ancestral Talisman
(168306,0,114173,100,0,1,0,1,1,NULL), -- Flask of Blazegrease -> Flask of Blazegrease
(168307,0,114175,100,0,1,0,1,1,NULL), -- Gronn-Tooth Necklace -> Gronn-Tooth Necklace
(168308,0,114177,100,0,1,0,1,1,NULL), -- Doomsday Prophecy -> Doomsday Prophecy
(168309,0,114181,100,0,1,0,1,1,NULL), -- Stonemaul Succession Stone -> Stonemaul Succession Stone
(168310,0,114183,100,0,1,0,1,1,NULL), -- Stone Manacles -> Stone Manacles
(168311,0,114185,100,0,1,0,1,1,NULL), -- Ogre Figurine -> Ogre Figurine
(168312,0,114187,100,0,1,0,1,1,NULL), -- Pictogram Carving -> Pictogram Carving
(168313,0,114189,100,0,1,0,1,1,NULL), -- Gladiator's Shield -> Gladiator's Shield
(168314,0,114190,100,0,1,0,1,1,NULL), -- Mortar and Pestle -> Mortar and Pestle
(168315,0,114191,100,0,1,0,1,1,NULL), -- Eye of Har'gunn the Blind -> Eye of Har'gunn the Blind
(168316,0,114192,100,0,1,0,1,1,NULL), -- Stone Dentures -> Stone Dentures
(168317,0,114193,100,0,1,0,1,1,NULL), -- Rylak Riding Harness -> Rylak Riding Harness
(168318,0,114199,100,0,1,0,1,1,NULL), -- Imperial Decree Stele -> Decree Scrolls
(168319,0,114195,100,0,1,0,1,1,NULL), -- Sorcerer-King Toe Ring -> Sorcerer-King Toe Ring
(168320,0,114196,100,0,1,0,1,1,NULL), -- Warmaul of the Warmaul Chieftain -> Warmaul of the Warmaul Chieftain
(168321,0,114197,100,0,1,0,1,1,NULL), -- Dreamcatcher -> Dreamcatcher
(168322,0,114198,100,0,1,0,1,1,NULL), -- Burial Urn -> Burial Urn
(168323,0,114199,100,0,1,0,1,1,NULL), -- Decree Scrolls -> Decree Scrolls
(168324,0,114200,100,0,1,0,1,1,NULL), -- Solar Orb -> Solar Orb
(168325,0,114201,100,0,1,0,1,1,NULL), -- Sundial -> Sundial
(168326,0,114202,100,0,1,0,1,1,NULL), -- Talonpriest Mask -> Talonpriest Mask
(168327,0,114203,100,0,1,0,1,1,NULL), -- Outcast Dreamcatcher -> Outcast Dreamcatcher
(168328,0,114204,100,0,1,0,1,1,NULL), -- Apexis Crystal -> Apexis Crystal
(168329,0,114205,100,0,1,0,1,1,NULL), -- Apexis Hieroglyph -> Apexis Hieroglyph
(168330,0,114206,100,0,1,0,1,1,NULL), -- Apexis Scroll -> Apexis Scroll
(168331,0,114207,100,0,1,0,1,1,NULL), -- Beakbreaker of Terokk -> Beakbreaker of Terokk
(170552,0,2840,100,0,1,0,1,1,NULL), -- Create Copper -> Copper Bar
(172459,0,116985,100,0,1,0,1,1,NULL), -- Headdress of the First Shaman -> Headdress of the First Shaman
(172460,0,117354,100,0,1,0,1,1,NULL), -- Ancient Nest Guardian -> Ancient Nest Guardian
(172466,0,117380,100,0,1,0,1,1,NULL), -- Ancient Frostwolf Fang -> Frostwolf Ghostpup
(173844,0,79320,100,0,1,0,1,1,NULL), -- Apple -> Half a Lovely Apple
(174308,0,111441,100,0,1,0,1,1,NULL), -- Recipe Idea: Grilled Gulper -> Grilled Gulper
(174309,0,111446,100,0,1,0,1,1,NULL), -- Recipe Idea: Skulker Chowder -> Skulker Chowder
(174310,0,111458,100,0,1,0,1,1,NULL), -- Recipe Idea: Feast of the Waters -> Feast of the Waters
(174311,0,111457,100,0,1,0,1,1,NULL), -- Recipe Idea: Feast of Blood -> Feast of Blood
(174312,0,111433,100,0,1,0,1,1,NULL), -- Recipe Idea: Blackrock Ham -> Blackrock Ham
(174313,0,111449,100,0,1,0,1,1,NULL), -- Recipe Idea: Blackrock Barbecue -> Blackrock Barbecue
(174314,0,111442,100,0,1,0,1,1,NULL), -- Recipe Idea: Sturgeon Stew -> Sturgeon Stew
(174315,0,111434,100,0,1,0,1,1,NULL), -- Recipe Idea: Pan-Seared Talbuk -> Pan-Seared Talbuk
(174316,0,111450,100,0,1,0,1,1,NULL), -- Recipe Idea: Frosty Stew -> Frosty Stew
(174317,0,111444,100,0,1,0,1,1,NULL), -- Recipe Idea: Fat Sleeper Cakes -> Fat Sleeper Cakes
(174318,0,111436,100,0,1,0,1,1,NULL), -- Recipe Idea: Braised Riverbeast -> Braised Riverbeast
(174319,0,111452,100,0,1,0,1,1,NULL), -- Recipe Idea: Sleeper Surprise -> Sleeper Surprise
(174320,0,111445,100,0,1,0,1,1,NULL), -- Recipe Idea: Fiery Calamari -> Fiery Calamari
(174321,0,111437,100,0,1,0,1,1,NULL), -- Recipe Idea: Rylak Crepes -> Rylak Crepes
(174322,0,111453,100,0,1,0,1,1,NULL), -- Recipe Idea: Calamari Crepes -> Calamari Crepes
(174323,0,111438,100,0,1,0,1,1,NULL), -- Recipe Idea: Clefthoof Sausages -> Clefthoof Sausages
(174324,0,111454,100,0,1,0,1,1,NULL), -- Recipe Idea: Gorgrond Chowder -> Gorgrond Chowder
(174325,0,111439,100,0,1,0,1,1,NULL), -- Recipe Idea: Steamed Scorpion -> Steamed Scorpion
(174326,0,111431,100,0,1,0,1,1,NULL), -- Recipe Idea: Hearty Elekk Steak -> Hearty Elekk Steak
(174327,0,111447,100,0,1,0,1,1,NULL), -- Recipe Idea: Talador Surf and Turf -> Talador Surf and Turf
(175024,0,119023,100,0,1,0,1,1,NULL), -- Reclaiming -> Merchant Order
(176482,0,119023,100,0,1,0,1,1,NULL), -- Combine -> Merchant Order
(176483,0,119023,100,0,1,0,1,1,NULL), -- Combine -> Merchant Order
(176484,0,119023,100,0,1,0,1,1,NULL), -- Combine -> Merchant Order
(176485,0,119023,100,0,1,0,1,1,NULL), -- Combine -> Merchant Order
(176486,0,119023,100,0,1,0,1,1,NULL), -- Combine -> Merchant Order
(176487,0,119023,100,0,1,0,1,1,NULL), -- Combine -> Merchant Order
(176488,0,119023,100,0,1,0,1,1,NULL), -- Combine -> Merchant Order
(176489,0,119023,100,0,1,0,1,1,NULL), -- Combine -> Merchant Order
(176490,0,119023,100,0,1,0,1,1,NULL), -- Combine -> Merchant Order
(176491,0,119023,100,0,1,0,1,1,NULL), -- Combine -> Merchant Order
(178444,0,114822,100,0,1,0,1,1,NULL), -- Create Armor Enhancement -> Heavily Reinforced Armor Enhancement
(178445,0,114131,100,0,1,0,1,1,NULL), -- Create Weapon Boost -> Power Overrun Weapon Enhancement
(179185,0,120948,100,1,1,0,1,1,NULL), -- Looting -> Nar'thalas Academy Robes
(185412,0,128690,100,0,1,0,1,1,NULL), -- Vignette Reward - Shivering Ashmaw Cub -> Ashmaw Cub
(186202,0,128292,100,0,1,0,1,1,NULL), -- The Blades of the Fallen Prince -> Blades of the Fallen Prince
(188068,0,128289,100,0,1,0,1,1,NULL), -- Taking the Armaments -> Scale of the Earth-Warder
(193570,0,124103,100,0,1,0,1,1,NULL), -- Foxflower Scraps -> Foxflower
(193745,0,128819,100,0,1,0,1,1,NULL), -- Retrieving the Doomhammer -> Doomhammer
(194199,0,128908,100,0,1,0,1,1,NULL), -- Taking the Warswords -> Warswords of the Valarjar
(196021,0,128820,100,0,1,0,1,1,NULL), -- Grasp Felo'melorn -> Felo'melorn
(196069,0,130108,100,0,1,0,1,1,NULL), -- Collecting Cliffthorn -> Cliffthorn
(196267,0,140355,100,0,1,0,1,1,NULL), -- Apple Toss -> Laden Apple
(196470,0,130906,100,0,1,0,1,1,NULL), -- Violetglass Vessel -> Violetglass Vessel
(196471,0,130907,100,0,1,0,1,1,NULL), -- Inert Leystone Charm -> Inert Leystone Charm
(196472,0,130908,100,0,1,0,1,1,NULL), -- Quietwine Vial -> Quietwine Vial
(196473,0,130909,100,0,1,0,1,1,NULL), -- Pre-War Highborne Tapestry -> Pre-War Highborne Tapestry
(196474,0,130910,100,0,1,0,1,1,NULL), -- Nobleman's Letter Opener -> Nobleman's Letter Opener
(196475,0,130911,100,0,1,0,1,1,NULL), -- Trailhead Drum -> Trailhead Drum
(196476,0,130912,100,0,1,0,1,1,NULL), -- Moosebone Fish-Hook -> Moosebone Fish-Hook
(196477,0,130913,100,0,1,0,1,1,NULL), -- Hand-Smoothed Pyrestone -> Hand-Smoothed Pyrestone
(196478,0,130914,100,0,1,0,1,1,NULL), -- Drogbar Gem-Roller -> Drogbar Gem-Roller
(196479,0,130915,100,0,1,0,1,1,NULL), -- Stonewood Bow -> Stonewood Bow
(196480,0,130916,100,0,1,0,1,1,NULL), -- Imp's Cup -> Imp's Cup
(196481,0,130917,100,0,1,0,1,1,NULL), -- Flayed-Skin Chronicle -> Flayed-Skin Chronicle
(196482,0,130918,100,0,1,0,1,1,NULL), -- Malformed Abyssal -> Malformed Abyssal
(196483,0,130919,100,0,1,0,1,1,NULL), -- Orb of Inner Chaos -> Orb of Inner Chaos
(196484,0,130920,100,0,1,0,1,1,NULL), -- Houndstooth Hauberk -> Houndstooth Hauberk
(197650,0,128808,100,0,1,0,1,1,NULL), -- Taking the Spear -> Talonclaw
(199500,0,128940,100,0,1,0,1,1,NULL), -- Take the Fists of the Heavens -> Fists of the Heavens
(199827,0,120978,100,0,1,0,1,1,NULL), -- Retrieving the Ashbringer -> Ashbringer
(199860,0,128935,100,0,1,0,1,1,NULL), -- Retrieving the Weapons of Storm -> The Fist of Ra-den
(199953,0,128821,100,0,1,0,1,1,NULL), -- Retrieving the Claws of Ursoc -> Claws of Ursoc
(200136,0,128402,100,0,1,0,1,1,NULL), -- Take Maw of the Damned -> Maw of the Damned
(201776,0,128827,100,0,1,0,1,1,NULL), -- Take the Blade -> Xal'atath, Blade of the Black Empire
(202241,0,133808,100,0,1,0,1,1,NULL), -- Prized Racing Snail -> Prized Racing Snail
(202436,0,128937,100,0,1,0,1,1,NULL), -- Retrieving Sheilun, Staff of the Mists -> Sheilun, Staff of the Mists
(211981,0,29571,100,0,1,0,1,1,NULL), -- Steamy Romance Novel Kit -> A Steamy Romance Novel
(212000,0,114822,100,0,1,0,1,1,NULL), -- Create Armor Enhancement -> Heavily Reinforced Armor Enhancement
(212810,0,111474,100,0,1,0,1,1,NULL), -- Pearl Reward -> Colossal Pearl
(223570,0,140346,100,0,1,0,1,1,NULL), -- Conjure Flask of Arcflame -> Flask of Arcflame
(240860,0,114822,100,0,1,0,1,1,NULL); -- Create Armor Enhancement -> Heavily Reinforced Armor Enhancement
