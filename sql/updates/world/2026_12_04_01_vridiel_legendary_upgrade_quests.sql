-- Arcanomancer Vridiel offers the legendary upgrade quests: Touch of a Titan (940) and Unsettled Power (970)
DELETE FROM `creature_queststarter` WHERE `id` = 106655 AND `quest` IN (45352, 45353, 47790, 47791);
INSERT INTO `creature_queststarter` (`id`, `quest`) VALUES
(106655, 45352),
(106655, 45353),
(106655, 47790),
(106655, 47791);
UPDATE `quest_template_addon` SET `PrevQuestID` = 45352, `SpecialFlags` = `SpecialFlags` | 1 WHERE `ID` = 45353;
