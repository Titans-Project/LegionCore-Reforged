-- Horse and Peachick: only their corpses lie dead, as on retail; the template made every one of them lie down
UPDATE `creature_template` SET `unit_flags` = 0, `unit_flags2` = 2048 WHERE `entry` = 385;
UPDATE `creature_template` SET `unit_flags` = 0, `unit_flags2` = 0 WHERE `entry` = 76915;
UPDATE `creature_template_addon` SET `auras` = '', `bytes1` = 0 WHERE `entry` = 385;

-- the dead horses of Draenor and the peachick Caleb mourns in Talador
DELETE FROM `creature_addon` WHERE `guid` IN (376900, 376901, 331616);
INSERT INTO `creature_addon` (`guid`, `path_id`, `mount`, `bytes1`, `bytes2`, `emote`, `auras`) VALUES
(376900, 0, 0, 262144, 0, 0, '159474'),
(376901, 0, 0, 262144, 0, 0, '159474'),
(331616, 0, 0, 0, 0, 0, '29266');
