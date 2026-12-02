-- The embassies' councils (allied races): the two lines left in English. Their English was rewritten after Legion, so
-- the French taken from TDB 12.1 skipped them; our own translation
DELETE FROM `broadcast_text_locale` WHERE `ID` IN (135921, 136628) AND `locale` = 'frFR';
INSERT INTO `broadcast_text_locale` (`ID`, `locale`, `Text_lang`, `Text1_lang`, `VerifiedBuild`) VALUES
(135921, 'frFR', '', 'Chacune de ces options a ses avantages. Je crois que $n connaît ces deux peuples. Quel allié potentiel nous conseillez-vous d’approcher en premier ?', 26972),
(136628, 'frFR', 'Merci à vous deux pour vos conseils. J’aimerais connaître l’avis de notre champion : vers lesquels de ces alliés potentiels devrions-nous nous tourner en premier ?', '', 26972);
