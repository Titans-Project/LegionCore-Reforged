-- Gilneas, Duskhaven: the two watchmen at the village gate stay in sight from outside the village before the invasion.
UPDATE `creature` SET `phaseMask` = 12288 WHERE `guid` IN (149093, 149094) AND `id` = 36211;

-- Gilneas, Duskhaven: the Slain Watchman lies dead in a pool of blood.
UPDATE `creature_template` SET `unit_flags` = 537165824, `unit_flags2` = 2049, `dynamicflags` = 32 WHERE `entry` = 36205;
DELETE FROM `creature_template_addon` WHERE `entry` = 36205;
INSERT INTO `creature_template_addon` (`entry`, `path_id`, `mount`, `bytes1`, `bytes2`, `emote`, `auras`) VALUES (36205, 0, 0, 0, 1, 0, '131041');

-- Gilneas, Hold the Line: the Forsaken Invaders come back after two minutes instead of one.
UPDATE `creature` SET `spawntimesecs` = 120 WHERE `id` = 34511 AND `map` = 654;

-- Gilneas: objects and creatures given a phase number (169-196) as their phase mask, invisible to everyone, get its mask.
UPDATE `gameobject` SET `phaseMask` = 1 << (`phaseMask` - 169) WHERE `map` = 654 AND `phaseMask` BETWEEN 169 AND 196;
UPDATE `creature` SET `phaseMask` = 1 << (`phaseMask` - 169) WHERE `map` = 654 AND `phaseMask` BETWEEN 169 AND 196;

-- Gilneas: progress texts of Sacrifices and Save the Children!, shown while the quest is not done yet.
DELETE FROM `quest_request_items` WHERE `ID` IN (14212, 14368);
INSERT INTO `quest_request_items` (`ID`, `EmoteOnComplete`, `EmoteOnIncomplete`, `EmoteOnCompleteDelay`, `EmoteOnIncompleteDelay`, `CompletionText`, `VerifiedBuild`) VALUES
(14212, 0, 0, 0, 0, 'Every $r we keep inside the city is one less $r going after our loved ones outside.', 0),
(14368, 0, 0, 0, 0, 'I... I don''t know if I can go on without them.', 0);
DELETE FROM `quest_request_items_locale` WHERE `ID` IN (14212, 14368) AND `Locale` = 'frFR';
INSERT INTO `quest_request_items_locale` (`ID`, `Locale`, `CompletionText`, `VerifiedBuild`) VALUES
(14212, 'frFR', 'Chaque $r que nous retenons dans la ville, c''est un $r de moins qui s''en prend à nos proches au-dehors.', 0),
(14368, 'frFR', 'Je... Je ne sais pas si je pourrai continuer sans eux.', 0);

-- Gilneas, Allen Farm: the closed cellar door doubling the open one is removed.
DELETE FROM `gameobject` WHERE `guid` = 47152 AND `id` = 206693;

-- Gilneas, Duskhaven: the Forsaken Catapults throw fiery boulders into the fields during the invasion.
UPDATE `creature_template` SET `AIName` = '', `ScriptName` = 'npc_forsaken_catapult_duskhaven' WHERE `entry` = 36283;
DELETE FROM `spell_script_names` WHERE `spell_id` = 68591;
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES (68591, 'spell_gilneas_catapult_fiery_boulder');
-- the impact point must be among the creatures the spell looks for
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 13 AND `SourceEntry` = 68591;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(13, 1, 68591, 0, 0, 31, 0, 3, 36198, 0, 0, 0, '', 'Fiery Boulder - only the catapult impact point');

-- Gilneas, Duskhaven: Two By Sea is offered with Save the Children! and Unleash the Beast; Leader of the Pack needs all three.
UPDATE `quest_template_addon` SET `PrevQuestID` = 14367 WHERE `ID` = 14382;
UPDATE `quest_template_addon` SET `ExclusiveGroup` = -14382 WHERE `ID` IN (14368, 14369, 14382);

-- Gilneas, Two By Sea: a boarded catapult gives Launch, the player takes the driver seat, and the captains are only aboard their ships.
UPDATE `creature_template` SET `spell1` = 68659 WHERE `entry` = 36283;
DELETE FROM `creature_addon` WHERE `guid` IN (149214, 149220);
DELETE FROM `creature` WHERE (`guid` = 149214 AND `id` = 36399) OR (`guid` = 149220 AND `id` = 36397);

-- Gilneas: the Generic Trigger LAB (impact point of the Forsaken Catapults) is an invisible trigger that players cannot select nor attack.
UPDATE `creature_template` SET `unit_flags` = 33554688, `flags_extra` = `flags_extra` | 128 WHERE `entry` = 36198;

-- Gilneas, Duskhaven: the Forsaken Machinist seated at the controls works each Forsaken Catapult, without a crew beside it.
UPDATE `vehicle_template_accessory` SET `seat_id` = 2 WHERE `EntryOrAura` = 36283 AND `accessory_entry` = 36292;
-- 46598 seats the machinist for good, 69434 seats the player for a minute at the most
DELETE FROM `npc_spellclick_spells` WHERE `npc_entry` = 36283;
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`, `user_type`, `add_npc_flag`) VALUES
(36283, 46598, 1, 0, 1),
(36283, 69434, 1, 0, 1);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 18 AND `SourceGroup` = 36283;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(18, 36283, 46598, 0, 0, 31, 0, 3, 36292, 0, 0, 0, '', 'Forsaken Catapult - ride for the Forsaken Machinist'),
(18, 36283, 69434, 0, 0, 31, 0, 4, 0, 0, 0, 0, '', 'Forsaken Catapult - ride for the players');
DELETE FROM `spell_script_names` WHERE `spell_id` = 68659;
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES (68659, 'spell_gilneas_catapult_launch');

-- Gilneas, Duskhaven: the Forsaken Machinist at the controls of a catapult can be attacked there, never fights and dies at the first blow of a player.
UPDATE `creature_template` SET `AIName` = '', `ScriptName` = 'npc_forsaken_machinist_duskhaven', `flags_extra` = `flags_extra` | 0x01000000 WHERE `entry` = 36292;

-- Gilneas, Duskhaven: Gwen Armstead is on horseback during the evacuation.
DELETE FROM `creature_template_addon` WHERE `entry` = 36452;
INSERT INTO `creature_template_addon` (`entry`, `mount`, `bytes2`) VALUES (36452, 2409, 1);

-- Gilneas, Grandma's Cat: Lucius the Cruel takes Chance away and attacks, Grandma Wahl comes to the rescue as a worgen; the cat is looted from him.
UPDATE `smart_scripts` SET `link` = 0, `action_param4` = 0 WHERE `entryorguid` = 36459 AND `source_type` = 0 AND `id` = 0;
DELETE FROM `smart_scripts` WHERE `source_type` = 0 AND ((`entryorguid` = 36459 AND `id` = 1) OR `entryorguid` = 36461);
UPDATE `creature_template` SET `AIName` = '', `ScriptName` = 'npc_lucius_the_cruel' WHERE `entry` = 36461;
UPDATE `creature_template` SET `AIName` = '', `ScriptName` = 'npc_grandma_wahl_worgen' WHERE `entry` = 36462;
DELETE FROM `creature_text` WHERE `CreatureID` = 36462;
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextID`, `comment`) VALUES
(36462, 0, 0, 'You do not mess with my kitty you son of a mongrel!', 14, 0, 100, 0, 0, 0, 36421, 'Grandma Wahl to Lucius the Cruel');
-- rolling pin
DELETE FROM `creature_equip_template` WHERE `CreatureID` = 36462;
INSERT INTO `creature_equip_template` (`CreatureID`, `ID`, `ItemID1`) VALUES (36462, 1, 3351);

-- Gilneas, Duskhaven evacuation: only the last one rescued (Grandma Wahl, the Haywards or Lorna Crowley) sends the player back to Gwen Armstead.
UPDATE `quest_template_addon` SET `ExclusiveGroup` = -14401 WHERE `ID` IN (14401, 14404, 14416);
UPDATE `quest_template_addon` SET `ExclusiveGroup` = 14402 WHERE `ID` IN (14402, 14405, 14463);
UPDATE `quest_template_addon` SET `PrevQuestID` = 14401 WHERE `ID` = 14402;

-- Gilneas, Duskhaven: Sebastian Hayward stays on his boat; attacked by the castaways, he fights where he stands.
UPDATE `creature_template` SET `AIName` = 'SmartAI', `ScriptName` = '' WHERE `entry` = 36456;
DELETE FROM `smart_scripts` WHERE `entryorguid` = 36456 AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(36456, 0, 0, 0, 25, 0, 100, 0, 0, 0, 0, 0, 21, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 'Sebastian Hayward - On Reset - Disable Combat Movement'),
(36456, 0, 1, 0, 25, 0, 100, 0, 0, 0, 0, 0, 8, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 'Sebastian Hayward - On Reset - Set Reactstate Defensive'),
(36456, 0, 2, 0, 25, 0, 100, 0, 0, 0, 0, 0, 42, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 'Sebastian Hayward - On Reset - Set Invincibility Hp 1');

-- Gilneas, Duskhaven: the Forsaken Castaways stand still until they fight.
UPDATE `creature` SET `spawndist` = 0, `MovementType` = 0 WHERE `id` = 36488 AND `map` = 654;

-- Gilneas, Greymane Manor: the Duskhaven Villagers stand in audience before Queen Mia Greymane and talk among themselves, instead of wandering.
UPDATE `creature` SET `phaseMask` = 16384, `spawndist` = 0, `MovementType` = 0 WHERE `id` = 36453 AND `guid` IN (148601, 148764, 148795, 149096, 149108, 149110, 149116, 149216, 149217, 149254);
DELETE FROM `creature` WHERE `guid` BETWEEN 15195710 AND 15195727;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `modelid`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `spawndist`, `MovementType`) VALUES
(15195710, 36453, 654, 4714, 4817, 1, 16384, 30215, -1605.12, 2508.97, 127.666, 0.383972, 300, 0, 0),
(15195711, 36453, 654, 4714, 4817, 1, 16384, 30218, -1603.15, 2507.29, 127.666, 1.39626, 300, 0, 0),
(15195712, 36453, 654, 4714, 6545, 1, 16384, 30214, -1625.73, 2534.27, 127.687, 1.27409, 300, 0, 0),
(15195713, 36453, 654, 4714, 6545, 1, 16384, 30217, -1626.96, 2537.85, 127.687, 0.331613, 300, 0, 0),
(15195714, 36453, 654, 4714, 4817, 1, 16384, 30215, -1602.92, 2510.03, 127.666, 5.93412, 300, 0, 0),
(15195715, 36453, 654, 4714, 4817, 1, 16384, 30218, -1601.11, 2507.54, 127.666, 2.14675, 300, 0, 0),
(15195716, 36453, 654, 4714, 4817, 1, 16384, 30214, -1604.51, 2510.9, 127.666, 4.79965, 300, 0, 0),
(15195717, 36453, 654, 4714, 4817, 1, 16384, 30217, -1592.35, 2545.37, 130.303, 0.698132, 300, 0, 0),
(15195718, 36453, 654, 4714, 4817, 1, 16384, 30215, -1583.85, 2540.37, 130.302, 0.698132, 300, 0, 0),
(15195719, 36453, 654, 4714, 4817, 1, 16384, 30218, -1591.45, 2553.62, 130.301, 0.698132, 300, 0, 0),
(15195720, 36453, 654, 4714, 4817, 1, 16384, 30214, -1600.38, 2549.99, 130.311, 0.698132, 300, 0, 0),
(15195721, 36453, 654, 4714, 4817, 1, 16384, 30217, -1589.36, 2538.09, 130.31, 0.698132, 300, 0, 0),
(15195722, 36453, 654, 4714, 4817, 1, 16384, 30215, -1586.36, 2536.38, 130.307, 0.698132, 300, 0, 0),
(15195723, 36453, 654, 4714, 4817, 1, 16384, 30218, -1599.35, 2548.51, 130.311, 0.610865, 300, 0, 0),
(15195724, 36453, 654, 4714, 4817, 1, 16384, 30214, -1589.92, 2551.05, 130.301, 0.698132, 300, 0, 0),
(15195725, 36453, 654, 4714, 4817, 1, 16384, 30217, -1594.89, 2536.92, 130.307, 0.698132, 300, 0, 0),
(15195726, 36453, 654, 4714, 4817, 1, 16384, 30215, -1583.71, 2549.18, 130.301, 0.698132, 300, 0, 0),
(15195727, 36453, 654, 4714, 4817, 1, 16384, 30218, -1587.86, 2552.05, 130.301, 0.698132, 300, 0, 0);

UPDATE `creature_template` SET `AIName` = 'SmartAI' WHERE `entry` = 36453 AND `ScriptName` = '';
DELETE FROM `smart_scripts` WHERE `source_type` = 0 AND (`entryorguid` BETWEEN -15195727 AND -15195710 OR `entryorguid` IN (-148601, -148764, -148795, -149096, -149108, -149110, -149116, -149216, -149217, -149254));
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`)
SELECT -CAST(`guid` AS SIGNED), 0, 0, 0, 1, 0, 100, 0, 1000, 15000, 8000, 20000, 10, 1, 1, 5, 6, 273, 274, 1, 0, 0, 0, 0, 0, 0, 0, 'Duskhaven Villager - Out of Combat - Talk'
FROM `creature` WHERE `id` = 36453 AND (`guid` BETWEEN 15195710 AND 15195727 OR `guid` IN (148601, 148764, 148795, 149096, 149108, 149110, 149116, 149216, 149217, 149254));

-- Gilneas, Greymane Manor: "Alas, Gilneas!" comes between "The King's Observatory" and "Exodus", and its reward plays the scene through King Greymane's Telescope.
UPDATE `quest_template_addon` SET `NextQuestID` = 14467 WHERE `ID` = 14466;
UPDATE `quest_template_addon` SET `PrevQuestID` = 14466, `NextQuestID` = 24438 WHERE `ID` = 14467;
UPDATE `quest_template_addon` SET `PrevQuestID` = 14467 WHERE `ID` = 24438;

DELETE FROM `gameobject` WHERE `guid` = 15130005;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(15130005, 197334, 654, 4714, 4817, 1, 147456, -1513.41, 2606.64, 203.495, 0.183447, 0, 0, 0, 0, 300, 255, 1);
-- the nameless telescope standing there leaves its place while the king is in the observatory
UPDATE `gameobject` SET `phaseMask` = `phaseMask` & ~147456 WHERE `guid` = 47942 AND `id` = 197338;

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 13 AND `SourceEntry` = 69257;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(13, 2, 69257, 0, 0, 31, 0, 5, 197334, 0, 0, 0, '', 'Alas, Gilneas! - Target King Greymane''s Telescope');

-- Queen Mia Greymane reassures the villagers.
UPDATE `creature_text` SET `GroupID` = 0, `ID` = `BroadcastTextID` - 38625 WHERE `CreatureID` = 36606 AND `BroadcastTextID` IN (38625, 38626, 38628);
UPDATE `creature_template` SET `AIName` = 'SmartAI' WHERE `entry` = 36606 AND `ScriptName` = '';
DELETE FROM `smart_scripts` WHERE `entryorguid` = 36606 AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(36606, 0, 0, 0, 1, 0, 100, 0, 5000, 20000, 40000, 80000, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 'Queen Mia Greymane - Out of Combat - Say Line 0');

-- Gilneas: King Greymane's Telescope bears the French name of the king, and only the reward of "Alas, Gilneas!" uses it: players cannot click it.
UPDATE `locales_gameobject` SET `name_loc2` = 'Télescope du roi Grisetête' WHERE `entry` = 197334;
UPDATE `gameobject_template` SET `flags` = `flags` | 4 WHERE `entry` = 197334;

-- Gilneas: missing progress texts, and the official French ones.
DELETE FROM `quest_request_items` WHERE `ID` IN (24468, 24484, 24501, 24593, 24676, 24679) AND COALESCE(`CompletionText`, '') = '';
INSERT IGNORE INTO `quest_request_items` (`ID`, `CompletionText`) VALUES
(24468, 'Were any of the passengers still alive?'),
(24484, 'You''re back, $N. Have the spiders been taken care of?'),
(24501, 'Did you take care of Rygna, $N?'),
(24593, 'It is always good to see you brother.'),
(24676, 'You''re back, $N.'),
(24679, 'Is it done, $N?');
DELETE FROM `quest_request_items_locale` WHERE `Locale` = 'frFR' AND `ID` IN (24468, 24472, 24484, 24495, 24501, 24592, 24593, 24646, 24675, 24676, 24679);
INSERT INTO `quest_request_items_locale` (`ID`, `Locale`, `CompletionText`) VALUES
(24468, 'frFR', 'Y avait-il encore des passagers en vie ?'),
(24472, 'frFR', 'Comment ça s''est passé, $N ?'),
(24484, 'frFR', 'Vous êtes de retour, $N. Vous êtes-vous occupé des araignées ?'),
(24495, 'frFR', 'Alors, vous avez retrouvé ces pages ?'),
(24501, 'frFR', 'Vous êtes-vous occupé de Rygna, $N ?'),
(24592, 'frFR', 'Prudence, $N.'),
(24593, 'frFR', 'C''est toujours bon de vous revoir, mon frère.'),
(24646, 'frFR', 'Vous avez la faux, $N ?'),
(24675, 'frFR', 'Avez-vous obtenu ce dont j''ai besoin, $N ?'),
(24676, 'frFR', 'Vous êtes de retour, $N.'),
(24679, 'frFR', 'C''est fait, $N ?');

-- Gilneas: once "The King's Observatory" is rewarded, Duskhaven is under water. The terrain of the first earthquake (655) gives way to the second one (656),
-- and the people of the village and the coast, in a phase of their own (0x20000000) held by the first terrain, leave with it.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 23 AND `SourceGroup` = 4714 AND `SourceEntry` = 1 AND `ConditionTypeOrReference` = 8 AND `ConditionValue1` = 14466;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(23, 4714, 1, 0, 0, 8, 0, 14466, 0, 0, 1, 0, '', 'Gilneas - First earthquake terrain - The King''s Observatory not rewarded');
UPDATE `phase_definitions` SET `phasemask` = 1 | 536870912 WHERE `zoneId` = 4714 AND `entry` = 1;

UPDATE `creature` SET `phaseMask` = (`phaseMask` & ~16384) | 536870912 WHERE `map` = 654 AND `phaseMask` & 16384 AND `phaseMask` <> 65535 AND (
    `id` IN (36440, 36451, 36452, 36454, 36456, 36457, 36458, 36459, 36488, 36491, 36540)
    OR (`id` IN (36132, 36198, 36290, 36453, 36602, 36628, 36631, 36632, 36652, 36653, 36690, 36695, 36713, 42722, 44125, 50247, 50252, 50567, 50574)
        AND `position_x` BETWEEN -2666 AND -1800 AND `position_y` BETWEEN 2133 AND 3200));
UPDATE `gameobject` SET `phaseMask` = (`phaseMask` & ~16384) | 536870912 WHERE `map` = 654 AND `phaseMask` & 16384 AND `id` IN (196472, 196473, 196808, 196809, 196810);

-- Gilneas, "Exodus": the stagecoach follows the same road in one smooth curve (read by npc_stagecoach_harness).
DELETE FROM `script_waypoint` WHERE `entry` = 43336;
DELETE FROM `waypoints` WHERE `entry` = 43336;
INSERT INTO `waypoints` (`entry`, `pointid`, `position_x`, `position_y`, `position_z`, `point_comment`) VALUES
(43336, 1, -1673.50, 2524.11, 97.99, 'Stagecoach Harness - Exodus'),
(43336, 2, -1676.45, 2517.73, 97.99, 'Stagecoach Harness - Exodus'),
(43336, 3, -1679.64, 2511.46, 97.99, 'Stagecoach Harness - Exodus'),
(43336, 4, -1683.23, 2505.42, 97.82, 'Stagecoach Harness - Exodus'),
(43336, 5, -1687.23, 2499.65, 96.98, 'Stagecoach Harness - Exodus'),
(43336, 6, -1691.41, 2494.00, 95.39, 'Stagecoach Harness - Exodus'),
(43336, 7, -1695.45, 2488.24, 93.11, 'Stagecoach Harness - Exodus'),
(43336, 8, -1698.94, 2482.15, 90.56, 'Stagecoach Harness - Exodus'),
(43336, 9, -1701.38, 2475.57, 87.92, 'Stagecoach Harness - Exodus'),
(43336, 10, -1702.32, 2468.62, 85.52, 'Stagecoach Harness - Exodus'),
(43336, 11, -1701.91, 2461.61, 83.74, 'Stagecoach Harness - Exodus'),
(43336, 12, -1700.77, 2454.68, 82.24, 'Stagecoach Harness - Exodus'),
(43336, 13, -1699.65, 2447.74, 80.69, 'Stagecoach Harness - Exodus'),
(43336, 14, -1699.24, 2440.74, 78.83, 'Stagecoach Harness - Exodus'),
(43336, 15, -1700.09, 2433.77, 76.76, 'Stagecoach Harness - Exodus'),
(43336, 16, -1702.31, 2427.12, 74.09, 'Stagecoach Harness - Exodus'),
(43336, 17, -1705.62, 2420.93, 71.35, 'Stagecoach Harness - Exodus'),
(43336, 18, -1709.58, 2415.12, 68.45, 'Stagecoach Harness - Exodus'),
(43336, 19, -1713.79, 2409.50, 65.94, 'Stagecoach Harness - Exodus'),
(43336, 20, -1717.93, 2403.82, 63.92, 'Stagecoach Harness - Exodus'),
(43336, 21, -1721.76, 2397.92, 62.22, 'Stagecoach Harness - Exodus'),
(43336, 22, -1725.10, 2391.74, 61.05, 'Stagecoach Harness - Exodus'),
(43336, 23, -1727.97, 2385.33, 60.50, 'Stagecoach Harness - Exodus'),
(43336, 24, -1730.52, 2378.78, 60.52, 'Stagecoach Harness - Exodus'),
(43336, 25, -1732.99, 2372.20, 61.38, 'Stagecoach Harness - Exodus'),
(43336, 26, -1735.55, 2365.65, 62.69, 'Stagecoach Harness - Exodus'),
(43336, 27, -1738.22, 2359.15, 64.18, 'Stagecoach Harness - Exodus'),
(43336, 28, -1740.87, 2352.64, 65.58, 'Stagecoach Harness - Exodus'),
(43336, 29, -1743.32, 2346.05, 66.90, 'Stagecoach Harness - Exodus'),
(43336, 30, -1745.42, 2339.35, 68.19, 'Stagecoach Harness - Exodus'),
(43336, 31, -1747.23, 2332.56, 69.36, 'Stagecoach Harness - Exodus'),
(43336, 32, -1748.96, 2325.74, 70.59, 'Stagecoach Harness - Exodus'),
(43336, 33, -1750.87, 2318.98, 71.76, 'Stagecoach Harness - Exodus'),
(43336, 34, -1753.18, 2312.34, 73.13, 'Stagecoach Harness - Exodus'),
(43336, 35, -1755.94, 2305.88, 74.71, 'Stagecoach Harness - Exodus'),
(43336, 36, -1759.12, 2299.61, 76.24, 'Stagecoach Harness - Exodus'),
(43336, 37, -1762.60, 2293.50, 77.56, 'Stagecoach Harness - Exodus'),
(43336, 38, -1766.28, 2287.52, 78.96, 'Stagecoach Harness - Exodus'),
(43336, 39, -1770.11, 2281.62, 80.21, 'Stagecoach Harness - Exodus'),
(43336, 40, -1774.10, 2275.84, 81.34, 'Stagecoach Harness - Exodus'),
(43336, 41, -1778.34, 2270.23, 82.71, 'Stagecoach Harness - Exodus'),
(43336, 42, -1782.98, 2264.96, 83.88, 'Stagecoach Harness - Exodus'),
(43336, 43, -1788.13, 2260.17, 85.14, 'Stagecoach Harness - Exodus'),
(43336, 44, -1793.80, 2256.03, 86.51, 'Stagecoach Harness - Exodus'),
(43336, 45, -1799.88, 2252.51, 87.76, 'Stagecoach Harness - Exodus'),
(43336, 46, -1806.19, 2249.41, 88.73, 'Stagecoach Harness - Exodus'),
(43336, 47, -1812.51, 2246.35, 89.32, 'Stagecoach Harness - Exodus'),
(43336, 48, -1818.62, 2242.87, 89.42, 'Stagecoach Harness - Exodus'),
(43336, 49, -1824.20, 2238.62, 89.42, 'Stagecoach Harness - Exodus'),
(43336, 50, -1829.04, 2233.54, 89.42, 'Stagecoach Harness - Exodus'),
(43336, 51, -1833.17, 2227.85, 89.42, 'Stagecoach Harness - Exodus'),
(43336, 52, -1836.88, 2221.88, 89.42, 'Stagecoach Harness - Exodus'),
(43336, 53, -1840.52, 2215.87, 89.42, 'Stagecoach Harness - Exodus'),
(43336, 54, -1844.35, 2209.98, 89.42, 'Stagecoach Harness - Exodus'),
(43336, 55, -1848.47, 2204.28, 89.42, 'Stagecoach Harness - Exodus'),
(43336, 56, -1852.82, 2198.76, 89.42, 'Stagecoach Harness - Exodus'),
(43336, 57, -1857.21, 2193.27, 89.42, 'Stagecoach Harness - Exodus'),
(43336, 58, -1861.35, 2187.60, 89.42, 'Stagecoach Harness - Exodus'),
(43336, 59, -1864.92, 2181.55, 89.42, 'Stagecoach Harness - Exodus'),
(43336, 60, -1867.61, 2175.06, 89.42, 'Stagecoach Harness - Exodus'),
(43336, 61, -1869.36, 2168.26, 89.42, 'Stagecoach Harness - Exodus'),
(43336, 62, -1870.38, 2161.31, 89.42, 'Stagecoach Harness - Exodus'),
(43336, 63, -1871.01, 2154.31, 89.42, 'Stagecoach Harness - Exodus'),
(43336, 64, -1871.51, 2147.30, 89.42, 'Stagecoach Harness - Exodus'),
(43336, 65, -1871.98, 2140.29, 89.42, 'Stagecoach Harness - Exodus'),
(43336, 66, -1872.40, 2133.27, 89.42, 'Stagecoach Harness - Exodus'),
(43336, 67, -1872.66, 2126.25, 89.42, 'Stagecoach Harness - Exodus'),
(43336, 68, -1872.71, 2119.22, 89.42, 'Stagecoach Harness - Exodus'),
(43336, 69, -1872.57, 2112.19, 89.42, 'Stagecoach Harness - Exodus'),
(43336, 70, -1872.36, 2105.17, 89.42, 'Stagecoach Harness - Exodus'),
(43336, 71, -1872.15, 2098.14, 89.42, 'Stagecoach Harness - Exodus'),
(43336, 72, -1872.04, 2091.11, 89.42, 'Stagecoach Harness - Exodus'),
(43336, 73, -1872.13, 2084.09, 89.42, 'Stagecoach Harness - Exodus'),
(43336, 74, -1872.54, 2077.07, 89.42, 'Stagecoach Harness - Exodus'),
(43336, 75, -1873.45, 2070.10, 89.42, 'Stagecoach Harness - Exodus'),
(43336, 76, -1875.01, 2063.25, 89.42, 'Stagecoach Harness - Exodus'),
(43336, 77, -1877.17, 2056.56, 89.42, 'Stagecoach Harness - Exodus'),
(43336, 78, -1879.66, 2049.99, 89.42, 'Stagecoach Harness - Exodus'),
(43336, 79, -1882.12, 2043.41, 89.42, 'Stagecoach Harness - Exodus'),
(43336, 80, -1884.23, 2036.71, 89.42, 'Stagecoach Harness - Exodus'),
(43336, 81, -1885.74, 2029.84, 89.42, 'Stagecoach Harness - Exodus'),
(43336, 82, -1886.50, 2022.86, 89.42, 'Stagecoach Harness - Exodus'),
(43336, 83, -1886.53, 2015.84, 89.42, 'Stagecoach Harness - Exodus'),
(43336, 84, -1885.88, 2008.84, 89.42, 'Stagecoach Harness - Exodus'),
(43336, 85, -1884.68, 2001.92, 89.42, 'Stagecoach Harness - Exodus'),
(43336, 86, -1883.07, 1995.08, 89.42, 'Stagecoach Harness - Exodus'),
(43336, 87, -1881.23, 1988.30, 89.42, 'Stagecoach Harness - Exodus'),
(43336, 88, -1879.37, 1981.52, 89.42, 'Stagecoach Harness - Exodus'),
(43336, 89, -1877.73, 1974.68, 89.38, 'Stagecoach Harness - Exodus'),
(43336, 90, -1876.55, 1967.76, 89.28, 'Stagecoach Harness - Exodus'),
(43336, 91, -1875.84, 1960.76, 89.24, 'Stagecoach Harness - Exodus'),
(43336, 92, -1875.48, 1953.75, 89.24, 'Stagecoach Harness - Exodus'),
(43336, 93, -1875.34, 1946.72, 89.24, 'Stagecoach Harness - Exodus'),
(43336, 94, -1875.44, 1939.69, 89.24, 'Stagecoach Harness - Exodus'),
(43336, 95, -1875.97, 1932.68, 89.25, 'Stagecoach Harness - Exodus'),
(43336, 96, -1877.19, 1925.77, 89.24, 'Stagecoach Harness - Exodus'),
(43336, 97, -1879.39, 1919.10, 89.24, 'Stagecoach Harness - Exodus'),
(43336, 98, -1882.77, 1912.95, 89.25, 'Stagecoach Harness - Exodus'),
(43336, 99, -1887.43, 1907.70, 89.25, 'Stagecoach Harness - Exodus'),
(43336, 100, -1893.36, 1903.99, 89.30, 'Stagecoach Harness - Exodus'),
(43336, 101, -1900.14, 1902.27, 89.30, 'Stagecoach Harness - Exodus'),
(43336, 102, -1907.16, 1902.13, 89.30, 'Stagecoach Harness - Exodus'),
(43336, 103, -1914.18, 1902.56, 89.30, 'Stagecoach Harness - Exodus'),
(43336, 104, -1921.20, 1902.72, 89.30, 'Stagecoach Harness - Exodus'),
(43336, 105, -1928.22, 1902.41, 89.30, 'Stagecoach Harness - Exodus'),
(43336, 106, -1935.25, 1902.20, 89.30, 'Stagecoach Harness - Exodus'),
(43336, 107, -1942.28, 1902.35, 89.30, 'Stagecoach Harness - Exodus'),
(43336, 108, -1949.30, 1902.57, 89.30, 'Stagecoach Harness - Exodus'),
(43336, 109, -1956.33, 1902.60, 89.30, 'Stagecoach Harness - Exodus'),
(43336, 110, -1963.36, 1902.45, 89.30, 'Stagecoach Harness - Exodus'),
(43336, 111, -1970.38, 1902.19, 89.30, 'Stagecoach Harness - Exodus'),
(43336, 112, -1977.40, 1901.88, 89.30, 'Stagecoach Harness - Exodus'),
(43336, 113, -1984.43, 1901.62, 89.30, 'Stagecoach Harness - Exodus'),
(43336, 114, -1991.44, 1901.97, 89.30, 'Stagecoach Harness - Exodus'),
(43336, 115, -1998.31, 1903.41, 89.33, 'Stagecoach Harness - Exodus'),
(43336, 116, -2005.00, 1905.58, 88.70, 'Stagecoach Harness - Exodus'),
(43336, 117, -2011.59, 1908.01, 88.03, 'Stagecoach Harness - Exodus'),
(43336, 118, -2018.21, 1910.38, 87.35, 'Stagecoach Harness - Exodus'),
(43336, 119, -2024.94, 1912.38, 86.20, 'Stagecoach Harness - Exodus'),
(43336, 120, -2031.84, 1913.68, 84.60, 'Stagecoach Harness - Exodus'),
(43336, 121, -2038.85, 1913.95, 82.67, 'Stagecoach Harness - Exodus'),
(43336, 122, -2045.81, 1913.02, 80.46, 'Stagecoach Harness - Exodus'),
(43336, 123, -2052.53, 1910.99, 78.12, 'Stagecoach Harness - Exodus'),
(43336, 124, -2058.92, 1908.08, 75.31, 'Stagecoach Harness - Exodus'),
(43336, 125, -2065.00, 1904.56, 72.27, 'Stagecoach Harness - Exodus'),
(43336, 126, -2070.83, 1900.63, 68.84, 'Stagecoach Harness - Exodus'),
(43336, 127, -2076.47, 1896.44, 65.43, 'Stagecoach Harness - Exodus'),
(43336, 128, -2081.98, 1892.08, 61.78, 'Stagecoach Harness - Exodus'),
(43336, 129, -2087.35, 1887.54, 58.07, 'Stagecoach Harness - Exodus'),
(43336, 130, -2092.49, 1882.75, 54.34, 'Stagecoach Harness - Exodus'),
(43336, 131, -2097.21, 1877.55, 50.98, 'Stagecoach Harness - Exodus'),
(43336, 132, -2101.28, 1871.83, 47.68, 'Stagecoach Harness - Exodus'),
(43336, 133, -2104.61, 1865.64, 44.66, 'Stagecoach Harness - Exodus'),
(43336, 134, -2107.32, 1859.16, 41.58, 'Stagecoach Harness - Exodus'),
(43336, 135, -2109.80, 1852.58, 38.73, 'Stagecoach Harness - Exodus'),
(43336, 136, -2112.48, 1846.09, 35.99, 'Stagecoach Harness - Exodus'),
(43336, 137, -2115.73, 1839.86, 33.39, 'Stagecoach Harness - Exodus'),
(43336, 138, -2119.71, 1834.08, 30.68, 'Stagecoach Harness - Exodus'),
(43336, 139, -2124.42, 1828.87, 28.03, 'Stagecoach Harness - Exodus'),
(43336, 140, -2129.73, 1824.27, 25.56, 'Stagecoach Harness - Exodus'),
(43336, 141, -2135.51, 1820.28, 23.01, 'Stagecoach Harness - Exodus'),
(43336, 142, -2141.65, 1816.87, 20.70, 'Stagecoach Harness - Exodus'),
(43336, 143, -2148.08, 1814.03, 18.59, 'Stagecoach Harness - Exodus'),
(43336, 144, -2154.73, 1811.75, 16.96, 'Stagecoach Harness - Exodus'),
(43336, 145, -2161.54, 1810.02, 15.36, 'Stagecoach Harness - Exodus'),
(43336, 146, -2168.46, 1808.82, 13.91, 'Stagecoach Harness - Exodus'),
(43336, 147, -2175.46, 1808.13, 12.93, 'Stagecoach Harness - Exodus'),
(43336, 148, -2182.48, 1807.91, 12.62, 'Stagecoach Harness - Exodus'),
(43336, 149, -2189.51, 1808.09, 12.60, 'Stagecoach Harness - Exodus'),
(43336, 150, -2196.52, 1808.55, 12.56, 'Stagecoach Harness - Exodus'),
(43336, 151, -2203.53, 1809.11, 12.33, 'Stagecoach Harness - Exodus'),
(43336, 152, -2210.54, 1809.55, 12.04, 'Stagecoach Harness - Exodus'),
(43336, 153, -2217.57, 1809.61, 11.88, 'Stagecoach Harness - Exodus'),
(43336, 154, -2224.57, 1809.02, 11.93, 'Stagecoach Harness - Exodus'),
(43336, 155, -2231.45, 1807.61, 11.91, 'Stagecoach Harness - Exodus'),
(43336, 156, -2238.11, 1805.39, 12.02, 'Stagecoach Harness - Exodus'),
(43336, 157, -2244.55, 1802.57, 12.06, 'Stagecoach Harness - Exodus'),
(43336, 158, -2250.86, 1799.47, 12.08, 'Stagecoach Harness - Exodus'),
(43336, 159, -2257.20, 1796.43, 12.01, 'Stagecoach Harness - Exodus'),
(43336, 160, -2263.69, 1793.74, 11.89, 'Stagecoach Harness - Exodus'),
(43336, 161, -2270.36, 1791.53, 11.71, 'Stagecoach Harness - Exodus'),
(43336, 162, -2277.15, 1789.73, 11.48, 'Stagecoach Harness - Exodus'),
(43336, 163, -2283.99, 1788.09, 11.34, 'Stagecoach Harness - Exodus'),
(43336, 164, -2290.75, 1786.19, 11.33, 'Stagecoach Harness - Exodus'),
(43336, 165, -2297.29, 1783.62, 11.34, 'Stagecoach Harness - Exodus'),
(43336, 166, -2303.34, 1780.05, 11.30, 'Stagecoach Harness - Exodus'),
(43336, 167, -2308.68, 1775.49, 11.19, 'Stagecoach Harness - Exodus'),
(43336, 168, -2313.34, 1770.23, 11.02, 'Stagecoach Harness - Exodus'),
(43336, 169, -2317.59, 1764.63, 11.04, 'Stagecoach Harness - Exodus'),
(43336, 170, -2321.80, 1759.01, 11.27, 'Stagecoach Harness - Exodus'),
(43336, 171, -2326.26, 1753.58, 11.44, 'Stagecoach Harness - Exodus'),
(43336, 172, -2331.08, 1748.46, 11.65, 'Stagecoach Harness - Exodus'),
(43336, 173, -2336.19, 1743.64, 11.86, 'Stagecoach Harness - Exodus'),
(43336, 174, -2341.49, 1739.02, 11.89, 'Stagecoach Harness - Exodus'),
(43336, 175, -2346.83, 1734.45, 11.72, 'Stagecoach Harness - Exodus'),
(43336, 176, -2352.09, 1729.79, 11.72, 'Stagecoach Harness - Exodus'),
(43336, 177, -2357.20, 1724.96, 11.83, 'Stagecoach Harness - Exodus'),
(43336, 178, -2362.13, 1719.95, 11.75, 'Stagecoach Harness - Exodus'),
(43336, 179, -2366.95, 1714.84, 11.49, 'Stagecoach Harness - Exodus'),
(43336, 180, -2371.72, 1709.68, 11.38, 'Stagecoach Harness - Exodus'),
(43336, 181, -2376.50, 1704.52, 11.26, 'Stagecoach Harness - Exodus');

-- Gilneas, "Exodus": the Ogre Ambushers hold the road during the ride only (phase 0x10000000) and cannot be fought.
DELETE FROM `phase_definitions` WHERE `zoneId` = 4714 AND `entry` IN (4, 5);
INSERT INTO `phase_definitions` (`zoneId`, `entry`, `phasemask`, `phaseId`, `PreloadMapID`, `VisibleMapID`, `UiWorldMapAreaID`, `flags`, `comment`) VALUES
(4714, 4, 268435456, '', 0, 0, 0, 0, 'Gilneas - Exodus, the ride');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 23 AND `SourceGroup` = 4714 AND `SourceEntry` IN (4, 5);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(23, 4714, 4, 0, 0, 8, 0, 14467, 0, 0, 0, 0, '', 'Gilneas - Exodus - Alas, Gilneas! rewarded'),
(23, 4714, 4, 0, 0, 8, 0, 24438, 0, 0, 1, 0, '', 'Gilneas - Exodus - Exodus not rewarded');
UPDATE `creature` SET `phaseMask` = 268435456, `spawndist` = 0, `MovementType` = 0 WHERE `map` = 654 AND `id` = 38762;
UPDATE `creature_template` SET `unit_flags` = `unit_flags` | 768 WHERE `entry` = 38762;

-- Gilneas, road to Stormglen: the stolen banner, the Forsaken and Koroth the Hillbreaker do not stand on the way of the stagecoach.
DELETE FROM `gameobject` WHERE `guid` = 47185 AND `id` = 201891;
DELETE FROM `creature_addon` WHERE `guid` IN (149434, 149436, 149437, 149438, 149439);
DELETE FROM `creature` WHERE `guid` IN (149434, 149436, 149437, 149438, 149439) AND `id` IN (37805, 37807, 37808);

-- Gilneas, Duskhaven and Greymane Manor: characters moved or removed in game.
DELETE FROM `creature` WHERE `guid` = 149309;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `PhaseId`, `modelid`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `spawndist`, `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `npcflag2`, `unit_flags`, `dynamicflags`, `AiID`, `MovementID`, `MeleeID`, `isActive`, `skipClone`, `personal_size`, `isTeemingSpawn`, `unit_flags3`) VALUES (149309, 36290, 654, 4714, 4792, 1, 536879104, '', 0, 0, -1873.94, 2528.21, -6.44851, 1.11427, 300, 0, 0, 102, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
DELETE FROM `creature_addon` WHERE `guid` = 149309;
DELETE FROM `creature` WHERE `guid` = 149227;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `PhaseId`, `modelid`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `spawndist`, `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `npcflag2`, `unit_flags`, `dynamicflags`, `AiID`, `MovementID`, `MeleeID`, `isActive`, `skipClone`, `personal_size`, `isTeemingSpawn`, `unit_flags3`) VALUES (149227, 36451, 654, 4714, 4792, 1, 536870912, '', 30052, 0, -1899.34, 2524.06, 1.95731, 5.5211, 60, 0, 0, 7, 138, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
DELETE FROM `creature_addon` WHERE `guid` = 149227;
DELETE FROM `creature` WHERE `guid` = 149320;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `PhaseId`, `modelid`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `spawndist`, `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `npcflag2`, `unit_flags`, `dynamicflags`, `AiID`, `MovementID`, `MeleeID`, `isActive`, `skipClone`, `personal_size`, `isTeemingSpawn`, `unit_flags3`) VALUES (149320, 36488, 654, 4714, 4808, 1, 536870912, '', 21958, 0, -2310.06, 2269.87, 0.338835, 0.687226, 60, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
DELETE FROM `creature_addon` WHERE `guid` = 149320;
DELETE FROM `creature` WHERE `guid` = 149319;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `PhaseId`, `modelid`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `spawndist`, `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `npcflag2`, `unit_flags`, `dynamicflags`, `AiID`, `MovementID`, `MeleeID`, `isActive`, `skipClone`, `personal_size`, `isTeemingSpawn`, `unit_flags3`) VALUES (149319, 36488, 654, 4714, 4808, 1, 536870912, '', 21956, 0, -2311.46, 2276, 0.232319, 6.22036, 60, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
DELETE FROM `creature_addon` WHERE `guid` = 149319;
DELETE FROM `creature` WHERE `guid` = 149361;
DELETE FROM `creature_addon` WHERE `guid` = 149361;
DELETE FROM `creature` WHERE `guid` = 149367;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `PhaseId`, `modelid`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `spawndist`, `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `npcflag2`, `unit_flags`, `dynamicflags`, `AiID`, `MovementID`, `MeleeID`, `isActive`, `skipClone`, `personal_size`, `isTeemingSpawn`, `unit_flags3`) VALUES (149367, 36488, 654, 4714, 4808, 1, 536870912, '', 21957, 0, -2305.52, 2286.57, 0.0742054, 4.88519, 60, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
DELETE FROM `creature_addon` WHERE `guid` = 149367;
DELETE FROM `creature` WHERE `guid` = 15195714;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `PhaseId`, `modelid`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `spawndist`, `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `npcflag2`, `unit_flags`, `dynamicflags`, `AiID`, `MovementID`, `MeleeID`, `isActive`, `skipClone`, `personal_size`, `isTeemingSpawn`, `unit_flags3`) VALUES (15195714, 36453, 654, 4714, 4817, 1, 16384, '', 30215, 0, -1601.78, 2509.76, 127.584, 3.89955, 300, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
DELETE FROM `creature_addon` WHERE `guid` = 15195714;
DELETE FROM `creature` WHERE `guid` = 148764;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `PhaseId`, `modelid`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `spawndist`, `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `npcflag2`, `unit_flags`, `dynamicflags`, `AiID`, `MovementID`, `MeleeID`, `isActive`, `skipClone`, `personal_size`, `isTeemingSpawn`, `unit_flags3`) VALUES (148764, 36453, 654, 4714, 6545, 1, 16384, '', 30217, 0, -1624.43, 2538.26, 127.602, 4.73599, 300, 0, 0, 5, 115, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
DELETE FROM `creature_addon` WHERE `guid` = 148764;
DELETE FROM `creature` WHERE `guid` = 15195713;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `PhaseId`, `modelid`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `spawndist`, `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `npcflag2`, `unit_flags`, `dynamicflags`, `AiID`, `MovementID`, `MeleeID`, `isActive`, `skipClone`, `personal_size`, `isTeemingSpawn`, `unit_flags3`) VALUES (15195713, 36453, 654, 4714, 6545, 1, 16384, '', 30217, 0, -1625.9, 2535.73, 127.602, 0.761865, 300, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
DELETE FROM `creature_addon` WHERE `guid` = 15195713;
