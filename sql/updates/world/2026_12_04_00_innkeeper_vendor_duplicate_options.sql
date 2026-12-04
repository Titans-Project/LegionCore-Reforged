-- Innkeepers and vendors: duplicated inn and vendor options removed, Hallow's End conditions taken off the inn option
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 15 AND `SourceEntry` = 0 AND `SourceGroup` IN (342, 345, 349, 441, 1581);

DELETE FROM `gossip_menu_option` WHERE (`MenuID`, `OptionID`) IN
((345, 2), (345, 3), (347, 2), (349, 2), (349, 3), (441, 2), (441, 4), (698, 1), (1581, 2), (1581, 3), (1582, 2), (1582, 3),
 (3162, 1), (3185, 1), (4005, 1), (8903, 1), (10417, 1), (11919, 2), (11919, 3));
DELETE FROM `gossip_menu_option_locale` WHERE (`MenuID`, `OptionID`) IN
((345, 2), (345, 3), (347, 2), (349, 2), (349, 3), (441, 2), (441, 4), (698, 1), (1581, 2), (1581, 3), (1582, 2), (1582, 3),
 (3162, 1), (3185, 1), (4005, 1), (8903, 1), (10417, 1), (11919, 2), (11919, 3));
