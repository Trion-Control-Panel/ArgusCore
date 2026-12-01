-- Battle Pay: the invented shop catalogue.
--
-- The in-game shop is a real Legion feature (off by default: FeatureSystem.BpayStore.Enabled = 0), but the catalogue
-- seeded by 2026_08_13_13 - 2026_08_15_00 is this project's invention: Jeweled Onyx Panther for 500 "Shop Points",
-- Reins of the Grove Warden for 1000, 5 Snowballs for 50, in the tabs "Mounts" and "Toys". None of these offers
-- existed in the Legion shop and "Shop Points" is not a Legion currency.
-- BattlePayMgr loads every battlepay table with "if (result)" / "0 rows" branches and builds the product list by
-- iterating the loaded groups, so an empty catalogue starts cleanly and the shop opens with no tabs.
--
-- KEPT - exactly what the character boost needs: battlepay_product 200 and battlepay_display_info 200 ("Character
-- Boost"). A boost credit (auth.battlepay_pending_boost, `.battlepay grantboost`) names ProductID 200, and
-- BattlePayMgr::FillDistributionProduct only sends the credit's product when GetProduct(200) and its display info
-- resolve. Product 200 has no price, no item, no group and no shop entry, so it is never offered for sale.
-- Rows: 3 battlepay_shop_entry, 3 battlepay_product_item, 3 battlepay_product, 2 battlepay_product_group,
-- 2 battlepay_display_info_visuals, 3 battlepay_display_info deleted (the two locale tables are empty).
-- Validated with a rolled back dry run on the test database.

DELETE FROM `battlepay_shop_entry` WHERE `ProductID` IN (1, 2, 3);
DELETE FROM `battlepay_product_item` WHERE `ProductID` IN (1, 2, 3);
DELETE FROM `battlepay_product` WHERE `ProductID` IN (1, 2, 3);
DELETE FROM `battlepay_product_group_locales` WHERE `Id` IN (1, 10);
DELETE FROM `battlepay_product_group` WHERE `GroupID` IN (1, 10);
DELETE FROM `battlepay_display_info_visuals` WHERE `DisplayInfoId` IN (1, 2, 3);
DELETE FROM `battlepay_display_info_locales` WHERE `Id` IN (1, 2, 3);
DELETE FROM `battlepay_display_info` WHERE `DisplayInfoId` IN (1, 2, 3);
