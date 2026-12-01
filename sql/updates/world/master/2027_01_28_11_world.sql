-- World states bound only to maps that do not exist in 7.3.5.26972 Map.db2 (later expansions): the loader ignored
-- each of them with "nonempty MapIDs but no valid map id was found".
DELETE FROM `world_state` WHERE `ID` IN
(13812, 13814, 13816, 13818, 14137, 14139, 14141, 14143, 14403, 14405, 14406, 14408, 14419, 14421, 14423, 14425, 14441, 14522, 14549, 14553, 14554,
14557, 14560, 14563, 14597, 14694, 14696, 14715, 14718, 14721, 14724, 14736, 14861, 14862, 14864, 14866, 14892, 14894, 14895, 14931, 15039, 15059,
15062, 15168, 15170, 15205);
