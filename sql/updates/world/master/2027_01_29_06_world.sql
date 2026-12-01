-- Loot rows that point at items which do not exist in 7.3.5.26972.
--
-- Startup error: "Table '<loot table>' Entry N ItemType 0 Item N: item does not exist - skipped" for creature, gameobject,
-- item and reference loot. This removes the 7 rows whose item is not in the client at all; the disenchant rows are
-- handled in 2027_01_29_05_world.sql. The rows whose item is still in Item.db2 but has no ItemSparse record are kept:
-- those items exist and only miss their hotfixes.item_sparse data.
-- The rows are already skipped when the tables load, so removing them changes no drop.
--
-- Checked for every item id: not in Item.db2, not in ItemSparse.db2 of build 26972 and not in hotfixes.item_sparse
-- (items removed from the game before Legion): 1375, 5397, 7146, 9293, 11098, 12537, 14480.

DELETE FROM `gameobject_loot_template` WHERE `ItemType`=0 AND (`Entry`,`Item`) IN ((2032,9293),(2032,11098),(2882,5397),(4668,7146),(49253,12537));
DELETE FROM `reference_loot_template` WHERE `ItemType`=0 AND (`Entry`,`Item`) IN ((10100,1375),(24709,14480));
