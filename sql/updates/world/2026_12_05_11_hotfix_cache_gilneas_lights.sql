-- Hotfix cache: the client fetches the Gilneas lights again
UPDATE `version` SET `hotfix_cache_id` = `hotfix_cache_id` + 1;
