-- Stormwind: Celestine of the Harvest moves into the small house next to her former spot, the furniture of her former house goes and the guards point to the house; Landscaper Ed, Gardener Flin and a few more spawns stood under the ground
UPDATE `creature` SET `position_x` = -8252.083, `position_y` = 764.249, `position_z` = 79.580, `orientation` = 4.218845 WHERE `guid` = 265661 AND `id` = 44395;
UPDATE `creature` SET `position_z` = 87.952 WHERE `guid` = 265662 AND `id` = 1412;
UPDATE `creature` SET `position_z` = 74.974 WHERE `guid` = 265640 AND `id` = 88067;
UPDATE `creature` SET `position_z` = 75.092 WHERE `guid` = 265644 AND `id` = 88070;
UPDATE `creature` SET `position_z` = 93.986 WHERE `guid` = 507214 AND `id` = 123412;
UPDATE `gameobject` SET `position_z` = 70.149 WHERE `guid` = 108178 AND `id` = 203751;
UPDATE `gameobject` SET `position_z` = 74.675 WHERE `guid` = 108179 AND `id` = 203751;
UPDATE `gameobject` SET `position_z` = 74.556 WHERE `guid` = 108180 AND `id` = 203751;
DELETE FROM `gameobject` WHERE `guid` IN (108208, 108209, 108210, 108211, 108212, 108213) AND `id` IN (22535, 22536, 22537, 22538, 3799, 3800);
UPDATE `points_of_interest` SET `x` = -8252.083, `y` = 764.249 WHERE `entry` = 457;
