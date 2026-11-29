-- Mythic Keystone dungeons (ChallengeMode.Enable): completed runs, their members, and the data of each character's keystone
CREATE TABLE IF NOT EXISTS `challenge_mode_run` (
  `id` bigint unsigned NOT NULL,
  `challengeId` int unsigned NOT NULL DEFAULT '0' COMMENT 'MapChallengeMode.db2',
  `mapId` int unsigned NOT NULL DEFAULT '0',
  `level` int unsigned NOT NULL DEFAULT '0' COMMENT 'keystone level',
  `affix1` int unsigned NOT NULL DEFAULT '0',
  `affix2` int unsigned NOT NULL DEFAULT '0',
  `affix3` int unsigned NOT NULL DEFAULT '0',
  `duration` int unsigned NOT NULL DEFAULT '0' COMMENT 'milliseconds, death penalties included',
  `completedTime` bigint NOT NULL DEFAULT '0',
  `timerLevel` tinyint unsigned NOT NULL DEFAULT '0' COMMENT 'time limits beaten, 0 = not in time',
  `deaths` int unsigned NOT NULL DEFAULT '0',
  `guildId` bigint unsigned NOT NULL DEFAULT '0' COMMENT 'guild run, 0 = none',
  PRIMARY KEY (`id`),
  KEY `idx_challenge` (`challengeId`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

CREATE TABLE IF NOT EXISTS `challenge_mode_run_member` (
  `runId` bigint unsigned NOT NULL,
  `guid` bigint unsigned NOT NULL,
  `specId` smallint unsigned NOT NULL DEFAULT '0',
  PRIMARY KEY (`runId`,`guid`),
  KEY `idx_guid` (`guid`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

CREATE TABLE IF NOT EXISTS `character_challenge_key` (
  `guid` bigint unsigned NOT NULL,
  `challengeId` int unsigned NOT NULL DEFAULT '0' COMMENT 'MapChallengeMode.db2',
  `level` int unsigned NOT NULL DEFAULT '0',
  `affix1` int unsigned NOT NULL DEFAULT '0',
  `affix2` int unsigned NOT NULL DEFAULT '0',
  `affix3` int unsigned NOT NULL DEFAULT '0',
  `isCharged` tinyint unsigned NOT NULL DEFAULT '1',
  PRIMARY KEY (`guid`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
