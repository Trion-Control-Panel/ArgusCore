-- battlemaster_entry: three Orgrimmar battlemasters.
--
--   * 34976 Ruk Warstomper and 49573 Karba Blazemaw (subname "Battlemaster") have UNIT_NPC_FLAG_BATTLEMASTER but no
--     battlemaster_entry row, so the flag is stripped at startup: "Creature_Template Entry: N has
--     UNIT_NPC_FLAG_BATTLEMASTER, but no data in the `battlemaster_entry` table. Removing flag." (2 lines).
--     Both the AshamaneCore and the DestinyCore dump bind them to battleground template 32 (random battleground),
--     like the other "Battlemaster" NPCs already in the table (34955, 34973, 34978, ...). 2 rows added.
--   * 50550 Envoy Droln ("Twin Peaks Battlemaster") has a battlemaster_entry row (108, Twin Peaks) but npcflag 1:
--     "Creature (Entry: 50550) listed in `battlemaster_entry` is not a battlemaster." (1 line). Both reference dumps
--     have npcflag 1048577 for it, and its six siblings 50546-50553 carry the battlemaster flag here. The flag
--     0x100000 is added. 1 row updated.
-- Validation: creatures 34976, 49573, 50550 exist; battleground_template 32 and 108 exist.
-- Not fixed: 62415, 62416, 62421-62424 (Silvershard / Tushui / Huojin emissaries) keep their message - neither
--   reference dump has a battlemaster_entry row for them and the battleground of the four Tushui / Huojin NPCs could
--   not be sourced; none of them is spawned.

DELETE FROM `battlemaster_entry` WHERE `entry` IN (34976, 49573);
INSERT INTO `battlemaster_entry` (`entry`, `bg_template`) VALUES
(34976, 32),
(49573, 32);

UPDATE `creature_template` SET `npcflag` = `npcflag` | 1048576 WHERE `entry` = 50550;
