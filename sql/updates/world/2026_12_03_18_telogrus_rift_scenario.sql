-- Telogrus Rift scenario: void pillars, Netherguard, graveyards, buried spawns and the scripts moved to C++
DELETE FROM `creature` WHERE `guid` IN (14207996,14207982,14207904,14207986,14207905,14207998,14207993,14208029,14208036);
DELETE FROM `creature_addon` WHERE `guid` IN (14207996,14207982,14207904,14207986,14207905,14207998,14207993,14208029,14208036);
UPDATE `creature_template` SET `unit_flags` = `unit_flags` | 33554432 WHERE `entry` = 126364;

UPDATE `smart_scripts` SET `target_type`=19, `target_param1`=126365, `target_param2`=40 WHERE `entryorguid`=126364 AND `source_type`=0 AND `id`=1;
UPDATE `creature` SET `MovementType`=1, `spawndist`=10 WHERE `map`=1622 AND `id`=126365;

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry`=251623 AND `ElseGroup`=1;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(13,1,251623,0,1,31,0,3,126364,0,0,0,'','Void Infusion - or a Void Pillar');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry` IN (250802,250803,250804);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(13,3,250804,0,0,31,0,3,126365,0,0,0,'','Void Surge - Lightning Pillar Target Bunny'),
(13,1,250802,0,0,32,0,16,0,0,0,0,'','Void Surge (slow) - players'),
(13,1,250803,0,0,32,0,16,0,0,0,0,'','Void Surge (damage) - players');

UPDATE `creature_template` SET `flags_extra` = `flags_extra` | 0x08000000 WHERE `entry` IN (126489,126491,126492,126493,126799);

DELETE FROM `game_graveyard_zone` WHERE `ghost_zone`=9188;
INSERT INTO `game_graveyard_zone` (`id`,`ghost_zone`,`faction`) VALUES
(6181,9188,0),
(6308,9188,0),
(6435,9188,0),
(6436,9188,0),
(6437,9188,0);

DELETE FROM `instance_template` WHERE `map`=1622;
INSERT INTO `instance_template` (`map`,`parent`,`script`,`allowMount`,`bonusChance`) VALUES (1622,0,'instance_telogrus_rift',1,0);

DELETE FROM `smart_scripts` WHERE `entryorguid` IN (126646,126602,126470) AND `source_type`=0;
DELETE FROM `smart_scripts` WHERE `entryorguid`=126646 AND `source_type`=9;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_telogrus_umbric' WHERE `entry`=126646;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_telogrus_alleria' WHERE `entry`=126602;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_telogrus_durzaan' WHERE `entry`=126470;

UPDATE `creature` SET `position_z`=33.52 WHERE `guid`=14207898;
UPDATE `creature` SET `position_z`=30.87 WHERE `guid`=14207902;
UPDATE `creature` SET `position_z`=61.21 WHERE `guid`=14208012;

UPDATE `creature_template` SET `dmg_multiplier`=0.5 WHERE `entry`=126559;

UPDATE `creature_template_movement` SET `Flight`=0 WHERE `CreatureId`=126470;
