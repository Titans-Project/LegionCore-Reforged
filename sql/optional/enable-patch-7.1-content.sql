-- enable map 1651 Return to Karazhan
DELETE FROM disables WHERE sourceType = 2 AND entry IN (1651);

-- enable quest 45271/45260 Insurrection / One Day at a Time (starting quests of the Suramar Insurrection chapter)
-- enable quest 45422 Edict of the God-King (starting quest of the Karazhan attunement)
-- enable quest 44720 A Call to Action (starting quest of Helya's Conquest and the Trial of Valor quests)
DELETE FROM disables WHERE sourceType = 1 AND entry IN (45271, 45260, 45422, 44720);

-- enable the Helarjar landings and falcosaur swarm world quests, the falcosaur hatchling questlines and The Hunt for Illidan Stormrage
DELETE FROM disables WHERE sourceType = 1 AND entry IN (43721, 44737, 44746, 44923, 44892, 44893, 44894, 44895, 45174);
DELETE FROM disables WHERE sourceType = 1 AND entry IN (44057, 44058, 44948, 44949, 44950, 44953, 44954, 44956, 44959, 44960, 44961, 44962, 44967, 44968, 44969, 44971, 44973, 44974, 44975, 44976, 44977, 44978, 44979, 44980, 44981, 44982, 44983, 44984, 44985, 44986, 44987, 44988, 44989, 44990, 44991, 44992, 44993, 44994, 44995, 44996, 44997, 44998, 44999, 45000, 45001, 45002, 45003, 45004, 45005, 45006, 45007, 45008, 45009, 45010, 45011, 45012, 45013, 45014, 45015, 45016, 45017, 45018, 45019, 45020);
