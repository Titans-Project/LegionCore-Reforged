-- The druid and portal trainers teach nothing in Legion: leftovers of their spell lists, ignored by the server.
DELETE n FROM `npc_trainer` n JOIN `creature_template` t ON t.`entry` = n.`entry` JOIN `creature_template_wdb` w ON w.`Entry` = n.`entry`
WHERE (t.`npcflag` & 16) = 0 AND w.`Title` IN ('Druid Trainer', 'Portal Trainer');
