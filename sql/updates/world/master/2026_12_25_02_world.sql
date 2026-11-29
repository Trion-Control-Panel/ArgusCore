-- Aura of Sacrifice (183416): "damage taken by allies within $s2 yds" - EFFECT_1 base value is 10, the areatrigger
-- added by 2026_08_11_07 used an unsourced 20 yards.
UPDATE `areatrigger_create_properties` SET `ShapeData0` = 10, `ShapeData1` = 10 WHERE `Id` = 6777 AND `IsCustom` = 0;
