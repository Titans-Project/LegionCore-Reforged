-- Ring of Frost: the freeze (82691) is cast from the ring, and its 3.5-6.5 yard band is measured from the ring, not from the mage.
DELETE FROM `spell_script_names` WHERE `spell_id` = 136511;
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES (136511, 'spell_mage_ring_of_frost');
UPDATE `spell_target_filter` SET `option` = 19 WHERE `spellId` = 82691 AND `option` = 2;
UPDATE `spell_target_filter` SET `comments` = 'Ring of Frost' WHERE `spellId` = 82691;
