-- Gossip options that carried both an NPC action and a submenu: each keeps the one it is meant for
DELETE FROM `gossip_menu_option_locale` WHERE `MenuID` = 1294 AND `OptionID` = 2;
DELETE FROM `gossip_menu_option` WHERE `MenuID` = 1294 AND `OptionID` = 2;
UPDATE `gossip_menu_option` SET `ActionMenuID` = 0 WHERE `MenuID` = 12040 AND `OptionID` = 0;
UPDATE `gossip_menu_option` SET `OptionNpc` = 0 WHERE `MenuID` = 12186 AND `OptionID` BETWEEN 11 AND 19;
UPDATE `gossip_menu_option` SET `OptionText` = 'Tell me about Alchemy.' WHERE `MenuID` = 12186 AND `OptionID` = 11;
UPDATE `gossip_menu_option` SET `OptionText` = 'Tell me about Blacksmithing.' WHERE `MenuID` = 12186 AND `OptionID` = 12;
UPDATE `gossip_menu_option` SET `OptionText` = 'Tell me about Enchanting.' WHERE `MenuID` = 12186 AND `OptionID` = 13;
UPDATE `gossip_menu_option` SET `OptionText` = 'Tell me about Engineering.' WHERE `MenuID` = 12186 AND `OptionID` = 14;
UPDATE `gossip_menu_option` SET `OptionText` = 'Tell me about Inscription.' WHERE `MenuID` = 12186 AND `OptionID` = 15;
UPDATE `gossip_menu_option` SET `OptionText` = 'Tell me about Jewelcrafting.' WHERE `MenuID` = 12186 AND `OptionID` = 16;
UPDATE `gossip_menu_option` SET `OptionText` = 'Tell me about Leatherworking.' WHERE `MenuID` = 12186 AND `OptionID` = 17;
UPDATE `gossip_menu_option` SET `OptionText` = 'Tell me about Tailoring.' WHERE `MenuID` = 12186 AND `OptionID` = 18;
UPDATE `gossip_menu_option` SET `OptionText` = 'Tell me about gathering professions.' WHERE `MenuID` = 12186 AND `OptionID` = 19;
