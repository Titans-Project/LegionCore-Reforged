-- The Alliance council (conversation 5861): the line start times were measured with the English voices; six
-- French lines are longer (up to 1.8 s) and were cut by the next one. Each line now starts at least half a second
-- after the French voice before it ends, the rest of the timing unchanged
UPDATE `conversation_data` SET `textId` = 16920 WHERE `entry` = 5861 AND `id` = 13122; -- was 14618
UPDATE `conversation_data` SET `textId` = 23915 WHERE `entry` = 5861 AND `id` = 13123; -- was 21613
UPDATE `conversation_data` SET `textId` = 33896 WHERE `entry` = 5861 AND `id` = 13124; -- was 30847
UPDATE `conversation_data` SET `textId` = 42975 WHERE `entry` = 5861 AND `id` = 13125; -- was 39926
UPDATE `conversation_data` SET `textId` = 53181 WHERE `entry` = 5861 AND `id` = 13126; -- was 49496
UPDATE `conversation_data` SET `textId` = 61631 WHERE `entry` = 5861 AND `id` = 13127; -- was 57946
UPDATE `conversation_data` SET `textId` = 68165 WHERE `entry` = 5861 AND `id` = 13128; -- was 63511
UPDATE `conversation_data` SET `textId` = 75950 WHERE `entry` = 5861 AND `id` = 13129; -- was 71008
UPDATE `conversation_data` SET `textId` = 85347 WHERE `entry` = 5861 AND `id` = 13130; -- was 79531
UPDATE `conversation_data` SET `textId` = 96426 WHERE `entry` = 5861 AND `id` = 13131; -- was 90610
UPDATE `conversation_data` SET `textId` = 107089 WHERE `entry` = 5861 AND `id` = 13132; -- was 100890
UPDATE `conversation_data` SET `textId` = 116476 WHERE `entry` = 5861 AND `id` = 15462; -- was 109765
UPDATE `conversation_creature` SET `duration` = 116476 WHERE `entry` = 5861; -- was 109765
