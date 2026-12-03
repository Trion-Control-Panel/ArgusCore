-- Battle Pay: battlepay_display_info columns named after what the client does with them.
--
-- Read from the 7.3.5.26972 client (the routine that builds the data of a shop tile): of the two optional numbers
-- that lead a display info, the first is the ICON of the tile and the second is a UiModelScene that overrides the
-- scene of the tile's 3D models. The table had them as `CreatureDisplayInfoID` (sent first) and `FileDataID` (sent
-- second), following the reference cores, so an icon id stored in `FileDataID` was sent as a scene id.
-- From now on `FileDataID` is sent first (the icon) and the former `CreatureDisplayInfoID` column, renamed to
-- `UiModelSceneID`, is sent second. The 3D models themselves are the battlepay_display_info_visuals rows.
-- No row carried a value in either column (the only display info left is 200, Character Boost, both 0).

ALTER TABLE `battlepay_display_info`
  CHANGE COLUMN `CreatureDisplayInfoID` `UiModelSceneID` INT UNSIGNED NOT NULL DEFAULT 0 AFTER `FileDataID`;
