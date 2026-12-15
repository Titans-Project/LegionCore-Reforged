-- Artifact research catch-up: Knowledge is Power follows Hitting the Books and is done once, Furthering Knowledge follows it, instead of both offered together
UPDATE `quest_template_addon` SET `SpecialFlags` = `SpecialFlags` & ~0x1 WHERE `ID` IN (46108, 46129, 46130, 46131, 46132, 46133, 46140, 46141, 46142, 46143, 46144, 46147);

UPDATE `quest_template_addon` SET `PrevQuestID` = 43877 WHERE `ID` = 46108;
UPDATE `quest_template_addon` SET `PrevQuestID` = 43885 WHERE `ID` = 46129;
UPDATE `quest_template_addon` SET `PrevQuestID` = 43880 WHERE `ID` = 46130;
UPDATE `quest_template_addon` SET `PrevQuestID` = 43887 WHERE `ID` = 46131;
UPDATE `quest_template_addon` SET `PrevQuestID` = 43883 WHERE `ID` = 46132;
UPDATE `quest_template_addon` SET `PrevQuestID` = 43878 WHERE `ID` = 46133;
UPDATE `quest_template_addon` SET `PrevQuestID` = 43884 WHERE `ID` = 46140;
UPDATE `quest_template_addon` SET `PrevQuestID` = 43879 WHERE `ID` = 46141;
UPDATE `quest_template_addon` SET `PrevQuestID` = 43749 WHERE `ID` = 46143;
UPDATE `quest_template_addon` SET `PrevQuestID` = 43881 WHERE `ID` = 46144;

UPDATE `quest_template_addon` SET `PrevQuestID` = 46108 WHERE `ID` = 46125;
UPDATE `quest_template_addon` SET `PrevQuestID` = 46129 WHERE `ID` = 46148;
UPDATE `quest_template_addon` SET `PrevQuestID` = 46130 WHERE `ID` = 46149;
UPDATE `quest_template_addon` SET `PrevQuestID` = 46131 WHERE `ID` = 46150;
UPDATE `quest_template_addon` SET `PrevQuestID` = 46132 WHERE `ID` = 46151;
UPDATE `quest_template_addon` SET `PrevQuestID` = 46133 WHERE `ID` = 46152;
UPDATE `quest_template_addon` SET `PrevQuestID` = 46140 WHERE `ID` = 46153;
UPDATE `quest_template_addon` SET `PrevQuestID` = 46141 WHERE `ID` = 46154;
UPDATE `quest_template_addon` SET `PrevQuestID` = 46142 WHERE `ID` = 46155;
UPDATE `quest_template_addon` SET `PrevQuestID` = 46143 WHERE `ID` = 46156;
UPDATE `quest_template_addon` SET `PrevQuestID` = 46144 WHERE `ID` = 46157;
UPDATE `quest_template_addon` SET `PrevQuestID` = 46147 WHERE `ID` = 46158;
