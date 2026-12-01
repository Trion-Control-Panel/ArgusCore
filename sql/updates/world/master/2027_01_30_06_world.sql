-- Gossip of later expansions: Innkeeper Brianna's menu and an orphaned option.
--
-- 1. Innkeeper Brianna (6727, Redridge) was bound to gossip menu 23691, a menu id sniffed on build 45745; the highest
--    7.3.5-sniffed menu id of this database is 22203 and neither AshamaneCore nor DestinyCore has menu 23691. Both
--    7.3.5 references give her gossip_menu_id 342. Menu 342 is here already with the same npc_text (820) and the same
--    two options (0 "Make this inn your home." binder, 1 "Let me browse your goods." vendor, broadcast texts 2822 /
--    2823), so she keeps exactly the same dialogue. She is rebound to 342, then menu 23691 and its options go.
--    npc_text 820 is used by menus 341, 342 and 1291 and stays.
-- 2. gossip_menu_option 25369 / 1 "I need a flight to The Skyfire." (build 57689) hangs on a menu that has no
--    gossip_menu row and no creature, so nobody can ever see it; menu id 25369 is far above the 7.3.5 range as well.
--    The option and its condition (quest 29548 taken) are removed. Quest 29548 itself is 7.3.5 content and stays.
-- Rows: 1 creature_template_gossip updated; 2 + 1 gossip_menu_option, 1 gossip_menu, 1 conditions deleted.
-- Validated with a rolled back dry run on the test database.

DELETE FROM `creature_template_gossip` WHERE `CreatureID` = 6727 AND `MenuID` = 342;
UPDATE `creature_template_gossip` SET `MenuID` = 342 WHERE `CreatureID` = 6727 AND `MenuID` = 23691;

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` IN (14, 15) AND `SourceGroup` IN (23691, 25369);
DELETE FROM `gossip_menu_option` WHERE `MenuID` IN (23691, 25369);
DELETE FROM `gossip_menu` WHERE `MenuID` = 23691;
