-- Dungeon finder entrances of Highmaul, Hellfire Citadel and Bloodmaul Slag Mines entries that had none
DELETE FROM `lfg_entrances` WHERE `dungeonId` IN (895, 896, 897, 987, 988, 989, 1005, 1366);
INSERT INTO `lfg_entrances` (`dungeonId`, `name`, `position_x`, `position_y`, `position_z`, `orientation`) VALUES
(895, 'Highmaul', -838.31, 4317.46, 744.8, 5.8952),
(896, 'Highmaul', -838.31, 4317.46, 744.8, 5.8952),
(897, 'Highmaul', -838.31, 4317.46, 744.8, 5.8952),
(987, 'Hellfire Citadel', 3976.81, -760.645, 35.5159, 1.81251),
(988, 'Hellfire Citadel', 3976.81, -760.645, 35.5159, 1.81251),
(989, 'Hellfire Citadel', 3976.81, -760.645, 35.5159, 1.81251),
(1366, 'Hellbreach', 3976.81, -760.645, 35.5159, 1.81251),
(1005, 'Bloodmaul Slag Mines', 1829.37, -245.757, 255.727, 0.804761);
