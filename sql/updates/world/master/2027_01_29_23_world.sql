-- gossip_menu / gossip_menu_option / npc_text: rows of menus that belong to later expansions.
--
-- Startup log: "Table gossip_menu: ID N is using non-existing TextID N" (menus 23820 - 23827, 24452, 26433, 26818),
-- "NPCText (ID: 580006) has a non-existing BroadcastText (ID: 205229, Index: 0)" + "probability sum 0", and
-- "Table `gossip_menu_option` for menu N, id N has non-existing or incompatible OptionBroadcastTextID N" (22946/2,
-- 23176/0).
--
-- Why these are not 7.3.5 data:
--   * The highest BroadcastText id of 7.3.5.26972 is 147276. TrinityCore master resolves the texts of these menus to
--     BroadcastText 169284 - 169296, 177840 (npc_text 500018 - 500026, custom TDB ids, VerifiedBuild -1), 205229
--     (npc_text 580006) and 207525 (npc_text 42769); the two options use BroadcastText 169023 and 160752. All of
--     them are above the 7.3.5 range (8.x and later).
--   * The rows carry VerifiedBuild 45745 - 50000 or -1 and were copied from a later-build TDB.
--   * No creature_template_gossip row, gameobject_template, gossip_menu_option.ActionMenuID, condition or script in
--     this tree references menus 22946, 23176, 23820 - 23827, 24452, 26433 or 26818; menu 23176 option 0 leads to
--     menu 23177, which does not exist. 22946 is Zidormi's Darkshore menu (8.1), 23176 a Bronze Dragonflight
--     menu (8.x), 26818 the Darkmoon dance game.
-- Rows: gossip_menu 11, gossip_menu_option 5 (22946: 2, 23176: 1, 26818: 2), npc_text 1.
-- Validation: reference check above on the test database; dry run in a rolled-back transaction.

DELETE FROM `gossip_menu` WHERE `MenuID` IN (23820, 23821, 23822, 23823, 23824, 23825, 23826, 23827, 24452) AND `TextID` BETWEEN 500018 AND 500026;
DELETE FROM `gossip_menu` WHERE `MenuID` = 26433 AND `TextID` = 580006;
DELETE FROM `gossip_menu` WHERE `MenuID` = 26818 AND `TextID` = 42769;

DELETE FROM `gossip_menu_option` WHERE `MenuID` IN (22946, 23176, 26818);

DELETE FROM `npc_text` WHERE `ID` = 580006 AND `BroadcastTextID0` = 205229;
