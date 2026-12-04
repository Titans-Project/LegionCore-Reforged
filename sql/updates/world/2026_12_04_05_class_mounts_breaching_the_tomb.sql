-- Class mounts: each class mount questline opens with Breaching the Tomb, the Legionfall campaign that ends with Champions of Legionfall
UPDATE `conditions` SET `ConditionValue1` = 11546 WHERE `SourceTypeOrReferenceId` = 19 AND `ConditionTypeOrReference` = 17 AND `ConditionValue1` = 11190
    AND `SourceEntry` IN (45788, 45844, 46069, 46103, 46208, 46237, 46317, 46333, 46336, 46353, 46719, 46791);
