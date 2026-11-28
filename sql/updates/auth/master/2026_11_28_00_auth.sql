DELETE FROM `rbac_linked_permissions` WHERE `linkedId` IN (890,891,892,893,894,895);
DELETE FROM `rbac_permissions` WHERE `id` IN (890,891,892,893,894,895);

INSERT INTO `rbac_permissions` (`id`,`name`) VALUES
(890,'Command: scenario info'),
(891,'Command: scenario event'),
(892,'Command: scenario advance'),
(893,'Command: dev as'),
(894,'Command: dev target'),
(895,'Command: dev mark');

INSERT INTO `rbac_linked_permissions` (`id`,`linkedId`) VALUES
(193,890),
(193,891),
(193,892),
(192,893),
(192,894),
(192,895);
