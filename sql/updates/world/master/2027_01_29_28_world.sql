-- trainer_spell / creature_trainer / conditions: trainer rows copied from later builds.
--
-- 1. Startup log: "Table `trainer_spell` references non-existing spell (SpellId: N) for TrainerId N, ignoring"
--    (21 lines).
--      * 20 spells 264212 - 271673: the highest spell id of 7.3.5.26972 is 263166; these are the 8.0 "Kul Tiran /
--        Zandalari <profession>" and per-expansion fishing ranks (rows with VerifiedBuild 30706). Not in 7.3.5.
--      * 42613 (trainer 62, enchanting): present in the 4.3.4 TDB, absent from Spell.db2 of 7.3.5.26972 and from
--        wowhead - removed before Legion.
--    21 rows deleted.
-- 2. "Table `creature_trainer` references non-existing trainer (TrainerID: 870) for CreatureID 17637 MenuID 7513
--    OptionID 0, ignoring": Mack Diver <Engineering Trainer> cannot train. Trainer 870 is TrinityCore
--    master's 8.0 "Outland Engineering" trainer (its spells require skill line 2505, which 7.3.5 does not have).
--    In 7.3.5 all engineering trainers share one list: the 4.3.4 TDB binds 17637 to trainer 407, and 407 is what
--    17634 K. Lee Smallfry and 18 other engineering trainers use here. 1 row updated.
-- 3. "Table `creature_trainer` references non-existing gossip menu option (MenuID 5665 OptionID 29500) for
--    CreatureID 56068 and TrainerID 10, ignoring": 29500 is the GossipOptionID of that option in later builds
--    (TrinityCore master gossip_menu_option: menu 5665, GossipOptionID 29500, OptionID 0), not an OptionID. The
--    correct row (56068, 10, 5665, 0) already exists. 1 row deleted.
-- 4. "[Condition SourceType: 31 (Trainer Spell), SourceGroup: 580, SourceEntry: 10711 / 10714, ConditionType: 16
--    (Race)] has non existing racemask (2048 / 8192), skipped": the two masks include Dark Iron Dwarf (2048) and
--    Mag'har Orc (8192), races added in 8.0. The whole condition is skipped, so the battle pet trainer teaches the
--    dwarf / gnome and the orc / troll racial pet to every race. The later-expansion bit is removed:
--    2116 -> 68 (Dwarf, Gnome), 8322 -> 130 (Orc, Troll). 2 rows updated.
-- Validation: spell ids checked against the 7.3.5 Spell.db2 id list; trainer 407 exists (233 spells); dry run in a
-- rolled-back transaction.

DELETE FROM `trainer_spell` WHERE (`TrainerId` = 4 AND `SpellId` = 264578)
    OR (`TrainerId` = 10 AND `SpellId` IN (271617, 271657, 271659, 271661, 271663, 271665, 271673))
    OR (`TrainerId` = 37 AND `SpellId` = 264435) OR (`TrainerId` = 62 AND `SpellId` = 42613)
    OR (`TrainerId` = 105 AND `SpellId` = 264212) OR (`TrainerId` = 119 AND `SpellId` = 264533)
    OR (`TrainerId` = 125 AND `SpellId` = 264457) OR (`TrainerId` = 126 AND `SpellId` = 264478)
    OR (`TrainerId` = 136 AND `SpellId` IN (264633, 264639)) OR (`TrainerId` = 157 AND `SpellId` = 264617)
    OR (`TrainerId` = 383 AND `SpellId` = 264495) OR (`TrainerId` = 424 AND `SpellId` = 265820)
    OR (`TrainerId` = 425 AND `SpellId` = 265838) OR (`TrainerId` = 426 AND `SpellId` = 265856);

UPDATE `creature_trainer` SET `TrainerID` = 407 WHERE `CreatureID` = 17637 AND `TrainerID` = 870;

DELETE FROM `creature_trainer` WHERE `CreatureID` = 56068 AND `TrainerID` = 10 AND `MenuID` = 5665 AND `OptionID` = 29500;

UPDATE `conditions` SET `ConditionValue1` = 68, `Comment` = 'Spell is taught if player is Dwarf or Gnome'
    WHERE `SourceTypeOrReferenceId` = 31 AND `SourceGroup` = 580 AND `SourceEntry` = 10711 AND `ConditionTypeOrReference` = 16 AND `ConditionValue1` = 2116;
UPDATE `conditions` SET `ConditionValue1` = 130, `Comment` = 'Spell is taught if player is Orc or Troll'
    WHERE `SourceTypeOrReferenceId` = 31 AND `SourceGroup` = 580 AND `SourceEntry` = 10714 AND `ConditionTypeOrReference` = 16 AND `ConditionValue1` = 8322;
