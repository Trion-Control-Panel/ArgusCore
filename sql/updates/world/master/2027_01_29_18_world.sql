-- gameobject_loot_template: the loot of 6 spawned chests was stored under the chest's own entry, while the template
-- (sniffed, Data1 chestLoot / Data30 chestPersonalLoot) points at Blizzard's loot id. The loader therefore reported both
-- "Entry <loot id> does not exist but it is used by Gameobject <entry>" and "Entry <entry> isn't gameobject entry and
-- not referenced from loot, and thus useless", and the chests were empty:
--   Argent Crusade Tribute Chest 195665 -> 27435, 195666 -> 27434, 195667 -> 27433, 195668 -> 27432, 195672 -> 27519
--   (Trial of the Crusader, map 649) and White Murloc Egg 244447 -> 62019.
-- The existing rows are moved to the id the template uses (21 + 1 rows). Checked: no row exists under the target ids,
-- no other template uses the old ids as loot id, and `conditions` has no gameobject-loot rows (source type 4) for them.
UPDATE `gameobject_loot_template` SET `Entry` = 27435 WHERE `Entry` = 195665;
UPDATE `gameobject_loot_template` SET `Entry` = 27434 WHERE `Entry` = 195666;
UPDATE `gameobject_loot_template` SET `Entry` = 27433 WHERE `Entry` = 195667;
UPDATE `gameobject_loot_template` SET `Entry` = 27432 WHERE `Entry` = 195668;
UPDATE `gameobject_loot_template` SET `Entry` = 27519 WHERE `Entry` = 195672;
UPDATE `gameobject_loot_template` SET `Entry` = 62019 WHERE `Entry` = 244447;
