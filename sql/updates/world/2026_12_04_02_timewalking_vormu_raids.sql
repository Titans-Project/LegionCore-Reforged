-- Vormu signs up premade groups for the Black Temple and Ulduar timewalking raids, beside Cupri in Shattrath and Auzin in Dalaran
DELETE FROM `creature_template` WHERE `entry` = 123252;
INSERT INTO `creature_template` (`entry`, `minlevel`, `maxlevel`, `faction`, `npcflag`, `unit_class`, `unit_flags`, `unit_flags2`, `WorldEffects`, `PassiveSpells`, `ScriptName`) VALUES
(123252, 110, 110, 35, 3, 8, 768, 2048, '', '', 'npc_vormu');
UPDATE `creature_template` SET `ScriptName` = 'npc_vormu' WHERE `entry` = 130654;

DELETE FROM `npc_text` WHERE `ID` = 5421862;
INSERT INTO `npc_text` (`ID`, `Probability0`, `BroadcastTextID0`, `VerifiedBuild`) VALUES
(5421862, 1, 141712, 26972);

DELETE FROM `game_event_creature` WHERE `guid` IN (5299003, 5299004);
DELETE FROM `creature` WHERE `guid` IN (5299003, 5299004);
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `PhaseId`, `modelid`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `spawndist`, `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `npcflag2`, `unit_flags`, `dynamicflags`, `AiID`, `MovementID`, `MeleeID`, `isActive`, `skipClone`, `personal_size`, `isTeemingSpawn`, `unit_flags3`) VALUES
(5299003, 123252, 530, 3703, 3703, 1, 1, '', 0, 0, -1812.5300, 5422.0500, 1.2499, 2.85236, 300, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0),
(5299004, 130654, 571, 4395, 4739, 1, 1, '', 0, 0, 5812.6900, 636.4600, 647.5920, 5.56074, 300, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
INSERT INTO `game_event_creature` (`eventEntry`, `guid`) VALUES
(96, 5299003),
(90, 5299004);

DELETE FROM `creature_queststarter` WHERE (`id` = 123252 AND `quest` = 47523) OR (`id` = 130654 AND `quest` = 50316);
DELETE FROM `game_event_creature_quest` WHERE (`id` = 123252 AND `quest` = 47523) OR (`id` = 130654 AND `quest` = 50316);
INSERT INTO `game_event_creature_quest` (`eventEntry`, `id`, `quest`) VALUES
(96, 123252, 47523),
(90, 130654, 50316);

DELETE FROM `game_event_seasonal_questrelation` WHERE `questId` IN (47523, 47663, 50316, 50318);
INSERT INTO `game_event_seasonal_questrelation` (`questId`, `eventEntry`) VALUES
(47523, 96),
(47663, 96),
(50316, 90),
(50318, 90);
