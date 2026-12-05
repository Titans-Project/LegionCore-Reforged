-- Gilneas: the city and bridge lights of terrain 638 match their twins of map 654, as the client mixes both while terrain 638 is shown
DELETE FROM `light` WHERE `ID` IN (1896, 1944, 1945, 1957, 1958);
INSERT INTO `light` (`ID`, `GameCoordsX`, `GameCoordsY`, `GameCoordsZ`, `GameFalloffStart`, `GameFalloffEnd`, `ContinentID`, `LightParamsID1`, `LightParamsID2`, `LightParamsID3`, `LightParamsID4`, `LightParamsID5`, `LightParamsID6`, `LightParamsID7`, `LightParamsID8`, `VerifiedBuild`) VALUES
(1896, -1602.48828125, 1496.63671875, 10.67583560944, 231.1515045166, 266.73049926758, 638, 867, 845, 867, 845, 3, 0, 0, 0, 26972),
(1957, -1433.033203125, 1564.77734375, 20.50005531311, 72.04151153564, 96.29726409912, 638, 832, 845, 832, 845, 3, 0, 0, 0, 26972),
(1958, -1512.421875, 1653.384765625, 20.48554229736, 72.04151153564, 96.29726409912, 638, 832, 845, 832, 845, 3, 0, 0, 0, 26972);
DELETE FROM `hotfix_data` WHERE `Id` IN (9101500, 9101501, 9101506, 9101507, 9101508);
INSERT INTO `hotfix_data` (`Id`, `TableHash`, `RecordID`, `Timestamp`, `Deleted`) VALUES
(9101506, 1556783290, 1896, 0, 0),
(9101507, 1556783290, 1957, 0, 0),
(9101508, 1556783290, 1958, 0, 0);
