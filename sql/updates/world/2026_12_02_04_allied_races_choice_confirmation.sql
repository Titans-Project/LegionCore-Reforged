-- The choice of an ally: no confirmation dialog. The 7.3.5 client has no CONFIRM_ALLY_CHOICE text: its dialog came up
-- empty and its OK sent nothing. Without a confirmation, the choice button sends the response itself
UPDATE `playerchoice_response` SET `Confirmation` = '' WHERE `ChoiceId` IN (308, 322) AND `ResponseId` IN (752, 753, 783, 784);
UPDATE `playerchoice_response_locale` SET `Confirmation` = '' WHERE `ChoiceId` IN (308, 322) AND `ResponseId` IN (752, 753, 783, 784);
