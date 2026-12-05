-- Shadowglen: Dentaria and Sandrya start their patrol with a real step instead of a leg to their own spawn point
DELETE FROM `waypoint_data` WHERE `id` IN (773790, 1909310);
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `delay`, `delay_chance`, `move_type`, `speed`, `action`, `action_chance`, `entry`, `wpguid`) VALUES
(773790, 1, 10321.2, 831.6, 1326.55, 0, 0, 0, 0, 0, 0, 100, 0, 0),
(773790, 2, 10325.4, 834.3, 1326.6, 0.6, 6000, 0, 0, 0, 0, 100, 0, 0),
(773790, 3, 10321.2, 831.6, 1326.55, 0, 0, 0, 0, 0, 0, 100, 0, 0),
(773790, 4, 10317, 827.27, 1326.46, 2.44346, 8000, 0, 0, 0, 0, 100, 0, 0),
(1909310, 1, 10312.3, 821.4, 1326.8, 0, 0, 0, 0, 0, 0, 100, 0, 0),
(1909310, 2, 10309.8, 817.2, 1327.3, 4.1, 6000, 0, 0, 0, 0, 100, 0, 0),
(1909310, 3, 10312.3, 821.4, 1326.8, 0, 0, 0, 0, 0, 0, 100, 0, 0),
(1909310, 4, 10315.3, 824.56, 1326.42, 2.25817, 10000, 0, 0, 0, 0, 100, 0, 0);
