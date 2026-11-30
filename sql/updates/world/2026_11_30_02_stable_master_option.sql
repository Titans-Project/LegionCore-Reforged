-- Stable masters: the hunters' stable option was missing from twelve menus (76 stable masters, most of the cities)
DELETE FROM `gossip_menu_option` WHERE `OptionNpc`=12 AND (`MenuID`,`OptionID`) IN ((7889,0),(8805,0),(9212,1),(9499,0),(9572,0),(9576,1),(9821,0),(9864,0),(12106,0),(14991,3),(21580,0),(100550,2));
INSERT INTO `gossip_menu_option` (`MenuID`,`OptionID`,`OptionNpc`,`OptionText`,`OptionBroadcastTextID`,`ActionMenuID`,`ActionPoiID`,`BoxCoded`,`BoxMoney`,`BoxText`,`BoxBroadcastTextID`,`VerifiedBuild`) VALUES
(7889,0,12,'I''d like to stable my pet here.',30181,0,0,0,0,'',0,26972),
(8805,0,12,'I''d like to stable my pet here.',30181,0,0,0,0,'',0,26972),
(9212,1,12,'I''d like to stable my pet here.',30181,0,0,0,0,'',0,26972),
(9499,0,12,'I''d like to stable my pet here.',30181,0,0,0,0,'',0,26972),
(9572,0,12,'I''d like to stable my pet here.',30181,0,0,0,0,'',0,26972),
(9576,1,12,'I''d like to stable my pet here.',30181,0,0,0,0,'',0,26972),
(9821,0,12,'I''d like to stable my pet here.',30181,0,0,0,0,'',0,26972),
(9864,0,12,'I''d like to stable my pet here.',30181,0,0,0,0,'',0,26972),
(12106,0,12,'I''d like to stable my pet here.',30181,0,0,0,0,'',0,26972),
(14991,3,12,'I''d like to stable my pet here.',30181,0,0,0,0,'',0,26972),
(21580,0,12,'I''d like to stable my pet here.',30181,0,0,0,0,'',0,26972),
(100550,2,12,'I''d like to stable my pet here.',30181,0,0,0,0,'',0,26972);
DELETE FROM `gossip_menu_option_locale` WHERE `Locale`='frFR' AND (`MenuID`,`OptionID`) IN ((7889,0),(8805,0),(9212,1),(9499,0),(9572,0),(9576,1),(9821,0),(9864,0),(12106,0),(14991,3),(21580,0),(100550,2));
INSERT INTO `gossip_menu_option_locale` (`MenuID`,`OptionID`,`Locale`,`OptionText`,`BoxText`) VALUES
(7889,0,'frFR','J’aimerais mettre mon familier à l’écurie.',''),
(8805,0,'frFR','J’aimerais mettre mon familier à l’écurie.',''),
(9212,1,'frFR','J’aimerais mettre mon familier à l’écurie.',''),
(9499,0,'frFR','J’aimerais mettre mon familier à l’écurie.',''),
(9572,0,'frFR','J’aimerais mettre mon familier à l’écurie.',''),
(9576,1,'frFR','J’aimerais mettre mon familier à l’écurie.',''),
(9821,0,'frFR','J’aimerais mettre mon familier à l’écurie.',''),
(9864,0,'frFR','J’aimerais mettre mon familier à l’écurie.',''),
(12106,0,'frFR','J’aimerais mettre mon familier à l’écurie.',''),
(14991,3,'frFR','J’aimerais mettre mon familier à l’écurie.',''),
(21580,0,'frFR','J’aimerais mettre mon familier à l’écurie.',''),
(100550,2,'frFR','J’aimerais mettre mon familier à l’écurie.','');
