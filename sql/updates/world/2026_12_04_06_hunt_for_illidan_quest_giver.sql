-- The Hunt for Illidan Stormrage: Allari the Souleater offers it at Illidari Stand
DELETE FROM `creature_queststarter` WHERE `id` = 89398 AND `quest` = 45174;
INSERT INTO `creature_queststarter` (`id`, `quest`) VALUES (89398, 45174);
