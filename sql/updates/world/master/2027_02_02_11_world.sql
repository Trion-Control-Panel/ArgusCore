-- Battle Pay: a product can be limited to one faction.
--
-- New column battlepay_product.Team: 0 = both factions (default, every existing product), 1 = Alliance only,
-- 2 = Horde only. A player in the world does not see a product of the other faction; a purchase started at character
-- select is refused when the target character is of the other faction. Independently of this column the server now
-- also honours the faction flags and allowable races of the delivered items themselves.

ALTER TABLE `battlepay_product`
  ADD COLUMN IF NOT EXISTS `Team` TINYINT UNSIGNED NOT NULL DEFAULT 0 AFTER `ClassMask`;
