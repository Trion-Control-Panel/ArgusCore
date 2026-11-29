-- Wailing Caverns: bind Kresh (no AI in the 7.3.5 data) to his Crushing Bite script
UPDATE `creature_template` SET `AIName`='', `ScriptName`='boss_kresh' WHERE `entry`=3653;
