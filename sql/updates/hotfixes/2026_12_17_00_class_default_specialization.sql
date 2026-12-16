-- Death knight, mage and monk: the class default specialization is the recommended one the character starts in (Unholy, Frost, Windwalker)
DELETE FROM `chr_classes` WHERE `ID` IN (6, 8, 10);
INSERT INTO `chr_classes` (`PetNameToken`, `Name`, `NameFemale`, `NameMale`, `Filename`, `CreateScreenFileDataID`, `SelectScreenFileDataID`, `LowResScreenFileDataID`, `IconFileDataID`, `StartingLevel`, `Flags`, `CinematicSequenceID`, `DefaultSpec`, `DisplayPower`, `SpellClassSet`, `AttackPowerPerStrength`, `AttackPowerPerAgility`, `RangedAttackPowerPerAgility`, `PrimaryStatPriority`, `ID`, `VerifiedBuild`) VALUES
('PET', 'Death Knight', '', 'Death Knight', 'DEATHKNIGHT', 236082, 236082, 1560617, 135771, 55, 1146, 165, 252, 6, 15, 1, 0, 0, 5, 6, 26972),
('PET', 'Mage', '', 'Mage', 'MAGE', 0, 0, 0, 626001, 1, 2, 0, 64, 0, 3, 0, 0, 0, 0, 8, 26972),
('PET', 'Monk', '', 'Monk', 'MONK', 0, 0, 0, 626002, 1, 1538, 0, 269, 3, 53, 0, 1, 0, 2, 10, 26972);
DELETE FROM `chr_classes_locale` WHERE `ID` IN (6, 8, 10) AND `locale` = 'frFR';
INSERT INTO `chr_classes_locale` (`ID`, `locale`, `PetNameToken_lang`, `Name_lang`, `NameFemale_lang`, `NameMale_lang`, `Filename_lang`, `VerifiedBuild`) VALUES
(6, 'frFR', 'PET', 'Chevalier de la mort', '', 'Chevalier de la mort', 'DEATHKNIGHT', 26972),
(8, 'frFR', 'PET', 'Mage', 'Mage', 'Mage', 'MAGE', 26972),
(10, 'frFR', 'PET', 'Moine', 'Moniale', 'Moine', 'MONK', 26972);
DELETE FROM `hotfix_data` WHERE `Id` IN (9101601, 9101602, 9101603);
INSERT INTO `hotfix_data` (`Id`, `TableHash`, `RecordID`, `Timestamp`, `Deleted`) VALUES
(9101601, 1870313703, 6, 0, 0),
(9101602, 1870313703, 8, 0, 0),
(9101603, 1870313703, 10, 0, 0);
