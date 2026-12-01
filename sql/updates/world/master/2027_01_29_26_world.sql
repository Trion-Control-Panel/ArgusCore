-- creature_template: vendor NPCs whose npcflag lacks UNIT_NPC_FLAG_VENDOR (128).
--
-- Startup log: "Table `(game_event_)npc_vendor` has data for creature template (Entry: N) without vendor flag,
-- ignore" (30 lines, 30 creatures). The item list of the creature is dropped and the NPC cannot sell anything.
--
-- Source: npcflag of the AshamaneCore and DestinyCore 7.3.5 dumps (they agree on all of them). The bits the dumps
-- have and we lack are OR-ed in, so vendor (128) comes with gossip (1) / repair (4096) / vendor subtype bits where
-- the dumps have them; nothing we already have is removed.
--   * 132960 Battle Alchemist Broadoak and 133056 Xander Silberman: the 7.3.5 dumps have npcflag 0 for them; wowhead
--     lists 133056 as "Added in patch 7.3.5.25632", all 7 items they sell exist in 7.3.5 (Item / ItemSparse /
--     ItemExtendedCost 6181, 6182) and TrinityCore master has npcflag 128. Only 128 is added.
-- NOT changed (2 of the 30): 33238 Argent Squire and 33239 Argent Gruntling. The retail template has npcflag 1;
--   the pet becomes a vendor only while the Argent Pony Bridle option is active (ScriptName
--   npc_argent_squire_gruntling), so a permanent vendor flag would change gameplay. Their 2 log lines stay until
--   the loader accepts script-driven vendors.
-- Rows: 28 updated.
-- Validation: all entries exist; every one of them has npc_vendor rows; dry run in a rolled-back transaction.

UPDATE `creature_template` SET `npcflag` = `npcflag` | 128 WHERE `entry` = 18990; -- Burko <First Aid Trainer>: 80 -> 208, 7.3.5 dumps 208
UPDATE `creature_template` SET `npcflag` = `npcflag` | 128 WHERE `entry` = 52497; -- Spanky <Mask Vendor>: 0 -> 128, 7.3.5 dumps 128
UPDATE `creature_template` SET `npcflag` = `npcflag` | 128 WHERE `entry` = 53702; -- Stymie <Wand Vendor>: 0 -> 128, 7.3.5 dumps 128
UPDATE `creature_template` SET `npcflag` = `npcflag` | 128 WHERE `entry` = 53728; -- Dorothy <Candy & Toy Vendor>: 0 -> 128, 7.3.5 dumps 128
UPDATE `creature_template` SET `npcflag` = `npcflag` | 128 WHERE `entry` = 53756; -- Darla <Wand Vendor>: 0 -> 128, 7.3.5 dumps 128
UPDATE `creature_template` SET `npcflag` = `npcflag` | 128 WHERE `entry` = 53757; -- Chub <Candy & Toy Vendor>: 0 -> 128, 7.3.5 dumps 128
UPDATE `creature_template` SET `npcflag` = `npcflag` | 128 WHERE `entry` = 53760; -- Farina <Mask Vendor>: 0 -> 128, 7.3.5 dumps 128
UPDATE `creature_template` SET `npcflag` = `npcflag` | 128 WHERE `entry` = 55103; -- Galissa Sundew <Fishing Prizes>: 0 -> 128, 7.3.5 dumps 128
UPDATE `creature_template` SET `npcflag` = `npcflag` | 4224 WHERE `entry` = 73701; -- Rory MacDuff <Blacksmith of Clan MacDuff>: 0 -> 4224, 7.3.5 dumps 4224
UPDATE `creature_template` SET `npcflag` = `npcflag` | 129 WHERE `entry` = 78564; -- Sergeant Crowler <Garrison Quartermaster>: 2 -> 131, 7.3.5 dumps 131
UPDATE `creature_template` SET `npcflag` = `npcflag` | 129 WHERE `entry` = 78568; -- Thaelin Darkanvil <Repairs>: 2 -> 131, 7.3.5 dumps 131
UPDATE `creature_template` SET `npcflag` = `npcflag` | 128 WHERE `entry` = 80159; -- Arsenio Zerep <Cook>: 2 -> 130, 7.3.5 dumps 130
UPDATE `creature_template` SET `npcflag` = `npcflag` | 128 WHERE `entry` = 80998; -- Taarvos <Merchant>: 0 -> 128, 7.3.5 dumps 128
UPDATE `creature_template` SET `npcflag` = `npcflag` | 4224 WHERE `entry` = 81346; -- Provisioner Hanfa <General Goods & Repairs>: 0 -> 4224, 7.3.5 dumps 4224
UPDATE `creature_template` SET `npcflag` = `npcflag` | 4224 WHERE `entry` = 81347; -- Sammy Schrimsher <Repairs & Facilities>: 0 -> 4224, 7.3.5 dumps 4224
UPDATE `creature_template` SET `npcflag` = `npcflag` | 4224 WHERE `entry` = 81348; -- Rachelle Black <Blacksmith>: 0 -> 4224, 7.3.5 dumps 4224
UPDATE `creature_template` SET `npcflag` = `npcflag` | 128 WHERE `entry` = 82386; -- Elisa Vanning <Merchant>: 0 -> 128, 7.3.5 dumps 128
UPDATE `creature_template` SET `npcflag` = `npcflag` | 128 WHERE `entry` = 84246; -- Ashley Zerep <Primal Trader>: 0 -> 128, 7.3.5 dumps 128
UPDATE `creature_template` SET `npcflag` = `npcflag` | 640 WHERE `entry` = 96999; -- Susana Averoy <General Goods>: 0 -> 640, 7.3.5 dumps 640
UPDATE `creature_template` SET `npcflag` = `npcflag` | 129 WHERE `entry` = 97004; -- "Red" Jack Findle <Trade Supplies>: 0 -> 129, 7.3.5 dumps 129
UPDATE `creature_template` SET `npcflag` = `npcflag` | 128 WHERE `entry` = 108138; -- Rebecca Laughlin <Tabard Designer>: 0 -> 128, 7.3.5 dumps 128
UPDATE `creature_template` SET `npcflag` = `npcflag` | 128 WHERE `entry` = 108533; -- Lenny "Fingers" McCoy: 0 -> 128, 7.3.5 dumps 128
UPDATE `creature_template` SET `npcflag` = `npcflag` | 128 WHERE `entry` = 108586; -- Len-Shu: 0 -> 128, 7.3.5 dumps 128
UPDATE `creature_template` SET `npcflag` = `npcflag` | 128 WHERE `entry` = 109685; -- Pippi <Pet Vendor>: 0 -> 128, 7.3.5 dumps 128
UPDATE `creature_template` SET `npcflag` = `npcflag` | 128 WHERE `entry` = 109688; -- Woim <Pet Vendor>: 0 -> 128, 7.3.5 dumps 128
UPDATE `creature_template` SET `npcflag` = `npcflag` | 66177 WHERE `entry` = 123395; -- High Priestess Ishanah <Innkeeper>: 0 -> 66177, 7.3.5 dumps 66177
UPDATE `creature_template` SET `npcflag` = `npcflag` | 128 WHERE `entry` = 132960; -- Battle Alchemist Broadoak: 0 -> 128, TC master (later build) 128
UPDATE `creature_template` SET `npcflag` = `npcflag` | 128 WHERE `entry` = 133056; -- Xander Silberman <Battle Alchemist>: 0 -> 128, TC master (later build) 128
