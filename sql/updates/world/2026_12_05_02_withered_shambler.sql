-- Withered Shambler: hostile and attackable, as on retail
UPDATE `creature_template` SET `unit_flags` = `unit_flags` & ~0x100 WHERE `entry` = 98555;
