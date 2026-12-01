-- npc_vendor: three limited-stock items without a restock time, and one item 7.3.5 does not have.
--
-- 1. Startup log: "Table `(game_event_)npc_vendor` has `maxcount` (N) for item N of vendor (Entry: N) but
--    `incrtime`=0, ignore" (3 lines). The row is dropped, so the vendor does not sell the recipe at all:
--      12022 Lorelae Wintersong  14483 Pattern: Felcloth Pants, 16224 Formula: Enchant Cloak - Superior Defense
--      56069 Tatia Brine         6533 Aquadynamic Fish Attractor
--    The rows came from a later-build sniff (VerifiedBuild 47213); a sniff shows the stock, not the restock time.
--    Source: AshamaneCore and DestinyCore 7.3.5 dumps have incrtime 3600 for all three (the 4.3.4 TDB has 2400 /
--    7200 for Lorelae's two). The restock time cannot be sniffed, so 3600 is the reference value, not a measured one.
--    3 rows updated.
-- 2. Startup log: "Table `(game_event_)npc_vendor` for Vendor (Entry: 1291) have in item list non-existed item
--    (23349, type 1), ignore" (1 line). Item 23349 "Battleworn Shoes" has an Item.db2 row but no ItemSparse row in
--    7.3.5.26972 (neither in the client table nor in hotfixes.item_sparse), so it cannot be created or shown. The
--    vendor row carries VerifiedBuild 48001 (10.0.5) and neither 7.3.5 dump nor the 4.3.4 TDB sells it from Carla
--    Granger. Later-build data: 1 row deleted.
-- Validation: keys taken from the log; dry run in a rolled-back transaction.

UPDATE `npc_vendor` SET `incrtime` = 3600 WHERE `entry` = 12022 AND `item` IN (14483, 16224) AND `type` = 1 AND `maxcount` > 0 AND `incrtime` = 0;
UPDATE `npc_vendor` SET `incrtime` = 3600 WHERE `entry` = 56069 AND `item` = 6533 AND `type` = 1 AND `maxcount` > 0 AND `incrtime` = 0;

DELETE FROM `npc_vendor` WHERE `entry` = 1291 AND `item` = 23349 AND `type` = 1;
