-- Gilneas: Prince Liam Greymane and the city guards no longer carry an invisibility aura, so new worgen can start the zone
UPDATE `creature_template_addon` SET `auras` = '' WHERE `entry` IN (34850, 34864) AND `auras` = '89319';
