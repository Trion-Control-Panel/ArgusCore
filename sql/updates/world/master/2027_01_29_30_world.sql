-- world_state: remove map ids and area ids that do not exist in the 7.3.5.26972 client from the MapIDs / AreaIDs lists.
--
-- What was wrong: 182 rows list one or more maps that are not in Map.db2 next to maps that are (265 startup errors
--   "contains a world state N with invalid MapID (M), map ignored"), and 52 rows list area 10176 that is not in AreaTable.db2
--   (52 errors "... with invalid AreaID (10176), area ignored"). The rows came from a later-expansion world_state dump.
--   Absent maps: 2197 (85 rows), 2118 (52), 2107 (23), 2177 (23), 2106 (12), 1825, 1911, 2167, 2373, 2509, 2511, 2547 (10 each).
--   The last map of 7.3.5 is 1903; 1825 is not in the 7.3.5 Map.db2 either. Absent area: 10176.
-- Source: client Map.db2 / AreaTable.db2 7.3.5.26972 (logs/db2csv, test database triage.c_Map and triage.c_AreaTable).
-- Effect: none at runtime - WorldStateMgr::LoadFromDB already drops exactly these tokens when it parses the lists; the
--   stored lists now equal what the loader keeps. No row is deleted and every row keeps at least one valid map.
--   For the 52 area rows the list becomes '4197' (Wintergrasp), which is the valid area they already named.
-- Rows: 182 MapIDs updates in 8 statements, 52 AreaIDs updates in 1 statement(s). Each UPDATE is keyed by ID and by
--   the old list value, so the file is idempotent.
-- Validation: the tokens removed were computed from the live table and reproduce the error log exactly (265 + 52).

UPDATE `world_state` SET `MapIDs`='30' WHERE `MapIDs`='30,2197' AND `ID` IN (
    601, 602, 801, 804, 922, 923, 1043, 1044, 1181, 1182, 1183, 1184, 1185, 1186, 1187, 1188, 1301, 1302, 1303, 1304, 1325, 1326, 1327, 1328, 1329,
    1330, 1331, 1332, 1333, 1334, 1335, 1336, 1337, 1338, 1339, 1340, 1341, 1342, 1343, 1344, 1346, 1347, 1348, 1349, 1351, 1352, 1355, 1356, 1357,
    1358, 1359, 1360, 1361, 1362, 1363, 1364, 1365, 1366, 1367, 1368, 1370, 1371, 1372, 1373, 1374, 1375, 1376, 1377, 1378, 1379, 1380, 1381, 1382,
    1383, 1384, 1385, 1387, 1388, 1389, 1390, 1392, 1393, 1394, 1395, 1966);

UPDATE `world_state` SET `MapIDs`='489,726' WHERE `MapIDs`='489,726,2106' AND `ID` IN (
    1545, 1546, 1547, 1581, 1582, 1601, 4247, 4248, 17303);

UPDATE `world_state` SET `MapIDs`='489' WHERE `MapIDs`='489,2106' AND `ID` IN (
    1664, 2338, 2339);

UPDATE `world_state` SET `MapIDs`='529,566,761,968,1105,1681' WHERE `MapIDs`='529,566,761,968,1105,1681,2107,2177' AND `ID` IN (
    1776, 1777, 1780);

UPDATE `world_state` SET `MapIDs`='529,761,1681' WHERE `MapIDs`='529,761,1681,2107,2177' AND `ID` IN (
    1778, 1779, 3644, 3645);

UPDATE `world_state` SET `MapIDs`='529,1681' WHERE `MapIDs`='529,1681,2107,2177' AND `ID` IN (
    1955, 5834, 8799, 8805, 8808, 8809, 17322, 17323, 17324, 17325, 17326, 17327, 17328, 17329, 17330, 17331);

UPDATE `world_state` SET `MapIDs`='571' WHERE `MapIDs`='571,2118' AND `ID` IN (
    3490, 3491, 3680, 3681, 3698, 3699, 3700, 3701, 3702, 3703, 3704, 3705, 3706, 3710, 3711, 3712, 3713, 3714, 3749, 3750, 3751, 3752, 3753, 3754,
    3755, 3756, 3757, 3758, 3759, 3760, 3761, 3762, 3763, 3764, 3765, 3766, 3767, 3768, 3769, 3770, 3771, 3772, 3773, 3781, 3801, 3802, 3803, 4022,
    4023, 4024, 4025, 4354);

UPDATE `world_state` SET `MapIDs`='559,562,572,617,618,980,1134,1504,1505,1552,1672' WHERE `MapIDs`='559,562,572,617,618,980,1134,1504,1505,1552,1672,1825,1911,2167,2373,2509,2511,2547' AND `ID` IN (
    3600, 3601, 3610, 8524, 8529, 13401, 15480, 15481, 21322, 21427);

UPDATE `world_state` SET `AreaIDs`='4197' WHERE `AreaIDs`='4197,10176' AND `ID` IN (
    3490, 3491, 3680, 3681, 3698, 3699, 3700, 3701, 3702, 3703, 3704, 3705, 3706, 3710, 3711, 3712, 3713, 3714, 3749, 3750, 3751, 3752, 3753, 3754,
    3755, 3756, 3757, 3758, 3759, 3760, 3761, 3762, 3763, 3764, 3765, 3766, 3767, 3768, 3769, 3770, 3771, 3772, 3773, 3781, 3801, 3802, 3803, 4022,
    4023, 4024, 4025, 4354);
