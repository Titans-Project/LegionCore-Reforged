-- Warlock demons summoned by Grimoire of Service use the standard summon AI; the spell itself makes them use their special ability
UPDATE `creature_template` SET `ScriptName` = '' WHERE `entry` IN (416, 417, 1860, 1863, 17252) AND `ScriptName` IN ('npc_grimoire_imp', 'npc_grimoire_felhunter', 'npc_grimoire_voidwalker', 'npc_grimoire_succubus', 'npc_fel_guard');
DELETE FROM `spell_script_names` WHERE `spell_id` IN (111859, 111895, 111896, 111897, 111898) AND `ScriptName` = 'spell_warl_grimoire_of_service';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(111859, 'spell_warl_grimoire_of_service'),
(111895, 'spell_warl_grimoire_of_service'),
(111896, 'spell_warl_grimoire_of_service'),
(111897, 'spell_warl_grimoire_of_service'),
(111898, 'spell_warl_grimoire_of_service');
