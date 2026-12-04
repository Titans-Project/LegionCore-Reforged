-- Gilneas City bridge: the lights at both ends blend with the city light over a longer stretch (the change was nearly instant)
DELETE FROM `light` WHERE `ID` IN (1957, 1958);
INSERT INTO `light` (`ID`, `GameCoordsX`, `GameCoordsY`, `GameCoordsZ`, `GameFalloffStart`, `GameFalloffEnd`, `ContinentID`, `LightParamsID1`, `LightParamsID2`, `LightParamsID3`, `LightParamsID4`, `LightParamsID5`, `LightParamsID6`, `LightParamsID7`, `LightParamsID8`, `VerifiedBuild`) VALUES
(1957, -1451.923828125, 1561.13671875, 20.48554229736, 45, 115, 638, 868, 845, 868, 845, 3, 0, 0, 0, 26972),
(1958, -1532.71875, 1656.6767578125, 20.757188797, 45, 115, 638, 868, 845, 868, 845, 3, 0, 0, 0, 26972);
DELETE FROM `hotfix_data` WHERE `Id` IN (9101500, 9101501);
INSERT INTO `hotfix_data` (`Id`, `TableHash`, `RecordID`, `Timestamp`, `Deleted`) VALUES
(9101500, 1556783290, 1957, 0, 0),
(9101501, 1556783290, 1958, 0, 0);
