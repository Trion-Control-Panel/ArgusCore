-- Valley of the Four Winds (map 870): bind the quest scripts of zone_valley_of_the_four_winds.cpp

-- Oh Sheepie..., Lost Sheepie, Lost Sheepie... Again
UPDATE `creature_template` SET `ScriptName`='npc_sheepie_found' WHERE `entry`=64391;
UPDATE `creature_template` SET `ScriptName`='npc_sheepie_lost' WHERE `entry` IN (64385, 64386);

-- Chasing the Chicken
UPDATE `creature_template` SET `ScriptName`='npc_hillpaws_chicken' WHERE `entry`=58918;

-- Money Matters: the four debtors
UPDATE `creature_template` SET `ScriptName`='npc_money_matters_debtor' WHERE `entry` IN (59581, 59582, 59583, 59585);
