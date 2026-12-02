-- Forge of Aeons and the Lightforged Beacon of the Vindicaar: T'paartos, the crystal and the beacon scripted in C++
UPDATE `creature` SET `position_z`=-9.9 WHERE `guid`=14207557 AND `id`=128036;
DELETE FROM `smart_scripts` WHERE `entryorguid` IN (127827,128036,130511) AND `source_type`=0;
DELETE FROM `smart_scripts` WHERE `entryorguid`=127827 AND `source_type`=9;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_forge_of_aeons_tpaartos' WHERE `entry`=127827;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_forge_of_aeons_crystal' WHERE `entry`=128036;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_lightforged_beacon_vindicaar' WHERE `entry`=130511;
DELETE FROM `instance_template` WHERE `map`=1774;
INSERT INTO `instance_template` (`map`,`parent`,`script`,`allowMount`,`bonusChance`) VALUES
(1774,0,'instance_forge_of_aeons',1,0);
DELETE FROM `scenario_poi_points` WHERE `criteriaTreeId` IN (61234,61549,61551,61553,61562,61564,61803,61870,62013,62022,62046);
INSERT INTO `scenario_poi_points` (`criteriaTreeId`,`id`,`idx`,`x`,`y`) VALUES
(61234,0,0,3410,-770),
(61549,0,0,3463,-775),
(61551,0,0,3496,-777),
(61553,0,0,3479,-744),
(61562,0,0,3492,-596),
(61564,0,0,3467,-605),
(61870,0,0,3503,-437),
(61803,0,0,3455,-380),
(62022,0,0,3379,-124),
(62013,0,0,3293,-435),
(62046,0,0,3140,-655);
UPDATE `smart_scripts` SET `event_param1`=8000, `event_param2`=12000, `event_param3`=18000, `event_param4`=25000 WHERE `entryorguid`=128713 AND `source_type`=0 AND `id`=1 AND `action_param1`=259995;
DELETE FROM `smart_scripts` WHERE `entryorguid`=128133 AND `source_type`=0 AND `id`=3;
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`link`,`Difficulties`,`event_type`,`event_phase_mask`,`event_chance`,`event_flags`,`event_param1`,`event_param2`,`event_param3`,`event_param4`,`event_param5`,`action_type`,`action_param1`,`action_param2`,`action_param3`,`action_param4`,`action_param5`,`action_param6`,`target_type`,`target_param1`,`target_param2`,`target_param3`,`target_param4`,`target_x`,`target_y`,`target_z`,`target_o`,`comment`) VALUES
(128133,0,3,0,'',4,0,100,1,0,0,0,0,0,60,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,'Demented - On aggro - Stop flying');
