-- Gilneas: the class spell quests were removed in patch 7.0.3, each class introduction leads straight to its Safety in Numbers
DELETE FROM `disables` WHERE `sourceType` = 1 AND `entry` IN (14266, 14272, 14274, 14276, 14281, 14283);
INSERT INTO `disables` (`sourceType`, `entry`, `flags`, `params_0`, `params_1`, `comment`) VALUES
(1, 14266, 0, '', '', 'Quest removed in patch 7.0.3: Charge - Worgen'),
(1, 14272, 0, '', '', 'Quest removed in patch 7.0.3: Eviscerate - Worgen'),
(1, 14274, 0, '', '', 'Quest removed in patch 7.0.3: Corruption - Worgen'),
(1, 14276, 0, '', '', 'Quest removed in patch 7.0.3: Steady Shot - Worgen'),
(1, 14281, 0, '', '', 'Quest removed in patch 7.0.3: Frost Nova - Worgen'),
(1, 14283, 0, '', '', 'Quest removed in patch 7.0.3: Moonfire - Worgen');
UPDATE `quest_template_addon` SET `NextQuestID` = 0 WHERE `ID` IN (14266, 14272, 14274, 14276, 14279, 14281, 14283);
UPDATE `quest_template_addon` SET `PrevQuestID` = 14265 WHERE `ID` = 14286;
UPDATE `quest_template_addon` SET `PrevQuestID` = 14269 WHERE `ID` = 14285;
UPDATE `quest_template_addon` SET `PrevQuestID` = 14273 WHERE `ID` = 14287;
UPDATE `quest_template_addon` SET `PrevQuestID` = 14275 WHERE `ID` = 14290;
UPDATE `quest_template_addon` SET `PrevQuestID` = 14277 WHERE `ID` = 14288;
UPDATE `quest_template_addon` SET `PrevQuestID` = 14278 WHERE `ID` = 14289;
UPDATE `quest_template_addon` SET `PrevQuestID` = 14280 WHERE `ID` = 14291;
