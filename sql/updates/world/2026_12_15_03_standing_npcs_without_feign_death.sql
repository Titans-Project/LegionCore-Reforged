-- NPCs to talk to, trade with or click stand up: they had the feign death flag without any of the death auras Blizzard gives to NPCs lying on purpose
UPDATE `creature_template` SET `unit_flags2` = `unit_flags2` & ~0x1 WHERE `entry` IN
(41125, 44311, 44313, 67639, 75081, 82569, 92688, 95272, 98461, 102025, 107519, 112618, 113985);

-- the invasion spawns of the Dreadmaul orcs at Nethergarde keep lying down
DELETE FROM `creature_addon` WHERE `guid` IN (255107, 255056, 255082);
INSERT INTO `creature_addon` (`guid`, `path_id`, `mount`, `bytes1`, `bytes2`, `emote`, `auras`) VALUES
(255107, 0, 0, 0, 0, 0, '29266'),
(255056, 0, 0, 0, 0, 0, '29266'),
(255082, 0, 0, 0, 0, 0, '29266');
