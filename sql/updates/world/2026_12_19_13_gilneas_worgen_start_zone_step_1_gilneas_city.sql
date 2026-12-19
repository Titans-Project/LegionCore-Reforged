-- Worgen start zone, step 1: Gilneas City, from Lockdown! to Royal Orders

-- Lockdown! is offered by Prince Liam instead of being accepted on its own
UPDATE `quest_template` SET `Flags` = `Flags` & ~0x80000 WHERE `ID` = 14078;

-- Something's Amiss is offered by Lieutenant Walden instead of being accepted on its own
UPDATE `quest_template` SET `Flags` = `Flags` & ~0x80000 WHERE `ID` = 14091;

-- the panicked citizens cower all the time instead of standing up between two cowers
UPDATE `creature_template_addon` SET `emote` = 431, `auras` = '' WHERE `entry` IN (34851, 44086);

-- the crows perched on Lieutenant Walden's body before Lockdown! is turned in
DELETE FROM `creature` WHERE `guid` BETWEEN 15100100 AND 15100107;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`) VALUES
(15100100, 50260, 654, 4755, 4756, 1, 1, -1408.59, 1443.69, 36.0939, 0.750492, 60),
(15100101, 50260, 654, 4755, 4756, 1, 1, -1405.48, 1444.84, 35.6393, 4.83456, 60),
(15100102, 50260, 654, 4755, 4756, 1, 1, -1406.9, 1446.51, 35.6393, 0.698132, 60),
(15100103, 50260, 654, 4755, 4756, 1, 1, -1401.52, 1448.19, 35.6393, 4.7822, 60),
(15100104, 50260, 654, 4755, 4756, 1, 1, -1407.2, 1441.68, 35.6393, 2.19912, 60),
(15100105, 50260, 654, 4755, 4756, 1, 1, -1407.16, 1445.04, 35.6393, 4.11898, 60),
(15100106, 50260, 654, 4755, 4756, 1, 1, -1403.54, 1446.68, 35.6393, 2.61799, 60),
(15100107, 50260, 654, 4755, 4756, 1, 1, -1403.39, 1444.31, 35.6393, 2.60054, 60);

-- Lieutenant Walden lies dead with the flags of the retail data, without a gossip option
UPDATE `creature_template` SET `npcflag` = 2, `unit_flags` = 537165824, `unit_flags2` = 2049, `dynamicflags` = 32 WHERE `entry` = 34863;
UPDATE `creature` SET `unit_flags` = 0, `dynamicflags` = 0, `npcflag` = 0 WHERE `guid` = 149781 AND `id` = 34863;

-- Lieutenant Walden's body stays where he fell once Something's Amiss is taken
UPDATE `creature` SET `phaseMask` = 3 WHERE `guid` = 149781 AND `id` = 34863;

-- the shadowy figures watching from the rooftops before Lockdown! is turned in
UPDATE `creature_template` SET `unit_flags` = 33587456, `unit_flags2` = 2099200 WHERE `entry` = 34867;
DELETE FROM `creature_addon` WHERE `guid` BETWEEN 15100110 AND 15100119;
DELETE FROM `creature` WHERE `guid` BETWEEN 15100110 AND 15100119;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`) VALUES
(15100110, 34867, 654, 4755, 4756, 1, 1, -1446.23, 1340.99, 71.1573, 1.857, 120),
(15100111, 34867, 654, 4755, 4756, 1, 1, -1464.9, 1450.8, 71.7703, 6.25706, 120),
(15100112, 34867, 654, 4755, 4756, 1, 1, -1387.78, 1394.85, 72.979, 1.50098, 120),
(15100113, 34867, 654, 4755, 4756, 1, 1, -1531.32, 1370.04, 71.8353, 2.19912, 120),
(15100114, 34867, 654, 4755, 4756, 1, 1, -1421.44, 1380.91, 72.8718, 1.53589, 120),
(15100115, 34867, 654, 4755, 4756, 1, 1, -1420.48, 1425.66, 73.8688, 1.52431, 120),
(15100116, 34867, 654, 4755, 4756, 1, 1, -1536.08, 1371.51, 60.5625, 1.55334, 120),
(15100117, 34867, 654, 4755, 4756, 1, 1, -1506.93, 1321.81, 76.1925, 3.45679, 120),
(15100118, 34867, 654, 4755, 4756, 1, 1, -1566.02, 1410.03, 71.1312, 0.139626, 120),
(15100119, 34867, 654, 4755, 4756, 1, 1, -1421.56, 1386.36, 71.8834, 1.59584, 120);
INSERT INTO `creature_addon` (`guid`, `bytes1`, `bytes2`, `auras`) VALUES
(15100110, 8, 1, '39662'),
(15100116, 8, 1, '39662');

-- the guards hold their posts and the rampaging worgen come back after 20 seconds instead of 1
UPDATE `creature` SET `MovementType` = 0, `spawndist` = 0 WHERE `id` = 34916 AND `map` = 654;
UPDATE `creature` SET `spawntimesecs` = 20 WHERE `id` = 34884 AND `map` = 654 AND `spawntimesecs` < 20;

-- the citizen chased out of a house by a worgen runs off and cries for help like the others
UPDATE `creature_template` SET `ScriptName` = 'npc_frightened_citizen', `AIName` = '' WHERE `entry` = 35836;
DELETE FROM `creature_text` WHERE `CreatureID` = 35836 AND `GroupID` = 0;
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextID`, `comment`) VALUES
(35836, 0, 0, 'Help!', 12, 0, 100, 430, 0, 0, 36040, 'Frightened Citizen - fleeing a worgen'),
(35836, 0, 1, 'There''s one after me!', 12, 0, 100, 430, 0, 0, 36039, 'Frightened Citizen - fleeing a worgen');

-- Royal Orders needs All Hell Breaks Loose and Evacuate the Merchant Square only, Gwen Armstead stands ready,
-- four worgen at work (hammer, potions, a workbench, an anvil) and the worgen next to a guard fight at his post
UPDATE `quest_template_addon` SET `ExclusiveGroup` = 0, `NextQuestID` = 0 WHERE `ID` = 14094;

UPDATE `creature` SET `equipment_id` = 1 WHERE `guid` = 148451 AND `id` = 34936;
DELETE FROM `creature_addon` WHERE `guid` = 148451;
INSERT INTO `creature_addon` (`guid`, `bytes2`, `emote`) VALUES (148451, 1, 333);

DELETE FROM `creature_equip_template` WHERE `CreatureID` = 34884 AND `ID` = 2;
INSERT INTO `creature_equip_template` (`CreatureID`, `ID`, `ItemID1`) VALUES (34884, 2, 5956);
DELETE FROM `creature_addon` WHERE `guid` IN (146957713, 146957779, 146957865, 146957872, 15100120, 15100121, 15100122, 15100123);
DELETE FROM `creature` WHERE `guid` IN (146957713, 146957779, 146957865, 146957872, 15100120, 15100121, 15100122, 15100123);
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`) VALUES
(15100120, 34884, 654, 4755, 4756, 1, 2, 2, -1470.52, 1382.87, 36.0047, 3.98985, 300),
(15100121, 34884, 654, 4755, 4756, 1, 2, 0, -1480.51, 1439.48, 35.9552, 1.62894, 300),
(15100122, 34884, 654, 4755, 4756, 1, 2, 0, -1521.99, 1383.05, 36.003, 4.64882, 300),
(15100123, 34884, 654, 4755, 4756, 1, 2, 2, -1518.51, 1407.41, 35.5561, 5.4303, 300);
INSERT INTO `creature_addon` (`guid`, `bytes2`, `emote`) VALUES
(15100120, 1, 173),
(15100121, 0, 572),
(15100122, 0, 569),
(15100123, 1, 613);

UPDATE `creature` AS `w` JOIN (SELECT DISTINCT `c`.`guid` FROM `creature` `c` JOIN `creature` `g` ON `g`.`id` = 34916 AND `g`.`map` = 654
    AND POW(`g`.`position_x` - `c`.`position_x`, 2) + POW(`g`.`position_y` - `c`.`position_y`, 2) < 16 WHERE `c`.`id` = 34884) AS `p` ON `p`.`guid` = `w`.`guid`
SET `w`.`MovementType` = 0, `w`.`spawndist` = 0;

-- the worgen at work beats with his hammer in a work loop whose sound stays on him
UPDATE `creature_addon` SET `emote` = 28 WHERE `guid` = 15100120;
