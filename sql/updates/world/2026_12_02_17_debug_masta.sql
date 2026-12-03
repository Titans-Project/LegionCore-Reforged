-- Debug Masta (600022): a test vendor without spawn, left as ender of the Lightforged and Void Elf heritage quests
DELETE FROM `creature_questender` WHERE `id`=600022;
DELETE FROM `creature_queststarter` WHERE `id`=600022;
DELETE FROM `smart_scripts` WHERE `entryorguid`=600022 AND `source_type`=0;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` IN (15,25) AND `SourceGroup`=600022;
DELETE FROM `gossip_menu_option_locale` WHERE `MenuID`=600022;
DELETE FROM `gossip_menu_option` WHERE `MenuID`=600022;
DELETE FROM `gossip_menu` WHERE `MenuID`=600022;
DELETE FROM `npc_vendor` WHERE `entry`=600022;
DELETE FROM `creature_template_wdb_locale` WHERE `ID`=600022;
DELETE FROM `creature_template_wdb` WHERE `Entry`=600022;
DELETE FROM `creature_template` WHERE `entry`=600022;
