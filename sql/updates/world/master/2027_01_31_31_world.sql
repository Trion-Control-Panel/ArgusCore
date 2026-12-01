-- gameobject_loot_template: loot of the Legion herb and ore nodes (18 loot ids, 98 rows)
--
-- What was wrong: the Legion gathering nodes had no spawns and no loot. The spawn imports of this series add the nodes; their
--   templates (ours are sniffed, type GATHERING_NODE) point at loot ids that have no rows, so a gathered node would be empty.
-- Source: `gameobject_loot_template` of the AshamaneCore world dump (identical in DestinyCore). Both cores number the loot by the
--   node entry; here the rows are keyed by the sniffed loot id of our template (gameobject_template.Data1):
--   62227 = Foxflower (241641)
--   60553 = Leystone Deposit (241726)
--   60585 = Felslate Deposit (241743)
--   62214 = Aethril (244774)
--   62218 = Dreamleaf (244775)
--   62222 = Dreamleaf (244776)
--   62231 = Fjarnskaggl (244777)
--   62237 = Starlight Rose (244778)
--   68513 = Rich Leystone Deposit (245324)
--   68514 = Rich Felslate Deposit (245325)
--   60576 = Leystone Seam (253280)
--   60590 = Felslate Seam (255344)
--   75344 = Empyrium Deposit (272768)
--   75347 = Rich Empyrium Deposit (272778)
--   75352 = Empyrium Seam (272780)
--   75356 = Astral Glory (272782)
--   75434 = Fel-Encrusted Herb (273052)
--   75435 = Fel-Encrusted Herb Cluster (273053)
-- Evidence: the nodes are sniffed 7.x spawns (see the spawn files); every item exists in Item.db2 7.3.5.26972 and each node's main
--   item is the ore / herb the node is named after. The drop chances are the reference cores' estimates, they cannot be sniffed.
-- Not imported: the loot of the Argus reward caches (Eredar War Supplies, Legion War Supplies, Ancient Eredar Cache: 12 loot ids of
--   39-48 rows each) - large hand-made tables that cannot be confirmed; fishing schools (the references have no loot for them).
-- Validation: none of these loot ids had rows before; no reference loot is used (reference column 0 everywhere).
-- Column mapping (reference -> ours): Entry -> our loot id; Item copied with ItemType 0 (item; the reference Reference column is 0 in all
--   rows); Chance, QuestRequired, LootMode, GroupId, MinCount, MaxCount copied; Comment = node name (empty in the reference).

DELETE FROM `gameobject_loot_template` WHERE `Entry` IN (62227,60553,60585,62214,62218,62222,62231,62237,68513,68514,60576,60590,75344,75347,75352,75356,75434,75435);
INSERT INTO `gameobject_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES
(62227,0,124103,100,0,1,0,1,3,'Foxflower'),
(62227,0,124124,2,0,1,0,1,1,'Foxflower'),
(62227,0,128304,83,0,1,0,1,5,'Foxflower'),
(62227,0,129119,3,0,1,0,1,1,'Foxflower'),
(62227,0,129137,0.397575,0,1,0,1,1,'Foxflower'),
(62227,0,129286,0.44281,0,1,0,1,1,'Foxflower'),
(60553,0,123918,100,0,1,0,1,2,'Leystone Deposit'),
(60553,0,124124,2,0,1,0,1,1,'Leystone Deposit'),
(60553,0,124489,0.45409,0,1,0,1,1,'Leystone Deposit'),
(60553,0,124492,0.231072,0,1,0,1,1,'Leystone Deposit'),
(60553,0,128769,3,0,1,0,1,3,'Leystone Deposit'),
(60585,0,123919,100,0,1,0,1,2,'Felslate Deposit'),
(60585,0,124124,0.268329,0,1,0,1,1,'Felslate Deposit'),
(60585,0,124496,1,0,1,0,1,1,'Felslate Deposit'),
(60585,0,124499,0.347893,0,1,0,1,1,'Felslate Deposit'),
(62214,0,124101,100,0,1,0,1,3,'Aethril'),
(62214,0,124124,3,0,1,0,1,1,'Aethril'),
(62214,0,128304,82,0,1,0,1,5,'Aethril'),
(62214,0,129117,1,0,1,0,1,1,'Aethril'),
(62214,0,129128,2,0,1,0,1,1,'Aethril'),
(62214,0,129131,2,0,1,0,1,1,'Aethril'),
(62214,0,129135,1,0,1,0,1,1,'Aethril'),
(62214,0,129284,1,0,1,0,1,1,'Aethril'),
(62218,0,124102,100,0,1,0,1,3,'Dreamleaf'),
(62218,0,124124,3,0,1,0,1,1,'Dreamleaf'),
(62218,0,128304,82,0,1,0,1,5,'Dreamleaf'),
(62218,0,129118,1,0,1,0,1,1,'Dreamleaf'),
(62218,0,129150,20,0,1,0,1,1,'Dreamleaf'),
(62218,0,129285,1,0,1,0,1,1,'Dreamleaf'),
(62222,0,124102,100,0,1,0,1,3,'Dreamleaf'),
(62222,0,124124,2,0,1,0,1,1,'Dreamleaf'),
(62222,0,128304,80,0,1,0,1,5,'Dreamleaf'),
(62222,0,129118,1,0,1,0,1,1,'Dreamleaf'),
(62222,0,129136,1,0,1,0,1,1,'Dreamleaf'),
(62222,0,129151,13,0,1,0,1,1,'Dreamleaf'),
(62222,0,129285,0.496002,0,1,0,1,1,'Dreamleaf'),
(62231,0,124104,100,0,1,0,1,3,'Fjarnskaggl'),
(62231,0,124124,3,0,1,0,1,1,'Fjarnskaggl'),
(62231,0,128304,82,0,1,0,1,5,'Fjarnskaggl'),
(62231,0,129120,2,0,1,0,1,1,'Fjarnskaggl'),
(62231,0,129138,1,0,1,0,1,1,'Fjarnskaggl'),
(62231,0,129287,1,0,1,0,1,1,'Fjarnskaggl'),
(62237,0,124124,3.89322,0,1,0,1,1,'Starlight Rose'),
(62237,0,124105,69.8248,0,1,0,1,1,'Starlight Rose'),
(62237,0,129288,0.706574,0,1,0,1,1,'Starlight Rose'),
(62237,0,129158,28,0,1,0,1,1,'Starlight Rose'),
(62237,0,129140,0.367607,0,1,0,1,1,'Starlight Rose'),
(62237,0,129121,2.10025,0,1,0,1,1,'Starlight Rose'),
(68513,0,123918,100,0,1,0,1,2,'Rich Leystone Deposit'),
(68513,0,124124,4,0,1,0,1,1,'Rich Leystone Deposit'),
(68513,0,124489,1,0,1,0,1,1,'Rich Leystone Deposit'),
(68513,0,124492,1,0,1,0,1,1,'Rich Leystone Deposit'),
(68513,0,128769,3,0,1,0,1,3,'Rich Leystone Deposit'),
(68514,0,123919,100,0,1,0,1,2,'Rich Felslate Deposit'),
(68514,0,124124,1,0,1,0,1,1,'Rich Felslate Deposit'),
(68514,0,124496,2,0,1,0,1,1,'Rich Felslate Deposit'),
(68514,0,124499,0.388758,0,1,0,1,1,'Rich Felslate Deposit'),
(60576,0,123918,100,0,1,0,2,6,'Leystone Seam'),
(60576,0,124124,5,0,1,0,1,1,'Leystone Seam'),
(60576,0,124490,3,0,1,0,1,1,'Leystone Seam'),
(60576,0,124493,1,0,1,0,1,1,'Leystone Seam'),
(60576,0,128769,2,0,1,0,1,4,'Leystone Seam'),
(60590,0,123919,100,0,1,0,3,6,'Felslate Seam'),
(60590,0,124124,7,0,1,0,1,1,'Felslate Seam'),
(60590,0,124497,4,0,1,0,1,1,'Felslate Seam'),
(60590,0,124500,3,0,1,0,1,1,'Felslate Seam'),
(60590,0,132199,0.000298546,0,1,0,1,1,'Felslate Seam'),
(60590,0,132204,0.000298546,0,1,0,6,6,'Felslate Seam'),
(75344,0,151564,100,0,1,0,1,2,'Empyrium Deposit'),
(75344,0,151568,4,0,1,0,1,1,'Empyrium Deposit'),
(75344,0,151860,2,0,1,0,1,1,'Empyrium Deposit'),
(75344,0,151861,1,0,1,0,1,1,'Empyrium Deposit'),
(75344,0,151862,0.233456,0,1,0,1,1,'Empyrium Deposit'),
(75347,0,151564,100,0,1,0,1,2,'Rich Empyrium Deposit'),
(75347,0,151568,9,0,1,0,1,1,'Rich Empyrium Deposit'),
(75347,0,151860,1,0,1,0,1,1,'Rich Empyrium Deposit'),
(75347,0,151861,1,0,1,0,1,1,'Rich Empyrium Deposit'),
(75347,0,151862,0.269344,0,1,0,1,1,'Rich Empyrium Deposit'),
(75352,0,151564,100,0,1,0,1,6,'Empyrium Seam'),
(75352,0,151568,3,0,1,0,1,1,'Empyrium Seam'),
(75352,0,151863,5,0,1,0,1,1,'Empyrium Seam'),
(75352,0,151864,1,0,1,0,1,1,'Empyrium Seam'),
(75352,0,151865,0.265379,0,1,0,1,1,'Empyrium Seam'),
(75356,0,151565,100,0,1,0,1,3,'Astral Glory'),
(75356,0,151568,7,0,1,0,1,1,'Astral Glory'),
(75356,0,151857,1,0,1,0,1,1,'Astral Glory'),
(75356,0,151858,0.378933,0,1,0,1,1,'Astral Glory'),
(75356,0,153045,0.299989,0,1,0,1,1,'Astral Glory'),
(75434,0,151565,100,0,1,0,1,3,'Fel-Encrusted Herb'),
(75434,0,151568,5,0,1,0,1,1,'Fel-Encrusted Herb'),
(75434,0,151856,2,0,1,0,1,1,'Fel-Encrusted Herb'),
(75434,0,151857,1,0,1,0,1,1,'Fel-Encrusted Herb'),
(75434,0,151858,0.279807,0,1,0,1,1,'Fel-Encrusted Herb'),
(75435,0,151565,100,0,1,0,1,3,'Fel-Encrusted Herb Cluster'),
(75435,0,151568,9,0,1,0,1,1,'Fel-Encrusted Herb Cluster'),
(75435,0,151856,1,0,1,0,1,1,'Fel-Encrusted Herb Cluster'),
(75435,0,151857,1,0,1,0,1,1,'Fel-Encrusted Herb Cluster'),
(75435,0,151858,0.218902,0,1,0,1,1,'Fel-Encrusted Herb Cluster');
