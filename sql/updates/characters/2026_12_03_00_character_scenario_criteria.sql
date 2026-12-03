-- Count of the objectives of the scenario step a character was in, so that a resumed scenario keeps it
CREATE TABLE IF NOT EXISTS `character_scenario_criteria` (
  `guid` BIGINT UNSIGNED NOT NULL,
  `scenario` INT UNSIGNED NOT NULL,
  `step` TINYINT UNSIGNED NOT NULL,
  `tree` INT UNSIGNED NOT NULL,
  `counter` BIGINT UNSIGNED NOT NULL DEFAULT 0,
  PRIMARY KEY (`guid`, `scenario`, `tree`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
