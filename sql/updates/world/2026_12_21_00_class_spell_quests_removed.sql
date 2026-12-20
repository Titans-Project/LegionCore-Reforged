-- Starting zones: the class spell quests removed in patch 7.0.3 (unavailable in the 7.3.5 data) are no longer offered.
DELETE FROM `disables` WHERE `sourceType` = 1 AND `entry` IN (3091, 3092, 3093, 3094, 3115, 14007, 14008, 14011, 14012, 14013, 24784, 26200, 26201, 26207, 26841, 26940, 26958, 26963, 26966, 27014, 27015, 27020, 27021, 27023, 27027, 27067, 31138, 31157, 31166, 31173);
INSERT INTO `disables` (`sourceType`, `entry`, `flags`, `params_0`, `params_1`, `comment`) VALUES
(1, 3091, 0, '', '', 'Quest removed in patch 7.0.3: Simple Note'),
(1, 3092, 0, '', '', 'Quest removed in patch 7.0.3: Etched Note'),
(1, 3093, 0, '', '', 'Quest removed in patch 7.0.3: Rune-Inscribed Note'),
(1, 3094, 0, '', '', 'Quest removed in patch 7.0.3: Verdant Note'),
(1, 3115, 0, '', '', 'Quest removed in patch 7.0.3: Tainted Rune'),
(1, 14007, 0, '', '', 'Quest removed in patch 7.0.3: Steady Shot'),
(1, 14008, 0, '', '', 'Quest removed in patch 7.0.3: Frost Nova'),
(1, 14011, 0, '', '', 'Quest removed in patch 7.0.3: Primal Strike'),
(1, 14012, 0, '', '', 'Quest removed in patch 7.0.3: Corruption'),
(1, 14013, 0, '', '', 'Quest removed in patch 7.0.3: Charge'),
(1, 24784, 0, '', '', 'Quest removed in patch 7.0.3: Learnin'' tha Word'),
(1, 26200, 0, '', '', 'Quest removed in patch 7.0.3: The Arts of a Priest'),
(1, 26201, 0, '', '', 'Quest removed in patch 7.0.3: The Power of a Warlock'),
(1, 26207, 0, '', '', 'Quest removed in patch 7.0.3: The Arts of a Rogue'),
(1, 26841, 0, '', '', 'Quest removed in patch 7.0.3: Forbidden Sigil'),
(1, 26940, 0, '', '', 'Quest removed in patch 7.0.3: Frost Nova'),
(1, 26958, 0, '', '', 'Quest removed in patch 7.0.3: Your First Lesson'),
(1, 26963, 0, '', '', 'Quest removed in patch 7.0.3: Steadying Your Shot'),
(1, 26966, 0, '', '', 'Quest removed in patch 7.0.3: The Light''s Power'),
(1, 27014, 0, '', '', 'Quest removed in patch 7.0.3: Hallowed Note'),
(1, 27015, 0, '', '', 'Quest removed in patch 7.0.3: Consecrated Note'),
(1, 27020, 0, '', '', 'Quest removed in patch 7.0.3: The First Lesson'),
(1, 27021, 0, '', '', 'Quest removed in patch 7.0.3: The Hunter''s Path'),
(1, 27023, 0, '', '', 'Quest removed in patch 7.0.3: The Way of the Sunwalkers'),
(1, 27027, 0, '', '', 'Quest removed in patch 7.0.3: Primal Strike'),
(1, 27067, 0, '', '', 'Quest removed in patch 7.0.3: Moonfire'),
(1, 31138, 0, '', '', 'Quest removed in patch 7.0.3: The Arts of a Monk'),
(1, 31157, 0, '', '', 'Quest removed in patch 7.0.3: Tiger Palm'),
(1, 31166, 0, '', '', 'Quest removed in patch 7.0.3: Tiger Palm'),
(1, 31173, 0, '', '', 'Quest removed in patch 7.0.3: The Tiger Palm');
-- the quests that offered them next offer nothing, the chains go on without them
UPDATE `quest_template` SET `RewardNextQuest` = 0 WHERE `ID` IN (9287, 9288, 9289, 31172) OR `RewardNextQuest` IN (3091, 3092, 3093, 3094, 3115, 14007, 14008, 14011, 14012, 14013, 24784, 26200, 26201, 26207, 26841, 26940, 26958, 26963, 26966, 27014, 27015, 27020, 27021, 27023, 27027, 27067, 31138, 31157, 31166, 31173);
UPDATE `quest_template_addon` SET `NextQuestID` = 0 WHERE `ID` IN (9287, 9288, 9289, 31172) OR `NextQuestID` IN (3091, 3092, 3093, 3094, 3115, 14007, 14008, 14011, 14012, 14013, 24784, 26200, 26201, 26207, 26841, 26940, 26958, 26963, 26966, 27014, 27015, 27020, 27021, 27023, 27027, 27067, 31138, 31157, 31166, 31173);
-- Echo Isles troll priest: More Than Expected follows Proving Pit
UPDATE `quest_template_addon` SET `PrevQuestID` = 24786 WHERE `ID` = 24787;
UPDATE `quest_template_addon` SET `NextQuestID` = 24787 WHERE `ID` = 24786;
UPDATE `quest_template` SET `RewardNextQuest` = 24787 WHERE `ID` = 24786;
