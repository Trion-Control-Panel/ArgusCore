-- creature_template: quest giver flag, a disallowed unit flag and a missing AIName.
--
-- Startup errors removed (65 lines):
--   "Table `creature_queststarter` / `creature_questender` has creature entry (N) for quest N, but npcflag does not
--    include UNIT_NPC_FLAG_QUESTGIVER" - 31 of the 46 lines (16 creatures)
--   "Table `creature_template` lists creature (Entry: N) with disallowed `unit_flags` 32768, removing incorrect flag." (22)
--   "SmartAIMgr::LoadSmartAIFromDB: Creature entry (N) is not using SmartAI, skipped loading." (12)
--
-- 1. UNIT_NPC_FLAG_QUESTGIVER (2) is added to 16 friendly NPCs that start or end 7.3.5 quests. AshamaneCore and
--    DestinyCore both have the bit set for every one of them; all other npcflag bits are left as they are.
--    Deliberately not changed (15 lines stay): the hostile creatures 15273, 15294, 15298, 20870, 20885, 20886, 20912,
--    for which the relation row itself is the doubtful part, and 109854 / 126332, which have the flag in neither
--    reference.
-- 2. 0x8000 is UNIT_FLAG_CAN_SWIM, part of UNIT_FLAG_DISALLOWED: the core derives it from the movement data and strips
--    it from the template at every start. Clearing it in the table changes nothing in game.
-- 3. Eight creatures have waypoint-driven SmartAI rows (emote state / timed action list on waypoint reached) but an
--    empty AIName, so the loader dropped the scripts. They have no ScriptName here or in the references. Setting
--    AIName turns those cosmetic scripts on - needs an in-game look.
--    Not changed: 49869, which has C++ script npc_stormwind_infantry_northshire; its 15 per-spawn SmartAI rows stay
--    unused (15 lines stay).
--
-- Rows: 16 + 22 + 8 updated. Validated with a rolled back dry run on the test database.

UPDATE `creature_template` SET `npcflag`=`npcflag`|2 WHERE (`npcflag`&2)=0 AND `entry` IN (
    1261, 11178, 17545, 18180, 18200, 18209, 18210, 18294, 18927, 19171, 19178, 57739, 97296, 102278, 106914, 106915
);

UPDATE `creature_template` SET `unit_flags`=`unit_flags`&~32768 WHERE (`unit_flags`&32768)<>0 AND `entry` IN (
    85290, 96507, 96781, 96789, 96790, 96796, 96799, 96806, 96807, 96809, 96811, 96813, 96817, 96818, 96819, 96820, 96821, 96822, 96823, 96825, 96826,
    99867
);

UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `AIName`='' AND `ScriptName`='' AND `entry` IN (18274, 43384, 48215, 48228, 48235, 48551, 48555, 48581);
