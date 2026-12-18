-- Frozen Orb: the orb stops at the first wall or ledge in its way
DELETE FROM `areatrigger_scripts` WHERE `entry` = 12740;
INSERT INTO `areatrigger_scripts` (`entry`, `ScriptName`) VALUES (12740, 'at_mage_frozen_orb');
