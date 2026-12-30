-- Cloud Ring (toy): the flying companion goes through the ring
DELETE FROM `spell_script_names` WHERE `spell_id` = 129312;
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES (129312, 'spell_item_cloud_ring');
UPDATE `creature_template` SET `ScriptName` = 'npc_cloud_ring_toy' WHERE `entry` = 65728;
