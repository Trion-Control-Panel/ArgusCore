-- gossip_menu_option: 13 vendor / trainer / taxi options that also carry an ActionMenuID.
--
-- Startup log: "Table `gossip_menu_option` for menu N, id N can not use ActionMenuID for GossipOptionNpc different
-- from GossipOptionNpc::None, ignoring" (13 lines). ObjectMgr::LoadGossipMenuItems resets ActionMenuID to 0 for
-- every option whose OptionNpc is not None, because such an option opens the vendor / trainer / taxi window and
-- never a submenu. The stored value is therefore dead data (a sniff artefact: the parser attributes the next
-- menu the player opened to the option). TrinityCore master has done the same for 21043/1.
-- Setting the column to 0 is exactly what the loader already does: no behaviour change, 13 log lines less.
--   1294/2, 7468/2, 8001/0, 8726/0, 9832/0, 10181/0, 21043/1  vendor options (the NPCs are vendors)
--   4261/0, 11821/0                                          "Train me." (tailoring / archaeology trainers)
--   8784/1 (Kylene, cooking), 12045/0, 12046/0                trainer-icon options
--   16597/0                                                  flight master option
-- Left as it is (reported, not changed): 8784/1, 12045/0 and 12046/0 very likely open a submenu on retail
-- (8785 / 12046 / 12047 exist) and would need OptionNpc 0 for that; this schema stores icon and action in one
-- column, so that is a behaviour decision and not a data fix.
-- Rows: 13 updated.
-- Validation: the 13 keys are the ones in the log; all have OptionNpc <> 0; dry run in a rolled-back transaction.

UPDATE `gossip_menu_option` SET `ActionMenuID` = 0 WHERE `OptionNpc` <> 0 AND `ActionMenuID` <> 0 AND (
    (`MenuID` = 1294 AND `OptionID` = 2) OR (`MenuID` = 4261 AND `OptionID` = 0) OR (`MenuID` = 7468 AND `OptionID` = 2) OR
    (`MenuID` = 8001 AND `OptionID` = 0) OR (`MenuID` = 8726 AND `OptionID` = 0) OR (`MenuID` = 8784 AND `OptionID` = 1) OR
    (`MenuID` = 9832 AND `OptionID` = 0) OR (`MenuID` = 10181 AND `OptionID` = 0) OR (`MenuID` = 11821 AND `OptionID` = 0) OR
    (`MenuID` = 12045 AND `OptionID` = 0) OR (`MenuID` = 12046 AND `OptionID` = 0) OR (`MenuID` = 16597 AND `OptionID` = 0) OR
    (`MenuID` = 21043 AND `OptionID` = 1));
