-- Allied races: the embassies of Stormwind and Orgrimmar

-- The council's conversation (Anduin Wrynn with Turalyon and Alleria, Sylvanas with the Horde's envoys) starts on
-- arriving at the embassy with The Call for Allies, as on the official servers (script player_allied_races_embassy):
-- no longer on handing the quest in, where it played a second time
DELETE FROM `smart_scripts` WHERE `entryorguid` = 126301 AND `source_type` = 0 AND `id` = 0 AND `event_type` = 20 AND `event_param1` = 49929;
DELETE FROM `smart_scripts` WHERE `entryorguid` = 126065 AND `source_type` = 0 AND `id` = 0 AND `event_type` = 20 AND `event_param1` = 49930;

-- The Call for Allies is offered in Dalaran and handed in at the embassy: not a hidden tracking quest, which the
-- server hands in on its own as soon as it is complete (a quest without objectives is complete when taken)
UPDATE `quest_template` SET `Flags` = `Flags` & ~0x400 WHERE `ID` IN (49929, 49930);

-- Prophet Velen sits at the council table
UPDATE `creature` SET `AiID` = 6467 WHERE `guid` = 14207405 AND `id` = 126323;

-- The choice of an ally, in French (the confirmation stays the client's own string)
DELETE FROM `playerchoice_locale` WHERE `ChoiceId` IN (308, 322) AND `locale` = 'frFR';
INSERT INTO `playerchoice_locale` (`ChoiceId`, `locale`, `Question`, `VerifiedBuild`) VALUES
(308, 'frFR', 'Quels alliés potentiels voulez-vous rallier à la Horde ?', 0),
(322, 'frFR', 'Quels alliés potentiels voulez-vous rallier à l’Alliance ?', 0);

DELETE FROM `playerchoice_response_locale` WHERE `ChoiceId` IN (308, 322) AND `locale` = 'frFR';
INSERT INTO `playerchoice_response_locale` (`ChoiceId`, `ResponseId`, `locale`, `Header`, `Answer`, `Description`, `Confirmation`, `VerifiedBuild`) VALUES
(308, 752, 'frFR', 'Taurens de Haut-Roc', 'Choisir', 'Les tribus de Haut-Roc se sont unies pour repousser la Légion ardente hors de leurs terres. Baine Sabot-de-Sang est convaincu que leur force et leur générosité serviront bien la Horde.', 'CONFIRM_ALLY_CHOICE', 0),
(308, 753, 'frFR', 'Sacrenuits', 'Choisir', 'Après des milliers d’années d’isolement, les sacrenuits de Suramar veulent retrouver leur place dans le monde. Dame Liadrin est convaincue que la Horde a tout à gagner d’une alliance avec ces elfes antiques.', 'CONFIRM_ALLY_CHOICE', 0),
(322, 783, 'frFR', 'Elfes du Vide', 'Choisir', 'Alleria Coursevent a appris l’existence d’un groupe d’elfes de sang exilés pour avoir étudié la magie du Vide. Elle pense que si vous retrouvez ces renégats, vous pourrez les rallier à l’Alliance.', 'CONFIRM_ALLY_CHOICE', 0),
(322, 784, 'frFR', 'Draeneïs sancteforge', 'Choisir', 'L’armée de la Lumière a joué un rôle décisif dans la défaite de la Légion ardente sur Argus. Le haut-exarque Turalyon est convaincu que les sancteforge défendront fièrement l’Alliance contre ses ennemis.', 'CONFIRM_ALLY_CHOICE', 0);
