-- Guild profession window: the two primary professions of each guild member and the recipes known in them, so the
-- roster and the guild recipe list can show members who are offline. A row is rewritten by the core when a member logs
-- in or out with changed professions and removed when the member leaves the guild; members get their rows at their
-- first login after this update.

CREATE TABLE IF NOT EXISTS `guild_member_profession` (
  `guid` bigint unsigned NOT NULL,
  `slot` tinyint unsigned NOT NULL COMMENT 'primary profession slot, 0 or 1',
  `skillId` smallint unsigned NOT NULL DEFAULT '0' COMMENT 'SkillLine.db2 id',
  `skillRank` smallint unsigned NOT NULL DEFAULT '0' COMMENT 'skill value at the last update',
  `skillStep` smallint unsigned NOT NULL DEFAULT '0',
  `recipes` varbinary(300) NOT NULL COMMENT 'known recipes, one bit per SkillLineAbility.db2 UniqueBit',
  PRIMARY KEY (`guid`,`slot`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci COMMENT='Guild member professions and known recipes';
