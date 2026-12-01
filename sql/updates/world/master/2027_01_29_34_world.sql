-- areatrigger_create_properties: clear values that do not exist in the 7.3.5.26972 client.
--
-- What was wrong (7 startup errors, the loader already resets each value, so nothing changes at runtime):
--   * SpellForVisuals 294534 (custom 86) and 294566 (16508): spell ids from a later expansion, not in Spell.db2
--     ("... with invalid SpellForVisual N, set to none").
--   * SpellForVisuals 0 (custom 87, custom 88, 8812): 0 is not a spell; "no visual" is NULL in this column.
--   * ScaleCurveId 32462 (1532) and MoveCurveId 21753 (21832): not in Curve.db2 ("... with invalid ScaleCurveId /
--     MoveCurveId (N), set to 0!").
-- Source: client Spell.db2 (triage.c_Spell) and Curve.db2 (logs/db2csv/Curve.csv), build 7.3.5.26972.
-- Rows: 7 updated, keyed by (Id, IsCustom) and the old value (idempotent).

UPDATE `areatrigger_create_properties` SET `SpellForVisuals` = NULL WHERE `Id` = 86 AND `IsCustom` = 1 AND `SpellForVisuals` = 294534;
UPDATE `areatrigger_create_properties` SET `SpellForVisuals` = NULL WHERE `Id` = 16508 AND `IsCustom` = 0 AND `SpellForVisuals` = 294566;
UPDATE `areatrigger_create_properties` SET `SpellForVisuals` = NULL WHERE `Id` IN (87, 88) AND `IsCustom` = 1 AND `SpellForVisuals` = 0;
UPDATE `areatrigger_create_properties` SET `SpellForVisuals` = NULL WHERE `Id` = 8812 AND `IsCustom` = 0 AND `SpellForVisuals` = 0;
UPDATE `areatrigger_create_properties` SET `ScaleCurveId` = 0 WHERE `Id` = 1532 AND `IsCustom` = 0 AND `ScaleCurveId` = 32462;
UPDATE `areatrigger_create_properties` SET `MoveCurveId` = 0 WHERE `Id` = 21832 AND `IsCustom` = 0 AND `MoveCurveId` = 21753;
