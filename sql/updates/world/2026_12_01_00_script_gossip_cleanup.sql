-- Script gossip options: NPCs freed from obsolete or custom scripts
UPDATE `creature_template` SET `ScriptName`='' WHERE `entry` IN (5164,7866,7867,7868,7869,7870,7871,11145,11146,11176,11177,11178,11191,11192,11193,17909,19052,22208,22212,22213,22427);
DELETE FROM `gossip_menu_option` WHERE `MenuID`=597 AND `OptionID`=1;
UPDATE `creature_template` SET `ScriptName`='' WHERE `entry`=4488;
UPDATE `creature_template` SET `ScriptName`='' WHERE `entry`=70436;
UPDATE `gossip_menu_option` SET `OptionBroadcastTextID`=3370 WHERE `MenuID`=15605 AND `OptionID`=0;
