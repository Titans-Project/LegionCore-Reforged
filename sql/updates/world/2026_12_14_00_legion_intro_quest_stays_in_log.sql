-- Legion intro: The Legion Returns is no longer a hidden tracking quest, rewarded the moment it was accepted
UPDATE `quest_template` SET `Flags` = `Flags` & ~0x400 WHERE `ID` IN (40519, 43926);
