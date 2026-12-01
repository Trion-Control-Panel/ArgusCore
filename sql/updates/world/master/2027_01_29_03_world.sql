-- milling_loot_template: loot of 20 herbs that had no rows.
--
-- Startup error: "Table 'milling_loot_template' Entry N does not exist but it is used by Item N".
--
-- Source: milling_loot_template of the AshamaneCore and DestinyCore 7.3.5 world dumps (identical for every entry),
-- converted from (Item, Reference) to (ItemType, Item).
-- Entries:
--   44299 Crinkly Grass, 72234 Green Tea Leaf, 72235 Silkweed, 72237 Rain Poppy, 79010 Snow Lily
--   79011 Fool's Cap, 89639 Desecrated Herb, 109124 Frostweed, 109125 Fireweed, 109126 Gorgrond Flytrap
--   109127 Starflower, 109128 Nagrand Arrowbloom, 109129 Talador Orchid, 124101 Aethril, 124102 Dreamleaf
--   124103 Foxflower, 124104 Fjarnskaggl, 124105 Starlight Rose, 124106 Felwort, 128304 Yseralline Seed
--
-- Validation: every entry is an item of ItemSparse.db2 7.3.5.26972 with no existing row in the table; every result
-- item is in Item.db2 and ItemSparse.db2; no group exceeds 100%.

DELETE FROM `milling_loot_template` WHERE `Entry` IN (44299,72234,72235,72237,79010,79011,89639,109124,109125,109126,109127,109128,109129,124101,124102,
    124103,124104,124105,124106,128304);

INSERT INTO `milling_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES
(44299,0,61979,100,0,1,0,1,1,NULL),(72234,0,79251,100,0,1,0,2,3,NULL),(72234,0,79253,25,0,1,0,1,3,NULL),(72235,0,79251,100,0,1,0,2,3,NULL),
(72235,0,79253,25,0,1,0,1,3,NULL),(72237,0,79251,100,0,1,0,2,3,NULL),(72237,0,79253,25,0,1,0,1,3,NULL),(79010,0,79251,100,0,1,0,2,3,NULL),
(79010,0,79253,25,0,1,0,1,3,NULL),(79011,0,79251,100,0,1,0,2,4,NULL),(79011,0,79253,50,0,1,0,1,3,NULL),(89639,0,79251,100,0,1,0,2,3,NULL),
(89639,0,79253,25,0,1,0,1,3,NULL),(109124,0,114931,100,0,1,0,2,2,NULL),(109125,0,114931,100,0,1,0,2,2,NULL),(109126,0,114931,100,0,1,0,2,2,NULL),
(109127,0,114931,100,0,1,0,2,2,NULL),(109128,0,114931,100,0,1,0,2,2,NULL),(109129,0,114931,100,0,1,0,2,2,NULL),(124101,0,129032,100,0,1,0,1,5,NULL),
(124101,0,129034,10,0,1,0,1,2,NULL),(124102,0,129032,100,0,1,0,1,5,NULL),(124102,0,129034,10,0,1,0,1,2,NULL),(124103,0,129032,100,0,1,0,1,5,NULL),
(124103,0,129034,10,0,1,0,1,2,NULL),(124104,0,129032,100,0,1,0,1,5,NULL),(124104,0,129034,10,0,1,0,1,2,NULL),(124105,0,129032,100,0,1,0,1,5,NULL),
(124105,0,129034,10,0,1,0,1,2,NULL),(124106,0,129032,100,0,1,0,1,5,NULL),(124106,0,129034,10,0,1,0,1,2,NULL),(128304,0,129032,100,0,1,0,1,5,NULL),
(128304,0,129034,10,0,1,0,1,2,NULL);
