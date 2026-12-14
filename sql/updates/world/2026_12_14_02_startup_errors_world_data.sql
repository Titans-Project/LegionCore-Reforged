-- Startup errors: dead conditions and SmartAI rows the server skipped, Grimrail's Healing Rain bound, two traps shown, dungeon crates given a respawn time
DELETE FROM `conditions` WHERE `ConditionTypeOrReference` = 41 AND (
    (`SourceTypeOrReferenceId` = 15 AND `SourceGroup` = 19438 AND `ConditionValue1` = 41784 AND `ConditionValue2` = 104820) OR
    (`SourceTypeOrReferenceId` = 22 AND `SourceEntry` = 96255 AND `ConditionValue1` = 39595 AND `ConditionValue2` = 96255) OR
    (`SourceTypeOrReferenceId` = 23 AND `SourceGroup` = 6722 AND `SourceEntry` = 57 AND `ConditionValue1` = 35704 AND `ConditionValue2` = 77857) OR
    (`SourceTypeOrReferenceId` = 23 AND `SourceGroup` = 8180 AND `SourceEntry` = 3 AND `ConditionValue1` = 42053 AND `ConditionValue2` = 112549));

DELETE FROM `smart_scripts` WHERE (`entryorguid` = 80423 AND `source_type` = 0 AND `id` = 1) OR (`entryorguid` = 105264 AND `source_type` = 0 AND `id` IN (0, 2));

DELETE FROM `areatrigger_scripts` WHERE `entry` = 1697;
INSERT INTO `areatrigger_scripts` (`entry`, `ScriptName`) VALUES (1697, 'grimrail_depot_at_healing_rain');

UPDATE `gameobject_template` SET `displayId` = 27052 WHERE `entry` IN (243302, 244420) AND `displayId` = 0;

UPDATE `gameobject` SET `spawntimesecs` = 7200 WHERE `guid` IN (25810002, 25810003, 25810005, 25810082, 25810083, 25810084, 25810085, 25810086) AND `spawntimesecs` = 0;
