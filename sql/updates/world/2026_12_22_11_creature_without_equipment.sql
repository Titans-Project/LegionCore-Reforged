-- Demons, undead beasts, crystals... given an equipment that does not exist: they carry none. The humanoids still lack their weapons.
UPDATE `creature` c JOIN `creature_template_wdb` w ON w.`Entry` = c.`id` LEFT JOIN `creature_equip_template` e ON e.`CreatureID` = c.`id` AND e.`ID` = c.`equipment_id`
SET c.`equipment_id` = 0 WHERE c.`equipment_id` > 0 AND e.`CreatureID` IS NULL AND w.`Type` <> 7;
