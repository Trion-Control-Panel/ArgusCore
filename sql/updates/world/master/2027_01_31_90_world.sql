-- instance_template: rows for the 11 Legion dungeon and raid maps that had none.
--
-- What was wrong: Neltharion's Lair (1458), Darkheart Thicket (1466), Halls of Valor (1477), Vault of the Wardens (1493),
--   The Arcway (1516), The Nighthold (1530), Assault on Violet Hold (1544), Court of Stars (1571), Tomb of Sargeras
--   (1676), Cathedral of Eternal Night (1677) and Seat of the Triumvirate (1753) had no instance_template row.
-- Evidence that these are 7.3.5 instances, independent of the reference cores: all 11 maps are in Map.db2 7.3.5.26972 as
--   ExpansionID 6 with InstanceType 1 (dungeon) or 2 (raid) and have MapDifficulty.db2 rows. 11 of 11 confirmed by
--   client data, none left out.
-- `parent` is the map the instance is entered from. It is NOT copied from the references (AshamaneCore has 0 for most,
--   DestinyCore 1220 for most and 0 for 1530 / 1753); it is the Continent of the client's own exit location of each
--   instance in WorldSafeLocs.db2 (the PortLocID of our existing exit rows in areatrigger_teleport: 5103, 5343, 5099,
--   5104, 5472, 5708, 5446, 5607, 5890, 5892 on map 1220; 6112 "7.3 Argus Dungeon - Corpse Location" on map 1669).
--   Where a reference has a non-zero parent it agrees. Note: ObjectMgr::GetGoBackTrigger only reads `parent` when
--   Map.db2 CorpseMapID >= 0, which is -1 for all 11 maps, so the value changes no behaviour today.
-- `script` is empty: this core has no instance script for any of the 11 maps (src/server/scripts has Legion instance
--   scripts only for 1456, 1492, 1501, 1520, 1648, 1651 and 1712, whose rows exist). The script names the references
--   use (instance_neltharions_lair, instance_tomb_of_sargeras, ...) are not registered here and would log an error.
-- Rows: 11. Existing rows are not touched (the 7 Legion rows we have keep parent 0 - reported, not changed).

DELETE FROM `instance_template` WHERE `map` IN (1458, 1466, 1477, 1493, 1516, 1530, 1544, 1571, 1676, 1677, 1753);
INSERT INTO `instance_template` (`map`, `parent`, `script`) VALUES
(1458, 1220, ''), -- Neltharion's Lair
(1466, 1220, ''), -- Darkheart Thicket
(1477, 1220, ''), -- Halls of Valor
(1493, 1220, ''), -- Vault of the Wardens
(1516, 1220, ''), -- The Arcway
(1530, 1220, ''), -- The Nighthold
(1544, 1220, ''), -- Assault on Violet Hold
(1571, 1220, ''), -- Court of Stars
(1676, 1220, ''), -- Tomb of Sargeras
(1677, 1220, ''), -- Cathedral of Eternal Night
(1753, 1669, ''); -- Seat of the Triumvirate
