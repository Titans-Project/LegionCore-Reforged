-- Vengeful Retreat: it ends Glide, so the leap back is no longer lost in the glide
DELETE FROM `spell_script_names` WHERE `spell_id` = 198793;
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES (198793, 'spell_dh_vengeful_retreat');
