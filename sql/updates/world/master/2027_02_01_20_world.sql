-- gameobject_template / gameobject_template_addon: the five capture points of Arathi Basin (227420, 227522, 227536, 227538, 227544).
--
-- battleground_arathi_basin.cpp counts nodes through GAMEOBJECT_TYPE_CAPTURE_POINT objects, and the 7.3.5 client is built for
-- them: AreaPOI.db2 26972 gives the five Arathi Basin map icons (1612 Stables, 1618 Blacksmith, 1623 Lumber Mill, 1628 Gold Mine,
-- 1632 Farm, ContinentID 529) the world states 5834, 8799, 8805, 8809 and 8808, and AreaPOIState.db2 26972 reads them as
-- 2 / 3 contested, 4 "Horde Controlled", 5 "Alliance Controlled" - the values a capture point writes into its worldState1.
-- The classic banners 180087 - 180091 name the spells 23932 - 23938, which are not in Spell.db2 26972, and the classic node
-- world states (1767 - 1795, 1842 - 1846) are not in WorldStateUI.db2 / AreaPOI.db2 26972 any more.
-- The five templates were missing here. Source: the gameobject_template rows of AshamaneCore and DestinyCore (identical in the
-- two dumps, sniffed on 6.0.3.19243, French client), which are the objects BattlegroundAB.h of both 7.3.5 cores spawns
-- (BG_AB_OBJECTID_NODE_BANNER_0 .. 4). Checked field by field against 7.3.5 data:
--   displayId 21202: GameObjectDisplayInfo.db2 26972, the display of the Battle for Gilneas capture points 228050 / 228052 /
--     228053 that are already in this table from a 7.0.3.22624 sniff, with the same layout;
--   Data4 - Data9 (assault / capture / defend texts): the 30 BroadcastText ids are in hotfixes.broadcast_text with VerifiedBuild
--     26365 and name the right node and side ("$n has assaulted the Stables!", "The Horde has taken the Farm!", ...);
--   Data10 (world state): the AreaPOI.db2 26972 world state of the same node, see above;
--   Data17 - Data21 (spell visuals 42975, 42976, 42978, 42979, 42980): SpellVisual.db2 26972, same as 228050.
-- Two values are NOT taken from the 6.0.3 rows:
--   name: 'Capture Point' (the 7.0.3 row of 228050) instead of the French 'Point de capture';
--   Data3 (lock): 2178 instead of 93. Lock.db2 26972 id 93 is a lock type 12 lock ("Open Tinkering", opened by the one second
--     spell 6477 "Opening"); lock 2178 is the lock of the 7.0.3 sniffed capture points 228050 - 228053 and is opened by spell
--     156098 "Capturing" with a 6 second cast, the capture time patch 6.2.0 (2015-06-23) gave Arathi Basin ("Capturing a point in
--     Arathi Basin now takes 6 seconds"). No 7.x sniff of these five entries is available, so this value is an inference from the
--     sister objects: if a 7.x row turns up, Data3 is the field to compare.
-- VerifiedBuild is therefore 0. The addon rows (faction 0, flags 0) are those of both references and of 228050.
-- Rows: 5 gameobject_template, 5 gameobject_template_addon. Validated with a rolled back dry run on the test database.

DELETE FROM `gameobject_template` WHERE `entry` IN (227420, 227522, 227536, 227538, 227544);
INSERT INTO `gameobject_template` (`entry`, `type`, `displayId`, `name`, `IconName`, `castBarCaption`, `unk1`, `size`,
    `Data0`, `Data1`, `Data2`, `Data3`, `Data4`, `Data5`, `Data6`, `Data7`, `Data8`, `Data9`, `Data10`,
    `Data11`, `Data12`, `Data13`, `Data14`, `Data15`, `Data16`, `Data17`, `Data18`, `Data19`, `Data20`, `Data21`,
    `Data22`, `Data23`, `Data24`, `Data25`, `Data26`, `Data27`, `Data28`, `Data29`, `Data30`, `Data31`, `Data32`, `Data33`,
    `RequiredLevel`, `AIName`, `ScriptName`, `StringId`, `VerifiedBuild`) VALUES
(227420, 42, 21202, 'Capture Point', '', '', '', 1,
    60000, 0, 1, 2178, 10200, 10204, 10201, 10199, 10203, 10202, 5834,
    28523, 28527, 28525, 28522, 28526, 28524, 42975, 42976, 42978, 42979, 42980,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, '', '', NULL, 0), -- Stables
(227522, 42, 21202, 'Capture Point', '', '', '', 1,
    60000, 0, 1, 2178, 10212, 10214, 10216, 10211, 10213, 10215, 8799,
    8876, 8773, 8770, 8874, 8769, 8774, 42975, 42976, 42978, 42979, 42980,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, '', '', NULL, 0), -- Blacksmith
(227536, 42, 21202, 'Capture Point', '', '', '', 1,
    60000, 0, 1, 2178, 10218, 91869, 10222, 10217, 91868, 10221, 8808,
    39398, 39399, 39400, 39401, 39402, 39403, 42975, 42976, 42978, 42979, 42980,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, '', '', NULL, 0), -- Farm
(227538, 42, 21202, 'Capture Point', '', '', '', 1,
    60000, 0, 1, 2178, 10231, 10233, 10235, 10230, 10232, 10234, 8809,
    39404, 39405, 39406, 39407, 39408, 39409, 42975, 42976, 42978, 42979, 42980,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, '', '', NULL, 0), -- Gold Mine
(227544, 42, 21202, 'Capture Point', '', '', '', 1,
    60000, 0, 1, 2178, 10225, 10227, 10229, 10224, 10226, 10228, 8805,
    39387, 39388, 39389, 39390, 39391, 39392, 42975, 42976, 42978, 42979, 42980,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, '', '', NULL, 0); -- Lumber Mill

DELETE FROM `gameobject_template_addon` WHERE `entry` IN (227420, 227522, 227536, 227538, 227544);
INSERT INTO `gameobject_template_addon` (`entry`, `faction`, `flags`, `mingold`, `maxgold`, `artkit0`, `artkit1`, `artkit2`, `artkit3`, `artkit4`,
    `WorldEffectID`, `AIAnimKitID`) VALUES
(227420, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0),
(227522, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0),
(227536, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0),
(227538, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0),
(227544, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
