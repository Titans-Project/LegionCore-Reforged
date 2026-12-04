-- A Royal Audience, started by the Grand Marshal's / High Warlord's Medal of Valor (prestige), does not ask for the class hall campaign
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 19 AND `SourceEntry` IN (42978, 42985) AND `ConditionTypeOrReference` = 17 AND `ConditionValue1` = 10994;
