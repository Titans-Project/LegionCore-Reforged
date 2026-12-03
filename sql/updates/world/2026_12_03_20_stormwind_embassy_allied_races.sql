-- Stormwind embassy: the rift to Telogrus and the Vindicaar beacon stay once unlocked, wayfarers come and go through the rift
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=23 AND `SourceGroup`=1519 AND `SourceEntry`=300;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(23,1519,300,0,0,14,0,48962,0,0,1,0,'','Rift to Telogrus: Telogrus Rift taken, done or handed in'),
(23,1519,300,0,1,9,0,49928,0,0,0,0,'','Rift to Telogrus: Heritage of the Void taken'),
(23,1519,300,0,2,16,0,268435456,0,0,0,0,'','Rift to Telogrus: Void Elf');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=23 AND `SourceGroup`=1519 AND `SourceEntry`=103 AND `ElseGroup`=1;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(23,1519,103,0,1,16,0,536870912,0,0,0,0,'','Lightforged Beacon: Lightforged Draenei');

UPDATE `gameobject_template` SET `AIName`='', `ScriptName`='go_stormwind_rift_to_telogrus' WHERE `entry`=279608;

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=23 AND `SourceGroup`=1519 AND ((`SourceEntry`=103 AND `ElseGroup`=2) OR (`SourceEntry`=300 AND `ElseGroup`=3));
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(23,1519,103,0,2,17,0,12243,0,0,0,0,'','Lightforged Beacon: Allied Races: Lightforged Draenei'),
(23,1519,300,0,3,17,0,12242,0,0,0,0,'','Rift to Telogrus: Allied Races: Void Elf');
