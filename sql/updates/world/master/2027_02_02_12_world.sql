-- Battle Pay: Warlord's Deathwheel in the shop (Horde only), and faction limits for four custom products.
--
-- CUSTOM CONTENT at the explicit wish of the server owner, like 2027_02_02_10: the mount was never sold. It was given
-- to Horde characters that logged in during the "Azeroth Choppers" promotion in 2014 and could not be obtained
-- afterwards (client data: Mount 651, "Achievement: Warlord's Deathwheel, Feats of Strength", item 116788, display
-- 60208, icon from Item.IconFileDataID). The item itself carries no faction restriction in the client data, so the
-- limit is the product's Team = 2. Its Alliance counterpart, Champion's Treadblade, is sold in game by Paulie in
-- Stormwind and is not added.

DELETE FROM `battlepay_shop_entry` WHERE `EntryID` = 1317;
DELETE FROM `battlepay_product_item` WHERE `ID` = 1317;
DELETE FROM `battlepay_product` WHERE `ProductID` = 1317;
DELETE FROM `battlepay_display_info_visuals` WHERE `DisplayInfoId` = 1317;
DELETE FROM `battlepay_display_info` WHERE `DisplayInfoId` = 1317;

INSERT INTO `battlepay_display_info` (`DisplayInfoId`, `FileDataID`, `Name1`, `Name3`) VALUES
(1317, 1044798, 'Warlord''s Deathwheel', '');

INSERT INTO `battlepay_product` (`ProductID`, `Type`, `WebsiteType`, `DisplayInfoID`, `ShopPointsPrice`, `Team`) VALUES
(1317, 0, 21, 1317, 25, 2);

INSERT INTO `battlepay_product_item` (`ID`, `ProductID`, `ItemID`, `Quantity`) VALUES
(1317, 1317, 116788, 1);

INSERT INTO `battlepay_display_info_visuals` (`DisplayInfoId`, `DisplayId`, `VisualId`, `ProductName`) VALUES
(1317, 60208, 10, 'Warlord''s Deathwheel');

INSERT INTO `battlepay_shop_entry` (`EntryID`, `GroupID`, `ProductID`, `Ordering`, `DisplayInfoID`) VALUES
(1317, 1, 1317, 60, 1317);

-- Faction limits for products of 2027_02_02_10 whose items carry none, taken from the client data:
--   Stormwind Skychaser   - Mount PlayerCondition 20068, Alliance races only
--   Orgrimmar Interceptor - PlayerCondition 20069, Horde races only
--   Knight-Captain Murky  - BattlePetSpecies flag 0x200, Alliance only
--   Legionnaire Murky     - BattlePetSpecies flag 0x100, Horde only
-- Nothing to set for the two Moonkin Hatchlings, Spectral Gryphon / Spectral Wind Rider and the four movie replica
-- weapons: their items carry the faction flag or the allowable races themselves, which the server now checks.
UPDATE `battlepay_product` SET `Team` = 1 WHERE `ProductID` IN (1231, 1291);
UPDATE `battlepay_product` SET `Team` = 2 WHERE `ProductID` IN (1232, 1290);
