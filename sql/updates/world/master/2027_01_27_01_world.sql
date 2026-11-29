-- Allied race embassy displays (Highmountain Tauren, Nightborne, Void Elf, Lightforged Draenei):
-- clicking one opens the allied race details frame (SMSG_OPEN_ALLIED_RACE_DETAILS_GIVER)
UPDATE `gameobject_template` SET `ScriptName`='go_allied_race_infos' WHERE `entry` IN (273286, 273293, 273853, 273855) AND `ScriptName`='';
