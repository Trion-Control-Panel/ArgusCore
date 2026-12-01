-- Gossip of three quest NPCs: invented menu / text ids replaced by the sniffed ones.
--
-- What was wrong: Jace Darkweaver (Demons Among Us), Duke Lankral (A Pact of Necessity) and Prince Farondis in the cave
-- (Save Yourself) used menus and texts numbered by this project (1519001, 7502002, npc_text 1220530 and the placeholder
-- text 1), two of them with hand-written option text.
--
-- Sources:
--  Jace Darkweaver 100675 -> menu 19134, text 28003 (broadcast 103350 "Do not be deceived by your mortal eyes! The Legion
--     is already among us!"), option "Show me the proof." (broadcast 103351): creature_template.gossip_menu_id in the
--     AshamaneCore and DestinyCore 7.3.5 dumps, menu rows sniffed in build 27843; the menu is already in our data. The
--     summoned Jace 101858 has no gossip in any dump: he gets the same menu (he is the same Jace in the same quest), which
--     is our assumption.
--  Duke Lankral 101441 -> menu 19169, text 28097 (broadcast 103822 "We did not start this war, but we will end it."),
--     option "I've changed my mind. Let me pick a different artifact." (broadcast 103823): TrinityCore master dump
--     (creature_template_gossip build 48676, menu / text / option build 27219); the DestinyCore 7.3.5 dump binds the same
--     menu 19169 to him. Both broadcast texts are in the 7.3.5 client.
--  Prince Farondis 89009: his text "Listen well, $n." (broadcast 93574) is npc_text 26279 (sniffed, build 22566, in all
--     three dumps and already in our data), part of the real Farondis menu 17377. The menu 1220530 itself stays: 17377
--     is shared with Farondis 88115 and carries other options and conditions.
--
-- That these are Legion (7.3.5 or earlier) data, independent of the reference cores: gossip menu and npc_text ids are
-- not client data and no website lists them, so the evidence is (a) all six broadcast texts (103350, 103351, 103822,
-- 103823, 93574, 91808) are in our hotfixes.broadcast_text with VerifiedBuild 26365 (7.3.5), (b) npc_text 26279 is a 7.0.3
-- sniff (22566), (c) the ids were allocated before Legion's release: npc_text 28098 and 28102 (above 28003 and 28097)
-- are 7.0.3 sniffs (22566 / 22624) in our data, and gossip menu 19332 (above 19134 and 19169) is a 7.3.5 sniff (25961).
-- The menu rows themselves carry builds 27843 and 27219, later than 26972: the binding of these menu ids to Jace and
-- Lankral is therefore dated by the id order and the 7.3.5 texts, not by a 7.x sniff of the rows.
-- The conditions and the SmartAI gossip events move with the menus; nothing in C++ refers to these menu ids.
--
-- Not replaced, no real data found (no menu for these creatures in the three dumps, and no broadcast_text with the
-- wording): 1220701 / 1220702 (Marogh, Zubashi), 1519010 / 1519011 / 1519012 (Loramus, Gaardoun, Malevolence),
-- 7334001 / 7334002 (Allari, Arev'naal), 7502001 (Kayn / Altruis: the option text 101848 is real, the menu id is not
-- known; DestinyCore's 20014 for Altruis is unsniffed), 1539001..1539004 (Slaghammer: real broadcast texts 104106..104112,
-- no menu or npc_text holds them in any dump).
--
-- Rows: 1 npc_text added, 3 removed; 1 menu and 1 option added; 2 menus with 2 options removed; 3 creature bindings,
-- 3 conditions and 2 SmartAI events re-keyed. Rolled-back dry run on the test database; not tested in game.

-- Jace Darkweaver
UPDATE `creature_template_gossip` SET `MenuID` = 19134 WHERE `CreatureID` IN (100675, 101858) AND `MenuID` = 1519001;
UPDATE `conditions` SET `SourceGroup` = 19134 WHERE `SourceTypeOrReferenceId` = 15 AND `SourceGroup` = 1519001;
DELETE FROM `gossip_menu_option` WHERE `MenuID` = 1519001;
DELETE FROM `gossip_menu` WHERE `MenuID` = 1519001;
DELETE FROM `npc_text` WHERE `ID` = 1519001;

-- Duke Lankral
DELETE FROM `npc_text` WHERE `ID` = 28097;
INSERT INTO `npc_text` (`ID`, `Probability0`, `BroadcastTextID0`, `VerifiedBuild`) VALUES
(28097, 1, 103822, 27219);
DELETE FROM `gossip_menu` WHERE `MenuID` = 19169;
INSERT INTO `gossip_menu` (`MenuID`, `TextID`, `VerifiedBuild`) VALUES
(19169, 28097, 27219);
DELETE FROM `gossip_menu_option` WHERE `MenuID` = 19169;
INSERT INTO `gossip_menu_option` (`MenuID`, `OptionID`, `OptionNpc`, `OptionText`, `OptionBroadcastTextID`, `VerifiedBuild`) VALUES
(19169, 0, 0, 'I''ve changed my mind. Let me pick a different artifact.', 103823, 27219);
UPDATE `creature_template_gossip` SET `MenuID` = 19169 WHERE `CreatureID` = 101441 AND `MenuID` = 7502002;
UPDATE `conditions` SET `SourceGroup` = 19169 WHERE `SourceTypeOrReferenceId` = 15 AND `SourceGroup` = 7502002;
UPDATE `smart_scripts` SET `event_param1` = 19169 WHERE `entryorguid` = 101441 AND `source_type` = 0 AND `event_type` = 62 AND `event_param1` = 7502002;
DELETE FROM `gossip_menu_option` WHERE `MenuID` = 7502002;
DELETE FROM `gossip_menu` WHERE `MenuID` = 7502002;

-- Prince Farondis in the cave
UPDATE `gossip_menu` SET `TextID` = 26279 WHERE `MenuID` = 1220530 AND `TextID` = 1220530;
DELETE FROM `npc_text` WHERE `ID` = 1220530;
