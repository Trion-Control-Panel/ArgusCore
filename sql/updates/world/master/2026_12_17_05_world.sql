-- Dread Wastes (map 870): bind the Klaxxi quest scripts of zone_dread_wastes.cpp

-- Dropping Our Signal, Preserved in Amber, Skeer the Bloodseeker, In Her Clutch: Ancient Amber Chunks
UPDATE `gameobject_template` SET `ScriptName`='go_ancient_amber_chunk' WHERE `entry` IN (212868, 212980, 214674);

-- Free From Her Clutches: Kunchong Cage
UPDATE `gameobject_template` SET `ScriptName`='go_kunchong_cage' WHERE `entry`=214292;

-- Extending Our Coverage, By the Sea, Nevermore
UPDATE `creature_template` SET `ScriptName`='npc_discover_amberglow_bunny' WHERE `entry`=65328;
UPDATE `creature_template` SET `ScriptName`='npc_kaztik_the_manipulator' WHERE `entry`=63876;

-- Corruption Runs Deep: Hisek and the Klaxxi Traitor
UPDATE `creature_template` SET `ScriptName`='npc_hisek_the_swarmkeeper' WHERE `entry`=64672;
UPDATE `creature_template` SET `ScriptName`='npc_hisek_the_swarmkeeper_escort' WHERE `entry`=64705;
UPDATE `creature_template` SET `ScriptName`='npc_klaxxi_traitor' WHERE `entry`=64583;

-- The Scent of Blood: Skeer the Bloodseeker
UPDATE `creature_template` SET `ScriptName`='npc_skeer_the_bloodseeker' WHERE `entry`=63071;
