-- Gossip menus: an option repeated with the same text, action and box, and without any condition, is shown once
DROP TEMPORARY TABLE IF EXISTS `tmp_gossip_option_dups`;
CREATE TEMPORARY TABLE `tmp_gossip_option_dups` AS
SELECT d.`MenuID`, d.`OptionID` FROM `gossip_menu_option` d
JOIN `gossip_menu_option` k ON k.`MenuID` = d.`MenuID` AND k.`OptionID` < d.`OptionID`
    AND k.`OptionNpc` = d.`OptionNpc` AND k.`OptionText` <=> d.`OptionText` AND k.`OptionBroadcastTextID` = d.`OptionBroadcastTextID`
    AND k.`ActionMenuID` = d.`ActionMenuID` AND k.`ActionPoiID` = d.`ActionPoiID` AND k.`BoxCoded` = d.`BoxCoded`
    AND k.`BoxMoney` = d.`BoxMoney` AND k.`BoxText` <=> d.`BoxText` AND k.`BoxBroadcastTextID` = d.`BoxBroadcastTextID`
WHERE NOT EXISTS (SELECT 1 FROM `conditions` c WHERE c.`SourceTypeOrReferenceId` = 15 AND c.`SourceGroup` = d.`MenuID` AND c.`SourceEntry` = d.`OptionID`)
  AND NOT EXISTS (SELECT 1 FROM `conditions` c WHERE c.`SourceTypeOrReferenceId` = 15 AND c.`SourceGroup` = k.`MenuID` AND c.`SourceEntry` = k.`OptionID`)
  AND NOT EXISTS (SELECT 1 FROM `smart_scripts` s WHERE s.`event_type` = 62 AND s.`event_param1` = d.`MenuID` AND s.`event_param2` = d.`OptionID`)
GROUP BY d.`MenuID`, d.`OptionID`;

DELETE l FROM `gossip_menu_option_locale` l JOIN `tmp_gossip_option_dups` x ON x.`MenuID` = l.`MenuID` AND x.`OptionID` = l.`OptionID`;
DELETE o FROM `gossip_menu_option` o JOIN `tmp_gossip_option_dups` x ON x.`MenuID` = o.`MenuID` AND x.`OptionID` = o.`OptionID`;
DROP TEMPORARY TABLE `tmp_gossip_option_dups`;
