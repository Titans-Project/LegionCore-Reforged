-- Legion PvP seasons 1-7: arena season events 924-930 (seasons 19-25) and their calendar announcements, disabled until dated.
DELETE FROM `game_event_arena_seasons` WHERE `eventEntry` BETWEEN 924 AND 930;
DELETE FROM `game_event` WHERE `eventEntry` BETWEEN 924 AND 930;
INSERT INTO `game_event` (`eventEntry`, `start_time`, `end_time`, `occurence`, `length`, `holiday`, `description`, `world_event`) VALUES
(924, NULL, NULL, 5184000, 2592000, 0, 'Legion PvP Season 1', 0),
(925, NULL, NULL, 5184000, 2592000, 0, 'Legion PvP Season 2', 0),
(926, NULL, NULL, 5184000, 2592000, 0, 'Legion PvP Season 3', 0),
(927, NULL, NULL, 5184000, 2592000, 0, 'Legion PvP Season 4', 0),
(928, NULL, NULL, 5184000, 2592000, 0, 'Legion PvP Season 5', 0),
(929, NULL, NULL, 5184000, 2592000, 0, 'Legion PvP Season 6', 0),
(930, NULL, NULL, 5184000, 2592000, 0, 'Legion PvP Season 7', 0);
INSERT INTO `game_event_arena_seasons` (`eventEntry`, `season`) VALUES
(924, 19), (925, 20), (926, 21), (927, 22), (928, 23), (929, 24), (930, 25);
DELETE FROM `custom_calendar_event` WHERE `HolidayID` BETWEEN 223 AND 229;
INSERT INTO `custom_calendar_event` (`HolidayID`, `HolidayNameID`, `HolidayDescriptionID`, `Name`, `NameLocalized`, `Description`, `DescriptionLocalized`, `StartDate`, `EndDate`, `DurationDays`, `RepeatDays`, `Texture1`, `Texture2`, `Texture3`, `Enabled`, `GameEventID`, `Notes`) VALUES
(223, 188, 189, 'Legion PvP Season 1', 'Saison JcJ 1 de Legion', 'Legion PvP Season 1: new ratings and new rewards.', 'Saison JcJ 1 de Legion : nouveaux classements et nouvelles récompenses.', NULL, NULL, 0, 0, 1129680, 1129679, 1129678, 0, 0, 'Set StartDate and EndDate, then Enabled = 1'),
(224, 189, 190, 'Legion PvP Season 2', 'Saison JcJ 2 de Legion', 'Legion PvP Season 2: new ratings and new rewards.', 'Saison JcJ 2 de Legion : nouveaux classements et nouvelles récompenses.', NULL, NULL, 0, 0, 1129680, 1129679, 1129678, 0, 0, 'Set StartDate and EndDate, then Enabled = 1'),
(225, 190, 191, 'Legion PvP Season 3', 'Saison JcJ 3 de Legion', 'Legion PvP Season 3: new ratings and new rewards.', 'Saison JcJ 3 de Legion : nouveaux classements et nouvelles récompenses.', NULL, NULL, 0, 0, 1129680, 1129679, 1129678, 0, 0, 'Set StartDate and EndDate, then Enabled = 1'),
(226, 191, 192, 'Legion PvP Season 4', 'Saison JcJ 4 de Legion', 'Legion PvP Season 4: new ratings and new rewards.', 'Saison JcJ 4 de Legion : nouveaux classements et nouvelles récompenses.', NULL, NULL, 0, 0, 1129680, 1129679, 1129678, 0, 0, 'Set StartDate and EndDate, then Enabled = 1'),
(227, 192, 193, 'Legion PvP Season 5', 'Saison JcJ 5 de Legion', 'Legion PvP Season 5: new ratings and new rewards.', 'Saison JcJ 5 de Legion : nouveaux classements et nouvelles récompenses.', NULL, NULL, 0, 0, 1129680, 1129679, 1129678, 0, 0, 'Set StartDate and EndDate, then Enabled = 1'),
(228, 193, 194, 'Legion PvP Season 6', 'Saison JcJ 6 de Legion', 'Legion PvP Season 6: new ratings and new rewards.', 'Saison JcJ 6 de Legion : nouveaux classements et nouvelles récompenses.', NULL, NULL, 0, 0, 1129680, 1129679, 1129678, 0, 0, 'Set StartDate and EndDate, then Enabled = 1'),
(229, 194, 195, 'Legion PvP Season 7', 'Saison JcJ 7 de Legion', 'Legion PvP Season 7: new ratings and new rewards.', 'Saison JcJ 7 de Legion : nouveaux classements et nouvelles récompenses.', NULL, NULL, 0, 0, 1129680, 1129679, 1129678, 0, 0, 'Set StartDate and EndDate, then Enabled = 1');
