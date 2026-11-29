-- Siege of Niuzao Temple (map 1011): Vizier Jin'bak, Commander Vo'jak and the resin trash.
-- General Pa'valak (61485) and Wing Leader Ner'onok (62205) are not scripted: no world dump spawns them.

UPDATE `instance_template` SET `script` = 'instance_siege_of_niuzao_temple' WHERE `map` = 1011;

-- Vizier Jin'bak
UPDATE `creature_template` SET `ScriptName` = 'boss_vizier_jinbak' WHERE `entry` = 61567;
UPDATE `creature_template` SET `ScriptName` = 'npc_jinbak_sap_puddle' WHERE `entry` = 61613;
UPDATE `creature_template` SET `ScriptName` = 'npc_sap_globule' WHERE `entry` = 61623;

-- Commander Vo'jak
UPDATE `creature_template` SET `ScriptName` = 'boss_commander_vojak' WHERE `entry` = 61634;
UPDATE `creature_template` SET `ScriptName` = 'npc_sikthik_vojak_add' WHERE `entry` IN (63106, 61670, 61701);
UPDATE `creature_template` SET `ScriptName` = 'npc_sikthik_amberwing' WHERE `entry` = 61699;
UPDATE `creature_template` SET `ScriptName` = 'npc_sikthik_warden' WHERE `entry` = 62795;
UPDATE `creature_template` SET `ScriptName` = 'npc_yang_ironclaw' WHERE `entry` = 61620;

-- Trash
UPDATE `creature_template` SET `ScriptName` = 'npc_sikthik_guardian' WHERE `entry` = 61928;
UPDATE `creature_template` SET `ScriptName` = 'npc_resin_flake' WHERE `entry` = 61910;
UPDATE `creature_template` SET `ScriptName` = 'npc_sikthik_amber_weaver' WHERE `entry` = 61929;

-- Spell scripts; the old Resin Weaving name is replaced
DELETE FROM `spell_script_names` WHERE `spell_id` IN (119941, 120001, 120070, 121114) AND `ScriptName` IN
('spell_resin_weaving', 'spell_sikthik_resin_weaving', 'spell_jinbak_sap_residue', 'spell_jinbak_sap_residue_shrink', 'spell_jinbak_detonate');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(119941, 'spell_jinbak_sap_residue'),
(120001, 'spell_jinbak_detonate'),
(120070, 'spell_jinbak_sap_residue_shrink'),
(121114, 'spell_sikthik_resin_weaving');
