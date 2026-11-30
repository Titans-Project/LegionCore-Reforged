-- Dalaran over Deadwind Pass (In the Blink of an Eye): the portal, the city seen from afar and drawn before its creatures, its fights
-- the portal of Stormwind Keep or of the Cleft of Shadow lands on the city's ground and holds the demon hunter until it shows;
-- Khadgar's copy left on the ground of the pass goes
DELETE FROM `spell_script_names` WHERE `spell_id` IN (228326,228327);
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(228326,'spell_dh_portal_to_deadwind_dalaran'),
(228327,'spell_dh_portal_to_deadwind_dalaran');
UPDATE `spell_target_position` SET `target_position_z`=757.83 WHERE `id`=228327 AND `target_map`=0;
UPDATE `gameobject_template` SET `MaxVisible`=1 WHERE `entry`=246854;
-- creatures placed around the city
DELETE FROM `creature` WHERE `guid` = 146933279;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `PhaseId`, `modelid`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `spawndist`, `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `npcflag2`, `unit_flags`, `dynamicflags`, `AiID`, `MovementID`, `MeleeID`, `isActive`, `skipClone`, `personal_size`, `isTeemingSpawn`, `unit_flags3`) VALUES (146933279, 114405, 0, 41, 2562, 1, 1, 7552, 0, 0, -11213, -2012.69, 745.351, 4.88623, 10, 0, 0, 415707, 1100000, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
DELETE FROM `creature_addon` WHERE `guid` = 146933279;
DELETE FROM `creature` WHERE `guid` = 349784;
DELETE FROM `creature_addon` WHERE `guid` = 349784;
DELETE FROM `creature` WHERE `guid` = 349789;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `PhaseId`, `modelid`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `spawndist`, `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `npcflag2`, `unit_flags`, `dynamicflags`, `AiID`, `MovementID`, `MeleeID`, `isActive`, `skipClone`, `personal_size`, `isTeemingSpawn`, `unit_flags3`) VALUES (349789, 114326, 0, 41, 2562, 1, 1, 7552, 0, 0, -11085.5, -2089.5, 749.844, 4.32074, 180, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
DELETE FROM `creature_addon` WHERE `guid` = 349789;
INSERT INTO `creature_addon` (`guid`, `path_id`, `mount`, `bytes1`, `bytes2`, `emote`, `auras`) VALUES (349789, 0, 0, 0, 1, 375, '');
DELETE FROM `creature` WHERE `guid` = 349790;
DELETE FROM `creature_addon` WHERE `guid` = 349790;
DELETE FROM `creature` WHERE `guid` = 349865;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `PhaseId`, `modelid`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `spawndist`, `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `npcflag2`, `unit_flags`, `dynamicflags`, `AiID`, `MovementID`, `MeleeID`, `isActive`, `skipClone`, `personal_size`, `isTeemingSpawn`, `unit_flags3`) VALUES (349865, 114407, 0, 41, 2562, 1, 1, 7552, 0, 0, -11054.5, -2055.8, 749.82, 5.11399, 10, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
DELETE FROM `creature_addon` WHERE `guid` = 349865;
DELETE FROM `creature` WHERE `guid` = 349813;
DELETE FROM `creature_addon` WHERE `guid` = 349813;
INSERT INTO `creature_addon` (`guid`, `path_id`, `mount`, `bytes1`, `bytes2`, `emote`, `auras`) VALUES (349813, 0, 0, 0, 1, 375, '');
DELETE FROM `creature` WHERE `guid` = 349844;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `PhaseId`, `modelid`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `spawndist`, `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `npcflag2`, `unit_flags`, `dynamicflags`, `AiID`, `MovementID`, `MeleeID`, `isActive`, `skipClone`, `personal_size`, `isTeemingSpawn`, `unit_flags3`) VALUES (349844, 113528, 0, 41, 2562, 1, 1, 7552, 0, 0, -11073.2, -1957.76, 740.667, 0.162061, 180, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
DELETE FROM `creature_addon` WHERE `guid` = 349844;
INSERT INTO `creature_addon` (`guid`, `path_id`, `mount`, `bytes1`, `bytes2`, `emote`, `auras`) VALUES (349844, 0, 0, 0, 1, 375, '');
DELETE FROM `creature` WHERE `guid` = 349845;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `PhaseId`, `modelid`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `spawndist`, `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `npcflag2`, `unit_flags`, `dynamicflags`, `AiID`, `MovementID`, `MeleeID`, `isActive`, `skipClone`, `personal_size`, `isTeemingSpawn`, `unit_flags3`) VALUES (349845, 114326, 0, 41, 2562, 1, 1, 7552, 0, 0, -11145.9, -1966.94, 741.342, 3.37434, 180, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
DELETE FROM `creature_addon` WHERE `guid` = 349845;
INSERT INTO `creature_addon` (`guid`, `path_id`, `mount`, `bytes1`, `bytes2`, `emote`, `auras`) VALUES (349845, 0, 0, 0, 1, 375, '');
DELETE FROM `creature` WHERE `guid` = 349873;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `PhaseId`, `modelid`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `spawndist`, `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `npcflag2`, `unit_flags`, `dynamicflags`, `AiID`, `MovementID`, `MeleeID`, `isActive`, `skipClone`, `personal_size`, `isTeemingSpawn`, `unit_flags3`) VALUES (349873, 114326, 0, 41, 2562, 1, 1, 7552, 0, 0, -11183.1, -2008.29, 745.499, 1.03778, 180, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
DELETE FROM `creature_addon` WHERE `guid` = 349873;
INSERT INTO `creature_addon` (`guid`, `path_id`, `mount`, `bytes1`, `bytes2`, `emote`, `auras`) VALUES (349873, 0, 0, 0, 1, 375, '');
DELETE FROM `creature` WHERE `guid` = 349962;
DELETE FROM `creature_addon` WHERE `guid` = 349962;
DELETE FROM `creature` WHERE `guid` = 349904;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `PhaseId`, `modelid`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `spawndist`, `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `npcflag2`, `unit_flags`, `dynamicflags`, `AiID`, `MovementID`, `MeleeID`, `isActive`, `skipClone`, `personal_size`, `isTeemingSpawn`, `unit_flags3`) VALUES (349904, 114411, 0, 41, 2562, 1, 1, 7552, 0, 0, -11177.6, -2046.47, 746.709, 3.28402, 10, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
DELETE FROM `creature_addon` WHERE `guid` = 349904;
DELETE FROM `creature` WHERE `guid` = 146933319;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `PhaseId`, `modelid`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `spawndist`, `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `npcflag2`, `unit_flags`, `dynamicflags`, `AiID`, `MovementID`, `MeleeID`, `isActive`, `skipClone`, `personal_size`, `isTeemingSpawn`, `unit_flags3`) VALUES (146933319, 114403, 0, 41, 2562, 1, 65535, 7552, 0, 0, -11146.5, -1985.36, 741.979, 5.84049, 10, 0, 0, 415707, 1100000, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
DELETE FROM `creature_addon` WHERE `guid` = 146933319;
DELETE FROM `creature` WHERE `guid` = 146933320;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `PhaseId`, `modelid`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `spawndist`, `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `npcflag2`, `unit_flags`, `dynamicflags`, `AiID`, `MovementID`, `MeleeID`, `isActive`, `skipClone`, `personal_size`, `isTeemingSpawn`, `unit_flags3`) VALUES (146933320, 114403, 0, 41, 2562, 1, 65535, 7552, 0, 0, -11142.7, -1980.94, 742.253, 4.1833, 10, 0, 0, 415707, 1100000, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
DELETE FROM `creature_addon` WHERE `guid` = 146933320;
DELETE FROM `creature` WHERE `guid` = 146933321;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `PhaseId`, `modelid`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `spawndist`, `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `npcflag2`, `unit_flags`, `dynamicflags`, `AiID`, `MovementID`, `MeleeID`, `isActive`, `skipClone`, `personal_size`, `isTeemingSpawn`, `unit_flags3`) VALUES (146933321, 114403, 0, 41, 2562, 1, 65535, 7552, 0, 0, -11128, -2086.82, 749.091, 6.25675, 10, 0, 0, 415707, 1100000, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
DELETE FROM `creature_addon` WHERE `guid` = 146933321;
DELETE FROM `creature` WHERE `guid` = 146933322;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `PhaseId`, `modelid`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `spawndist`, `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `npcflag2`, `unit_flags`, `dynamicflags`, `AiID`, `MovementID`, `MeleeID`, `isActive`, `skipClone`, `personal_size`, `isTeemingSpawn`, `unit_flags3`) VALUES (146933322, 114403, 0, 41, 2562, 1, 65535, 7552, 0, 0, -11063.6, -2064.9, 749.997, 5.24358, 10, 0, 0, 415707, 1100000, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
DELETE FROM `creature_addon` WHERE `guid` = 146933322;
DELETE FROM `creature` WHERE `guid` = 146933323;
DELETE FROM `creature_addon` WHERE `guid` = 146933323;
DELETE FROM `creature` WHERE `guid` = 146933324;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `PhaseId`, `modelid`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `spawndist`, `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `npcflag2`, `unit_flags`, `dynamicflags`, `AiID`, `MovementID`, `MeleeID`, `isActive`, `skipClone`, `personal_size`, `isTeemingSpawn`, `unit_flags3`) VALUES (146933324, 114403, 0, 41, 2562, 1, 65535, 7552, 0, 0, -11017.8, -2002.16, 743.62, 1.99203, 10, 0, 0, 415707, 1100000, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
DELETE FROM `creature_addon` WHERE `guid` = 146933324;
DELETE FROM `creature` WHERE `guid` = 146933325;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `PhaseId`, `modelid`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `spawndist`, `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `npcflag2`, `unit_flags`, `dynamicflags`, `AiID`, `MovementID`, `MeleeID`, `isActive`, `skipClone`, `personal_size`, `isTeemingSpawn`, `unit_flags3`) VALUES (146933325, 114403, 0, 41, 2562, 1, 65535, 7552, 0, 0, -10991, -2013.82, 743.94, 5.22394, 10, 0, 0, 415707, 1100000, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
DELETE FROM `creature_addon` WHERE `guid` = 146933325;
DELETE FROM `creature` WHERE `guid` = 146933326;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `PhaseId`, `modelid`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `spawndist`, `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `npcflag2`, `unit_flags`, `dynamicflags`, `AiID`, `MovementID`, `MeleeID`, `isActive`, `skipClone`, `personal_size`, `isTeemingSpawn`, `unit_flags3`) VALUES (146933326, 114403, 0, 41, 2562, 1, 65535, 7552, 0, 0, -11030.8, -2020.5, 745.37, 3.49607, 10, 0, 0, 415707, 1100000, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
DELETE FROM `creature_addon` WHERE `guid` = 146933326;
DELETE FROM `creature` WHERE `guid` = 349955;
DELETE FROM `creature_addon` WHERE `guid` = 349955;
DELETE FROM `creature` WHERE `guid` = 349794;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `PhaseId`, `modelid`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `spawndist`, `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `npcflag2`, `unit_flags`, `dynamicflags`, `AiID`, `MovementID`, `MeleeID`, `isActive`, `skipClone`, `personal_size`, `isTeemingSpawn`, `unit_flags3`) VALUES (349794, 114410, 0, 41, 2562, 1, 1, 7552, 0, 0, -11087.4, -2083.4, 749.203, 3.49214, 10, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
DELETE FROM `creature_addon` WHERE `guid` = 349794;
DELETE FROM `creature` WHERE `guid` = 146933327;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `PhaseId`, `modelid`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `spawndist`, `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `npcflag2`, `unit_flags`, `dynamicflags`, `AiID`, `MovementID`, `MeleeID`, `isActive`, `skipClone`, `personal_size`, `isTeemingSpawn`, `unit_flags3`) VALUES (146933327, 114405, 0, 41, 2562, 1, 65535, 7552, 0, 0, -11056.9, -2059.46, 749.919, 5.71874, 10, 0, 0, 415707, 1100000, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
DELETE FROM `creature_addon` WHERE `guid` = 146933327;
DELETE FROM `creature` WHERE `guid` = 146933328;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `PhaseId`, `modelid`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `spawndist`, `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `npcflag2`, `unit_flags`, `dynamicflags`, `AiID`, `MovementID`, `MeleeID`, `isActive`, `skipClone`, `personal_size`, `isTeemingSpawn`, `unit_flags3`) VALUES (146933328, 114405, 0, 41, 2562, 1, 65535, 7552, 0, 0, -11091.6, -2117.96, 750.206, 6.09573, 10, 0, 0, 415707, 1100000, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
DELETE FROM `creature_addon` WHERE `guid` = 146933328;
DELETE FROM `creature` WHERE `guid` = 146933329;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `PhaseId`, `modelid`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `spawndist`, `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `npcflag2`, `unit_flags`, `dynamicflags`, `AiID`, `MovementID`, `MeleeID`, `isActive`, `skipClone`, `personal_size`, `isTeemingSpawn`, `unit_flags3`) VALUES (146933329, 114405, 0, 41, 2562, 1, 65535, 7552, 0, 0, -11098.8, -2119.01, 750.205, 5.94258, 10, 0, 0, 415707, 1100000, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
DELETE FROM `creature_addon` WHERE `guid` = 146933329;
DELETE FROM `creature` WHERE `guid` = 146933330;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `PhaseId`, `modelid`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `spawndist`, `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `npcflag2`, `unit_flags`, `dynamicflags`, `AiID`, `MovementID`, `MeleeID`, `isActive`, `skipClone`, `personal_size`, `isTeemingSpawn`, `unit_flags3`) VALUES (146933330, 114405, 0, 41, 2562, 1, 65535, 7552, 0, 0, -11092.8, -2186.73, 757.86, 0.381959, 10, 0, 0, 415707, 1100000, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
DELETE FROM `creature_addon` WHERE `guid` = 146933330;
DELETE FROM `creature` WHERE `guid` = 349783;
DELETE FROM `creature_addon` WHERE `guid` = 349783;
DELETE FROM `creature` WHERE `guid` = 146933331;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `PhaseId`, `modelid`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `spawndist`, `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `npcflag2`, `unit_flags`, `dynamicflags`, `AiID`, `MovementID`, `MeleeID`, `isActive`, `skipClone`, `personal_size`, `isTeemingSpawn`, `unit_flags3`) VALUES (146933331, 113528, 0, 41, 2562, 1, 65535, 7552, 0, 1, -11090.8, -2088.05, 749.073, 1.13986, 300, 0, 0, 10392670, 220000, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
DELETE FROM `creature_addon` WHERE `guid` = 146933331;
INSERT INTO `creature_addon` (`guid`, `path_id`, `mount`, `bytes1`, `bytes2`, `emote`, `auras`) VALUES (146933331, 0, 0, 0, 1, 375, '');
DELETE FROM `creature` WHERE `guid` = 349829;
DELETE FROM `creature_addon` WHERE `guid` = 349829;
DELETE FROM `creature` WHERE `guid` = 349836;
DELETE FROM `creature_addon` WHERE `guid` = 349836;
DELETE FROM `creature` WHERE `guid` = 349954;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `PhaseId`, `modelid`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `spawndist`, `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `npcflag2`, `unit_flags`, `dynamicflags`, `AiID`, `MovementID`, `MeleeID`, `isActive`, `skipClone`, `personal_size`, `isTeemingSpawn`, `unit_flags3`) VALUES (349954, 114404, 0, 41, 2562, 1, 1, 7552, 0, 0, -11065.6, -2067.83, 749.898, 5.95827, 10, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
DELETE FROM `creature_addon` WHERE `guid` = 349954;
DELETE FROM `creature` WHERE `guid` = 349943;
DELETE FROM `creature_addon` WHERE `guid` = 349943;
DELETE FROM `creature` WHERE `guid` = 349796;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `PhaseId`, `modelid`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `spawndist`, `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `npcflag2`, `unit_flags`, `dynamicflags`, `AiID`, `MovementID`, `MeleeID`, `isActive`, `skipClone`, `personal_size`, `isTeemingSpawn`, `unit_flags3`) VALUES (349796, 114409, 0, 41, 2562, 1, 1, 7552, 0, 0, -11120.5, -2084.45, 749.016, 3.04837, 10, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
DELETE FROM `creature_addon` WHERE `guid` = 349796;
DELETE FROM `creature` WHERE `guid` = 146933874;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `PhaseId`, `modelid`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `spawndist`, `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `npcflag2`, `unit_flags`, `dynamicflags`, `AiID`, `MovementID`, `MeleeID`, `isActive`, `skipClone`, `personal_size`, `isTeemingSpawn`, `unit_flags3`) VALUES (146933874, 114405, 0, 41, 2562, 1, 1, 7552, 0, 0, -11090.5, -2191.61, 757.856, 1.41477, 10, 0, 0, 415707, 1100000, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
DELETE FROM `creature_addon` WHERE `guid` = 146933874;
DELETE FROM `creature` WHERE `guid` = 349958;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `PhaseId`, `modelid`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `spawndist`, `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `npcflag2`, `unit_flags`, `dynamicflags`, `AiID`, `MovementID`, `MeleeID`, `isActive`, `skipClone`, `personal_size`, `isTeemingSpawn`, `unit_flags3`) VALUES (349958, 114405, 0, 41, 2562, 1, 1, 7552, 0, 0, -11181, -2013.99, 745.623, 1.56005, 10, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
DELETE FROM `creature_addon` WHERE `guid` = 349958;
-- its creatures have their own phase, shown once the portal objective is given at the end of the hold
UPDATE `phase_definitions` SET `phaseId`='7714' WHERE `zoneId`=41 AND `entry`=1000;
DELETE FROM `phase_definitions` WHERE `zoneId`=41 AND `entry`=1001;
INSERT INTO `phase_definitions` (`zoneId`,`entry`,`phasemask`,`phaseId`,`PreloadMapID`,`VisibleMapID`,`UiWorldMapAreaID`,`flags`,`comment`) VALUES
(41,1001,0,'7552',0,0,0,16,'Deadwind Pass Dalaran: its creatures, after the portal');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=23 AND `SourceGroup`=41 AND `SourceEntry`=1001;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(23,41,1001,0,0,41,0,44663,113762,0,0,0,'condition_deadwind_dalaran_drawn','Dalaran creatures: portal taken (In the Blink of an Eye), 5 s after entering Deadwind Pass'),
(23,41,1001,0,0,8,0,44663,0,0,1,0,'','Dalaran creatures: In the Blink of an Eye not rewarded');
UPDATE `creature` SET `PhaseId`='7552' WHERE `map`=0 AND `zoneId`=41 AND `position_z`>700 AND `id`<>6491;
-- shown on drawn ground, they walk on it (the server finds its floor): no flight or swim,
-- the floating energies, the Legion ship and the winged doomguards keep their flight
DELETE `o` FROM `creature_movement_override` `o` JOIN `creature` `c` ON `c`.`guid`=`o`.`SpawnId` WHERE `c`.`map`=0 AND `c`.`zoneId`=41 AND `c`.`position_z`>700;
INSERT INTO `creature_movement_override` (`SpawnId`,`Ground`,`Swim`,`Flight`,`Rooted`,`Random`)
SELECT `guid`,1,0,0,0,0 FROM `creature` WHERE `map`=0 AND `zoneId`=41 AND `position_z`>700 AND `id` NOT IN (6491,113507,113917,114400,114401);
-- its demons come back 15 s after falling (5 s of corpse, then 10 s)
UPDATE `creature` SET `spawntimesecs`=10 WHERE `map`=0 AND `zoneId`=41 AND `position_z`>700 AND `id` IN (114400,114401,114403,114404,114405,114406,114407,114409,114410,114411);
-- its demons are of the Legion without the PvP flag, which the city's sanctuary forbade to strike, and its winged doomguards fly
UPDATE `creature_template` SET `faction`=2898 WHERE `entry` IN (114400,114401,114403,114404,114405,114406,114407,114409,114410,114411);
UPDATE `creature_template_addon` SET `bytes1`=50331648 WHERE `entry` IN (114400,114401);
-- its defenders and demons standing side by side fight each other
UPDATE `creature_template` SET `ScriptName`='npc_deadwind_dalaran_fighter' WHERE `entry` IN (113528,113530,113531,113558,113561,113564,113565,113566,113925,113926,113928,113929,113931,113933,113934,114325,114326,114400,114401,114403,114404,114405,114406,114407,114409,114410,114411);
-- its Kirin Tor Guardians stand ready, staff in hand
DELETE `a` FROM `creature_addon` `a` JOIN `creature` `c` ON `c`.`guid`=`a`.`guid` WHERE `c`.`map`=0 AND `c`.`zoneId`=41 AND `c`.`position_z`>700 AND `c`.`id` IN (113528,114325,114326);
INSERT INTO `creature_addon` (`guid`,`path_id`,`mount`,`bytes1`,`bytes2`,`emote`,`auras`)
SELECT `guid`,0,0,0,1,375,'' FROM `creature` WHERE `map`=0 AND `zoneId`=41 AND `position_z`>700 AND `id` IN (113528,114325,114326);
DELETE FROM `creature` WHERE `guid`=371048 AND `id`=113986;
