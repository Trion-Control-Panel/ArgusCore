-- gameobject_addon flags. 0x1 (GAMEOBJECT_ADDON_FLAG_MAP_WIDE): the spawn is kept loaded and sent to every player on
-- its map who can see it (phasing and conditions source 32 still apply) wherever they are, like a transport, and the
-- range-based visibility passes never remove it from their client.
DROP PROCEDURE IF EXISTS gameobject_addon_flags_2026_11_30_15;
DELIMITER ;;
CREATE PROCEDURE gameobject_addon_flags_2026_11_30_15() BEGIN
  IF NOT EXISTS (SELECT * FROM `information_schema`.`columns` WHERE `table_schema`=SCHEMA() AND `table_name`='gameobject_addon' AND `column_name`='Flags') THEN
    ALTER TABLE `gameobject_addon` ADD COLUMN `Flags` INT UNSIGNED NOT NULL DEFAULT '0' AFTER `AIAnimKitID`;
  END IF;
END;;
DELIMITER ;
CALL gameobject_addon_flags_2026_11_30_15();
DROP PROCEDURE IF EXISTS gameobject_addon_flags_2026_11_30_15;

-- Dalaran over Deadwind Pass (246854, map 0) is map-wide: a player on In the Blink of an Eye (44663) already has the
-- city at their client in Stormwind, so they land on it after the Portal to Dalaran instead of falling through while
-- it is sent from 533 yd. The spawn is taken from the gameobject table (20405464 in the reference dumps).
INSERT INTO `gameobject_addon` (`guid`, `Flags`)
SELECT `guid`, 1 FROM `gameobject` WHERE `id` = 246854 AND `map` = 0
ON DUPLICATE KEY UPDATE `Flags` = 1;
