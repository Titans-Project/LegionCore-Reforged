-- Gossip options without French: their text from the options' own French rows
DELETE FROM `broadcast_text_locale` WHERE `locale` = 'frFR' AND `ID` IN (2822, 10753, 26525, 27042, 27046, 27048, 27524, 38339, 47188, 72967, 104107, 104112, 106285);
INSERT INTO `broadcast_text_locale` (`ID`, `locale`, `Text_lang`, `Text1_lang`, `VerifiedBuild`) VALUES
(2822, 'frFR', 'Faire de cette auberge votre foyer.', 'Faire de cette auberge votre foyer.', 26972),
(10753, 'frFR', 'Où voulez-vous aller en vol ?', 'Où voulez-vous aller en vol ?', 26972),
(26525, 'frFR', 'Où est détenu le scribe principal Barriga ?', 'Où est détenu le scribe principal Barriga ?', 26972),
(27042, 'frFR', 'Je voudrais aller voir le seigneur Afrasastrasz au milieu du temple.', 'Je voudrais aller voir le seigneur Afrasastrasz au milieu du temple.', 26972),
(27046, 'frFR', 'Pouvez-vous me ramener au niveau du sol, seigneur Afrasastrasz ?', 'Pouvez-vous me ramener au niveau du sol, seigneur Afrasastrasz ?', 26972),
(27048, 'frFR', 'Pouvez-vous me prêter un drake pour m''emmener voir le seigneur Afrasastrasz au milieu du temple ?', 'Pouvez-vous me prêter un drake pour m''emmener voir le seigneur Afrasastrasz au milieu du temple ?', 26972),
(27524, 'frFR', 'Oui, mon prince. Nous sommes prêts.', 'Oui, mon prince. Nous sommes prêts.', 26972),
(38339, 'frFR', 'Où pourrait-on trouver des demoiselles ?', 'Où pourrait-on trouver des demoiselles ?', 26972),
(47188, 'frFR', 'Montez, ma belle.', 'Montez, ma belle.', 26972),
(72967, 'frFR', 'Transmogrification et chambre forte du Vide', 'Transmogrification et chambre forte du Vide', 26972),
(104107, 'frFR', 'Tout est arrivé soudainement. Où sommes-nous ? Que se passe-t-il ?', 'Tout est arrivé soudainement. Où sommes-nous ? Que se passe-t-il ?', 26972),
(104112, 'frFR', 'Vous avez parlé de ce que $gil a fait:elle a fait; avec une sorte de lame magique. Pouvez-vous m''en dire plus ?', 'Vous avez parlé de ce que $gil a fait:elle a fait; avec une sorte de lame magique. Pouvez-vous m''en dire plus ?', 26972),
(106285, 'frFR', 'Je veux aller aux salles des Valeureux (donjon).', 'Je veux aller aux salles des Valeureux (donjon).', 26972);
