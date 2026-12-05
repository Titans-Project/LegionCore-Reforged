-- disable map 1651 Return to Karazhan
DELETE FROM disables WHERE sourceType = 2 AND entry IN (1651);
INSERT INTO disables (`sourceType`, `entry`, `comment`) VALUES
(2, 1651, '7.1 content - Return to Karazhan');

-- disable quest 45271/45260 Insurrection / One Day at a Time (starting quests of the Suramar Insurrection chapter)
-- disable quest 45422 Edict of the God-King (starting quest of the Karazhan attunement)
-- disable quest 44720 A Call to Action (starting quest of Helya's Conquest and the Trial of Valor quests)
-- (Trial of Valor itself opens from worldserver.conf, RAID OPENING)
DELETE FROM disables WHERE sourceType = 1 AND entry IN (45271, 45260, 45422, 44720);
INSERT INTO disables (`sourceType`, `entry`, `comment`) VALUES
(1, 45271, '7.1 content - Insurrection'),
(1, 45260, '7.1 content - One Day at a Time'),
(1, 45422, '7.1 content - Edict of the God-King'),
(1, 44720, '7.1 content - A Call to Action');

-- disable the Helarjar landings world quests (43721 The Helarjar Have Surfaced, 44737/44746/44923 Helarjar Landing)
-- disable the falcosaur swarm world quests (44892-44895) and the falcosaur hatchling questlines (quests of NPCs 115784-115787)
-- disable quest 45174 The Hunt for Illidan Stormrage (start of the hunt for Illidan's soul)
DELETE FROM disables WHERE sourceType = 1 AND entry IN (43721, 44737, 44746, 44923, 44892, 44893, 44894, 44895, 45174);
DELETE FROM disables WHERE sourceType = 1 AND entry IN (44057, 44058, 44948, 44949, 44950, 44953, 44954, 44956, 44959, 44960, 44961, 44962, 44967, 44968, 44969, 44971, 44973, 44974, 44975, 44976, 44977, 44978, 44979, 44980, 44981, 44982, 44983, 44984, 44985, 44986, 44987, 44988, 44989, 44990, 44991, 44992, 44993, 44994, 44995, 44996, 44997, 44998, 44999, 45000, 45001, 45002, 45003, 45004, 45005, 45006, 45007, 45008, 45009, 45010, 45011, 45012, 45013, 45014, 45015, 45016, 45017, 45018, 45019, 45020);
INSERT INTO disables (`sourceType`, `entry`, `comment`) VALUES
(1, 43721, '7.1 content - Helarjar Landing'),
(1, 44737, '7.1 content - Helarjar Landing'),
(1, 44746, '7.1 content - Helarjar Landing'),
(1, 44923, '7.1 content - Helarjar Landing'),
(1, 44892, '7.1 content - Falcosaur Swarm'),
(1, 44893, '7.1 content - Falcosaur Swarm'),
(1, 44894, '7.1 content - Falcosaur Swarm'),
(1, 44895, '7.1 content - Falcosaur Swarm'),
(1, 45174, '7.1 content - The Hunt for Illidan Stormrage'),
(1, 44057, '7.1 content - Falcosaur hatchling'),
(1, 44058, '7.1 content - Falcosaur hatchling'),
(1, 44948, '7.1 content - Falcosaur hatchling'),
(1, 44949, '7.1 content - Falcosaur hatchling'),
(1, 44950, '7.1 content - Falcosaur hatchling'),
(1, 44953, '7.1 content - Falcosaur hatchling'),
(1, 44954, '7.1 content - Falcosaur hatchling'),
(1, 44956, '7.1 content - Falcosaur hatchling'),
(1, 44959, '7.1 content - Falcosaur hatchling'),
(1, 44960, '7.1 content - Falcosaur hatchling'),
(1, 44961, '7.1 content - Falcosaur hatchling'),
(1, 44962, '7.1 content - Falcosaur hatchling'),
(1, 44967, '7.1 content - Falcosaur hatchling'),
(1, 44968, '7.1 content - Falcosaur hatchling'),
(1, 44969, '7.1 content - Falcosaur hatchling'),
(1, 44971, '7.1 content - Falcosaur hatchling'),
(1, 44973, '7.1 content - Falcosaur hatchling'),
(1, 44974, '7.1 content - Falcosaur hatchling'),
(1, 44975, '7.1 content - Falcosaur hatchling'),
(1, 44976, '7.1 content - Falcosaur hatchling'),
(1, 44977, '7.1 content - Falcosaur hatchling'),
(1, 44978, '7.1 content - Falcosaur hatchling'),
(1, 44979, '7.1 content - Falcosaur hatchling'),
(1, 44980, '7.1 content - Falcosaur hatchling'),
(1, 44981, '7.1 content - Falcosaur hatchling'),
(1, 44982, '7.1 content - Falcosaur hatchling'),
(1, 44983, '7.1 content - Falcosaur hatchling'),
(1, 44984, '7.1 content - Falcosaur hatchling'),
(1, 44985, '7.1 content - Falcosaur hatchling'),
(1, 44986, '7.1 content - Falcosaur hatchling'),
(1, 44987, '7.1 content - Falcosaur hatchling'),
(1, 44988, '7.1 content - Falcosaur hatchling'),
(1, 44989, '7.1 content - Falcosaur hatchling'),
(1, 44990, '7.1 content - Falcosaur hatchling'),
(1, 44991, '7.1 content - Falcosaur hatchling'),
(1, 44992, '7.1 content - Falcosaur hatchling'),
(1, 44993, '7.1 content - Falcosaur hatchling'),
(1, 44994, '7.1 content - Falcosaur hatchling'),
(1, 44995, '7.1 content - Falcosaur hatchling'),
(1, 44996, '7.1 content - Falcosaur hatchling'),
(1, 44997, '7.1 content - Falcosaur hatchling'),
(1, 44998, '7.1 content - Falcosaur hatchling'),
(1, 44999, '7.1 content - Falcosaur hatchling'),
(1, 45000, '7.1 content - Falcosaur hatchling'),
(1, 45001, '7.1 content - Falcosaur hatchling'),
(1, 45002, '7.1 content - Falcosaur hatchling'),
(1, 45003, '7.1 content - Falcosaur hatchling'),
(1, 45004, '7.1 content - Falcosaur hatchling'),
(1, 45005, '7.1 content - Falcosaur hatchling'),
(1, 45006, '7.1 content - Falcosaur hatchling'),
(1, 45007, '7.1 content - Falcosaur hatchling'),
(1, 45008, '7.1 content - Falcosaur hatchling'),
(1, 45009, '7.1 content - Falcosaur hatchling'),
(1, 45010, '7.1 content - Falcosaur hatchling'),
(1, 45011, '7.1 content - Falcosaur hatchling'),
(1, 45012, '7.1 content - Falcosaur hatchling'),
(1, 45013, '7.1 content - Falcosaur hatchling'),
(1, 45014, '7.1 content - Falcosaur hatchling'),
(1, 45015, '7.1 content - Falcosaur hatchling'),
(1, 45016, '7.1 content - Falcosaur hatchling'),
(1, 45017, '7.1 content - Falcosaur hatchling'),
(1, 45018, '7.1 content - Falcosaur hatchling'),
(1, 45019, '7.1 content - Falcosaur hatchling'),
(1, 45020, '7.1 content - Falcosaur hatchling');

-- Alcaz Island: the classic island, Doctor Weavil's revamp came with 7.1
UPDATE creature SET spawnMask = 1 WHERE guid IN (92980, 150485, 92985, 92968, 92969, 92970, 92971, 92972, 92973, 92975, 92976, 92979, 92981, 150483, 150484, 150486, 150487, 151268, 151443);
UPDATE creature SET spawnMask = 0 WHERE guid BETWEEN 5310000 AND 5310041;
UPDATE creature_template SET minlevel = 63, maxlevel = 63, lootid = 15552 WHERE entry = 15552;
UPDATE creature_template SET minlevel = 60, maxlevel = 60, lootid = 15553 WHERE entry = 15553;
UPDATE creature_template SET minlevel = 60, maxlevel = 61, lootid = 15591 WHERE entry = 15591;

-- Alcaz Island: the classic naga and drakes, and none of Doctor Weavil's 7.1 minions
UPDATE creature SET spawnMask = 1 WHERE guid IN (92939,92940,92941,92943,92944,92945,92946,92947,92948,92949,92950,92951,92952,92953,92954,92955,92956,92957,92958,92959,92960,92961,92962,92963,92964,92965,92966,92967,92974,92977,92978,92982,92983,92984,92986,92987,92988,92989,92990,92991,92992,92993,92994,92995,150216,150217,150221,150222,150223,150224,150225,150226,150227,150420,150421,150430,150431,150447,150448,150449,150450,150478,150479,150495,150496,150497,150498,150604,150605,150606,150609,151017,151120,151141,151174,151198,151214,151236,151289,151293,151303,151306,151418,151433,151458,151477,151494,151504,151588,151655,151798,151814,151830,151840,151847,151951,151979);
UPDATE creature SET spawnMask = 0 WHERE guid BETWEEN 5310042 AND 5310078;
