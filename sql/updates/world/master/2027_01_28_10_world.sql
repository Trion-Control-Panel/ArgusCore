-- Vendor rows selling items from later expansions: the item id is above the highest item of 7.3.5.26972 (157831), so
-- it cannot exist in this client; the loader skipped each row with an error.
DELETE FROM `npc_vendor` WHERE `type` = 1 AND `item` > 157831;
