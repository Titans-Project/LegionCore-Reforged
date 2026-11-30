-- Class hall armor sets: drop the unpriced duplicates that skipped the unlock conditions, fill the missing conditions
DELETE v FROM `npc_vendor` v
JOIN `npc_vendor` p ON p.`entry`=v.`entry` AND p.`item`=v.`item` AND p.`ExtendedCost`=6125
WHERE v.`ExtendedCost`=0 AND v.`money`=0
AND v.`entry` IN (93550,100196,103693,105986,112318,112323,112338,112392,112401,112407,112434,112440);

UPDATE `npc_vendor` SET `PlayerConditionID`=43118 WHERE `entry`=112440 AND `item`=139751 AND `ExtendedCost`=6125;
UPDATE `npc_vendor` SET `PlayerConditionID`=43119 WHERE `entry`=112440 AND `item`=139749 AND `ExtendedCost`=6125;
UPDATE `npc_vendor` SET `PlayerConditionID`=43138 WHERE `entry`=112440 AND `item`=139753 AND `ExtendedCost`=6125;
UPDATE `npc_vendor` SET `PlayerConditionID`=43117 WHERE `entry`=112440 AND `item`=139754 AND `ExtendedCost`=6125;
UPDATE `npc_vendor` SET `PlayerConditionID`=43119 WHERE `entry`=112318 AND `item`=139701 AND `ExtendedCost`=6125;
UPDATE `npc_vendor` SET `PlayerConditionID`=43119 WHERE `entry`=112407 AND `item`=139718 AND `ExtendedCost`=6125;
