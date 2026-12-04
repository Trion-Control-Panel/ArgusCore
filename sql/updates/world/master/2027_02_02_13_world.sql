-- Creatures of Legion dungeons: restore the level scaling on Normal difficulty.
--
-- creature_template_difficulty has the scaling range of a creature (for the Legion dungeons 98-110) on its
-- DifficultyID 0 row. A creature without a DifficultyID 1 (Normal dungeon) row falls back to that row and scales
-- with the player. The creatures of Darkheart Thicket (map 1466, all 28) and some of Vault of the Wardens (1493)
-- and Court of Stars (1571) also have a DifficultyID 1 row, and on it the four scaling columns are 0, so on Normal
-- they were fixed at level 110 and hit a level 98-109 character with level 110 damage.
--
-- Reconstructed data: the values are copied from the creature's own DifficultyID 0 row, they are not sniffed for
-- DifficultyID 1. Heroic and Mythic rows are left alone - those difficulties are level 110 only.

UPDATE `creature_template_difficulty` d1
JOIN `creature_template_difficulty` d0 ON d0.`Entry` = d1.`Entry` AND d0.`DifficultyID` = 0
SET d1.`LevelScalingMin` = d0.`LevelScalingMin`,
    d1.`LevelScalingMax` = d0.`LevelScalingMax`,
    d1.`LevelScalingDeltaMin` = d0.`LevelScalingDeltaMin`,
    d1.`LevelScalingDeltaMax` = d0.`LevelScalingDeltaMax`
WHERE d1.`DifficultyID` = 1
  AND d1.`LevelScalingMin` = 0 AND d1.`LevelScalingMax` = 0
  AND d0.`LevelScalingMin` > 0 AND d0.`LevelScalingMax` > 0;
