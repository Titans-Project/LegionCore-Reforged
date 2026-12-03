-- Allied races: a second ally's first quest waits for A Second Ally For the Cause to be handed in
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=19 AND `SourceEntry` IN (48066,49698,49787,49973) AND `ConditionTypeOrReference` IN (9,28) AND `ConditionValue1` IN (50248,50254);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(19,0,49698,0,0,9,0,50248,0,0,1,0,'','The Lightforged: A Second Ally For the Cause not in progress'),
(19,0,49698,0,0,28,0,50248,0,0,1,0,'','The Lightforged: A Second Ally For the Cause not awaiting turn-in'),
(19,0,49787,0,0,9,0,50248,0,0,1,0,'','The Ghostlands: A Second Ally For the Cause not in progress'),
(19,0,49787,0,0,28,0,50248,0,0,1,0,'','The Ghostlands: A Second Ally For the Cause not awaiting turn-in'),
(19,0,48066,0,0,9,0,50254,0,0,1,0,'','A Feast for Our Kin: A Second Ally For the Cause not in progress'),
(19,0,48066,0,0,28,0,50254,0,0,1,0,'','A Feast for Our Kin: A Second Ally For the Cause not awaiting turn-in'),
(19,0,49973,0,0,9,0,50254,0,0,1,0,'','Thalyssra''s Estate: A Second Ally For the Cause not in progress'),
(19,0,49973,0,0,28,0,50254,0,0,1,0,'','Thalyssra''s Estate: A Second Ally For the Cause not awaiting turn-in');
