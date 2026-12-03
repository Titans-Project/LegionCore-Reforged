-- Void Elf recruitment: Alleria's and the ranger's conversations set on the longest voice, the High Elf Ranger moved to C++
UPDATE `conversation_data` SET `textId`=7140 WHERE `entry`=5862 AND `idx`=1;
UPDATE `conversation_data` SET `textId`=11550 WHERE `entry`=5862 AND `idx`=2;
UPDATE `conversation_data` SET `textId`=14930 WHERE `entry`=6468 AND `idx`=1;

DELETE FROM `smart_scripts` WHERE `entryorguid`=130919 AND `source_type`=0;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_ghostlands_high_elf_ranger', `speed_walk`=1, `speed_run`=1.14286 WHERE `entry`=130919;
