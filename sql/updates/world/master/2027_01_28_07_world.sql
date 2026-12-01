-- 372 vendor rows carry one of six PlayerConditionID values that do not exist in 7.3.5.26972 PlayerCondition.db2 and
-- have no `conditions` rows either, so ObjectMgr::IsVendorItemValid dropped the item: Tini Smalls 58152, Grex
-- Brainboiler 40209, Krixel Pinchwhistle 23396, Leeni "Smiley" Smalls 54648 and others sold (almost) nothing.
-- The items themselves are valid 7.3.5 items; only the condition comes from a later build. Clear it.
UPDATE `npc_vendor` SET `PlayerConditionID` = 0 WHERE `PlayerConditionID` IN (5201, 12249, 12250, 13632, 13633, 19985);
