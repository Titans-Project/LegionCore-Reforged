-- The allied races' hidden unlock quests (Void Elf 48602, Lightforged Draenei 48603, Highmountain Tauren 47957,
-- Nightborne 47958) are server-side flags, handed in by the reward spell of the choice of an ally. Without the tracking
-- flag the spell only completed them, in the quest log, and A Choice of Allies waited forever for them to be handed in
UPDATE `quest_template` SET `Flags` = `Flags` | 0x400 WHERE `ID` IN (47957, 47958, 48602, 48603);
