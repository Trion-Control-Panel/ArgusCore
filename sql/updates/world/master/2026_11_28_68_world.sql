-- Legion class hall world data.

-- The class hall order (CharShipment) a gossip option of type 28 (shipment crafter) offers.
DROP PROCEDURE IF EXISTS gossip_menu_option_addon_char_shipment_2026_11_28_68;
DELIMITER ;;
CREATE PROCEDURE gossip_menu_option_addon_char_shipment_2026_11_28_68() BEGIN
  IF NOT EXISTS (SELECT * FROM `information_schema`.`columns` WHERE `table_schema`=SCHEMA() AND `table_name`='gossip_menu_option_addon' AND `column_name`='CharShipmentID') THEN
    ALTER TABLE `gossip_menu_option_addon` ADD COLUMN `CharShipmentID` INT DEFAULT NULL AFTER `GarrTalentTreeID`;
  END IF;
END;;
DELIMITER ;
CALL gossip_menu_option_addon_char_shipment_2026_11_28_68();
DROP PROCEDURE IF EXISTS gossip_menu_option_addon_char_shipment_2026_11_28_68;

-- What a class hall mission gives when it succeeds and its chest is opened: items, currencies, and money as CurrencyID 0
-- with the amount in copper. Every row of a mission is given; Overmax rows are the bonus, given when the team's chance
-- over 100% wins the bonus roll. The client data has no mission rewards: the rows are content.
CREATE TABLE IF NOT EXISTS `class_hall_mission_reward` (
  `MissionID` int unsigned NOT NULL,
  `Overmax` tinyint unsigned NOT NULL DEFAULT '0',
  `Idx` tinyint unsigned NOT NULL,
  `ItemID` int unsigned NOT NULL DEFAULT '0',
  `ItemQuantity` int unsigned NOT NULL DEFAULT '0',
  `CurrencyID` int unsigned NOT NULL DEFAULT '0',
  `CurrencyQuantity` int unsigned NOT NULL DEFAULT '0',
  `VerifiedBuild` int NOT NULL DEFAULT '0',
  PRIMARY KEY (`MissionID`,`Overmax`,`Idx`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci COMMENT='Legion class hall mission rewards';
