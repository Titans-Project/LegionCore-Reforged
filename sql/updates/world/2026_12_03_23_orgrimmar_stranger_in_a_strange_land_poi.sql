-- Stranger in a Strange Land (Nightborne, Highmountain Tauren): the way and the turn-in point to the Warchief's Command Board, not to the embassy
UPDATE `quest_poi_points` SET `X`=1601, `Y`=-4372 WHERE `QuestID`=50303 AND `Idx1`=0 AND `Idx2`=0;
UPDATE `quest_poi_points` SET `X`=1600, `Y`=-4372 WHERE `QuestID` IN (50303,50319) AND `Idx1`=2 AND `Idx2`=0;
