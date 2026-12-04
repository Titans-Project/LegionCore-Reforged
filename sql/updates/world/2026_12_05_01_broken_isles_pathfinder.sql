-- Pathfinder (Broken Isles Pathfinder, Part One): the ground mount bonus only counts on the Broken Isles
DELETE FROM `spell_script_names` WHERE `spell_id` = 228350;
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES (228350, 'spell_gen_broken_isles_pathfinder');
