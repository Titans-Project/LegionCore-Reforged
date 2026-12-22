-- Druid: Lunar and Solar Empowerment hold one charge; only Starsurge (Rank 2), learned at level 70, raises it to three.
UPDATE `spell_proc` SET `modcharges` = 1 WHERE `spellId` IN (164545, 164547);
