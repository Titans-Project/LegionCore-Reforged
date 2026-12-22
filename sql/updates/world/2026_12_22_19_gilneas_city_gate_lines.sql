-- Gilneas City, start: the Panicked Citizens argue with the guard who keeps the gate closed.
DELETE FROM `creature_text` WHERE `CreatureID` IN (34864, 44086);
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextID`, `comment`) VALUES
(34864, 0, 0, 'No one''s allowed to leave. Prince Liam''s orders.', 12, 0, 100, 1, 0, 0, 44373, 'Gilneas City Guard'),
(34864, 0, 1, 'It isn''t safe to leave, there''s something lurking out there in the woods.', 12, 0, 100, 1, 0, 0, 44374, 'Gilneas City Guard'),
(34864, 0, 2, 'Stay calm. We have everything under control.', 12, 0, 100, 1, 0, 0, 44375, 'Gilneas City Guard'),
(44086, 0, 0, 'You can''t do this to us!', 12, 0, 100, 5, 0, 0, 44377, 'Panicked Citizen'),
(44086, 0, 1, 'My children are in Stormglen alone! I have to get to them!', 12, 0, 100, 5, 0, 0, 44378, 'Panicked Citizen'),
(44086, 0, 2, 'What''s going on? I thought I saw something on the rooftops.', 12, 0, 100, 6, 0, 0, 44379, 'Panicked Citizen');
UPDATE `creature_template` SET `AIName` = 'SmartAI' WHERE `entry` = 44086 AND `ScriptName` = '';
DELETE FROM `smart_scripts` WHERE `entryorguid` = 44086 AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(44086, 0, 0, 0, 1, 0, 100, 0, 1000, 6000, 6000, 9000, 10, 1, 5, 18, 20, 430, 0, 1, 0, 0, 0, 0, 0, 0, 0, 'Panicked Citizen - Out of Combat - Random Emote'),
(44086, 0, 1, 0, 1, 0, 100, 0, 5000, 120000, 90000, 180000, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 'Panicked Citizen - Out of Combat - Say Line 0');
