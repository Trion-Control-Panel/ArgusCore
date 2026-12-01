-- areatrigger_involvedrelation: remove 9 links to quests that are no longer completed by an area trigger.
--
-- What was wrong: "Table `areatrigger_involvedrelation` has record (id: N) for not quest Q, but quest not have flag
--   QUEST_FLAGS_COMPLETION_AREA_TRIGGER and no objective with type QUEST_OBJECTIVE_AREATRIGGER. Trigger is obsolete,
--   skipped." (9 lines). The rows are pre-Cataclysm data: (78, 155 The Defias Brotherhood), (230, 954 Bashal'Aran),
--   (2926, 25 Simmer Down Now), (4300, 9752 Escape from Umbrafen), (5030, 12575 The Lost Mistwhisper Treasure),
--   (5703 and 5704, 24656 Pilfering Perfume), (5705 and 5706, 24541 Pilfering Perfume).
-- Evidence that the link does not exist in 7.3.5: all seven quest_template rows are sniffed (VerifiedBuild 26365) and
--   none has flag 0x4 (QUEST_FLAGS_COMPLETION_AREA_TRIGGER); none has a quest objective of type 10 (area trigger) in
--   our quest_objectives or in the AshamaneCore / DestinyCore dumps (25 and 12575 have kill / item objectives only,
--   the other five have no objectives at all).
-- The loader already skips these rows, so nothing changes at runtime. The quests and the area triggers themselves
--   are not touched. Rows: 9 deleted, keyed by (id, quest).

DELETE FROM `areatrigger_involvedrelation` WHERE (`id`, `quest`) IN
((78, 155), (230, 954), (2926, 25), (4300, 9752), (5030, 12575), (5703, 24656), (5704, 24656), (5705, 24541), (5706, 24541));
