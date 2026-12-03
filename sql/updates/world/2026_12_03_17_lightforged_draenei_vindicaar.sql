-- Vindicaar: the Lightforged Draenei start, apart from the recruitment scenario
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=130993 AND `AIName`='';

-- 9891: Captain Fareeya, High Exarch Turalyon, T'paartos, the Lightsworn Recruits and the beacon of the recruitment
UPDATE `creature` SET `PhaseId`='9891' WHERE `guid` IN (14207582,14207577,14207568,14207576,14207583,14207585,14207595,14207599) AND `map`=1860;
-- 9914: Captain Fareeya who welcomes a new Lightforged Draenei
UPDATE `creature` SET `PhaseId`='9914' WHERE `guid`=14556704 AND `id`=130993;
-- 9915: the beacon to Stormwind, once For the Alliance is accepted
DELETE FROM `creature` WHERE `guid`=14556706;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`) VALUES
(14556706,130511,1860,9359,9359,1,1,'9915',458.957,1450.15,757.656,0.44104,7200);

DELETE FROM `phase_definitions` WHERE `zoneId`=9359 AND `entry` IN (4,5,6);
INSERT INTO `phase_definitions` (`zoneId`,`entry`,`phasemask`,`phaseId`,`PreloadMapID`,`VisibleMapID`,`UiWorldMapAreaID`,`flags`,`comment`) VALUES
(9359,4,0,'9891',0,0,0,16,'Recruitment of the Lightforged Draenei: its NPCs, not for a Lightforged Draenei'),
(9359,5,0,'9914',0,0,0,16,'Lightforged Draenei start: Captain Fareeya'),
(9359,6,0,'9915',0,0,0,16,'Lightforged Draenei start: beacon to Stormwind once For the Alliance is accepted');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=23 AND `SourceGroup`=9359 AND `SourceEntry` IN (4,5,6);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(23,9359,4,0,0,8,0,49266,0,0,1,0,'','Recruitment NPCs: The Forge of Aeons not rewarded'),
(23,9359,4,0,0,28,0,49266,0,0,1,0,'','Recruitment NPCs: The Forge of Aeons not complete'),
(23,9359,4,0,0,16,0,536870912,0,0,1,0,'','Recruitment NPCs: not a Lightforged Draenei'),
(23,9359,5,0,0,16,0,536870912,0,0,0,0,'','Start Fareeya: Lightforged Draenei'),
(23,9359,6,0,0,16,0,536870912,0,0,0,0,'','Start beacon: Lightforged Draenei'),
(23,9359,6,0,0,9,0,49772,0,0,0,0,'','Start beacon: For the Alliance taken'),
(23,9359,6,0,1,16,0,536870912,0,0,0,0,'','Start beacon: Lightforged Draenei'),
(23,9359,6,0,1,28,0,49772,0,0,0,0,'','Start beacon: For the Alliance complete');

DELETE FROM `creature` WHERE `guid`=14556707;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`unit_flags`) VALUES
(14556707,130511,1860,9359,9359,1,1,'9918',458.957,1450.15,757.656,0.44104,7200,33555200);

DELETE FROM `phase_definitions` WHERE `zoneId`=9359 AND `entry`=7;
INSERT INTO `phase_definitions` (`zoneId`,`entry`,`phasemask`,`phaseId`,`PreloadMapID`,`VisibleMapID`,`UiWorldMapAreaID`,`flags`,`comment`) VALUES
(9359,7,0,'9918',0,0,0,16,'Lightforged Draenei start: the beacon, not selectable until For the Alliance is accepted');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=23 AND `SourceGroup`=9359 AND `SourceEntry`=7;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(23,9359,7,0,0,16,0,536870912,0,0,0,0,'','Inert beacon: Lightforged Draenei'),
(23,9359,7,0,0,9,0,49772,0,0,1,0,'','Inert beacon: For the Alliance not taken'),
(23,9359,7,0,0,28,0,49772,0,0,1,0,'','Inert beacon: For the Alliance not complete');
