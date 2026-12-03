-- Telogrus Rift, void elf hub: researchers, forge, warden, scholars, and the wayfarers of the rift to Stormwind
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry` IN (132385,132616,126773,132671,132705) AND `AIName`='';

-- the suppression beams meet the Sphere of the Abyss, above the bunny they are cast on
UPDATE `creature` SET `position_z`=57.58 WHERE `guid`=14556627;
DELETE FROM `creature_template_movement` WHERE `CreatureId`=132397;
INSERT INTO `creature_template_movement` (`CreatureId`,`Ground`,`Swim`,`Flight`,`Rooted`,`Random`,`InteractionPauseTimer`) VALUES (132397,0,0,1,1,0,NULL);

DELETE FROM `creature_equip_template` WHERE `CreatureID`=132705;
INSERT INTO `creature_equip_template` (`CreatureID`,`ID`,`ItemID1`,`ItemID2`,`ItemID3`,`ItemID4`,`ItemID5`,`ItemID6`) VALUES (132705,1,5956,0,0,0,0,0);

DELETE FROM `creature_addon` WHERE `guid` IN (14556619,14556617,14556622,14556626,14556634,14556638,14556639);
INSERT INTO `creature_addon` (`guid`,`path_id`,`mount`,`bytes1`,`bytes2`,`emote`,`auras`) VALUES
(14556619,0,0,0,1,173,''),
(14556617,0,0,0,1,415,''),
(14556622,0,0,1,1,0,''),
(14556626,145566260,0,0,1,0,''),
(14556634,0,0,0,1,0,''),
(14556638,0,0,0,1,0,''),
(14556639,0,0,0,1,0,'');

UPDATE `creature` SET `MovementType`=2, `spawndist`=0 WHERE `guid`=14556626;
DELETE FROM `waypoint_data` WHERE `id`=145566260;
INSERT INTO `waypoint_data` (`id`,`point`,`position_x`,`position_y`,`position_z`,`orientation`,`delay`,`delay_chance`,`move_type`,`speed`,`action`,`action_chance`,`entry`,`wpguid`) VALUES
(145566260,1,2082.05,3314.14,56.03,0,0,0,0,0,0,100,0,0),
(145566260,2,2086.39,3308.65,55.53,0,0,0,0,0,0,100,0,0),
(145566260,3,2089.58,3304.28,55.61,0,14012,0,0,0,0,100,0,0),
(145566260,4,2086.47,3308.54,55.43,0,0,0,0,0,0,100,0,0),
(145566260,5,2082.05,3314.14,56.03,0,0,0,0,0,0,100,0,0),
(145566260,6,2072.94,3324.88,56.89,0,0,0,0,0,0,100,0,0),
(145566260,7,2067.14,3332.45,57.99,0,0,0,0,0,0,100,0,0),
(145566260,8,2059.92,3344.84,57.21,0,0,0,0,0,0,100,0,0),
(145566260,9,2055.95,3353.85,57.56,0,0,0,0,0,0,100,0,0),
(145566260,10,2054.88,3362.98,57.32,0,0,0,0,0,0,100,0,0),
(145566260,11,2054.96,3372.37,56.10,0,0,0,0,0,0,100,0,0),
(145566260,12,2054.85,3379.70,55.63,0,0,0,0,0,0,100,0,0),
(145566260,13,2055.53,3388.04,55.63,0,0,0,0,0,0,100,0,0),
(145566260,14,2058.24,3396.74,55.63,0,13252,0,0,0,0,100,0,0),
(145566260,15,2055.53,3388.04,55.63,0,0,0,0,0,0,100,0,0),
(145566260,16,2054.85,3379.70,55.63,0,0,0,0,0,0,100,0,0),
(145566260,17,2054.96,3372.37,56.10,0,0,0,0,0,0,100,0,0),
(145566260,18,2054.88,3362.98,57.32,0,0,0,0,0,0,100,0,0),
(145566260,19,2055.95,3353.85,57.56,0,0,0,0,0,0,100,0,0),
(145566260,20,2059.92,3344.84,57.21,0,0,0,0,0,0,100,0,0),
(145566260,21,2067.14,3332.45,57.99,0,0,0,0,0,0,100,0,0),
(145566260,22,2072.94,3324.88,56.89,0,0,0,0,0,0,100,0,0);

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (-14556634,-14556638,-14556639,-14556619,-14556615,-14556616,-14556628,-14556637,-14556613,-14556618,-14556620,-14556621);
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`link`,`event_type`,`event_phase_mask`,`event_chance`,`event_flags`,`event_param1`,`event_param2`,`event_param3`,`event_param4`,`action_type`,`action_param1`,`action_param2`,`action_param3`,`action_param4`,`action_param5`,`action_param6`,`target_type`,`target_param1`,`target_param2`,`target_param3`,`target_x`,`target_y`,`target_z`,`target_o`,`comment`) VALUES
(-14556634,0,0,0,1,0,100,1,1000,1000,0,0,11,260888,0,0,0,0,0,10,14556627,132397,0,0,0,0,0,'Locus Researcher - Out of combat - Cast Void Suppression on the bunny'),
(-14556638,0,0,0,1,0,100,1,1000,1000,0,0,11,260888,0,0,0,0,0,10,14556627,132397,0,0,0,0,0,'Locus Researcher - Out of combat - Cast Void Suppression on the bunny'),
(-14556639,0,0,0,1,0,100,1,1000,1000,0,0,11,260888,0,0,0,0,0,10,14556627,132397,0,0,0,0,0,'Locus Researcher - Out of combat - Cast Void Suppression on the bunny'),
(-14556619,0,0,0,1,0,100,0,2000,4000,2500,4500,4,4614,0,0,0,0,0,1,0,0,0,0,0,0,0,'Danessa - Out of combat - Hammer on the anvil'),
(-14556615,0,0,0,1,0,100,0,2000,5000,4000,8000,10,1,6,273,274,5,0,1,0,0,0,0,0,0,0,'Silvermoon Scholar - Out of combat - Talk'),
(-14556616,0,0,0,1,0,100,0,3000,6000,4000,8000,10,1,6,273,274,5,0,1,0,0,0,0,0,0,0,'Silvermoon Scholar - Out of combat - Talk'),
(-14556628,0,0,0,1,0,100,0,1000,4000,4000,8000,10,1,6,273,274,5,0,1,0,0,0,0,0,0,0,'Silvermoon Scholar - Out of combat - Talk'),
(-14556637,0,0,0,1,0,100,0,2000,4000,4000,7000,10,1,6,5,25,1,0,1,0,0,0,0,0,0,0,'Locus-Walker - Out of combat - Speak to the travellers'),
(-14556613,0,0,0,1,0,100,0,5000,9000,7000,12000,10,273,274,6,1,0,0,1,0,0,0,0,0,0,0,'High Elf Wayfarer - Out of combat - Answer the Locus-Walker'),
(-14556618,0,0,0,1,0,100,0,6000,10000,7000,12000,10,273,6,1,274,0,0,1,0,0,0,0,0,0,0,'High Elf Wayfarer - Out of combat - Answer the Locus-Walker'),
(-14556620,0,0,0,1,0,100,0,4000,8000,8000,13000,10,273,1,6,0,0,0,1,0,0,0,0,0,0,0,'Silvermoon Scholar - Out of combat - Answer the Locus-Walker'),
(-14556621,0,0,0,1,0,100,0,7000,11000,8000,13000,10,274,273,1,0,0,0,1,0,0,0,0,0,0,0,'Silvermoon Scholar - Out of combat - Answer the Locus-Walker');

UPDATE `gameobject_template` SET `AIName`='', `ScriptName`='go_telogrus_rift_to_stormwind' WHERE `entry`=279607;

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry`=260888;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(13,1,260888,0,0,31,0,3,132397,0,0,0,'','Void Suppression - Void Suppression Visual Bunny');

DELETE FROM `creature` WHERE `guid`=14556649;
