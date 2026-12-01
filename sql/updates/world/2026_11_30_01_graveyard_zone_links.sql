-- Graveyards of old world dungeons, their corridors and starting zones missing from the zones they serve (TDB 7.3.5): a
-- ghost released there was sent to any graveyard of the zone list, far from his corpse
DELETE FROM `game_graveyard_zone` WHERE (`id`, `ghost_zone`) IN ((1748,1), (1855,17), (1753,25), (1877,25), (1878,28), (1874,85), (1870,130), (1777,148), (1961,308), (1962,308), (1886,357), (1872,491), (1817,618), (1854,717), (1869,718), (1881,721), (1873,722), (1874,796), (1858,1176), (1875,1337), (1876,1477), (96,1497), (101,1537), (1880,1583), (1877,1584), (1878,2057), (1762,2100), (1265,2159), (1857,2437), (1859,2557), (1880,2677), (1309,3456), (229,4709), (1707,4709), (1753,4926), (1848,5094), (1722,5146), (1723,5146), (1724,5146), (1725,5146), (1745,5146), (1746,5146), (1747,5146), (1778,5146), (4575,5840), (4443,6134), (709,6145), (105,6170), (100,6176), (93,6450), (709,6451), (34,6452), (1700,6453), (94,6454), (912,6455), (918,6456));
INSERT INTO `game_graveyard_zone` (`id`, `ghost_zone`, `faction`) VALUES
(1748, 1, 0), -- Dun Morogh, Ironforge Airfield - Dun Morogh
(1855, 17, 0), -- Northern Barrens 4.x - Wailing Caverns GY - Northern Barrens
(1753, 25, 0), -- Burning Steppes, Forgewright's Tomb - Blackrock Mountain
(1877, 25, 0), -- Burning Steppes, Blackrock Depths GY - Blackrock Mountain
(1878, 28, 0), -- Western Plaguelands, Scholo GY - Western Plaguelands
(1874, 85, 0), -- Tirisfal Glades, Scarlet Monastery GY - Tirisfal Glades
(1870, 130, 0), -- Silverpine Forest, Shadowfang Keep GY - Silverpine Forest
(1777, 148, 0), -- Darkshore, Gary's Rock - Darkshore
(1961, 308, 0), -- Twilight Highlands, Forbidding Sea (Obsidian Forest) GY - The Forbidding Sea
(1962, 308, 0), -- Badlands, Forbidding Sea GY - The Forbidding Sea
(1886, 357, 0), -- The Steam Pools - Feralas
(1872, 491, 0), -- South Barrens 4.x - Razorfen Kraul GY - Razorfen Kraul
(1817, 618, 0), -- Winterspring, Gorge Upper Ledge - Winterspring
(1854, 717, 0), -- Stormwind Stockade, GY - The Stockade
(1869, 718, 0), -- Northern Barrens 4.x - Wailing Caverns (Micro) GY - Wailing Caverns
(1881, 721, 0), -- Dun Morogh, Gnomeregan (Micro) GY - Gnomeregan
(1873, 722, 0), -- South Barrens 4.x - Razorfen Downs (Micro) GY - Razorfen Downs
(1874, 796, 0), -- Tirisfal Glades, Scarlet Monastery GY - Scarlet Monastery
(1858, 1176, 0), -- Tanaris, Zul'Farrak GY - Zul'Farrak
(1875, 1337, 0), -- Badlands, Uldaman GY - Uldaman
(1876, 1477, 0), -- Swamp of Sorrows, Sunken Temple GY - The Temple of Atal'Hakkar
(96, 1497, 67), -- Tirisfal Glades, Undercity - Undercity
(101, 1537, 67), -- Dun Morogh, Kharanos - Ironforge
(1880, 1583, 0), -- Burning Steppes, Blackrock Spire GY - Blackrock Spire
(1877, 1584, 0), -- Burning Steppes, Blackrock Depths GY - Blackrock Depths
(1878, 2057, 0), -- Western Plaguelands, Scholo GY - ScholomanceOLD
(1762, 2100, 0), -- Desolace, Maraudon GY - Maraudon
(1265, 2159, 0), -- Dustwallow Marsh, Mudsprocket GY - Onyxia's Lair
(1857, 2437, 0), -- Durotar, Orgrimmar - Ragefire GY - Ragefire Chasm
(1859, 2557, 0), -- Feralas, Dire Maul Dungeon GY - Dire Maul
(1880, 2677, 0), -- Burning Steppes, Blackrock Spire GY - Blackwing Lair
(1309, 3456, 67), -- Dragonblight, Forsaken East GY - Naxxramas
(229, 4709, 0), -- The Barrens, Camp Taurajo GY - Southern Barrens
(1707, 4709, 0), -- South Barrens 4.x - East Overgrowth - Southern Barrens
(1753, 4926, 0), -- Burning Steppes, Forgewright's Tomb - Blackrock Caverns
(1848, 5094, 0), -- Searing Gorge, Sea of Cinders GY - Blackwing Descent
(1722, 5146, 0), -- Vashj'ir, Silver Tide Trench GY - Vashj'ir
(1723, 5146, 0), -- Vashj'ir, Mid Kelp Shelf GY - Vashj'ir
(1724, 5146, 0), -- Vashj'ir, Early Kelp Shelf GY - Vashj'ir
(1725, 5146, 0), -- Vashj'ir, Vrykul Shelf GY - Vashj'ir
(1745, 5146, 0), -- Vashj'ir, Marianas Face GY - Vashj'ir
(1746, 5146, 0), -- Vashj'ir, Korthun's End GY - Vashj'ir
(1747, 5146, 0), -- Vashj'ir, Deepfin Ridge GY - Vashj'ir
(1778, 5146, 0), -- Vashj'ir, The Abyssal Maw - Vashj'ir
(4575, 5840, 0), -- Vale of Eternal Blossoms - Vale Raid GY
(4443, 6134, 0), -- Krasarang Wilds - Kea Krak GY
(709, 6145, 67), -- Durotar, Valley of Trials GY - Durotar
(105, 6170, 469), -- Elwynn Forest, Northshire - Elwynn Forest
(100, 6176, 469), -- Dun Morogh, Anvilmar - Dun Morogh
(93, 6450, 469), -- Teldrassil, Aldrassil GY - Teldrassil
(709, 6451, 67), -- Durotar, Valley of Trials
(34, 6452, 67), -- Mulgore, Red Cloud Mesa GY - Mulgore
(1700, 6453, 67), -- Durotar, Echo Isles GY - Durotar
(94, 6454, 67), -- Tirisfal Glades, Deathknell - Tirisfal Glades
(912, 6455, 67), -- Eversong Woods, Sunstrider Isle - Eversong Woods
(918, 6456, 469); -- Azuremyst Isle, Crash Site GY - Ammen Vale
