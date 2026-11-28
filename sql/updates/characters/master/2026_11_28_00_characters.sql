-- Legion class hall: the hall itself, its talents, followers (champions and troops) and their equipment and temporary
-- abilities, troop orders, missions and the troops missions used up. Kept apart from the character_garrison tables,
-- which hold the Warlords garrison. No foreign keys to character_class_hall: its row is saved by delete and insert,
-- so a cascading link would wipe the rest on every save; the core deletes these rows itself.

CREATE TABLE IF NOT EXISTS `character_class_hall` (
  `guid` bigint unsigned NOT NULL,
  `siteLevelId` int unsigned NOT NULL DEFAULT '0' COMMENT 'GarrSiteLevel.db2 id (560 = site 161, level 1)',
  `followerActivationsRemaining` int unsigned NOT NULL DEFAULT '1' COMMENT 'reset to 1 with the daily quest reset',
  PRIMARY KEY (`guid`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci COMMENT='Legion class hall, one row per character';

CREATE TABLE IF NOT EXISTS `character_class_hall_expired_troop` (
  `guid` bigint unsigned NOT NULL,
  `idx` tinyint unsigned NOT NULL,
  `followerId` int unsigned NOT NULL,
  `expireTime` bigint NOT NULL,
  PRIMARY KEY (`guid`,`idx`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci COMMENT='Legion class hall troops used up by missions, kept for a revive';

CREATE TABLE IF NOT EXISTS `character_class_hall_follower` (
  `dbId` bigint unsigned NOT NULL,
  `guid` bigint unsigned NOT NULL,
  `followerId` int unsigned NOT NULL COMMENT 'GarrFollower.db2 id',
  `quality` int unsigned NOT NULL DEFAULT '0',
  `level` int unsigned NOT NULL DEFAULT '0',
  `itemLevelWeapon` int unsigned NOT NULL DEFAULT '0',
  `itemLevelArmor` int unsigned NOT NULL DEFAULT '0',
  `xp` int unsigned NOT NULL DEFAULT '0',
  `durability` int unsigned NOT NULL DEFAULT '0',
  `status` int unsigned NOT NULL DEFAULT '0',
  `missionId` int unsigned NOT NULL DEFAULT '0' COMMENT '0 while the follower is free',
  PRIMARY KEY (`dbId`),
  KEY `idx_guid` (`guid`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci COMMENT='Legion class hall followers';

CREATE TABLE IF NOT EXISTS `character_class_hall_follower_equipment` (
  `guid` bigint unsigned NOT NULL,
  `dbId` bigint unsigned NOT NULL,
  `slot` tinyint unsigned NOT NULL,
  `abilityId` int unsigned NOT NULL,
  PRIMARY KEY (`dbId`,`slot`),
  KEY `idx_guid` (`guid`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci COMMENT='Legion class hall champion equipment';

CREATE TABLE IF NOT EXISTS `character_class_hall_follower_temporary_ability` (
  `guid` bigint unsigned NOT NULL,
  `dbId` bigint unsigned NOT NULL,
  `abilityId` int unsigned NOT NULL,
  PRIMARY KEY (`dbId`,`abilityId`),
  KEY `idx_guid` (`guid`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci COMMENT='Legion class hall champion abilities until the next completed mission';

CREATE TABLE IF NOT EXISTS `character_class_hall_mission` (
  `guid` bigint unsigned NOT NULL,
  `missionId` int unsigned NOT NULL,
  `dbId` bigint unsigned NOT NULL,
  `offerTime` bigint NOT NULL DEFAULT '0',
  `startTime` bigint NOT NULL DEFAULT '0' COMMENT '0 while only offered',
  `successChance` int NOT NULL DEFAULT '0',
  `missionDuration` int unsigned NOT NULL DEFAULT '0' COMMENT '0 = the mission''s own duration',
  `bonusWon` tinyint unsigned NOT NULL DEFAULT '0',
  `state` tinyint unsigned NOT NULL DEFAULT '0' COMMENT '0 offered, 1 in progress, 2 completed',
  PRIMARY KEY (`guid`,`missionId`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci COMMENT='Legion class hall missions';

CREATE TABLE IF NOT EXISTS `character_class_hall_shipment` (
  `guid` bigint unsigned NOT NULL,
  `shipmentId` bigint unsigned NOT NULL,
  `charShipmentId` int unsigned NOT NULL,
  `creationTime` bigint NOT NULL DEFAULT '0',
  `duration` int unsigned NOT NULL DEFAULT '0',
  PRIMARY KEY (`guid`,`shipmentId`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci COMMENT='Legion class hall troop orders';

CREATE TABLE IF NOT EXISTS `character_class_hall_talent` (
  `guid` bigint unsigned NOT NULL,
  `talentId` int unsigned NOT NULL COMMENT 'GarrTalent.db2 id',
  `researchStartTime` bigint NOT NULL DEFAULT '0',
  `flags` int unsigned NOT NULL DEFAULT '0',
  PRIMARY KEY (`guid`,`talentId`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci COMMENT='Legion class hall talents';
