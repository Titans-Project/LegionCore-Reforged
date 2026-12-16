-- Gilneas City: the quest phases replace the opening one instead of adding to it, and Lieutenant Walden leaves with it
UPDATE `phase_definitions` SET `phasemask` = 0 WHERE `zoneId` = 4755 AND `entry` = 1;
UPDATE `creature` SET `phaseMask` = 1 WHERE `guid` = 149781 AND `id` = 34863;
