-- Gilneas: terrain 638 is the default terrain of the whole map 654, not of Gilneas City alone
DELETE FROM `phase_definitions` WHERE `zoneId`=4714 AND `entry`=3;
INSERT INTO `phase_definitions` (`zoneId`,`entry`,`phasemask`,`phaseId`,`PreloadMapID`,`VisibleMapID`,`UiWorldMapAreaID`,`flags`,`comment`) VALUES
(4714,3,1,'',638,0,0,0,'Gilneas default terrain');
