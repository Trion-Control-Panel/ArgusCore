-- Rows that reference spells which are not in 7.3.5.
--
-- Startup errors removed (68 lines):
--   "Creature (Entry: N) has wrong spell 'N' defined in `auras` field in `creature_template_addon`." (20)
--   "Creature (GUID: N) has wrong spell 'N' defined in `auras` field in `creature_addon`." (6)
--   "SmartAIMgr: Entry N SourceType N Event N Action N uses non-existent Spell entry N, skipped." (12 of 13)
--   "SmartAIMgr::LoadSmartAIFromDB: Entry 3310 SourceType 0, Event 1, Link Source Event not found or invalid." (1)
--   "Table npc_spellclick_spells creature: N references unknown spellid N. Skipping entry." (11)
--   "npc_spellclick_spells: Creature template N has UNIT_NPC_FLAG_SPELLCLICK but no data in spellclick table!" (6 of 19)
--   "The spell N listed in `spell_linked_spell` does not exist." (9)
--   "The spell 20895 listed in `spell_pet_auras` does not exist." (1)
--   "[Condition SourceType: 13 (Spell Impl. Target) ...] SourceEntry in `condition` table does not exist in `Spell.db2`" (2)
--
-- Check: every spell id named in this file was looked up in Spell.db2 7.3.5.26972 and is absent. They are either later
-- than the build (262484 and above; the highest 7.3.5 spell id is 263166 and none of them is in the table) or were
-- removed before Legion (8143 Tremor Totem, 21562, 41637, 47960, 54501, 56641 Steady Shot, 59907 / 60123 Lightwell,
-- 63230, 64382, 73015, 77767, 82359, 82456, 83580, 89480, 131700, 20895). The loader drops each of these references at
-- every start, so removing them changes nothing in game. Aura lists keep all their other spells.
--
-- Not touched: Shadowstalker Getry 25729 id 21 (casts 347365 as quest credit and links to a say line - the 7.3.5 credit
-- spell could not be sourced, so the row is left for a proper fix; 2 lines stay).
--
-- Rows: 26 aura lists updated, 20 smart_scripts, 11 npc_spellclick_spells, 9 spell_linked_spell, 1 spell_pet_auras and
-- 2 conditions deleted (the third condition row of 374570 goes with 2027_01_29_49), 6 creature_template updated.
-- Validated with a rolled back dry run on the test database.

-- 1. creature_template_addon.auras / creature_addon.auras: drop the spell ids that are not in 7.3.5
UPDATE `creature_template_addon` SET `auras`='12187' WHERE `entry`=15195 AND `auras`='131700 12187';
UPDATE `creature_template_addon` SET `auras`='34429 63623' WHERE `entry`=19668 AND `auras`='34429 63623 262484';
UPDATE `creature_template_addon` SET `auras`='34429 63623' WHERE `entry`=62982 AND `auras`='34429 63623 284621';
UPDATE `creature_template_addon` SET `auras`='187714' WHERE `entry`=91003 AND `auras`='187714 355784';
UPDATE `creature_template_addon` SET `auras`='' WHERE `entry`=91004 AND `auras`='355784';
UPDATE `creature_template_addon` SET `auras`='' WHERE `entry`=91007 AND `auras`='355784';
UPDATE `creature_template_addon` SET `auras`='42459' WHERE `entry`=95885 AND `auras`='355784 42459';
UPDATE `creature_template_addon` SET `auras`='200354' WHERE `entry`=95886 AND `auras`='355784 200354';
UPDATE `creature_template_addon` SET `auras`='192750' WHERE `entry`=95888 AND `auras`='355784 192750';
UPDATE `creature_template_addon` SET `auras`='' WHERE `entry`=96512 AND `auras`='355784';
UPDATE `creature_template_addon` SET `auras`='' WHERE `entry`=96756 AND `auras`='342788';
UPDATE `creature_template_addon` SET `auras`='' WHERE `entry`=98542 AND `auras`='355784';
UPDATE `creature_template_addon` SET `auras`='72242 198114' WHERE `entry`=98949 AND `auras`='72242 198114 355784';
UPDATE `creature_template_addon` SET `auras`='' WHERE `entry`=98965 AND `auras`='355784';
UPDATE `creature_template_addon` SET `auras`='195106' WHERE `entry`=99192 AND `auras`='195106 355784';
UPDATE `creature_template_addon` SET `auras`='165950 218987' WHERE `entry`=103344 AND `auras`='165950 218987 355784';
UPDATE `creature_template_addon` SET `auras`='227147 210143' WHERE `entry`=104215 AND `auras`='227147 210143 355784';
UPDATE `creature_template_addon` SET `auras`='209723 209435 42459' WHERE `entry`=104217 AND `auras`='209723 209435 355784 42459';
UPDATE `creature_template_addon` SET `auras`='210140' WHERE `entry`=104218 AND `auras`='210140 355784';
UPDATE `creature_template_addon` SET `auras`='' WHERE `entry`=114252 AND `auras`='388184';
UPDATE `creature_addon` SET `auras`='' WHERE `guid`=313459 AND `auras`='282130';
UPDATE `creature_addon` SET `auras`='' WHERE `guid`=313605 AND `auras`='282130';
UPDATE `creature_addon` SET `auras`='' WHERE `guid`=313891 AND `auras`='131700';
UPDATE `creature_addon` SET `auras`='' WHERE `guid`=314291 AND `auras`='131700';
UPDATE `creature_addon` SET `auras`='12187' WHERE `guid`=3800066 AND `auras`='131700 12187';
UPDATE `creature_addon` SET `auras`='227147 210143' WHERE `guid`=6001966 AND `auras`='227147 210143 355784';

-- 2. smart_scripts
-- Doras 3310: gossip option that casts 333254 (a later 'Summon Wind Rider') and its linked "close gossip" row
DELETE FROM `smart_scripts` WHERE `entryorguid`=3310 AND `source_type`=0 AND `id` IN (0, 1)
    AND EXISTS (SELECT 1 FROM (SELECT 1 FROM `smart_scripts` WHERE `entryorguid`=3310 AND `source_type`=0 AND `id`=0 AND `action_type`=134 AND
    `action_param1`=333254) x);
-- Grimlok 4854: Tremor Totem 8143; Thauris Balgarr 8978: 339065
DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `action_type`=11 AND ((`entryorguid`=4854 AND `id`=3 AND `action_param1`=8143)
    OR (`entryorguid`=8978 AND `id`=2 AND `action_param1`=339065));
-- "on spell hit" events for 21562 (Power Word: Fortitude, old id) and 56641 (Steady Shot, old id): can never fire
DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `event_type`=8 AND ((`entryorguid`=15938 AND `id`=3 AND `event_param1`=21562)
    OR (`entryorguid` IN (44614, 44794) AND `event_param1`=56641));
-- three spawns of 29019 whose whole script is "cast / remove aura 282130 at a waypoint"
DELETE FROM `smart_scripts` WHERE `source_type`=9 AND `entryorguid` IN (31345900, 31345901, 31358000, 31358001, 31360500, 31360501)
    AND `action_type` IN (28, 85) AND `action_param1`=282130;
DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (-313459, -313580, -313605) AND `action_type`=80
    AND `action_param1` IN (31345900, 31345901, 31358000, 31358001, 31360500, 31360501);

-- 3. npc_spellclick_spells, and the spell click flag of the six Lightwell templates whose only click spell is gone
DELETE FROM `npc_spellclick_spells` WHERE (`npc_entry`=29152 AND `spell_id`=83580) OR (`npc_entry` IN (31883, 31893, 31894, 31895, 31896, 31897) AND
    `spell_id`=60123)
    OR (`npc_entry`=43984 AND `spell_id`=82359) OR (`npc_entry`=44049 AND `spell_id`=82456) OR (`npc_entry`=46411 AND `spell_id`=59907)
    OR (`npc_entry`=48116 AND `spell_id`=89480);
UPDATE `creature_template` SET `npcflag`=`npcflag`&~16777216 WHERE `entry` IN (31883, 31893, 31894, 31895, 31896, 31897)
    AND (`npcflag`&16777216)<>0 AND `entry` NOT IN (SELECT `npc_entry` FROM `npc_spellclick_spells`);

-- 4. spell_linked_spell
DELETE FROM `spell_linked_spell` WHERE (`spell_trigger`=-70923 AND `spell_effect`=-73015) OR (`spell_trigger`=-59907 AND `spell_effect`=7)
    OR (`spell_trigger`=-47960 AND `spell_effect`=-63311) OR (`spell_trigger`=17767 AND `spell_effect`=54501) OR (`spell_trigger`=41635 AND
    `spell_effect`=41637)
    OR (`spell_trigger`=47585 AND `spell_effect`=63230) OR (`spell_trigger`=56641 AND `spell_effect`=77443) OR (`spell_trigger`=64382 AND `spell_effect`=64380)
    OR (`spell_trigger`=77767 AND `spell_effect`=91954);

-- 5. spell_pet_auras
DELETE FROM `spell_pet_auras` WHERE `spell`=20895;

-- 6. conditions of implicit targets of two later spells
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry` IN (375652, 374570);
