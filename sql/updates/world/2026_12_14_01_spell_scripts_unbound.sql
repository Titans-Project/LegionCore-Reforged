-- Spell scripts no longer needed: the 7.3.5 data or a core spell fix does their work, and Barim's own script copies his weapon
DELETE FROM `spell_script_names` WHERE (`spell_id` = 69893 AND `ScriptName` = 'spell_gen_clone_weapon_aura') OR (`spell_id` = 86492 AND `ScriptName` = 'spell_hurricane') OR (`spell_id` = 145573 AND `ScriptName` = 'spell_blind_hatred_periodic');
