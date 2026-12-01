-- creature_template_model: thirteen "High Overlord Saurfang" templates had no display id at all.
--
-- Startup errors removed (13 lines):
--   "Creature (Entry: N) does not have any existing display id in creature_template_model."
--
-- Source: AshamaneCore and DestinyCore creature_template.modelid1 = 14732 for all thirteen entries (modelid2-4 are 0 in
-- both). Display 14732 is in CreatureDisplayInfo.db2 7.3.5.26972 and is the display the existing Saurfang templates
-- use. Only templates that have no model row get one. One of the thirteen (73716) is spawned.
--
-- Rows: 13 inserted. Validated with a rolled back dry run on the test database.

INSERT INTO `creature_template_model` (`CreatureID`, `Idx`, `CreatureDisplayID`, `Probability`, `VerifiedBuild`)
SELECT t.`entry`, 0, 14732, 1, 0 FROM `creature_template` t
WHERE t.`entry` IN (73716, 89753, 91195, 91498, 93773, 93791, 93795, 100636, 109071, 110519, 111105, 111106, 112590)
    AND NOT EXISTS (SELECT 1 FROM `creature_template_model` m WHERE m.`CreatureID`=t.`entry`);
