-- Kun-Lai Summit (map 870): bind the White Tiger Temple trial scripts of zone_kun_lai_summit.cpp

-- Xuen, who calls the opponents of each round into the arena
UPDATE `creature_template` SET `ScriptName`='npc_xuen_white_tiger_trials' WHERE `entry`=60968;

-- Round 1 to Round 4 opponents
UPDATE `creature_template` SET `ScriptName`='npc_white_tiger_opponent' WHERE `entry` IN
(60978, 60979, 60980, 60994, 60996, 60997, 61004, 61006, 61007, 61012, 61013);
