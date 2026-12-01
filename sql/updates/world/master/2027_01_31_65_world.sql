-- Gossip of Legion NPCs (entries 88000-133934): creature_template_gossip, gossip_menu, gossip_menu_option, npc_text.
--
-- What was wrong: 63 Legion templates have a gossip menu in both 7.3.5 reference databases and no
-- `creature_template_gossip` row here, so they open no gossip window.
-- Source: AshamaneCore ADB_world_735.02 / DestinyCore DB_world_735.02 (creature_template.gossip_menu_id, gossip_menu,
-- gossip_menu_option + gossip_menu_option_action + gossip_menu_option_box, npc_text). Ids are the references' sniffed
-- ids; none collides with an existing row (new menu ids, text ids and option keys were checked to be free).
-- Column mapping:
--   creature_template.gossip_menu_id -> creature_template_gossip (CreatureID, MenuID, VerifiedBuild 0)
--   gossip_menu (MenuId, TextId)     -> gossip_menu (MenuID, TextID)
--   gossip_menu_option: OptionIndex -> OptionID, OptionIcon -> OptionNpc (same wire value: identical on all 7,900
--     options the references and our base dump share), OptionText, OptionBroadcastTextId; ActionMenuId / ActionPoiId
--     from gossip_menu_option_action; Box* from gossip_menu_option_box; OptionType / OptionNpcFlag have no column here.
--   npc_text: 1:1.  VerifiedBuild is kept when it is a 7.x build up to 26972, otherwise written as 0.
-- Evidence independent of the two cores:
--   * creature -> menu (counted before menus without usable text were dropped):
--       19: refs disagree; the menu taken is the one confirmed by sniff / wiki text
--       36: same link in the TrinityCore master sniffs
--       32: the menu text (7.3.5 BroadcastText) is quoted as this NPC gossip on its wiki page
--     (TrinityCore master is a later-build sniff of the same retail NPC; the NPC itself is a 7.3.5 template here);
--   * menu -> text and menu options: the pair carries a sniffed build in the references or is in the TrinityCore master
--     sniffs, AND every BroadcastText id it shows exists in the 7.3.5.26972 client (hotfixes.broadcast_text), which
--     dates the text itself;
--   * no npc_text row filled with a placeholder BroadcastText (4957, 1) is imported.
-- Left out: 156 links - listed in the import report:
--       31: we already link another menu (ours kept)
--       81: link not confirmed (TC master has no row, wiki page does not quote the text)
--       19: refs disagree on the menu, none or both confirmed
--       1: link not confirmed (TC master has another menu, wiki page does not quote the text)
--       24: menu has no usable text
-- UNIT_NPC_FLAG_GOSSIP (1) is OR-ed into the 58 linked templates that lack it (a menu is never shown without it).
-- Validated: BroadcastText ids against hotfixes.broadcast_text, ActionPoiID against points_of_interest, action menus
-- exist here or in this file; rolled-back dry run on the test database.

DELETE FROM `npc_text` WHERE `ID` IN (26697,29853);
INSERT INTO `npc_text` (`ID`,`Probability0`,`Probability1`,`Probability2`,`Probability3`,`Probability4`,`Probability5`,`Probability6`,`Probability7`,`BroadcastTextID0`,`BroadcastTextID1`,`BroadcastTextID2`,`BroadcastTextID3`,`BroadcastTextID4`,`BroadcastTextID5`,`BroadcastTextID6`,`BroadcastTextID7`,`VerifiedBuild`) VALUES
(26697,1,0,0,0,0,0,0,0,95486,0,0,0,0,0,0,0,25996),
(29853,1,0,0,0,0,0,0,0,118749,0,0,0,0,0,0,0,26365);

DELETE FROM `gossip_menu` WHERE (`MenuID`,`TextID`) IN ((18475,26697),(20094,29853));
INSERT INTO `gossip_menu` (`MenuID`,`TextID`,`VerifiedBuild`) VALUES
(18475,26697,0),
(20094,29853,0);

DELETE FROM `gossip_menu_option` WHERE (`MenuID`,`OptionID`) IN ((18475,2));
INSERT INTO `gossip_menu_option` (`MenuID`,`OptionID`,`OptionNpc`,`OptionText`,`OptionBroadcastTextID`,`ActionMenuID`,`ActionPoiID`,`BoxCoded`,`BoxMoney`,`BoxText`,`BoxBroadcastTextID`,`VerifiedBuild`) VALUES
(18475,2,3,'Train me.',3266,0,0,0,0,NULL,0,0);

DELETE FROM `creature_template_gossip` WHERE (`CreatureID`,`MenuID`) IN ((92218,20106),(92264,18475),(92456,18380),(92464,18379),(92986,19233),(93231,18772),(93603,18625),(93759,19109),(93977,18531),(94393,18543),(94410,18899),(96258,18672),(96465,18693),(96666,19234),(96675,18831),(96786,9777),(97061,18741),(97140,18748),(97643,18832),(97644,19012),(97986,18843),(98106,20270),(98229,18993),(99514,19264),(99890,19267),(100429,19075),(101759,19197),(103131,20372),(103155,19301),(103796,20232),(103797,19781),(105729,19515),(106468,19722),(107253,19696),(107435,19764),(107675,19809),(109008,19952),(109409,19929),(110677,20094),(111324,18068),(112699,19764),(113986,20457),(115349,21064),(115710,20591),(115736,20644),(116302,20710),(116576,21062),(117134,20730),(117135,20924),(117873,21060),(119886,20898),(120118,6944),(120183,21005),(120316,21065),(120898,21067),(126319,22081),(126321,22082),(126323,22202),(126324,22200),(126326,22199),(129679,341),(133108,9821),(133197,22201));
INSERT INTO `creature_template_gossip` (`CreatureID`,`MenuID`,`VerifiedBuild`) VALUES
(92218,20106,0), -- Thrymjaris
(92264,18475,0), -- Felsmith Nal'ryssa
(92456,18380,0), -- Linzy Blackbolt
(92464,18379,0), -- Kuhuine Tenderstride
(92986,19233,0), -- Altruis the Sufferer
(93231,18772,0), -- Vydhar
(93603,18625,0), -- Nathanos Blightcaller
(93759,19109,0), -- Jace Darkweaver
(93977,18531,0), -- Leyweaver Tellumi
(94393,18543,0), -- Statue
(94410,18899,0), -- Allari the Souleater
(96258,18672,0), -- Yotnar
(96465,18693,0), -- Vethir
(96666,19234,0), -- Kayn Sunfury
(96675,18831,0), -- Allari the Souleater
(96786,9777,0), -- Archmage Celindra
(97061,18741,0), -- Thrymjaris
(97140,18748,0), -- First Arcanist Thalyssra
(97643,18832,0), -- Kor'vas Bloodthorn
(97644,19012,0), -- Kor'vas Bloodthorn
(97986,18843,0), -- Vethir
(98106,20270,0), -- Elliot Theodric
(98229,18993,0), -- Kayn Sunfury
(99514,19264,0), -- Lyana Darksorrow
(99890,19267,0), -- Lyana Darksorrow
(100429,19075,0), -- Anduin Wrynn
(101759,19197,0), -- Kiatke
(103131,20372,0), -- Keelay Moongrow
(103155,19301,0), -- Arcanist Valtrois
(103796,20232,0), -- Riala the Hearthwatcher
(103797,19781,0), -- Brulf the Heavy
(105729,19515,0), -- Signal Lantern
(106468,19722,0), -- Ly'leth Lunastre
(107253,19696,0), -- Arluin
(107435,19764,0), -- Suspicious Noble
(107675,19809,0), -- Rax Sixtrigger
(109008,19952,0), -- First Arcanist Thalyssra
(109409,19929,0), -- Nightborne Wretch
(110677,20094,0), -- Image of Khadgar
(111324,18068,0), -- Falara Nightsong
(112699,19764,0), -- Suspicious Noble
(113986,20457,0), -- Archmage Khadgar
(115349,21064,0), -- Amalia Jones
(115710,20591,0), -- Chief Telemancer Oculeth
(115736,20644,0), -- First Arcanist Thalyssra
(116302,20710,0), -- Archmage Khadgar
(116576,21062,0), -- Maiev Shadowsong
(117134,20730,0), -- Tehd Shoemaker
(117135,20924,0), -- Marius Felbane
(117873,21060,0), -- Illidan Stormrage
(119886,20898,0), -- Excavator Karla
(120118,6944,0), -- Heidirk the Scalekeeper
(120183,21005,0), -- Commander Chambers
(120316,21065,0), -- Matt DeVine
(120898,21067,0), -- Warmage Kath'leen
(126319,22081,0), -- High Exarch Turalyon
(126321,22082,0), -- Alleria Windrunner
(126323,22202,0), -- Prophet Velen
(126324,22200,0), -- Genn Greymane
(126326,22199,0), -- Gelbin Mekkatorque
(129679,341,0), -- Shani Ward
(133108,9821,0), -- Hern Cragfeather
(133197,22201,0); -- Moira Thaurissan

UPDATE `creature_template` SET `npcflag`=`npcflag`|1 WHERE `entry` IN (92218,92264,92456,92464,92986,93231,93603,93977,94393,96258,96465,96666,96675,96786,97061,97140,97643,97644,97986,98106,99514,99890,100429,103131,103155,103796,103797,105729,106468,107253,107435,107675,109008,109409,110677,111324,112699,115349,115710,115736,116302,116576,117134,117135,117873,119886,120118,120183,120316,120898,126319,126321,126323,126324,126326,129679,133108,133197);

-- Trainers that now open a gossip menu: bind their trainer to the menu's trainer option as well
DELETE FROM `creature_trainer` WHERE (`CreatureID`,`MenuID`,`OptionID`) IN ((92264,18475,2),(92456,18380,0),(92464,18379,0));
INSERT INTO `creature_trainer` (`CreatureID`,`TrainerID`,`MenuID`,`OptionID`) VALUES
(92264,27,18475,2),
(92456,122,18380,0),
(92464,133,18379,0);
