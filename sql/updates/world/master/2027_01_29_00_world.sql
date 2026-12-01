-- spell_loot_template: 152 crafting spells whose created item is named by the client data.
--
-- Startup error: "Table 'spell_loot_template' Entry N does not exist but it is used by Spell N".
-- Spell::EffectCreateItem2 takes the item of every SPELL_EFFECT_CREATE_LOOT (157) spell from spell_loot_template and
-- ignores SpellEffect.EffectItemType, so a spell without a row consumes its reagents and creates nothing.
--
-- Source: SpellEffect.db2 7.3.5.26972 (Effect 157, EffectItemType <> 0). Item = EffectItemType, count = EffectBasePoints
-- (minimum 1), which is what Spell::DoCreateItem would create. The AshamaneCore and DestinyCore world dumps have the same
-- item for these spells, except 153651 / 153654 / 153655 / 153656 where their item id is off by 100 (the client value
-- was used). Count differs from the dumps (which have 1) for 169080 / 169081 (4) and 178240 / 178242 (10).
-- Not included: Mass Mill / Mass Prospect / Research / Wild Transmutation and three more spells whose EffectItemType is
-- only a tooltip placeholder, and 11 dead recipes whose EffectItemType is not an item of this build.
--
-- Validation: every spell is in Spell.db2 and had no spell_loot_template row, every item is in Item.db2 and
-- ItemSparse.db2 of the same build.

DELETE FROM `spell_loot_template` WHERE `Entry` IN (
    124571,124572,124573,124574,124575,124576,124577,124578,124579,124580,124581,124582,124583,124584,124585,124586,125523,125524,125525,125526,125527,
    125528,125529,125530,130655,130656,132579,136533,153627,153629,153630,153631,153643,153644,153645,153646,153647,153648,153649,153650,153651,153653,
    153654,153655,153656,153657,153658,153659,153660,153661,153662,153663,153664,153666,153667,153668,156587,160958,160962,160966,160968,160969,160971,
    160973,160978,160979,160981,160982,160983,160984,160986,160987,160989,160999,161000,161001,161002,163294,168042,168835,169080,169081,169092,169140,
    169669,170700,170832,171391,171690,171713,171718,172539,172540,172541,172542,173978,173979,178240,178241,178242,180757,180758,180759,180760,180761,
    180762,188297,188299,188301,188302,188304,188305,188307,188308,188310,188311,188313,188314,188316,188317,188319,188320,188322,188323,188325,188326,
    188328,188329,188331,188332,188334,188335,188337,188338,188340,188341,188343,188344,188346,188347,188349,188350,191659,192859,192890,247619,247620,
    247688,247690,247694,247695,251646);

INSERT INTO `spell_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES
(124571,0,85837,100,0,1,0,1,1,NULL), -- Misthide Helm -> Misthide Helm
(124572,0,85839,100,0,1,0,1,1,NULL), -- Misthide Shoulders -> Misthide Shoulders
(124573,0,85835,100,0,1,0,1,1,NULL), -- Misthide Chestguard -> Misthide Chestguard
(124574,0,85836,100,0,1,0,1,1,NULL), -- Misthide Gloves -> Misthide Gloves
(124575,0,85838,100,0,1,0,1,1,NULL), -- Misthide Leggings -> Misthide Leggings
(124576,0,85834,100,0,1,0,1,1,NULL), -- Misthide Bracers -> Misthide Bracers
(124577,0,85833,100,0,1,0,1,1,NULL), -- Misthide Boots -> Misthide Boots
(124578,0,85832,100,0,1,0,1,1,NULL), -- Misthide Belt -> Misthide Belt
(124579,0,85846,100,0,1,0,1,1,NULL), -- Stormscale Helm -> Stormscale Helm
(124580,0,85848,100,0,1,0,1,1,NULL), -- Stormscale Shoulders -> Stormscale Shoulders
(124581,0,85844,100,0,1,0,1,1,NULL), -- Stormscale Chestguard -> Stormscale Chestguard
(124582,0,85845,100,0,1,0,1,1,NULL), -- Stormscale Gloves -> Stormscale Gloves
(124583,0,85847,100,0,1,0,1,1,NULL), -- Stormscale Leggings -> Stormscale Leggings
(124584,0,85843,100,0,1,0,1,1,NULL), -- Stormscale Bracers -> Stormscale Bracers
(124585,0,85842,100,0,1,0,1,1,NULL), -- Stormscale Boots -> Stormscale Boots
(124586,0,85841,100,0,1,0,1,1,NULL), -- Stormscale Belt -> Stormscale Belt
(125523,0,82397,100,0,1,0,1,1,NULL), -- Windwool Hood -> Windwool Hood
(125524,0,82398,100,0,1,0,1,1,NULL), -- Windwool Shoulders -> Windwool Shoulders
(125525,0,82399,100,0,1,0,1,1,NULL), -- Windwool Tunic -> Windwool Tunic
(125526,0,82400,100,0,1,0,1,1,NULL), -- Windwool Gloves -> Windwool Gloves
(125527,0,82401,100,0,1,0,1,1,NULL), -- Windwool Pants -> Windwool Pants
(125528,0,82402,100,0,1,0,1,1,NULL), -- Windwool Bracers -> Windwool Bracers
(125529,0,82403,100,0,1,0,1,1,NULL), -- Windwool Boots -> Windwool Boots
(125530,0,82404,100,0,1,0,1,1,NULL), -- Windwool Belt -> Windwool Belt
(130655,0,89675,100,0,1,0,1,1,NULL), -- Tense Roguestone -> Tense Roguestone
(130656,0,89678,100,0,1,0,1,1,NULL), -- Assassin's Roguestone -> Assassin's Roguestone
(132579,0,90902,100,0,1,0,1,1,NULL), -- Silkworm Cocoon -> Imperial Silkworm
(136533,0,76097,100,0,1,0,1,1,NULL), -- Potion -> Master Healing Potion
(153627,0,108046,100,0,1,0,1,1,NULL), -- Draenic Steel War Axe -> Draenic Steel War Axe
(153629,0,108054,100,0,1,0,1,1,NULL), -- Draenic Steel Dagger -> Draenic Steel Dagger
(153630,0,108058,100,0,1,0,1,1,NULL), -- Draenic Steel Mace -> Draenic Steel Mace
(153631,0,108062,100,0,1,0,1,1,NULL), -- Draenic Steel Bulwark -> Draenic Steel Bulwark
(153643,0,108078,100,0,1,0,1,1,NULL), -- Hardened Draenic Steel Chestplate -> Hardened Draenic Steel Chestplate
(153644,0,108079,100,0,1,0,1,1,NULL), -- Hardened Draenic Steel Warboots -> Hardened Draenic Steel Warboots
(153645,0,108080,100,0,1,0,1,1,NULL), -- Hardened Draenic Steel Gauntlets -> Hardened Draenic Steel Gauntlets
(153646,0,108081,100,0,1,0,1,1,NULL), -- Hardened Draenic Steel Helm -> Hardened Draenic Steel Helm
(153647,0,108082,100,0,1,0,1,1,NULL), -- Hardened Draenic Steel Legguards -> Hardened Draenic Steel Legguards
(153648,0,108083,100,0,1,0,1,1,NULL), -- Hardened Draenic Steel Shoulders -> Hardened Draenic Steel Shoulders
(153649,0,108084,100,0,1,0,1,1,NULL), -- Hardened Draenic Steel Girdle -> Hardened Draenic Steel Girdle
(153650,0,108085,100,0,1,0,1,1,NULL), -- Hardened Draenic Steel Wristwraps -> Hardened Draenic Steel Wristwraps
(153651,0,108142,100,0,1,0,1,1,NULL), -- Hardened Draenic Steel War Axe -> Hardened Draenic Steel War Axe
(153653,0,108150,100,0,1,0,1,1,NULL), -- Hardened Draenic Steel Dagger -> Hardened Draenic Steel Dagger
(153654,0,108154,100,0,1,0,1,1,NULL), -- Hardened Draenic Steel Mace -> Hardened Draenic Steel Mace
(153655,0,108158,100,0,1,0,1,1,NULL), -- Hardened Draenic Steel Bulwark -> Hardened Draenic Steel Bulwark
(153656,0,108162,100,0,1,0,1,1,NULL), -- Peerless Draenic Steel Chestplate -> Peerless Draenic Steel Chestplate
(153657,0,108163,100,0,1,0,1,1,NULL), -- Peerless Draenic Steel Warboots -> Peerless Draenic Steel Warboots
(153658,0,108164,100,0,1,0,1,1,NULL), -- Peerless Draenic Steel Gauntlets -> Peerless Draenic Steel Gauntlets
(153659,0,108165,100,0,1,0,1,1,NULL), -- Peerless Draenic Steel Helm -> Peerless Draenic Steel Helm
(153660,0,108166,100,0,1,0,1,1,NULL), -- Peerless Draenic Steel Legguards -> Peerless Draenic Steel Legguards
(153661,0,108167,100,0,1,0,1,1,NULL), -- Peerless Draenic Steel Shoulders -> Peerless Draenic Steel Shoulders
(153662,0,108168,100,0,1,0,1,1,NULL), -- Peerless Draenic Steel Girdle -> Peerless Draenic Steel Girdle
(153663,0,108169,100,0,1,0,1,1,NULL), -- Peerless Draenic Steel Wristwraps -> Peerless Draenic Steel Wristwraps
(153664,0,108226,100,0,1,0,1,1,NULL), -- Peerless Draenic Steel War Axe -> Peerless Draenic Steel War Axe
(153666,0,108234,100,0,1,0,1,1,NULL), -- Peerless Draenic Steel Dagger -> Peerless Draenic Steel Dagger
(153667,0,108238,100,0,1,0,1,1,NULL), -- Peerless Draenic Steel Mace -> Peerless Draenic Steel Mace
(153668,0,108242,100,0,1,0,1,1,NULL), -- Peerless Draenic Steel Bulwark -> Peerless Draenic Steel Bulwark
(156587,0,108996,100,0,1,0,1,1,NULL), -- Alchemical Catalyst -> Alchemical Catalyst
(160958,0,111431,100,0,1,0,1,1,NULL), -- Hearty Elekk Steak -> Hearty Elekk Steak
(160962,0,111433,100,0,1,0,1,1,NULL), -- Blackrock Ham -> Blackrock Ham
(160966,0,111434,100,0,1,0,1,1,NULL), -- Pan-Seared Talbuk -> Pan-Seared Talbuk
(160968,0,111436,100,0,1,0,1,1,NULL), -- Braised Riverbeast -> Braised Riverbeast
(160969,0,111437,100,0,1,0,1,1,NULL), -- Rylak Crepes -> Rylak Crepes
(160971,0,111438,100,0,1,0,1,1,NULL), -- Clefthoof Sausages -> Clefthoof Sausages
(160973,0,111439,100,0,1,0,1,1,NULL), -- Steamed Scorpion -> Steamed Scorpion
(160978,0,111441,100,0,1,0,1,1,NULL), -- Grilled Gulper -> Grilled Gulper
(160979,0,111442,100,0,1,0,1,1,NULL), -- Sturgeon Stew -> Sturgeon Stew
(160981,0,111444,100,0,1,0,1,1,NULL), -- Fat Sleeper Cakes -> Fat Sleeper Cakes
(160982,0,111445,100,0,1,0,1,1,NULL), -- Fiery Calamari -> Fiery Calamari
(160983,0,111446,100,0,1,0,1,1,NULL), -- Skulker Chowder -> Skulker Chowder
(160984,0,111447,100,0,1,0,1,1,NULL), -- Talador Surf and Turf -> Talador Surf and Turf
(160986,0,111449,100,0,1,0,1,1,NULL), -- Blackrock Barbecue -> Blackrock Barbecue
(160987,0,111450,100,0,1,0,1,1,NULL), -- Frosty Stew -> Frosty Stew
(160989,0,111452,100,0,1,0,1,1,NULL), -- Sleeper Surprise -> Sleeper Surprise
(160999,0,111453,100,0,1,0,1,1,NULL), -- Calamari Crepes -> Calamari Crepes
(161000,0,111454,100,0,1,0,1,1,NULL), -- Gorgrond Chowder -> Gorgrond Chowder
(161001,0,111455,100,0,1,0,1,1,NULL), -- Saberfish Broth -> Saberfish Broth
(161002,0,111456,100,0,1,0,1,1,NULL), -- Grilled Saberfish -> Grilled Saberfish
(163294,0,112270,100,0,1,0,1,1,NULL), -- Darkmoon Card of Draenor -> Darkmoon Card of Draenor
(168042,0,108996,100,0,1,0,1,1,NULL), -- Alchemical Catalyst -> Alchemical Catalyst
(168835,0,111556,100,0,1,0,1,1,NULL), -- Hexweave Cloth -> Hexweave Cloth
(169080,0,111366,100,0,1,0,4,4,NULL), -- Gearspring Parts -> Gearspring Parts
(169081,0,112377,100,0,1,0,4,4,NULL), -- War Paints -> War Paints
(169092,0,113588,100,0,1,0,1,1,NULL), -- Temporal Crystal -> Temporal Crystal
(169140,0,114943,100,0,1,0,1,1,NULL), -- Ultimate Gnomish Army Knife -> Ultimate Gnomish Army Knife
(169669,0,111556,100,0,1,0,1,1,NULL), -- Hexweave Cloth -> Hexweave Cloth
(170700,0,115524,100,0,1,0,1,1,NULL), -- Taladite Crystal -> Taladite Crystal
(170832,0,115524,100,0,1,0,1,1,NULL), -- Taladite Crystal -> Taladite Crystal
(171391,0,110611,100,0,1,0,1,1,NULL), -- Burnished Leather -> Burnished Leather
(171690,0,108257,100,0,1,0,1,1,NULL), -- Truesteel Ingot -> Truesteel Ingot
(171713,0,110611,100,0,1,0,1,1,NULL), -- Burnished Leather -> Burnished Leather
(171718,0,108257,100,0,1,0,1,1,NULL), -- Truesteel Ingot -> Truesteel Ingot
(172539,0,111603,100,0,1,0,1,1,NULL), -- Antiseptic Bandage -> Antiseptic Bandage
(172540,0,109223,100,0,1,0,1,1,NULL), -- Healing Tonic -> Healing Tonic
(172541,0,116979,100,0,1,0,1,1,NULL), -- Blackwater Anti-Venom -> Blackwater Anti-Venom
(172542,0,116981,100,0,1,0,1,1,NULL), -- Fire Ammonite Oil -> Fire Ammonite Oil
(173978,0,111457,100,0,1,0,1,1,NULL), -- Feast of Blood -> Feast of Blood
(173979,0,111458,100,0,1,0,1,1,NULL), -- Feast of the Waters -> Feast of the Waters
(178240,0,112377,100,0,1,0,10,10,NULL), -- War Paints -> War Paints
(178241,0,113588,100,0,1,0,1,1,NULL), -- Temporal Crystal -> Temporal Crystal
(178242,0,111366,100,0,1,0,10,10,NULL), -- Gearspring Parts -> Gearspring Parts
(180757,0,122344,100,0,1,0,1,1,NULL), -- Salty Squid Roll -> Salty Squid Roll
(180758,0,122345,100,0,1,0,1,1,NULL), -- Pickled Eel -> Pickled Eel
(180759,0,122346,100,0,1,0,1,1,NULL), -- Jumbo Sea Dog -> Jumbo Sea Dog
(180760,0,122347,100,0,1,0,1,1,NULL), -- Whiptail Fillet -> Whiptail Fillet
(180761,0,122348,100,0,1,0,1,1,NULL), -- Buttered Sturgeon -> Buttered Sturgeon
(180762,0,122343,100,0,1,0,1,1,NULL), -- Sleeper Sushi -> Sleeper Sushi
(188297,0,127834,100,0,1,0,1,1,NULL), -- Ancient Healing Potion -> Ancient Healing Potion
(188299,0,127834,100,0,1,0,1,1,NULL), -- Ancient Healing Potion -> Ancient Healing Potion
(188301,0,127835,100,0,1,0,1,1,NULL), -- Ancient Mana Potion -> Ancient Mana Potion
(188302,0,127835,100,0,1,0,1,1,NULL), -- Ancient Mana Potion -> Ancient Mana Potion
(188304,0,127836,100,0,1,0,1,1,NULL), -- Ancient Rejuvenation Potion -> Ancient Rejuvenation Potion
(188305,0,127836,100,0,1,0,1,1,NULL), -- Ancient Rejuvenation Potion -> Ancient Rejuvenation Potion
(188307,0,127837,100,0,1,0,1,1,NULL), -- Draught of Raw Magic -> Draught of Raw Magic
(188308,0,127837,100,0,1,0,1,1,NULL), -- Draught of Raw Magic -> Draught of Raw Magic
(188310,0,127838,100,0,1,0,1,1,NULL), -- Sylvan Elixir -> Sylvan Elixir
(188311,0,127838,100,0,1,0,1,1,NULL), -- Sylvan Elixir -> Sylvan Elixir
(188313,0,127839,100,0,1,0,1,1,NULL), -- Avalanche Elixir -> Avalanche Elixir
(188314,0,127839,100,0,1,0,1,1,NULL), -- Avalanche Elixir -> Avalanche Elixir
(188316,0,127840,100,0,1,0,1,1,NULL), -- Skaggldrynk -> Skaggldrynk
(188317,0,127840,100,0,1,0,1,1,NULL), -- Skaggldrynk -> Skaggldrynk
(188319,0,127841,100,0,1,0,1,1,NULL), -- Skystep Potion -> Skystep Potion
(188320,0,127841,100,0,1,0,1,1,NULL), -- Skystep Potion -> Skystep Potion
(188322,0,127842,100,0,1,0,1,1,NULL), -- Infernal Alchemist Stone -> Infernal Alchemist Stone
(188323,0,127842,100,0,1,0,1,1,NULL), -- Infernal Alchemist Stone -> Infernal Alchemist Stone
(188325,0,127843,100,0,1,0,1,1,NULL), -- Potion of Deadly Grace -> Potion of Deadly Grace
(188326,0,127843,100,0,1,0,1,1,NULL), -- Potion of Deadly Grace -> Potion of Deadly Grace
(188328,0,127844,100,0,1,0,1,1,NULL), -- Potion of the Old War -> Potion of the Old War
(188329,0,127844,100,0,1,0,1,1,NULL), -- Potion of the Old War -> Potion of the Old War
(188331,0,127845,100,0,1,0,1,1,NULL), -- Unbending Potion -> Unbending Potion
(188332,0,127845,100,0,1,0,1,1,NULL), -- Unbending Potion -> Unbending Potion
(188334,0,127846,100,0,1,0,1,1,NULL), -- Leytorrent Potion -> Leytorrent Potion
(188335,0,127846,100,0,1,0,1,1,NULL), -- Leytorrent Potion -> Leytorrent Potion
(188337,0,127847,100,0,1,0,1,1,NULL), -- Flask of the Whispered Pact -> Flask of the Whispered Pact
(188338,0,127847,100,0,1,0,1,1,NULL), -- Flask of the Whispered Pact -> Flask of the Whispered Pact
(188340,0,127848,100,0,1,0,1,1,NULL), -- Flask of the Seventh Demon -> Flask of the Seventh Demon
(188341,0,127848,100,0,1,0,1,1,NULL), -- Flask of the Seventh Demon -> Flask of the Seventh Demon
(188343,0,127849,100,0,1,0,1,1,NULL), -- Flask of the Countless Armies -> Flask of the Countless Armies
(188344,0,127849,100,0,1,0,1,1,NULL), -- Flask of the Countless Armies -> Flask of the Countless Armies
(188346,0,127850,100,0,1,0,1,1,NULL), -- Flask of Ten Thousand Scars -> Flask of Ten Thousand Scars
(188347,0,127850,100,0,1,0,1,1,NULL), -- Flask of Ten Thousand Scars -> Flask of Ten Thousand Scars
(188349,0,127851,100,0,1,0,1,1,NULL), -- Spirit Cauldron -> Spirit Cauldron
(188350,0,127851,100,0,1,0,1,1,NULL), -- Spirit Cauldron -> Spirit Cauldron
(191659,0,128712,100,0,1,0,1,1,NULL), -- Darkmoon Card of the Legion -> Darkmoon Card of the Legion
(192859,0,128712,100,0,1,0,1,1,NULL), -- Darkmoon Card of the Legion -> Darkmoon Card of the Legion
(192890,0,128712,100,0,1,0,1,1,NULL), -- Darkmoon Card of the Legion -> Darkmoon Card of the Legion
(247619,0,151608,100,0,1,0,1,1,NULL), -- Lightblood Elixir -> Lightblood Elixir
(247620,0,151608,100,0,1,0,1,1,NULL), -- Lightblood Elixir -> Lightblood Elixir
(247688,0,151609,100,0,1,0,1,1,NULL), -- Tears of the Naaru -> Tears of the Naaru
(247690,0,151609,100,0,1,0,1,1,NULL), -- Tears of the Naaru -> Tears of the Naaru
(247694,0,151607,100,0,1,0,1,1,NULL), -- Astral Alchemist Stone -> Astral Alchemist Stone
(247695,0,151607,100,0,1,0,1,1,NULL), -- Astral Alchemist Stone -> Astral Alchemist Stone
(251646,0,152615,100,0,1,0,1,1,NULL); -- Astral Healing Potion -> Astral Healing Potion
