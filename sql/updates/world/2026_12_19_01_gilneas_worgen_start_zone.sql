-- Gilneas: the worgen start zone scripted from Gilneas City to Endgame on the gunship

-- Gilneas (zones 4714, 4755) quests checked against the Cataclysm 4.3.4 world DB (zone-quests-vs-ref.js).
-- Marcus (37803), giver and turn-in of Slaves to No One (24674), had no spawn: Cata spawn, in the phase of the
-- Battle for Gilneas camp around him (Lorna Crowley, Gilnean Militia: phaseMask 278528). GUIDs 15100000+.
DELETE FROM creature WHERE guid=15100000;
INSERT INTO creature (guid,id,map,zoneId,areaId,spawnMask,phaseMask,PhaseId,modelid,equipment_id,position_x,position_y,position_z,orientation,spawntimesecs,spawndist,MovementType) VALUES
(15100000,37803,654,4714,4842,1,278528,'',0,0,-1371.58,1207.51,35.6669,5.09315,300,0,0);

-- Invasion (14321): accepting it at the Slain Watchman (36205) summons the Forsaken Assassin ambush (68492 ->
-- 68491 summons 36207), as in the Cata SmartAI. The watchman had no script here.
UPDATE creature_template SET AIName='SmartAI' WHERE entry=36205 AND ScriptName='';
DELETE FROM smart_scripts WHERE entryorguid=36205 AND source_type=0;
INSERT INTO smart_scripts (entryorguid,source_type,id,link,event_type,event_phase_mask,event_chance,event_flags,event_param1,event_param2,event_param3,event_param4,action_type,action_param1,action_param2,action_param3,action_param4,action_param5,action_param6,target_type,target_param1,target_param2,target_param3,target_x,target_y,target_z,target_o,comment) VALUES
(36205,0,0,0,19,0,100,0,14321,0,0,0,11,68492,2,0,0,0,0,7,0,0,0,0,0,0,0,'Slain Watchman - On quest Invasion accepted - Cast Forcecast Summon Forsaken Assassin on invoker');

-- Gilneas: SmartAI and texts of the Cataclysm 4.3.4 world DB (TDB 434.22011) for NPCs that had no script here.
-- Quest dialogues (Gwen Armstead, Krennan Aranas, King Genn Greymane, Lord Godfrey, Melinda Hammond), the
-- earthquake after Leader of the Pack (14386, spell 69027), Liam's reaction (68558 -> 68559), Celestine's channel,
-- combat abilities of Forsaken Castaway, Vilebrood Skitterer, Forsaken Infantry, Lord Walden, Baron Ashbury,
-- Howling Banshee; Forsaken Invaders attack the nearby defenders.
-- Cata creature GUID targets mapped to our spawns: Gwen Armstead 255442 -> 149048, Melinda Hammond 255676 -> 388385.
-- Time to Regroup (14294): the Cata scene ran one action list on each speaker; Lord Darius Crowley (35552) has a
-- C++ AI here, so King Genn Greymane (35911) runs the whole scene (same timings) and makes Crowley (148861) and
-- Prince Liam (148800) speak with SIMPLE_TALK. Texts go through BroadcastTextID (localized by the client DB2).
UPDATE creature_template SET AIName='SmartAI' WHERE entry IN (34571,35112,36132,35115,36290,36140,35873,34511,36488,36813,37692,37733,37735,37757,35911) AND ScriptName='';
DELETE FROM smart_scripts WHERE source_type=0 AND entryorguid IN (34571,35112,36132,35115,36290,36140,35873,34511,36488,36813,37692,37733,37735,37757,35911);
DELETE FROM smart_scripts WHERE source_type=9 AND entryorguid=3591100;
INSERT INTO smart_scripts (entryorguid,source_type,id,link,Difficulties,event_type,event_phase_mask,event_chance,event_flags,event_param1,event_param2,event_param3,event_param4,event_param5,action_type,action_param1,action_param2,action_param3,action_param4,action_param5,action_param6,target_type,target_param1,target_param2,target_param3,target_param4,target_x,target_y,target_z,target_o,comment) VALUES
(34511,0,0,0,'',1,0,100,0,1000,1000,10000,10000,0,49,0,0,0,0,0,0,19,36211,10,0,0,0,0,0,0,'When out of combat and timer at the begining between 1000 and 1000 ms (and later repeats every 10000 and 10000 ms) - Self: Attack Closest alive creature Duskhaven Watchman (36211) in 10 yards //'),
(34571,0,0,0,'',38,0,100,0,0,0,0,0,0,1,0,0,0,0,0,0,12,0,0,0,0,0,0,0,0,'On data 0 set to 0 - storedTarget[0]: Talk 0 //'),
(35112,0,0,0,'',38,0,100,0,0,1,0,0,0,67,0,5000,5000,0,0,0,0,0,0,0,0,0,0,0,0,'On data 0 set to 1 - Trigger timed event #0 in 5000 - 5000 ms //'),
(35112,0,1,0,'',59,0,100,0,0,0,0,0,0,1,0,0,0,0,0,0,12,0,0,0,0,0,0,0,0,'On timed event 0 triggered - storedTarget[0]: Talk 0 //'),
(35115,0,0,1,'',19,0,100,0,24930,0,0,0,0,1,0,0,0,0,0,0,7,0,0,0,0,0,0,0,0,'When player accepts quest 24930 - Action invoker: Talk 0 //'),
(35115,0,1,2,'',61,0,100,0,0,0,0,0,0,64,0,0,0,0,0,0,7,0,0,0,0,0,0,0,0,'Linked - Self: Target_0 = Action invoker //'),
(35115,0,2,3,'',61,0,100,0,0,0,0,0,0,100,0,0,0,0,0,0,11,35112,10,0,0,0,0,0,0,'Linked - Self: Send stored target 0 to Creature King Genn Greymane (35112) in 10 yd //'),
(35115,0,3,0,'',61,0,100,0,0,0,0,0,0,45,0,1,0,0,0,0,11,35112,10,0,0,0,0,0,0,'Linked - Creature King Genn Greymane (35112) in 10 yd: Set creature data #0 to 1 //'),
(35873,0,0,0,'',25,0,100,0,0,0,0,0,0,11,13236,2,0,0,0,0,1,0,0,0,0,0,0,0,0,'On reset (e.g. after reaching home) - Self: Cast spell 13236 on Self //'),
(36132,0,0,1,'',20,0,100,0,14313,0,0,0,0,64,0,0,0,0,0,0,7,0,0,0,0,0,0,0,0,'When player rewards quest 14313 - Self: Target_0 = Action invoker //'),
(36132,0,1,2,'',61,0,100,0,0,0,0,0,0,100,0,0,0,0,0,0,10,149048,0,0,0,0,0,0,0,'Linked - Self: Send stored target 0 to Creature Gwen Armstead 34571 (255442) //'),
(36132,0,2,3,'',61,0,100,0,0,0,0,0,0,45,0,0,0,0,0,0,10,149048,0,0,0,0,0,0,0,'Linked - Creature Gwen Armstead 34571 (255442): Set creature data #0 to 0 //'),
(36132,0,3,0,'',61,0,100,0,0,0,0,0,0,67,0,6000,6000,0,0,0,0,0,0,0,0,0,0,0,0,'Linked - Trigger timed event #0 in 6000 - 6000 ms //'),
(36132,0,4,0,'',59,0,100,0,0,0,0,0,0,1,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,'On timed event 0 triggered - Self: Talk 0 //'),
(36140,0,0,0,'',8,0,100,0,68558,0,0,0,0,11,68559,0,0,0,0,0,7,0,0,0,0,0,0,0,0,'On spell 68558 hit  - Self: Cast spell 68559 on Action invoker //'),
(36290,0,0,1,'',20,0,100,0,14386,0,0,0,0,11,69027,2,0,0,0,0,7,0,0,0,0,0,0,0,0,'When player rewards quest Leader of the Pack (14386) - Self: Cast spell 69027 on Action invoker //'),
(36290,0,1,2,'',61,0,100,0,0,0,0,0,0,1,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,'Linked - Self: Talk 0 //'),
(36290,0,2,0,'',61,0,100,0,0,0,0,0,0,84,0,0,0,0,0,0,10,388385,0,0,0,0,0,0,0,'Linked - Creature Melinda Hammond 36291 (255676): Talk 0 //'),
(36488,0,0,0,'',0,0,100,0,6000,9000,18000,27000,0,11,75395,0,0,0,0,0,2,0,0,0,0,0,0,0,0,'Forsaken Castaway - In Combat - Cast ''Planked'''),
(36813,0,0,0,'',0,0,100,0,5000,6000,18500,21500,0,11,744,0,0,0,0,0,2,0,0,0,0,0,0,0,0,'Vilebrood Skitterer - In Combat - Cast ''Poison'''),
(37692,0,0,0,'',0,0,100,0,2500,4500,12000,13000,0,11,57846,0,0,0,0,0,2,0,0,0,0,0,0,0,0,'Forsaken Infantry - In Combat - Cast ''Heroic Strike'''),
(37733,0,0,0,'',0,0,100,0,4000,7000,15000,19000,0,11,75359,0,0,0,0,0,2,0,0,0,0,0,0,0,0,'Lord Walden - In Combat - Cast ''Seasoned Brandy'''),
(37735,0,0,1,'',2,0,100,1,0,30,0,0,0,11,8599,0,0,0,0,0,1,0,0,0,0,0,0,0,0,'Baron Ashbury - Between 0-30% Health - Cast ''Enrage'' (No Repeat)'),
(37735,0,1,0,'',61,0,100,1,0,30,0,0,0,1,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,'Baron Ashbury - Between 0-30% Health - Say Line 0 (No Repeat)'),
(37757,0,0,0,'',0,0,100,0,0,0,3400,4700,0,11,9613,64,0,0,0,0,2,0,0,0,0,0,0,0,0,'Howling Banshee - In Combat - Cast ''Shadow Bolt'''),
(37757,0,1,0,'',0,0,100,0,8000,12000,25000,27000,0,11,75438,0,0,0,0,0,1,0,0,0,0,0,0,0,0,'Howling Banshee - In Combat - Cast ''Banshee Screech'''),
(35911,0,0,1,'',20,0,100,0,14294,0,0,0,0,1,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,'King Genn Greymane - On quest Time to Regroup rewarded - Talk 0'),
(35911,0,1,0,'',61,0,100,0,0,0,0,0,0,80,3591100,0,0,0,0,0,1,0,0,0,0,0,0,0,0,'King Genn Greymane - Linked - Start the regroup scene'),
(3591100,9,0,0,'',0,0,100,0,8000,8000,0,0,0,84,0,0,0,0,0,0,10,148861,35552,0,0,0,0,0,0,'Regroup scene - Lord Darius Crowley says 0'),
(3591100,9,1,0,'',0,0,100,0,8000,8000,0,0,0,84,0,0,0,0,0,0,10,148800,35551,0,0,0,0,0,0,'Regroup scene - Prince Liam Greymane says 0'),
(3591100,9,2,0,'',0,0,100,0,6000,6000,0,0,0,84,1,0,0,0,0,0,10,148861,35552,0,0,0,0,0,0,'Regroup scene - Lord Darius Crowley says 1'),
(3591100,9,3,0,'',0,0,100,0,9000,9000,0,0,0,84,2,0,0,0,0,0,10,148861,35552,0,0,0,0,0,0,'Regroup scene - Lord Darius Crowley says 2'),
(3591100,9,4,0,'',0,0,100,0,8000,8000,0,0,0,1,1,0,0,0,0,0,1,0,0,0,0,0,0,0,0,'Regroup scene - King Genn Greymane says 1');

DELETE FROM creature_text WHERE (CreatureID,GroupID) IN ((34571,0),(35112,0),(35115,0),(35911,0),(35911,1),(36132,0),(36290,0),(36291,0),(37735,0),(35551,0));
INSERT INTO creature_text (CreatureID,GroupID,ID,Text,Type,Language,Probability,Emote,Duration,Sound,BroadcastTextID,comment) VALUES
(34571,0,0,'Welcome back, $n.  You were fortunate.  Krennan''s treatment doesn''t always work this well on people who''ve had the Curse as long as you.',12,0,100,1,0,0,36618,'Gwen Armstead to Player'),
(35112,0,0,'Enough!  I''ve made up my mind.  We need Crowley on our side.',12,0,100,0,0,0,38602,'King Genn Greymane to Player'),
(35115,0,0,'We ought to leave Crowley in prison with those beasts!',12,0,100,0,0,0,38601,'Lord Godfrey to Player'),
(35551,0,0,'I''ll stay behind with the Royal Guard, father.  It is my duty to Gilneas.',12,0,100,1,0,19696,36106,'Prince Liam Greymane to Player'),
(35911,0,0,'If we can make it past the gates into Duskhaven we''ll be safe.  The eastern mountains are virtually impassable.',12,0,100,1,0,19696,36107,'King Genn Greymane to Player'),
(35911,1,0,'We were fools to take up arms against each other, Darius.  The worgen would''ve never stood a chance.',12,0,100,1,0,19696,36108,'King Genn Greymane to Player'),
(36132,0,0,'Do exercise caution.  Don''t expect anyone to invite you to their homes just yet.  But at least they won''t shoot you outright.',12,0,100,1,0,0,36617,'Krennan Aranas to Player'),
(36290,0,0,'Hold your positions, men!',14,0,100,0,0,0,36632,'Lord Godfrey to Player'),
(36291,0,0,'What''s happening?!',12,0,100,430,0,0,36633,'Melinda Hammond to Player'),
(37735,0,0,'%s becomes enraged!',16,0,100,0,0,0,10677,'combat Enrage');

-- By the Skin of His Teeth (14154): the wounded Sean Dempsey (35081) lies on the prison roof while the player
-- holds the worgen back. He was a normal target, so the worgen attacked him and he stood up to fight.
-- Immune to players and creatures (256 | 512): nobody engages him, he keeps lying (creature_template_addon bytes1 7).
UPDATE creature_template SET unit_flags=unit_flags|768 WHERE entry=35081;

-- Gilneas City prison roof (By the Skin of His Teeth, 14154): Vincent Hersham kneeling over the wounded Sean Dempsey
-- and a Slain Guard on the roof had no spawn. Cata 4.3.4 spawns; phases of our roof spawns (Crowley 2, Slain Guard 7).
-- Kneel / feign death come from their creature_template_addon.
DELETE FROM creature WHERE guid IN (15100001,15100002);
INSERT INTO creature (guid,id,map,zoneId,areaId,spawnMask,phaseMask,PhaseId,modelid,equipment_id,position_x,position_y,position_z,orientation,spawntimesecs,spawndist,MovementType) VALUES
(15100001,35123,654,4755,4762,1,2,'',0,0,-1682.8,1441.26,52.37,5.48033,300,0,0), -- Vincent Hersham
(15100002,39095,654,4755,4762,1,7,'',0,0,-1669.83,1435.02,52.37,0.453786,300,0,0); -- Slain Guard
-- Vincent Hersham tends the wounded Dempsey during the event: immune to players and creatures (256 | 512), so the
-- event worgen do not pull him into the fight.
UPDATE creature_template SET unit_flags=unit_flags|768 WHERE entry=35123;

-- Gilneas storyline checked against the Wowhead chain (98 quests of 7.3.5) and the Cataclysm 4.3.4 world DB:
-- all quests present, givers and turn-ins spawned; five quests had no previous quest here and opened early
-- in a phase shared with the quest before them. PrevQuestID from the Cata DB.
INSERT INTO quest_template_addon (ID, PrevQuestID) VALUES
(14321,14320), -- Invasion after In Need of Ingredients
(14347,14336), -- Hold the Line after Kill or Be Killed
(14348,14336), -- You Can't Take 'Em Alone after Kill or Be Killed
(14368,14367), -- Save the Children! after The Allens' Storm Cellar
(14406,14399)  -- The Crowley Orchard after Grandma's Lost It Alright
ON DUPLICATE KEY UPDATE PrevQuestID=VALUES(PrevQuestID);

-- Gilneas City phases (zone 4755), as the Cataclysm 4.3.4 spell_area: phase 2 (59073) ends when The Rebel Lord's
-- Arsenal (14159) is rewarded; phase 4 (72870) from 14159 to Save Krennan Aranas (14293); phase 8 (72872) from 14293
-- to Never Surrender, Sometimes Retreat (14221); phase 1024 (76642) from 14221 to Last Stand (14222).
-- The C++ quest scripts switch these auras on the spot; without spell_area rows phase 2 came back on every area
-- change (phases 2 and 4 together) and phases 4/8 were lost on relog.
-- quest_end_status is the set of allowed statuses of the end quest: 11 = none | complete | incomplete (not rewarded).
UPDATE spell_area SET quest_end=14159, quest_end_status=11 WHERE spell=59073 AND area=4755 AND quest_start=14091;
DELETE FROM spell_area WHERE area=4755 AND spell IN (72870,72872,76642);
INSERT INTO spell_area (spell,area,quest_start,quest_end,aura_spell,racemask,classmask,active_event,gender,autocast,quest_start_status,quest_end_status) VALUES
(72870,4755,14159,14293,0,0,0,0,2,1,64,11),
(72872,4755,14293,14221,0,0,0,0,2,1,64,11),
(76642,4755,14221,14222,0,0,0,0,2,1,64,11);

-- Cathedral of Light's Dawn, Gilneas City (Never Surrender, Sometimes Retreat): 14 Northgate Rebels (36057) stand
-- guard in the Cata 4.3.4 DB, 5 here, none in the hall by Lord Darius Crowley. The Cata spawns farther than 9 yards
-- from ours (8), in our phase of the rebels (8), default equipment. GUIDs 15100003+.
DELETE FROM creature WHERE guid BETWEEN 15100003 AND 15100020;
INSERT INTO creature (guid,id,map,zoneId,areaId,spawnMask,phaseMask,PhaseId,modelid,equipment_id,position_x,position_y,position_z,orientation,spawntimesecs,spawndist,MovementType) VALUES
(15100003,36057,654,4755,4759,1,8,'',0,0,-1537.35,1610.78,20.5689,3.11985,300,0,0),
(15100004,36057,654,4755,4759,1,8,'',0,0,-1543.22,1593.94,26.6217,5.11352,300,0,0),
(15100005,36057,654,4755,4759,1,8,'',0,0,-1536.83,1591.83,26.6219,2.32564,300,0,0),
(15100006,36057,654,4755,4759,1,8,'',0,0,-1513.15,1597.8,20.5689,1.5708,300,0,0),
(15100007,36057,654,4755,4759,1,8,'',0,0,-1523.64,1567.74,26.6218,6.27488,300,0,0),
(15100008,36057,654,4755,4759,1,8,'',0,0,-1506.04,1563.99,20.5689,3.2827,300,0,0),
(15100009,36057,654,4755,4759,1,8,'',0,0,-1578.75,1528.74,29.3415,0.890118,300,0,0),
(15100010,36057,654,4755,4759,1,8,'',0,0,-1588.89,1539.08,29.3359,0.663225,300,0,0);

-- Last Stand (14222), Cathedral of Light's Dawn: the Northgate Rebels (41015) had no script and stood idle, so every
-- Frenzied Stalker (35627) around the cathedral door went for the player. Cata 4.3.4 SmartAI: out of combat, every
-- 2 seconds the rebel attacks the closest Frenzied Stalker (30 yards here, the Cata row had no range). The stalkers'
-- C++ AI (npc_rampaging_worgen) takes no damage from creatures and switches to the player only when hit by one.
UPDATE creature_template SET AIName='SmartAI' WHERE entry=41015 AND ScriptName='';
DELETE FROM smart_scripts WHERE entryorguid=41015 AND source_type=0;
INSERT INTO smart_scripts (entryorguid,source_type,id,link,Difficulties,event_type,event_phase_mask,event_chance,event_flags,event_param1,event_param2,event_param3,event_param4,event_param5,action_type,action_param1,action_param2,action_param3,action_param4,action_param5,action_param6,target_type,target_param1,target_param2,target_param3,target_param4,target_x,target_y,target_z,target_o,comment) VALUES
(41015,0,0,0,'',1,0,100,0,0,0,2000,2000,0,49,0,0,0,0,0,0,19,35627,30,0,0,0,0,0,0,'Northgate Rebel - OOC every 2 s - Attack the closest Frenzied Stalker');

-- Duskhaven: the Captive Worgen (36698) stood next to the stocks instead of being locked in them; the Cata 4.3.4
-- template addon carries the stocks aura 69196.
DELETE FROM creature_template_addon WHERE entry=36698;
INSERT INTO creature_template_addon (entry,path_id,mount,bytes1,bytes2,emote,auras) VALUES (36698,0,0,0,1,0,'69196');

-- Quest 14368 "Save the Children!" (Duskhaven, Gilneas).
-- Broken: Cynthia 36287, Ashley 36288 and James 36289 had SmartAI rows on the gossip event (64) but an empty
-- AIName, while the quest runs through spellclick 68596-68598 (DUMMY + SCRIPT_EFFECT), so clicking a child did
-- nothing and the quest could not be done.
-- Now: C++ npc_gilneas_children (ported from LoA-Pandaria-Playerbots): the spell hit gives the credit, the
-- player says the line, the child answers and runs to the Allens' basement, then despawns.
-- Revert: UPDATE creature_template SET ScriptName='' WHERE entry IN (36287,36288,36289);
DELETE FROM smart_scripts WHERE entryorguid IN (36287,36288,36289) AND source_type=0;
UPDATE creature_template SET AIName='', ScriptName='npc_gilneas_children' WHERE entry IN (36287,36288,36289);

-- Quest 14382 "Two By Sea" (Duskhaven, Gilneas): kill the Forsaken Machinist piloting a Forsaken Catapult, take
-- the catapult and launch yourself onto a ship to kill Captain Anson and Captain Morris.
-- Broken: catapult 36283 had the hostile faction 1735, so the client attacked it instead of using its spellclick;
-- the machinist sat in seat 2, and 6 more machinists stood beside the catapults as separate spawns; Launch 68659
-- had no script, so the ships could not be reached.
-- Now (after LoA-Pandaria-Playerbots 2026_10_04_30, MoP 5.4.8 data): faction 35, the machinist in seat 0
-- (killing him frees the driver seat), the standalone machinists removed, 68659 bound to spell_gen_launch
-- (same effects as 66218: DUMMY at DEST_TRAJ + FORCE_CAST on the passenger).
-- Revert:
--   UPDATE creature_template SET faction=1735 WHERE entry=36283;
--   UPDATE vehicle_template_accessory SET seat_id=2, offsetX=-1.58749, offsetY=-1.51857, offsetZ=2.1183, summontype=8, summontimer=0 WHERE EntryOrAura=36283 AND accessory_entry=36292;
--   DELETE FROM spell_script_names WHERE spell_id=68659;
--   and re-insert the creature rows listed at the end of this file.
UPDATE creature_template SET faction=35, unit_flags=16384 WHERE entry=36283;

DELETE FROM vehicle_template_accessory WHERE EntryOrAura=36283;
INSERT INTO vehicle_template_accessory (EntryOrAura,accessory_entry,seat_id,offsetX,offsetY,offsetZ,offsetO,minion,description,summontype,summontimer) VALUES
(36283,36292,0,0,0,0,0,1,'Forsaken Catapult - Forsaken Machinist',6,30000);

DELETE FROM spell_script_names WHERE spell_id=68659;
INSERT INTO spell_script_names (spell_id,ScriptName) VALUES (68659,'spell_gen_launch');

DELETE FROM creature_addon WHERE guid IN (149158,149175,149177,149180,149181,149200);
DELETE FROM creature WHERE id=36292 AND guid IN (149158,149175,149177,149180,149181,149200);

-- Removed spawns (for the revert):
-- INSERT INTO `creature` VALUES (149158,36292,654,4714,5720,1,8192,'',30054,0,-2046.56,2544.94,-1.92011,0.20944,60,0,0,6,0,0,0,0,0,0,0,0,0,0,0,0,0,0);
-- INSERT INTO `creature` VALUES (149175,36292,654,4714,5720,1,8192,'',30057,0,-2036.7,2592.44,2.96491,5.96903,60,0,0,6,0,0,0,0,0,0,0,0,0,0,0,0,0,0);
-- INSERT INTO `creature` VALUES (149177,36292,654,4714,5720,1,8192,'',30056,0,-1982.44,2661.19,0.62804,4.93928,60,0,0,6,0,0,0,0,0,0,0,0,0,0,0,0,0,0);
-- INSERT INTO `creature` VALUES (149180,36292,654,4714,5720,1,8192,'',30054,0,-2090.19,2507.16,1.69648,6.02139,60,0,0,6,0,0,0,0,0,0,0,0,0,0,0,0,0,0);
-- INSERT INTO `creature` VALUES (149181,36292,654,4714,5720,1,8192,'',30056,0,-2077.52,2597.63,7.49282,6.05629,60,0,0,6,0,0,0,0,0,0,0,0,0,0,0,0,0,0);
-- INSERT INTO `creature` VALUES (149200,36292,654,4714,5720,1,8192,'',30056,0,-2046.56,2544.94,0.195683,0.20944,60,0,0,6,0,0,0,0,0,0,0,0,0,0,0,0,0,0);

-- Quest 14395 "Gasping for Breath" (Duskhaven, Gilneas): carry Drowning Watchmen out of the flooded area.
-- Broken: Drowning Watchman 36440 had a SmartAI row on the gossip event (credit 36450) but an empty AIName, while
-- the quest runs through spellclick 68735 (vehicle kit 520 on the player), so nothing gave the credit.
-- Now: C++ npc_drowning_watchman (ported from LoA-Pandaria-Playerbots, SQL 2026_10_04_36): the watchman boards the
-- player; standing on dry land with him gives credit 36450 and one of his three thank-you lines.
-- The texts were only in group 3 here (with a German duplicate); groups 0-2 are added, group 3 is left alone.
-- Revert:
--   UPDATE creature_template SET ScriptName='' WHERE entry=36440;
--   DELETE FROM creature_text WHERE CreatureID=36440 AND GroupID IN (0,1,2);
--   INSERT INTO smart_scripts (entryorguid,source_type,id,link,event_type,event_chance,action_type,action_param1,target_type,comment)
--     VALUES (36440,0,0,0,64,100,33,36450,7,'Give me quest credit for Gasping for breath.');
DELETE FROM smart_scripts WHERE entryorguid=36440 AND source_type=0;
UPDATE creature_template SET AIName='', ScriptName='npc_drowning_watchman' WHERE entry=36440;

DELETE FROM creature_text WHERE CreatureID=36440 AND GroupID IN (0,1,2);
INSERT INTO creature_text (CreatureID,GroupID,ID,Text,Type,Language,Probability,Emote,Duration,Sound,BroadcastTextID,comment) VALUES
(36440,0,0,'I ... I thought I was ending. Thanks.',12,0,100,0,0,0,36418,'Drowning Watchman - saved'),
(36440,1,0,'Thank you... *gasp*   I owe you my life.',12,0,100,0,0,0,36417,'Drowning Watchman - saved'),
(36440,2,0,'The land gave way from under our feet...  I thought I was dead.  I owe you one.',12,0,100,0,0,0,36419,'Drowning Watchman - saved');

-- Quest 24438 "Exodus" (Greymane Manor -> Stormglen Village, Gilneas): ride the stagecoach to Prince Liam.
-- Broken: the static Stagecoach Harness 38755 and Carriage 44928 at the manor stood in phase 8374 (Duskhaven
-- before the earthquake), so they were invisible during the quest (phase 16384); the carriage only teleported the
-- player (SmartAI on spellclick); harness 43336 and carriage 44928 had VehicleId 0 and 43336 had no waypoints.
-- Now (after LoA-Pandaria-Playerbots: C++ npc_stagecoach_harness / npc_stagecoach_carriage_exodus, data from the
-- Pandaria 5.4.8 world DB and world.gilneas.sql): talking to the carriage with the quest complete summons a harness
-- that carries a carriage with the player in seat 1 along 33 waypoints; the player is set down by Liam at point 30.
-- Revert:
--   UPDATE creature SET phaseMask=8374 WHERE guid IN (148584,148523);
--   UPDATE creature_template SET VehicleId=0, ScriptName='' WHERE entry=43336;
--   UPDATE creature_template SET VehicleId=0, npcflag=16777216, AIName='SmartAI', ScriptName='' WHERE entry=44928;
--   UPDATE vehicle_template_accessory SET accessory_entry=43337, description='43336 - 43337' WHERE EntryOrAura=43336 AND seat_id=2;
--   UPDATE vehicle_template_accessory SET seat_id=1 WHERE EntryOrAura=44928 AND accessory_entry=38853;
--   DELETE FROM script_waypoint WHERE entry=43336; DELETE FROM creature_text WHERE CreatureID=51409 AND GroupID=0;
--   INSERT INTO npc_spellclick_spells VALUES (44928,46598,1,0,1),(44928,72767,1,0,1);
--   INSERT INTO smart_scripts (entryorguid,source_type,id,link,event_type,event_chance,action_type,action_param1,target_type,target_x,target_y,target_z,target_o,comment)
--     VALUES (44928,0,0,0,73,100,62,654,7,-2210.22,1810.17,11.95,3.2,'on click - tele player');
UPDATE creature SET phaseMask=180224 WHERE guid IN (148584,148523) AND id IN (38755,44928);

UPDATE creature_template SET VehicleId=958, AIName='', ScriptName='npc_stagecoach_harness' WHERE entry=43336;
UPDATE creature_template SET VehicleId=959, npcflag=1, AIName='', ScriptName='npc_stagecoach_carriage_exodus' WHERE entry=44928;
DELETE FROM smart_scripts WHERE entryorguid=44928 AND source_type=0;
-- add_npc_flag would put the spellclick flag back and the click would board the static carriage instead of the gossip.
DELETE FROM npc_spellclick_spells WHERE npc_entry=44928;

-- The summoned harness carries the carriage 44928 (seat 2); seat 1 of the carriage is the player's.
DELETE FROM vehicle_template_accessory WHERE EntryOrAura=43336 AND seat_id=2;
INSERT INTO vehicle_template_accessory (EntryOrAura,accessory_entry,seat_id,offsetX,offsetY,offsetZ,offsetO,minion,description,summontype,summontimer) VALUES
(43336,44928,2,0,0,-0.0139,0,1,'Stagecoach Harness - Stagecoach Carriage',8,0);
UPDATE vehicle_template_accessory SET seat_id=0 WHERE EntryOrAura=44928 AND accessory_entry=38853 AND seat_id=1;

DELETE FROM creature_text WHERE CreatureID=51409 AND GroupID=0;
INSERT INTO creature_text (CreatureID,GroupID,ID,Text,Type,Language,Probability,Emote,Duration,Sound,BroadcastTextID,comment) VALUES
(51409,0,0,'Look out! We''re under attack!',14,0,100,0,0,0,8328,'Lorna Crowley - stagecoach ambush');

DELETE FROM script_waypoint WHERE entry=43336;
INSERT INTO script_waypoint (entry,pointid,location_x,location_y,location_z,point_comment) VALUES
(43336, 1, -1681.45, 2508.27, 97.84, 'Stagecoach Harness'),
(43336, 2, -1695.46, 2486.82, 92.64, 'Stagecoach Harness'),
(43336, 3, -1704.99, 2468.26, 84.84, 'Stagecoach Harness'),
(43336, 4, -1698.38, 2447.65, 80.77, 'Stagecoach Harness'),
(43336, 5, -1698.42, 2432.73, 76.52, 'Stagecoach Harness'),
(43336, 6, -1725.88, 2390.50, 60.80, 'Stagecoach Harness'),
(43336, 7, -1735.64, 2362.27, 63.15, 'Stagecoach Harness'),
(43336, 8, -1745.18, 2343.69, 67.34, 'Stagecoach Harness'),
(43336, 9, -1746.53, 2329.92, 69.60, 'Stagecoach Harness'),
(43336, 10, -1757.21, 2300.38, 75.77, 'Stagecoach Harness'),
(43336, 11, -1776.38, 2271.80, 82.11, 'Stagecoach Harness'),
(43336, 12, -1799.38, 2251.48, 87.64, 'Stagecoach Harness'),
(43336, 13, -1826.19, 2238.05, 89.31, 'Stagecoach Harness'),
(43336, 14, -1868.50, 2174.60, 89.31, 'Stagecoach Harness'),
(43336, 15, -1872.45, 2135.71, 89.31, 'Stagecoach Harness'),
(43336, 16, -1872.96, 2075.18, 89.31, 'Stagecoach Harness'),
(43336, 17, -1881.14, 2046.58, 89.31, 'Stagecoach Harness'),
(43336, 18, -1885.72, 2019.56, 89.31, 'Stagecoach Harness'),
(43336, 19, -1876.85, 1970.16, 89.17, 'Stagecoach Harness'),
(43336, 20, -1878.35, 1921.33, 89.13, 'Stagecoach Harness'),
(43336, 21, -1890.52, 1904.26, 89.15, 'Stagecoach Harness'),
(43336, 22, -1990.23, 1901.42, 89.28, 'Stagecoach Harness'),
(43336, 23, -2036.81, 1914.56, 83.23, 'Stagecoach Harness'),
(43336, 24, -2061.07, 1905.41, 73.95, 'Stagecoach Harness'),
(43336, 25, -2093.23, 1881.99, 53.77, 'Stagecoach Harness'),
(43336, 26, -2103.06, 1870.42, 46.52, 'Stagecoach Harness'),
(43336, 27, -2122.61, 1831.95, 29.18, 'Stagecoach Harness'),
(43336, 28, -2146.32, 1814.97, 19.03, 'Stagecoach Harness'),
(43336, 29, -2186.33, 1808.11, 12.11, 'Stagecoach Harness'),
(43336, 30, -2217.77, 1809.60, 11.78, 'Stagecoach Harness'),
(43336, 31, -2239.38, 1805.10, 11.94, 'Stagecoach Harness'),
(43336, 32, -2310.30, 1774.33, 11.05, 'Stagecoach Harness'),
(43336, 33, -2376.50, 1704.52, 11.15, 'Stagecoach Harness');

-- Quest 24468 "Stranded at the Marsh" (Gilneas): kill 5 Swamp Crocolisks 37078 that keep the Crash Survivors busy.
-- Broken: the crocolisk had no spawns at all and the Crash Survivor 37067 had no AI, so the quest could not be done.
-- Now: C++ npc_crash_survivor (ported from LoA-Pandaria-Playerbots, SQL 2026_10_04_36; MoP 5.4.8 SmartAI 37067):
-- every survivor summons a crocolisk and fights it; when a player kills it the survivor thanks him and runs to
-- the crash site, then respawns with a new crocolisk. Texts BT 36909-36912 added as group 0 (group 3 left alone).
-- Revert:
--   UPDATE creature_template SET ScriptName='' WHERE entry=37067;
--   DELETE FROM creature_text WHERE CreatureID=37067 AND GroupID=0;
UPDATE creature_template SET AIName='', ScriptName='npc_crash_survivor' WHERE entry=37067;

DELETE FROM creature_text WHERE CreatureID=37067 AND GroupID=0;
INSERT INTO creature_text (CreatureID,GroupID,ID,Text,Type,Language,Probability,Emote,Duration,Sound,BroadcastTextID,comment) VALUES
(37067,0,0,'You got here just in time.  Thanks!',12,0,100,0,0,0,36909,'Crash Survivor - saved'),
(37067,0,1,'I wasn''t ready to die in a marsh.  Thanks again!',12,0,100,0,0,0,36910,'Crash Survivor - saved'),
(37067,0,2,'Time to run!',12,0,100,0,0,0,36911,'Crash Survivor - saved'),
(37067,0,3,'Let''s get out of this marsh!',12,0,100,0,0,0,36912,'Crash Survivor - saved');

-- Quest 24472 "Introductions Are in Order" (Koroth's Den, Gilneas): looting Koroth's Banner 201594 should bring
-- Koroth the Hillbreaker 36294 out of his den, yelling at the thief. The quest worked, but Koroth had no AI and
-- the scene never played.
-- Now: C++ npc_koroth_the_hillbreaker / go_koroth_banner (ported from LoA-Pandaria-Playerbots, SQL 2026_10_04_34).
-- His yells (BT 36914/36913) were only in groups 3/4 here; groups 0/1 are added, the old groups are left alone.
-- Revert:
--   UPDATE creature_template SET ScriptName='' WHERE entry=36294;
--   UPDATE gameobject_template SET ScriptName='' WHERE entry=201594;
--   DELETE FROM creature_text WHERE CreatureID=36294 AND GroupID IN (0,1);
UPDATE creature_template SET AIName='', ScriptName='npc_koroth_the_hillbreaker' WHERE entry=36294;
UPDATE gameobject_template SET AIName='', ScriptName='go_koroth_banner' WHERE entry=201594;

DELETE FROM creature_text WHERE CreatureID=36294 AND GroupID IN (0,1);
INSERT INTO creature_text (CreatureID,GroupID,ID,Text,Type,Language,Probability,Emote,Duration,Sound,BroadcastTextID,comment) VALUES
(36294,0,0,'Who dares to touch Koroth''s banner!?',14,0,100,0,0,0,36914,'Koroth the Hillbreaker - banner taken'),
(36294,1,0,'You puny thief!  Koroth find you!  Koroth smash your face in!',14,0,100,0,0,0,36913,'Koroth the Hillbreaker - banner taken');

-- Quest 24616 "Losing Your Tail" (Stormglen, Gilneas): the player walks into the Dark Scout's Freezing Trap on the
-- road, the scout appears and winds up an Aimed Shot, Belysra's Talisman (70797) frees the player, who kills her.
-- Broken: the Dark Scout 37953 was a static mob (guid 149392) with no AI; no trap, no ambush, and the talisman
-- had nothing to hit.
-- Now (after LoA-Pandaria-Playerbots 2026_10_04_35 and _40, MoP 5.4.8 SmartAI): the trigger 35374 on the road
-- (our guid 149086 = Pandaria 219500, same position) makes a player with 24616 cast Freezing Trap Effect 70794
-- (stun + summon the scout), once per player (no scout within 30 yd, not already trapped, 5 s cooldown); the
-- scout says her line, shows the talisman hint and casts Aimed Shot on her summoner; the talisman interrupts it,
-- frees the player and makes her attackable. The static scout is removed. The trigger keeps phase 16384: our
-- Stormglen spawns (Liam, survivors) are in 16384, not in Pandaria's 131072.
-- Revert:
--   UPDATE creature_template SET AIName='' WHERE entry IN (35374,37953);
--   DELETE FROM smart_scripts WHERE entryorguid IN (-149086,37953) AND source_type=0;
--   DELETE FROM conditions WHERE (SourceTypeOrReferenceId=22 AND SourceEntry=-149086) OR (SourceTypeOrReferenceId=13 AND SourceEntry=70797);
--   DELETE FROM creature_text WHERE CreatureID=37953 AND GroupID IN (0,1,2);
--   INSERT INTO creature (guid,id,map,zoneId,areaId,spawnMask,phaseMask,position_x,position_y,position_z,orientation,spawntimesecs) VALUES
--     (149392,37953,654,4714,4730,1,16384,-2239.28,1424.67,-22.82,0,300);  -- full row below
-- INSERT INTO `creature` VALUES (149392,37953,654,4714,4730,1,16384,'',0,0,-2239.28,1424.67,-22.819,6.08149,300,0,0,126,289,0,0,0,0,0,0,0,0,0,0,0,0,0);
UPDATE creature_template SET AIName='SmartAI' WHERE entry IN (35374,37953) AND ScriptName='';

DELETE FROM creature_addon WHERE guid=149392;
DELETE FROM creature WHERE guid=149392 AND id=37953;

DELETE FROM smart_scripts WHERE entryorguid IN (-149086,37953) AND source_type=0;
INSERT INTO smart_scripts (entryorguid,source_type,id,link,Difficulties,event_type,event_phase_mask,event_chance,event_flags,event_param1,event_param2,event_param3,event_param4,event_param5,action_type,action_param1,action_param2,action_param3,action_param4,action_param5,action_param6,target_type,target_param1,target_param2,target_param3,target_param4,target_x,target_y,target_z,target_o,comment) VALUES
(-149086,0,0,0,'',10,0,100,0,1,25,5000,5000,0,85,70794,2,0,0,0,0,7,0,0,0,0,0,0,0,0,'Losing Your Tail trap trigger - OOC LOS player (quest 24616 taken, no scout near) - Invoker Cast Freezing Trap Effect'),
(37953,0,0,1,'',54,0,100,0,0,0,0,0,0,59,1,0,0,0,0,0,1,0,0,0,0,0,0,0,0,'Dark Scout - On Just Summoned - Set Run'),
(37953,0,1,2,'',61,0,100,0,0,0,0,0,0,1,1,0,0,0,0,0,1,0,0,0,0,0,0,0,0,'Dark Scout - On Just Summoned - Say Line 1 (Such easy prey)'),
(37953,0,2,3,'',61,0,100,0,0,0,0,0,0,1,2,0,0,0,0,0,1,0,0,0,0,0,0,0,0,'Dark Scout - On Just Summoned - Boss Emote Line 2 (use the talisman)'),
(37953,0,3,0,'',61,0,100,0,0,0,0,0,0,18,898,0,0,0,0,0,1,0,0,0,0,0,0,0,0,'Dark Scout - On Just Summoned - Set Unit Flags (non attackable, immune)'),
(37953,0,4,0,'',60,0,100,1,3500,3500,0,0,0,11,70796,0,0,0,0,0,23,0,0,0,0,0,0,0,0,'Dark Scout - 3.5 s after summon - Cast Aimed Shot on summoner'),
(37953,0,5,6,'',8,0,100,1,70797,0,0,0,0,1,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,'Dark Scout - On Spellhit Belysra''s Talisman - Say Line 0 (How did you--?!)'),
(37953,0,6,7,'',61,0,100,0,0,0,0,0,0,92,0,70796,1,0,0,0,1,0,0,0,0,0,0,0,0,'Dark Scout - On Spellhit Belysra''s Talisman - Interrupt Aimed Shot'),
(37953,0,7,8,'',61,0,100,0,0,0,0,0,0,19,898,0,0,0,0,0,1,0,0,0,0,0,0,0,0,'Dark Scout - On Spellhit Belysra''s Talisman - Remove Unit Flags'),
(37953,0,8,9,'',61,0,100,0,0,0,0,0,0,28,70794,0,0,0,0,0,23,0,0,0,0,0,0,0,0,'Dark Scout - On Spellhit Belysra''s Talisman - Free summoner from Freezing Trap'),
(37953,0,9,0,'',61,0,100,0,0,0,0,0,0,49,0,0,0,0,0,0,23,0,0,0,0,0,0,0,0,'Dark Scout - On Spellhit Belysra''s Talisman - Attack summoner'),
(37953,0,10,0,'',7,0,100,0,0,0,0,0,0,41,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,'Dark Scout - On Evade - Despawn');

DELETE FROM conditions WHERE (SourceTypeOrReferenceId=22 AND SourceEntry=-149086) OR (SourceTypeOrReferenceId=13 AND SourceEntry=70797);
INSERT INTO conditions (SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,ConditionTypeOrReference,ConditionTarget,ConditionValue1,ConditionValue2,ConditionValue3,NegativeCondition,ErrorTextId,ScriptName,Comment) VALUES
(22,1,-149086,0,0,9,0,24616,0,0,0,0,'','Losing Your Tail trap - invoker has quest 24616 taken'),
(22,1,-149086,0,0,29,0,37953,30,0,1,0,'','Losing Your Tail trap - no Dark Scout within 30 yd of the invoker'),
(22,1,-149086,0,0,1,0,70794,0,0,1,0,'','Losing Your Tail trap - invoker not already trapped (Freezing Trap Effect)'),
(13,2,70797,0,0,31,0,3,37953,0,0,0,'','Belysra''s Talisman effect 1 - targets Dark Scout');

DELETE FROM creature_text WHERE CreatureID=37953 AND GroupID IN (0,1,2);
INSERT INTO creature_text (CreatureID,GroupID,ID,Text,Type,Language,Probability,Emote,Duration,Sound,BroadcastTextID,comment) VALUES
(37953,0,0,'How did you--?!  It doesn''t matter -- I don''t need a trap to defeat you.',12,0,100,0,0,0,37673,'Dark Scout - talisman used'),
(37953,1,0,'Such easy prey.  Sylvanas will be most pleased!',12,0,100,0,0,0,37672,'Dark Scout - ambush'),
(37953,2,0,'Use Belysra''s Talisman to escape before the Dark Scout shoots you!',41,0,100,0,0,0,37674,'Dark Scout - talisman hint');

-- Stout Mountain Horse 38765 rides: 14465 "To Greymane Manor" (Gwen Armstead, Duskhaven -> Greymane Manor) and
-- 24677 "Flank the Forsaken" (Lord Hewell -> Livery Outpost). Both summon the horse with 72772 (the summoner rides).
-- Broken: nothing cast 72772 (Gwen 36452 and Lord Hewell 38764 had no AI, Hewell had no gossip flag or menu), the
-- horse had VehicleId 0 and no paths, so both were long runs.
-- Now (after LoA-Pandaria-Playerbots 2026_10_04_37 and _42; Pandaria 5.4.8 world DB: VehicleId 542, Gwen's SmartAI,
-- path 38765): Gwen summons the horse on accepting 14465, Hewell's "I need a horse." summons it for 24677, and the
-- C++ npc_stout_mountain_horse drives path 38765 (15 points, opens the Duskhaven gates at points 3 and 13) or
-- 387650 (76 points), then sets the rider down.
-- Revert:
--   UPDATE creature_template SET VehicleId=0, AIName='', ScriptName='' WHERE entry=38765;
--   UPDATE creature_template SET AIName='' WHERE entry IN (36452,38764);
--   UPDATE creature_template SET npcflag=0, gossip_menu_id=0 WHERE entry=38764;
--   DELETE FROM smart_scripts WHERE entryorguid IN (36452,38764,38765) AND source_type=0;
--   DELETE FROM waypoints WHERE entry IN (38765,387650);
UPDATE creature_template SET VehicleId=542, AIName='', ScriptName='npc_stout_mountain_horse' WHERE entry=38765;
DELETE FROM smart_scripts WHERE entryorguid=38765 AND source_type=0;

-- Gwen Armstead: summon the horse on accepting 14465 (Pandaria 5.4.8 SmartAI).
UPDATE creature_template SET AIName='SmartAI' WHERE entry=36452 AND ScriptName='';
DELETE FROM smart_scripts WHERE entryorguid=36452 AND source_type=0;
INSERT INTO smart_scripts (entryorguid,source_type,id,link,Difficulties,event_type,event_phase_mask,event_chance,event_flags,event_param1,event_param2,event_param3,event_param4,event_param5,action_type,action_param1,action_param2,action_param3,action_param4,action_param5,action_param6,target_type,target_param1,target_param2,target_param3,target_param4,target_x,target_y,target_z,target_o,comment) VALUES
(36452,0,0,0,'',19,0,100,0,14465,0,0,0,0,85,72772,0,0,0,0,0,7,0,0,0,0,0,0,0,0,'Gwen Armstead - On Quest Accept 14465 - Invoker Cast Summon Stout Mountain Horse');

-- Lord Hewell: "I need a horse." summons it for 24677.
UPDATE creature_template SET npcflag=npcflag|1, gossip_menu_id=11079, AIName='SmartAI' WHERE entry=38764 AND ScriptName='';
DELETE FROM smart_scripts WHERE entryorguid=38764 AND source_type=0;
INSERT INTO smart_scripts (entryorguid,source_type,id,link,Difficulties,event_type,event_phase_mask,event_chance,event_flags,event_param1,event_param2,event_param3,event_param4,event_param5,action_type,action_param1,action_param2,action_param3,action_param4,action_param5,action_param6,target_type,target_param1,target_param2,target_param3,target_param4,target_x,target_y,target_z,target_o,comment) VALUES
(38764,0,0,1,'',62,0,100,0,11079,0,0,0,0,72,0,0,0,0,0,0,7,0,0,0,0,0,0,0,0,'Lord Hewell - On Gossip Select - Close Gossip'),
(38764,0,1,0,'',61,0,100,0,0,0,0,0,0,85,72772,0,0,0,0,0,7,0,0,0,0,0,0,0,0,'Lord Hewell - On Gossip Select - Invoker Cast Summon Stout Mountain Horse');

DELETE FROM waypoints WHERE entry IN (38765,387650);
INSERT INTO waypoints (entry,pointid,position_x,position_y,position_z,point_comment) VALUES
(38765,1,-1870.36,2282.73,42.32,'Stout Mountain Horse - 14465 Duskhaven to Greymane Manor'),
(38765,2,-1852.05,2302.51,41.83,'Stout Mountain Horse - 14465 Duskhaven to Greymane Manor'),
(38765,3,-1829.29,2323.74,37.55,'Stout Mountain Horse - 14465 Duskhaven to Greymane Manor'),
(38765,4,-1818.32,2332.8,36.37,'Stout Mountain Horse - 14465 Duskhaven to Greymane Manor'),
(38765,5,-1801.58,2344.71,35.77,'Stout Mountain Horse - 14465 Duskhaven to Greymane Manor'),
(38765,6,-1792.48,2352.44,36.52,'Stout Mountain Horse - 14465 Duskhaven to Greymane Manor'),
(38765,7,-1787.74,2359.6,38,'Stout Mountain Horse - 14465 Duskhaven to Greymane Manor'),
(38765,8,-1781.81,2383.18,43.27,'Stout Mountain Horse - 14465 Duskhaven to Greymane Manor'),
(38765,9,-1777.55,2423.56,55.68,'Stout Mountain Horse - 14465 Duskhaven to Greymane Manor'),
(38765,10,-1770.01,2447.47,62.25,'Stout Mountain Horse - 14465 Duskhaven to Greymane Manor'),
(38765,11,-1754.47,2464.13,69.36,'Stout Mountain Horse - 14465 Duskhaven to Greymane Manor'),
(38765,12,-1710.82,2466.15,82.81,'Stout Mountain Horse - 14465 Duskhaven to Greymane Manor'),
(38765,13,-1691.46,2493.66,95.2,'Stout Mountain Horse - 14465 Duskhaven to Greymane Manor'),
(38765,14,-1682.62,2507.22,97.79,'Stout Mountain Horse - 14465 Duskhaven to Greymane Manor'),
(38765,15,-1669.61,2519.56,97.89,'Stout Mountain Horse - 14465 Duskhaven to Greymane Manor'),
(387650,1,-2043.51,971.751,70.0641,'Stout Mountain Horse - 24677 Hewell to Livery Outpost'),
(387650,2,-2051.27,960.127,70.0962,'Stout Mountain Horse - 24677 Hewell to Livery Outpost'),
(387650,3,-2054.27,951.06,70.0172,'Stout Mountain Horse - 24677 Hewell to Livery Outpost'),
(387650,4,-2049.76,945.173,69.9058,'Stout Mountain Horse - 24677 Hewell to Livery Outpost'),
(387650,5,-2037.85,942.373,68.8608,'Stout Mountain Horse - 24677 Hewell to Livery Outpost'),
(387650,6,-2024.34,938.771,65.8467,'Stout Mountain Horse - 24677 Hewell to Livery Outpost'),
(387650,7,-2010.33,929.75,61.5077,'Stout Mountain Horse - 24677 Hewell to Livery Outpost'),
(387650,8,-2002.81,920.062,58.8925,'Stout Mountain Horse - 24677 Hewell to Livery Outpost'),
(387650,9,-1995.87,902.164,57.1566,'Stout Mountain Horse - 24677 Hewell to Livery Outpost'),
(387650,10,-1991.55,891.491,57.8934,'Stout Mountain Horse - 24677 Hewell to Livery Outpost'),
(387650,11,-1980.98,871.16,63.5979,'Stout Mountain Horse - 24677 Hewell to Livery Outpost'),
(387650,12,-1972.82,863.64,64.4,'Stout Mountain Horse - 24677 Hewell to Livery Outpost'),
(387650,13,-1946.91,857.269,65.3255,'Stout Mountain Horse - 24677 Hewell to Livery Outpost'),
(387650,14,-1933.24,857.888,69.4688,'Stout Mountain Horse - 24677 Hewell to Livery Outpost'),
(387650,15,-1912.38,860.041,75.408,'Stout Mountain Horse - 24677 Hewell to Livery Outpost'),
(387650,16,-1895.56,863.66,80.0938,'Stout Mountain Horse - 24677 Hewell to Livery Outpost'),
(387650,17,-1885.44,872.751,81.9168,'Stout Mountain Horse - 24677 Hewell to Livery Outpost'),
(387650,18,-1878.03,896.832,81.101,'Stout Mountain Horse - 24677 Hewell to Livery Outpost'),
(387650,19,-1876.78,907.252,80.0149,'Stout Mountain Horse - 24677 Hewell to Livery Outpost'),
(387650,20,-1875.41,938.711,78.4323,'Stout Mountain Horse - 24677 Hewell to Livery Outpost'),
(387650,21,-1876.2,953.704,77.6575,'Stout Mountain Horse - 24677 Hewell to Livery Outpost'),
(387650,22,-1881.51,969.001,76.7696,'Stout Mountain Horse - 24677 Hewell to Livery Outpost'),
(387650,23,-1887.66,982.358,75.8184,'Stout Mountain Horse - 24677 Hewell to Livery Outpost'),
(387650,24,-1882.21,998.779,72.8388,'Stout Mountain Horse - 24677 Hewell to Livery Outpost'),
(387650,25,-1880.43,1015.48,68.6976,'Stout Mountain Horse - 24677 Hewell to Livery Outpost'),
(387650,26,-1875,1034.73,63.7603,'Stout Mountain Horse - 24677 Hewell to Livery Outpost'),
(387650,27,-1866,1049.49,60.2971,'Stout Mountain Horse - 24677 Hewell to Livery Outpost'),
(387650,28,-1860.66,1058.53,58.0102,'Stout Mountain Horse - 24677 Hewell to Livery Outpost'),
(387650,29,-1853.13,1077.48,52.8661,'Stout Mountain Horse - 24677 Hewell to Livery Outpost'),
(387650,30,-1850.45,1098.29,47.5895,'Stout Mountain Horse - 24677 Hewell to Livery Outpost'),
(387650,31,-1845.46,1119.29,42.0725,'Stout Mountain Horse - 24677 Hewell to Livery Outpost'),
(387650,32,-1846.62,1140.24,37.3987,'Stout Mountain Horse - 24677 Hewell to Livery Outpost'),
(387650,33,-1849.3,1161.06,33.307,'Stout Mountain Horse - 24677 Hewell to Livery Outpost'),
(387650,34,-1855.24,1191.97,26.7668,'Stout Mountain Horse - 24677 Hewell to Livery Outpost'),
(387650,35,-1858.99,1211.97,23.4134,'Stout Mountain Horse - 24677 Hewell to Livery Outpost'),
(387650,36,-1857.08,1224.13,22.2441,'Stout Mountain Horse - 24677 Hewell to Livery Outpost'),
(387650,37,-1855.33,1224.98,22.1217,'Stout Mountain Horse - 24677 Hewell to Livery Outpost'),
(387650,38,-1832.74,1203.03,19.7035,'Stout Mountain Horse - 24677 Hewell to Livery Outpost'),
(387650,39,-1816.36,1189.94,19.7795,'Stout Mountain Horse - 24677 Hewell to Livery Outpost'),
(387650,40,-1798.55,1178.88,20.755,'Stout Mountain Horse - 24677 Hewell to Livery Outpost'),
(387650,41,-1783.45,1171.8,21.8187,'Stout Mountain Horse - 24677 Hewell to Livery Outpost'),
(387650,42,-1763.66,1164.79,24.3709,'Stout Mountain Horse - 24677 Hewell to Livery Outpost'),
(387650,43,-1745.48,1158.22,26.9495,'Stout Mountain Horse - 24677 Hewell to Livery Outpost'),
(387650,44,-1731.23,1150.99,27.2255,'Stout Mountain Horse - 24677 Hewell to Livery Outpost'),
(387650,45,-1711.28,1144.5,25.9203,'Stout Mountain Horse - 24677 Hewell to Livery Outpost'),
(387650,46,-1698.47,1140.45,25.6273,'Stout Mountain Horse - 24677 Hewell to Livery Outpost'),
(387650,47,-1680.45,1129.74,26.0414,'Stout Mountain Horse - 24677 Hewell to Livery Outpost'),
(387650,48,-1666.59,1122.15,27.1156,'Stout Mountain Horse - 24677 Hewell to Livery Outpost'),
(387650,49,-1657.23,1117.41,27.7283,'Stout Mountain Horse - 24677 Hewell to Livery Outpost'),
(387650,50,-1639.72,1112.05,29.1036,'Stout Mountain Horse - 24677 Hewell to Livery Outpost'),
(387650,51,-1629.23,1112.32,29.1893,'Stout Mountain Horse - 24677 Hewell to Livery Outpost'),
(387650,52,-1608.44,1114.89,30.087,'Stout Mountain Horse - 24677 Hewell to Livery Outpost'),
(387650,53,-1598.07,1116.51,30.225,'Stout Mountain Horse - 24677 Hewell to Livery Outpost'),
(387650,54,-1577.25,1119.26,30.3166,'Stout Mountain Horse - 24677 Hewell to Livery Outpost'),
(387650,55,-1564.35,1120.15,30.241,'Stout Mountain Horse - 24677 Hewell to Livery Outpost'),
(387650,56,-1542.24,1117.42,30.2171,'Stout Mountain Horse - 24677 Hewell to Livery Outpost'),
(387650,57,-1532.27,1111.27,30.0303,'Stout Mountain Horse - 24677 Hewell to Livery Outpost'),
(387650,58,-1521.59,1101.39,29.4908,'Stout Mountain Horse - 24677 Hewell to Livery Outpost'),
(387650,59,-1505.32,1089.47,29.0793,'Stout Mountain Horse - 24677 Hewell to Livery Outpost'),
(387650,60,-1489.19,1083.18,29.6792,'Stout Mountain Horse - 24677 Hewell to Livery Outpost'),
(387650,61,-1473.93,1081.27,29.7116,'Stout Mountain Horse - 24677 Hewell to Livery Outpost'),
(387650,62,-1460.47,1081.21,29.2542,'Stout Mountain Horse - 24677 Hewell to Livery Outpost'),
(387650,63,-1440.07,1082.5,29.0997,'Stout Mountain Horse - 24677 Hewell to Livery Outpost'),
(387650,64,-1419.61,1087.15,28.8834,'Stout Mountain Horse - 24677 Hewell to Livery Outpost'),
(387650,65,-1400.19,1095.03,29.7621,'Stout Mountain Horse - 24677 Hewell to Livery Outpost'),
(387650,66,-1390.87,1099.86,29.9771,'Stout Mountain Horse - 24677 Hewell to Livery Outpost'),
(387650,67,-1372.74,1110.42,30.4781,'Stout Mountain Horse - 24677 Hewell to Livery Outpost'),
(387650,68,-1355.68,1116.74,31.9977,'Stout Mountain Horse - 24677 Hewell to Livery Outpost'),
(387650,69,-1336.96,1119.93,34.6389,'Stout Mountain Horse - 24677 Hewell to Livery Outpost'),
(387650,70,-1319.93,1124.14,36.7613,'Stout Mountain Horse - 24677 Hewell to Livery Outpost'),
(387650,71,-1315.68,1131.31,37.1873,'Stout Mountain Horse - 24677 Hewell to Livery Outpost'),
(387650,72,-1320.67,1135.37,36.9177,'Stout Mountain Horse - 24677 Hewell to Livery Outpost'),
(387650,73,-1334.59,1151.08,36.0186,'Stout Mountain Horse - 24677 Hewell to Livery Outpost'),
(387650,74,-1347.96,1167.27,34.7997,'Stout Mountain Horse - 24677 Hewell to Livery Outpost'),
(387650,75,-1361.64,1183.2,34.8543,'Stout Mountain Horse - 24677 Hewell to Livery Outpost'),
(387650,76,-1383.54,1209.61,35.5577,'Stout Mountain Horse - 24677 Hewell to Livery Outpost');

-- Quest 24902 "The Hunt For Sylvanas" (Gilneas City): on accept Lorna Crowley calls Tobias Mistmantle, who sneaks
-- to the cathedral with the player; they watch Sylvanas, General Warhowl and High Executor Crenshaw talk, and the
-- scene completes the quest.
-- Broken: Lorna 38611, Tobias 38507, Sylvanas 38530, Warhowl 38533 and Crenshaw 38537 had no AI and no paths, the
-- quest has no objective (done on accept), the scene was missing; their lines sat only in creature_text group 3.
-- Now (after LoA-Pandaria-Playerbots 2026_10_04_33, _41 and 2026_10_09_11; MoP 5.4.8 SmartAI and waypoints):
-- Lorna summons Tobias on accept, Tobias is passive and immune from creation (no fight can stop his path), he
-- summons the three Forsaken leaders, and Sylvanas' last line completes 24902 for players within 100 yd
-- (SpecialFlags |= 2). Talk groups in Cata 4.3.4 order, copied from the group 3 rows (BroadcastText kept);
-- Tobias' 4th line is group 5 and Sylvanas' 4th line group 4, since group 3 keeps the original mixed rows.
-- Not taken: 2026_10_09_10 (Lorna's guards fighting Soultethered Banshees): the banshees have no spawns here.
-- Revert:
--   UPDATE creature_template SET AIName='' WHERE entry IN (38611,38507,38530,38533,38537);
--   UPDATE creature_template SET unit_flags=0 WHERE entry=38507;
--   DELETE FROM smart_scripts WHERE entryorguid IN (38611,38507,38530,38533,38537) AND source_type=0;
--   DELETE FROM waypoints WHERE entry IN (38507,385070,385071,385073,38530,38533,385330,38537,385370);
--   UPDATE quest_template_addon SET SpecialFlags=SpecialFlags&~2 WHERE ID=24902;
--   DELETE FROM creature_text WHERE (CreatureID=38507 AND GroupID IN (1,2,4,5)) OR (CreatureID=38530 AND GroupID IN (0,1,2,4)) OR (CreatureID IN (38533,38537,38617) AND GroupID IN (0,1,2));
UPDATE creature_template SET AIName='SmartAI' WHERE entry IN (38611,38507,38530,38533,38537) AND ScriptName='';
UPDATE creature_template SET unit_flags=32768|256|512 WHERE entry=38507;
UPDATE quest_template_addon SET SpecialFlags=SpecialFlags|2 WHERE ID=24902;

DELETE FROM smart_scripts WHERE entryorguid IN (38611,38507,38530,38533,38537) AND source_type=0;
INSERT INTO smart_scripts (entryorguid,source_type,id,link,Difficulties,event_type,event_phase_mask,event_chance,event_flags,event_param1,event_param2,event_param3,event_param4,event_param5,action_type,action_param1,action_param2,action_param3,action_param4,action_param5,action_param6,target_type,target_param1,target_param2,target_param3,target_param4,target_x,target_y,target_z,target_o,comment) VALUES
(38611, 0, 0, 0, '', 19, 0, 100, 0, 24902, 0, 0, 0, 0, 12, 38507, 3, 210000, 0, 0, 0, 8, 0, 0, 0, 0, -1654.18, 1604.09, 23.13, 3.9, 'Lorna Crowley - On q a 24902 summon 38507'),
(38507, 0, 0, 0, '', 60, 0, 100, 1, 4000, 4000, 4000, 4000, 0, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Tobias Mistmantle - On update 4 sec talk text - 0'),
(38507, 0, 1, 0, '', 60, 0, 100, 1, 8000, 8000, 8000, 8000, 0, 1, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Tobias Mistmantle - after4 sec say text 1'),
(38507, 0, 2, 0, '', 60, 0, 100, 1, 12000, 12000, 12000, 12000, 0, 1, 2, 0, 0, 0, 0, 0, 21, 20, 0, 0, 0, 0, 0, 0, 0, 'Tobias Mistmantle - after 12 sec text 2'),
(38507, 0, 3, 0, '', 60, 0, 100, 1, 18000, 18000, 18000, 18000, 0, 97, 20, 20, 0, 0, 0, 0, 8, 0, 0, 0, 0, -1590.24, 1606.87, 21.59, 21.59, 'Tobias Mistmantle - After 18 sec jump 86859'),
(38507, 0, 4, 0, '', 60, 0, 100, 1, 26000, 26000, 26000, 26000, 0, 97, 20, 20, 0, 0, 0, 0, 8, 0, 0, 0, 0, -1576.35, 1627.63, 20.64, 5.98, 'Tobias Mistmantle - After 26 sec jump next trigger'),
(38507, 0, 5, 0, '', 60, 0, 100, 1, 32000, 32000, 32000, 32000, 0, 53, 1, 38507, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Tobias Mistmantle - After 32 sec Start WP 1'),
(38507, 0, 6, 0, '', 40, 0, 100, 1, 1, 38507, 0, 0, 0, 97, 20, 20, 0, 0, 0, 0, 8, 0, 0, 0, 0, -1538.74, 1618.07, 20.49, 5.94, 'Tobias Mistmantle - on WP reach'),
(38507, 0, 7, 0, '', 60, 0, 100, 1, 37000, 37000, 37000, 37000, 0, 53, 1, 385070, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Tobias Mistmantle - After 37 sec WP2 start'),
(38507, 0, 8, 0, '', 40, 0, 100, 1, 3, 385070, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 19, 38617, 50, 0, 0, 0, 0, 0, 0, 'Tobias Mistmantle - On wp reached 2 make talk General'),
(38507, 0, 9, 10, '', 60, 0, 100, 1, 60000, 60000, 60000, 60000, 0, 1, 3, 0, 0, 0, 0, 0, 21, 20, 0, 0, 0, 0, 0, 0, 0, 'Tobias Mistmantle - After 60 sec Talk text 3 and do WP3'),
(38507, 0, 10, 0, '', 61, 0, 100, 1, 0, 0, 0, 0, 0, 53, 1, 385071, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Tobias Mistmantle - Wp3 start on link 9'),
(38507, 0, 11, 14, '', 40, 0, 100, 1, 11, 385071, 0, 0, 0, 97, 5, 5, 0, 0, 0, 0, 8, 0, 0, 0, 0, -1613.6, 1538.48, 27.27, 5.51, 'Tobias Mistmantle - On wp3 Reach cast jump on trigger'),
(38507, 0, 14, 15, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, 1, 4, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Tobias Mistmantle - Text 4 on link 10'),
(38507, 0, 15, 16, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, 12, 38530, 3, 120000, 0, 0, 0, 8, 0, 0, 0, 0, -1574.55, 1542.17, 29.21, 3.893, 'Tobias Mistmantle - On wp reach summon sylvanas'),
(38507, 0, 16, 17, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, 12, 38533, 3, 120000, 0, 0, 0, 8, 0, 0, 0, 0, -1571.86, 1539.48, 29.21, 3.98, 'Tobias Mistmantle - On wp reach summon General'),
(38507, 0, 17, 0, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, 12, 38537, 3, 120000, 0, 0, 0, 8, 0, 0, 0, 0, -1569.67, 1537.31, 29.219, 3.92, 'Tobias Mistmantle - On wp reach summon Crenshaw'),
(38507, 0, 18, 0, '', 60, 0, 100, 1, 5000, 5000, 5000, 5000, 0, 53, 1, 385073, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Tobias Mistmantle - On 5 sec lets WP 1 start'),
(38530, 0, 0, 0, '', 54, 0, 100, 0, 0, 0, 0, 0, 0, 53, 0, 38530, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Lady Sylvanas Windrunner - On summoned do WP'),
(38530, 0, 1, 0, '', 60, 0, 100, 1, 26000, 26000, 26000, 26000, 0, 1, 0, 0, 0, 0, 0, 0, 19, 38533, 100, 0, 0, 0, 0, 0, 0, 'Lady Sylvanas Windrunner - After 26sec Make talk General'),
(38530, 0, 2, 0, '', 58, 0, 100, 0, 3, 38530, 0, 0, 0, 69, 0, 0, 0, 0, 0, 0, 8, 0, 0, 0, 0, -1601.31, 1521.2, 29.01, 0.62, 'Lady Sylvanas Windrunner - ON WP Reach'),
(38530, 0, 3, 0, '', 60, 0, 100, 1, 34000, 34000, 34000, 34000, 0, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Lady Sylvanas Windrunner - update 34sec'),
(38530, 0, 4, 0, '', 60, 0, 100, 1, 45000, 45000, 45000, 45000, 0, 1, 1, 0, 0, 0, 0, 0, 19, 38533, 100, 0, 0, 0, 0, 0, 0, 'Lady Sylvanas Windrunner - 45 sec talk 1 General'),
(38530, 0, 5, 0, '', 60, 0, 100, 1, 58000, 58000, 58000, 58000, 0, 1, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Lady Sylvanas Windrunner - 58 sec Sylvanas text 1'),
(38530, 0, 6, 0, '', 60, 0, 100, 1, 72000, 72000, 72000, 72000, 0, 1, 2, 0, 0, 0, 0, 0, 19, 38533, 100, 0, 0, 0, 0, 0, 0, 'Lady Sylvanas Windrunner - 72sec Say text 2 general'),
(38530, 0, 7, 0, '', 60, 0, 100, 1, 79000, 79000, 79000, 79000, 0, 1, 2, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Lady Sylvanas Windrunner - 79 sec'),
(38530, 0, 8, 0, '', 60, 0, 100, 1, 85000, 85000, 85000, 85000, 0, 1, 0, 0, 0, 0, 0, 0, 19, 38537, 100, 0, 0, 0, 0, 0, 0, 'Lady Sylvanas Windrunner - 85sec talk Crenshaw'),
(38530, 0, 9, 11, '', 60, 0, 100, 1, 96000, 96000, 96000, 96000, 0, 1, 3, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Lady Sylvanas Windrunner - 96 sec talk and do WP  and quest complete'),
(38530, 0, 11, 0, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, 15, 24902, 0, 0, 0, 0, 0, 18, 100, 0, 0, 0, 0, 0, 0, 0, 'Lady Sylvanas Windrunner - Event Complete'),
(38533, 0, 0, 0, '', 60, 0, 100, 1, 3000, 3000, 3000, 3000, 0, 53, 0, 38533, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'General Warhowl - On summoned do wp'),
(38533, 0, 1, 0, '', 60, 0, 100, 1, 75000, 75000, 75000, 75000, 0, 53, 0, 385330, 0, 0, 1000, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'General Warhowl - After 75 sec WP 2'),
(38537, 0, 0, 0, '', 60, 0, 100, 1, 3000, 3000, 3000, 3000, 0, 53, 0, 38537, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'High Executor Crenshaw - On summoned start wp'),
(38537, 0, 1, 2, '', 60, 0, 100, 1, 110000, 110000, 110000, 110000, 0, 1, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'High Executor Crenshaw - Update 110 sec talk 1'),
(38537, 0, 2, 0, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, 53, 0, 385370, 0, 0, 100, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'High Executor Crenshaw - wp start 2'),
(38507, 0, 19, 20, '', 54, 0, 100, 0, 0, 0, 0, 0, 0, 8, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Tobias Mistmantle - On Just Summoned - Set Passive'),
(38507, 0, 20, 0, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, 18, 768, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Tobias Mistmantle - On Just Summoned - Immune to PC and NPC (he sneaks, nothing may engage him)');

DELETE FROM waypoints WHERE entry IN (38507,385070,385071,385073,38530,38533,385330,38537,385370);
INSERT INTO waypoints (entry,pointid,position_x,position_y,position_z,point_comment) VALUES
(38507,1,-1555.59,1619.31,20.8307,'Hunt for Sylvanas'),
(38530,1,-1564.62,1552.24,29.2244,'Hunt for Sylvanas'),
(38530,2,-1576.57,1540.68,29.2129,'Hunt for Sylvanas'),
(38530,3,-1603.74,1520.56,29.2485,'Hunt for Sylvanas'),
(38533,1,-1565.98,1551.01,29.2228,'Hunt for Sylvanas'),
(38533,2,-1576.66,1540.44,29.2131,'Hunt for Sylvanas'),
(38533,3,-1595.19,1526.14,29.235,'Hunt for Sylvanas'),
(38537,1,-1566.99,1550.3,29.2016,'Hunt for Sylvanas'),
(38537,2,-1573.24,1543.88,29.2059,'Hunt for Sylvanas'),
(38537,3,-1592.1,1521.45,29.2363,'Hunt for Sylvanas'),
(385070,1,-1514.53,1603.12,20.4856,'Hunt for Sylvanas'),
(385070,2,-1504.51,1583.39,20.4856,'Hunt for Sylvanas'),
(385070,3,-1491.99,1576.42,20.4856,'Hunt for Sylvanas'),
(385071,1,-1505.06,1582.71,20.4856,'Hunt for Sylvanas'),
(385071,2,-1520.19,1582.69,26.2706,'Hunt for Sylvanas'),
(385071,3,-1534.11,1580.41,26.9622,'Hunt for Sylvanas'),
(385071,4,-1550.85,1567.72,29.2209,'Hunt for Sylvanas'),
(385071,5,-1557.66,1567.85,29.1986,'Hunt for Sylvanas'),
(385071,6,-1566.24,1559.66,29.1908,'Hunt for Sylvanas'),
(385071,7,-1566.93,1551.57,29.2267,'Hunt for Sylvanas'),
(385071,8,-1588.49,1529.09,29.2281,'Hunt for Sylvanas'),
(385071,9,-1593.3,1527.39,29.2325,'Hunt for Sylvanas'),
(385071,10,-1599.47,1528.52,29.235,'Hunt for Sylvanas'),
(385071,11,-1610.49,1535.68,29.2288,'Hunt for Sylvanas'),
(385073,1,-1664.86,1613.22,20.4896,'Hunt for Sylvanas'),
(385073,2,-1648.61,1620.66,20.4893,'Hunt for Sylvanas'),
(385073,3,-1627.57,1614.18,21.5902,'Hunt for Sylvanas'),
(385330,1,-1577.42,1540.39,29.2166,'Hunt for Sylvanas'),
(385330,2,-1563.92,1553.29,29.2246,'Hunt for Sylvanas'),
(385330,3,-1564.31,1556.02,29.2228,'Hunt for Sylvanas'),
(385370,1,-1572.36,1544.62,29.2054,'Hunt for Sylvanas'),
(385370,2,-1564.2,1552.82,29.2247,'Hunt for Sylvanas'),
(385370,3,-1566.89,1555.4,29.2011,'Hunt for Sylvanas');

-- Talk groups (Cata 4.3.4 order), copied from the group 3 rows (which stay as they are). Group 3 is taken by those
-- mixed-language rows, so Tobias' line 3 goes to group 5 and Sylvanas' line 3 to group 4.
UPDATE smart_scripts SET action_param1=5 WHERE entryorguid=38507 AND source_type=0 AND id=9 AND action_type=1;
UPDATE smart_scripts SET action_param1=4 WHERE entryorguid=38530 AND source_type=0 AND id=9 AND action_type=1;
DELETE FROM creature_text WHERE (CreatureID=38507 AND GroupID IN (1,2,4,5)) OR (CreatureID=38530 AND GroupID IN (0,1,2,4)) OR (CreatureID IN (38533,38537,38617) AND GroupID IN (0,1,2));
INSERT INTO creature_text (CreatureID,GroupID,ID,Text,Type,Language,Probability,Emote,Duration,Sound,BroadcastTextID,comment) SELECT CreatureID,1,0,Text,IF(Type=42,41,Type),Language,Probability,Emote,Duration,Sound,BroadcastTextID,'Hunt for Sylvanas' FROM creature_text WHERE CreatureID=38507 AND GroupID=3 AND BroadcastTextID=38400 AND Text LIKE 'Follow%' LIMIT 1;
INSERT INTO creature_text (CreatureID,GroupID,ID,Text,Type,Language,Probability,Emote,Duration,Sound,BroadcastTextID,comment) SELECT CreatureID,2,0,Text,IF(Type=42,41,Type),Language,Probability,Emote,Duration,Sound,BroadcastTextID,'Hunt for Sylvanas' FROM creature_text WHERE CreatureID=38507 AND GroupID=3 AND BroadcastTextID=38401 AND Text LIKE 'Let%' LIMIT 1;
INSERT INTO creature_text (CreatureID,GroupID,ID,Text,Type,Language,Probability,Emote,Duration,Sound,BroadcastTextID,comment) SELECT CreatureID,5,0,Text,IF(Type=42,41,Type),Language,Probability,Emote,Duration,Sound,BroadcastTextID,'Hunt for Sylvanas' FROM creature_text WHERE CreatureID=38507 AND GroupID=3 AND BroadcastTextID=38402 AND Text LIKE 'Did%' LIMIT 1;
INSERT INTO creature_text (CreatureID,GroupID,ID,Text,Type,Language,Probability,Emote,Duration,Sound,BroadcastTextID,comment) SELECT CreatureID,4,0,Text,IF(Type=42,41,Type),Language,Probability,Emote,Duration,Sound,BroadcastTextID,'Hunt for Sylvanas' FROM creature_text WHERE CreatureID=38507 AND GroupID=3 AND BroadcastTextID=38403 AND Text LIKE 'Quick%' LIMIT 1;
INSERT INTO creature_text (CreatureID,GroupID,ID,Text,Type,Language,Probability,Emote,Duration,Sound,BroadcastTextID,comment) SELECT CreatureID,0,0,Text,IF(Type=42,41,Type),Language,Probability,Emote,Duration,Sound,BroadcastTextID,'Hunt for Sylvanas' FROM creature_text WHERE CreatureID=38530 AND GroupID=3 AND BroadcastTextID=38422 AND Text LIKE 'You can%' LIMIT 1;
INSERT INTO creature_text (CreatureID,GroupID,ID,Text,Type,Language,Probability,Emote,Duration,Sound,BroadcastTextID,comment) SELECT CreatureID,1,0,Text,IF(Type=42,41,Type),Language,Probability,Emote,Duration,Sound,BroadcastTextID,'Hunt for Sylvanas' FROM creature_text WHERE CreatureID=38530 AND GroupID=3 AND BroadcastTextID=38423 AND Text LIKE 'You''d%' LIMIT 1;
INSERT INTO creature_text (CreatureID,GroupID,ID,Text,Type,Language,Probability,Emote,Duration,Sound,BroadcastTextID,comment) SELECT CreatureID,2,0,Text,IF(Type=42,41,Type),Language,Probability,Emote,Duration,Sound,BroadcastTextID,'Hunt for Sylvanas' FROM creature_text WHERE CreatureID=38530 AND GroupID=3 AND BroadcastTextID=38424 AND Text LIKE 'Go%' LIMIT 1;
INSERT INTO creature_text (CreatureID,GroupID,ID,Text,Type,Language,Probability,Emote,Duration,Sound,BroadcastTextID,comment) SELECT CreatureID,4,0,Text,IF(Type=42,41,Type),Language,Probability,Emote,Duration,Sound,BroadcastTextID,'Hunt for Sylvanas' FROM creature_text WHERE CreatureID=38530 AND GroupID=3 AND BroadcastTextID=38425 AND Text LIKE 'What%' LIMIT 1;
INSERT INTO creature_text (CreatureID,GroupID,ID,Text,Type,Language,Probability,Emote,Duration,Sound,BroadcastTextID,comment) SELECT CreatureID,0,0,Text,IF(Type=42,41,Type),Language,Probability,Emote,Duration,Sound,BroadcastTextID,'Hunt for Sylvanas' FROM creature_text WHERE CreatureID=38533 AND GroupID=3 AND BroadcastTextID=38426 AND Text LIKE 'It%' LIMIT 1;
INSERT INTO creature_text (CreatureID,GroupID,ID,Text,Type,Language,Probability,Emote,Duration,Sound,BroadcastTextID,comment) SELECT CreatureID,1,0,Text,IF(Type=42,41,Type),Language,Probability,Emote,Duration,Sound,BroadcastTextID,'Hunt for Sylvanas' FROM creature_text WHERE CreatureID=38533 AND GroupID=3 AND BroadcastTextID=38427 AND Text LIKE 'You sound%' LIMIT 1;
INSERT INTO creature_text (CreatureID,GroupID,ID,Text,Type,Language,Probability,Emote,Duration,Sound,BroadcastTextID,comment) SELECT CreatureID,2,0,Text,IF(Type=42,41,Type),Language,Probability,Emote,Duration,Sound,BroadcastTextID,'Hunt for Sylvanas' FROM creature_text WHERE CreatureID=38533 AND GroupID=3 AND BroadcastTextID=38428 AND Text LIKE 'I will%' LIMIT 1;
INSERT INTO creature_text (CreatureID,GroupID,ID,Text,Type,Language,Probability,Emote,Duration,Sound,BroadcastTextID,comment) SELECT CreatureID,0,0,Text,IF(Type=42,41,Type),Language,Probability,Emote,Duration,Sound,BroadcastTextID,'Hunt for Sylvanas' FROM creature_text WHERE CreatureID=38537 AND GroupID=3 AND BroadcastTextID=38440 AND Text LIKE 'My%' LIMIT 1;
INSERT INTO creature_text (CreatureID,GroupID,ID,Text,Type,Language,Probability,Emote,Duration,Sound,BroadcastTextID,comment) SELECT CreatureID,1,0,Text,IF(Type=42,41,Type),Language,Probability,Emote,Duration,Sound,BroadcastTextID,'Hunt for Sylvanas' FROM creature_text WHERE CreatureID=38537 AND GroupID=3 AND BroadcastTextID=52083 AND Text LIKE 'As%' LIMIT 1;
INSERT INTO creature_text (CreatureID,GroupID,ID,Text,Type,Language,Probability,Emote,Duration,Sound,BroadcastTextID,comment) SELECT CreatureID,0,0,Text,IF(Type=42,41,Type),Language,Probability,Emote,Duration,Sound,BroadcastTextID,'Hunt for Sylvanas' FROM creature_text WHERE CreatureID=38617 AND GroupID=3 AND BroadcastTextID=38514 AND Text LIKE 'Make%' LIMIT 1;

-- Quest 24904 "The Battle for Gilneas City": talk to Krennan Aranas at the Livery Outpost to start the battle; Prince
-- Liam leads the militia through the city to Greymane Court, where Sylvanas shoots at Genn and Liam takes the arrow.
-- Broken: nothing gave the credit 38854 (no spawn, no KillCredit, no AI), so the quest could not be completed.
-- Now: C++ npc_krennan_aranas_battle / npc_prince_liam_greymane_gilneas / npc_lady_sylvanas_gilneas (ported from
-- LoA-Pandaria-Playerbots, SQL 2026_10_04_38): Krennan's "Let us take back our city!" (menu 11061) starts the march,
-- late players are teleported to Liam, and every player on the quest within 150 yd of Liam at the end gets the
-- credit. Lorna asks Krennan to yell on accept (MoP 5.4.8 SmartAI).
-- Sylvanas 38469 and King Genn 38470 had no spawns here: added at Greymane Court in the battle phase 262144 at the
-- Pandaria 5.4.8 world positions. The march holds at a district only while its Forsaken are visible to Liam; most of
-- our Forsaken there are in phase 65536, so those holds end on their 3 s minimum.
-- Texts: Cata 4.3.4 order with the BroadcastText of the existing rows; Liam's lines are groups 20-34 (his groups 1, 3
-- and 4 hold old mixed-language rows, left alone); Liam 32-34 and Sylvanas 2 from Pandaria (BT 38369-38372).
-- Revert:
--   UPDATE creature_template SET ScriptName='' WHERE entry IN (38553,38218,38469);
--   UPDATE creature_template SET AIName='' WHERE entry=37783;
--   DELETE FROM smart_scripts WHERE entryorguid=37783 AND source_type=0;
--   DELETE FROM conditions WHERE SourceTypeOrReferenceId=13 AND SourceEntry=72116;
--   DELETE FROM creature WHERE guid IN (15100011,15100012);
--   DELETE FROM creature_text WHERE comment='Battle for Gilneas City';
UPDATE creature_template SET AIName='', ScriptName='npc_krennan_aranas_battle' WHERE entry=38553;
UPDATE creature_template SET AIName='', ScriptName='npc_prince_liam_greymane_gilneas' WHERE entry=38218;
UPDATE creature_template SET AIName='', ScriptName='npc_lady_sylvanas_gilneas' WHERE entry=38469;

UPDATE creature_template SET AIName='SmartAI' WHERE entry=37783 AND ScriptName='';
DELETE FROM smart_scripts WHERE entryorguid=37783 AND source_type=0;
INSERT INTO smart_scripts (entryorguid,source_type,id,link,Difficulties,event_type,event_phase_mask,event_chance,event_flags,event_param1,event_param2,event_param3,event_param4,event_param5,action_type,action_param1,action_param2,action_param3,action_param4,action_param5,action_param6,target_type,target_param1,target_param2,target_param3,target_param4,target_x,target_y,target_z,target_o,comment) VALUES
(37783,0,0,0,'',19,0,100,0,24904,0,0,0,0,1,0,0,0,0,0,0,19,38553,60,0,0,0,0,0,0,'Lorna Crowley - On Quest 24904 Accept - Krennan Aranas yells "It''s time to join the fray"');

DELETE FROM conditions WHERE SourceTypeOrReferenceId=13 AND SourceEntry=72116;
INSERT INTO conditions (SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,ConditionTypeOrReference,ConditionTarget,ConditionValue1,ConditionValue2,ConditionValue3,NegativeCondition,ErrorTextId,ScriptName,Comment) VALUES
(13,1,72116,0,0,31,0,3,38218,0,0,0,'','Shoot Liam - targets Prince Liam Greymane (battle)');

DELETE FROM creature WHERE guid IN (15100011,15100012);
INSERT INTO creature (guid,id,map,zoneId,areaId,spawnMask,phaseMask,position_x,position_y,position_z,orientation,spawntimesecs,curhealth,curmana) VALUES
(15100011,38469,654,4755,4758,1,262144,-1678.06,1611.81,20.5728,2.44346,300,0,0),
(15100012,38470,654,4755,4758,1,262144,-1743.12,1665.32,20.6206,6.05747,300,0,0);

DELETE FROM creature_text WHERE comment='Battle for Gilneas City';
INSERT INTO creature_text (CreatureID,GroupID,ID,Text,Type,Language,Probability,Emote,Duration,Sound,BroadcastTextID,comment) VALUES
(38218,20,0,'The Forsaken think we''re weak.  A broken people.  They think we''ll roll over like a scared dog.',14,0,100,0,0,19623,0,'Battle for Gilneas City'),
(38218,21,0,'How wrong they are.  We will fight them in the fields until the last trench collapses and the last cannon is silenced.',14,0,100,0,0,19624,37893,'Battle for Gilneas City'),
(38218,22,0,'We will fight them on the streets until the last shot is fired.  And when there''s no more ammunition, we''ll crush their skulls with the stones that pave our city.',14,0,100,0,0,19625,37891,'Battle for Gilneas City'),
(38218,23,0,'We will fight them in the alleys, until our knuckles are skinned and bloody and our rapiers lay on the ground shattered.',14,0,100,0,0,19626,37892,'Battle for Gilneas City'),
(38218,24,0,'And if we find ourselves surrounded and disarmed... wounded and without hope... we will lift our heads in defiance and spit in their faces.',14,0,100,25,0,19627,37895,'Battle for Gilneas City'),
(38218,25,0,'But we will... NEVER SURRENDER!!!!!',14,0,100,0,0,19628,37896,'Battle for Gilneas City'),
(38218,26,0,'FOR GILNEAS!!!',14,0,100,0,0,19651,37897,'Battle for Gilneas City'),
(38218,27,0,'Attack!',12,0,100,0,0,0,0,'Battle for Gilneas City'),
(38218,28,0,'Push them back!',12,0,100,0,0,0,38496,'Battle for Gilneas City'),
(38218,29,0,'Abominations are blocking the way towards the military district!  This won''t be easy.',12,0,100,0,0,19609,38362,'Battle for Gilneas City'),
(38218,30,0,'You''re a sight for sore eyes, Lorna.  Let''s get those cannons manned!  The rest of you, lure the abominations into the open!',14,0,100,0,0,19610,0,'Battle for Gilneas City'),
(38218,31,0,'Crowley''s troops are up ahead!  Press on!',14,0,100,0,0,19611,0,'Battle for Gilneas City'),
(38415,0,0,'He''s too strong!  Use the catapults to bring him down!',14,0,100,0,0,19499,0,'Battle for Gilneas City'),
(38415,1,0,'Let us join your father''s force''s, Liam.  They''ll need our help against Sylvanas.',14,0,100,0,0,19500,0,'Battle for Gilneas City'),
(38426,0,0,'The villagers were thankful to have Emberstone back.  They brought us a little something to help against the Forsaken!',12,0,100,0,0,19684,38322,'Battle for Gilneas City'),
(38469,0,0,'Enough!',14,0,100,0,0,23517,0,'Battle for Gilneas City'),
(38469,1,0,'Let''s see how brave Gilneas gets on without its stubborn leader!',14,0,100,0,0,0,0,'Battle for Gilneas City'),
(38470,0,0,'Block their retreat, Liam!  We''ve got them right where we want them!',14,0,100,0,0,19725,0,'Battle for Gilneas City'),
(38470,1,0,'SYLVANAS!!',14,0,100,0,0,19726,38365,'Battle for Gilneas City'),
(38470,2,0,'LIAM!!  NO!!!',14,0,100,0,0,19727,38485,'Battle for Gilneas City'),
(38218,32,0,'FATHER!!!',14,0,100,0,0,19612,38369,'Battle for Gilneas City'),
(38218,33,0,'We did it, father...',12,0,100,0,0,0,38371,'Battle for Gilneas City'),
(38218,34,0,'We took back our city... we took back...',12,0,100,0,0,0,38372,'Battle for Gilneas City'),
(38469,2,0,'Such a waste.  That arrow''s poison was not meant to be wasted on your whelp.  We''ll meet again, Genn!',12,0,100,0,0,0,38370,'Battle for Gilneas City');

-- Quest 26706 "Endgame" (Keel Harbor): wait for Tobias' signal, ride a hippogryph to the Horde gunship, board it with
-- Lorna Crowley, kill Korm Bonegrind (or hold out until the explosives go off) and escape on a wyvern.
-- Broken: nothing gave the credit 43729 "Finale Credit"; the hippogryph 43747 had no gossip, the flight hippogryph
-- 43751 and the wyvern 43713 had no VehicleId and no AI; the gunship deck crew stood in mid-air (no ship), Lorna
-- Crowley 43566 had no spawn, Korm Bonegrind stood far away at -962 2307.
-- Now: C++ npc_tobias_mistmantle_endgame / npc_hippogryph_endgame / npc_hippogryph / npc_lorna_crowley_endgame /
-- npc_wyvern_endgame / go_gilneas_gunship_rope (ported from LoA-Pandaria-Playerbots SQL 2026_10_04_39 + 2026_10_09_14,
-- after ShatterCore). Spell 81779 (summon wyvern 43713 + KILL_CREDIT 43729) gives the credit; VehicleId 641/983 from
-- MoP 5.4.8 (both exist in Vehicle.db2 7.3.5).
-- Static gunship: GO 800100 type 5, display 8253 (= transport 203428 "Orc Gunship", model is in vmaps, so the decks
-- have collision), at the Pandaria/ShatterCore ship frame, phase 4194304 like the existing deck crew.
-- Spawns: Lorna, 18 grunts, 2 Worgen Warriors, 3 Sharpshooters, the Navigator and 2 roosting wyverns that the
-- Pandaria deck has and we lacked (our 4 grunts, 3 warriors, 1 sharpshooter, Admiral, wyvern and ropes are the same
-- spawns and stay). Korm moved to the furnace room, spawn unit_flags 768 (IMMUNE_TO_PC|NPC) until Lorna's furnace beat.
-- Texts: Tobias groups 0-2 (BT 43813-43840, Pandaria), Lorna groups 10-17 (her group 3 holds the mixed EN/DE sniffed
-- rows, left alone; BT/sound from those rows), Navigator group 0 "Dabu?" (Orcish).
-- Revert:
--   UPDATE creature_template SET npcflag=npcflag&~1, ScriptName='' WHERE entry=43747;
--   UPDATE creature_template SET VehicleId=0, ScriptName='' WHERE entry IN (43751,43713);
--   UPDATE creature_template SET ScriptName='' WHERE entry IN (43749,43566);
--   UPDATE creature_template SET AIName='' WHERE entry=43727;
--   DELETE FROM smart_scripts WHERE entryorguid=43727 AND source_type=0;
--   UPDATE gameobject_template SET ScriptName='' WHERE entry=204428;
--   UPDATE gameobject SET phaseMask=191 WHERE guid IN (47147,47208);
--   DELETE FROM gameobject WHERE guid BETWEEN 15100013 AND 15100016;
--   DELETE FROM gameobject_template WHERE entry=800100;
--   DELETE FROM creature WHERE guid BETWEEN 15100013 AND 15100039;
--   UPDATE creature SET position_x=-962.076, position_y=2307.14, position_z=120.604, orientation=3.09623, unit_flags=0, spawntimesecs=60 WHERE guid=149789;
--   DELETE FROM creature_text WHERE comment='Endgame';

UPDATE creature_template SET npcflag=npcflag|1, AIName='', ScriptName='npc_hippogryph_endgame' WHERE entry=43747;
UPDATE creature_template SET VehicleId=641, AIName='', ScriptName='npc_hippogryph' WHERE entry=43751;
UPDATE creature_template SET VehicleId=983, AIName='', ScriptName='npc_wyvern_endgame' WHERE entry=43713;
UPDATE creature_template SET AIName='', ScriptName='npc_tobias_mistmantle_endgame' WHERE entry=43749;
UPDATE creature_template SET AIName='', ScriptName='npc_lorna_crowley_endgame' WHERE entry=43566;
DELETE FROM smart_scripts WHERE entryorguid IN (43713,43751) AND source_type=0;

-- Lorna Crowley (quest giver) asks Tobias for a waiting line on accept (MoP 5.4.8 SmartAI).
UPDATE creature_template SET AIName='SmartAI' WHERE entry=43727 AND ScriptName='';
DELETE FROM smart_scripts WHERE entryorguid=43727 AND source_type=0;
INSERT INTO smart_scripts (entryorguid,source_type,id,link,Difficulties,event_type,event_phase_mask,event_chance,event_flags,event_param1,event_param2,event_param3,event_param4,event_param5,action_type,action_param1,action_param2,action_param3,action_param4,action_param5,action_param6,target_type,target_param1,target_param2,target_param3,target_param4,target_x,target_y,target_z,target_o,comment) VALUES
(43727,0,0,0,'',19,0,100,0,26706,0,0,0,0,1,0,0,0,0,0,0,19,43749,60,0,0,0,0,0,0,'Lorna Crowley - On Quest 26706 Accept - Tobias Mistmantle says a waiting line');

-- Static gunship + Incendiary Explosives in the furnace room
DELETE FROM gameobject_template WHERE entry=800100;
INSERT INTO gameobject_template (entry,type,displayId,name,IconName,castBarCaption,unk1,size,AIName,ScriptName,VerifiedBuild) VALUES
(800100,5,8253,'Orc Gunship','','','',1,'','',0);
DELETE FROM gameobject WHERE guid BETWEEN 15100013 AND 15100016;
INSERT INTO gameobject (guid,id,map,zoneId,areaId,spawnMask,phaseMask,PhaseId,position_x,position_y,position_z,orientation,rotation0,rotation1,rotation2,rotation3,spawntimesecs,animprogress,state) VALUES
(15100013,800100,654,4714,4714,1,4194304,'',-1465.76,3251.48,93.84,2.14335,0,0,0.878003,0.478655,7200,255,1),
(15100014,204458,654,4714,4714,1,4194304,'',-1494.8164,3296.5706,104.2867,2.14335,0,0,0.878003,0.478655,7200,255,1),
(15100015,204458,654,4714,4714,1,4194304,'',-1493.0065,3297.7837,104.2948,2.14335,0,0,0.878003,0.478655,7200,255,1),
(15100016,204458,654,4714,4714,1,4194304,'',-1496.3229,3294.9650,104.2769,2.14335,0,0,0.878003,0.478655,7200,255,1);

-- Top-deck ropes: visible in the 26706 phase, click = down to the rafters
UPDATE gameobject SET phaseMask=191|4194304 WHERE guid IN (47147,47208) AND id=204428;
UPDATE gameobject_template SET ScriptName='go_gilneas_gunship_rope' WHERE entry=204428;

-- Korm Bonegrind to the furnace room (ShatterCore 9000554)
UPDATE creature SET position_x=-1436.3203, position_y=3229.6905, position_z=105.4304, orientation=3.18799, MovementType=0, spawndist=0, unit_flags=768, spawntimesecs=120 WHERE guid=149789 AND id=43567;

-- Deck crew missing here (Pandaria world_548 positions)
DELETE FROM creature WHERE guid BETWEEN 15100013 AND 15100039;
INSERT INTO creature (guid,id,map,zoneId,areaId,spawnMask,phaseMask,PhaseId,modelid,equipment_id,position_x,position_y,position_z,orientation,spawntimesecs,spawndist,currentwaypoint,curhealth,curmana,MovementType) VALUES
(15100013,43566,654,4714,4714,1,4194304,'',0,0,-1469.53,3257.18,178.637,2.14335,120,0,0,0,0,0), -- Pandaria 223334
(15100014,42141,654,4714,4714,1,4194304,'',0,0,-1450.46,3274.05,183.789,0.101316,120,0,0,0,0,0), -- Pandaria 223312
(15100015,42141,654,4714,4714,1,4194304,'',0,0,-1493.51,3249.3,183.778,5.79109,120,0,0,0,0,0), -- Pandaria 223313
(15100016,42141,654,4714,4714,1,4194304,'',0,0,-1474.49,3248.86,178.72,5.00569,120,0,0,0,0,0), -- Pandaria 223315
(15100017,42141,654,4714,4714,1,4194304,'',0,0,-1459.93,3260.24,179.101,5.00569,120,0,0,0,0,0), -- Pandaria 223316
(15100018,42141,654,4714,4714,1,4194304,'',0,0,-1487.04,3237.9,183.829,5.00569,120,0,0,0,0,0), -- Pandaria 223318
(15100019,42141,654,4714,4714,1,4194304,'',0,0,-1480.53,3283.47,104.216,5.00569,120,0,0,0,0,0), -- Pandaria 223319
(15100020,42141,654,4714,4714,1,4194304,'',0,0,-1497.27,3256.49,129.571,2.14335,120,0,0,0,0,0), -- Pandaria 223320
(15100021,42141,654,4714,4714,1,4194304,'',0,0,-1472.57,3232.76,103.475,2.14335,120,0,0,0,0,0), -- Pandaria 223321
(15100022,42141,654,4714,4714,1,4194304,'',0,0,-1483.17,3243.47,103.081,2.14335,120,0,0,0,0,0), -- Pandaria 223322
(15100023,42141,654,4714,4714,1,4194304,'',0,0,-1458.74,3273.7,103.502,2.14335,120,0,0,0,0,0), -- Pandaria 223323
(15100024,42141,654,4714,4714,1,4194304,'',0,0,-1490.18,3278.72,104.102,5.63401,120,0,0,0,0,0), -- Pandaria 223324
(15100025,42141,654,4714,4714,1,4194304,'',0,0,-1447.29,3209.93,106.266,2.14335,120,0,0,0,0,0), -- Pandaria 223325
(15100026,42141,654,4714,4714,1,4194304,'',0,0,-1455.52,3237.28,100.673,2.14335,120,0,0,0,0,0), -- Pandaria 223326
(15100027,42141,654,4714,4714,1,4194304,'',0,0,-1443.07,3252.09,103.442,2.14335,120,0,0,0,0,0), -- Pandaria 223327
(15100028,42141,654,4714,4714,1,4194304,'',0,0,-1459.69,3282.16,129.533,2.14335,120,0,0,0,0,0), -- Pandaria 223328
(15100029,42141,654,4714,4714,1,4194304,'',0,0,-1483.85,3237.61,128.319,2.14335,120,0,0,0,0,0), -- Pandaria 223329
(15100030,42141,654,4714,4714,1,4194304,'',0,0,-1472.57,3236.51,127.826,2.14335,120,0,0,0,0,0), -- Pandaria 223330
(15100031,42141,654,4714,4714,1,4194304,'',0,0,-1446.6,3249.2,127.773,2.14335,120,0,0,0,0,0), -- Pandaria 223331
(15100032,43651,654,4714,4714,1,4194304,'',0,0,-1471.44,3252.87,178.637,2.19571,120,0,0,0,0,0), -- Pandaria 223338
(15100033,43651,654,4714,4714,1,4194304,'',0,0,-1436.34,3255.14,183.869,2.19571,120,0,0,0,0,0), -- Pandaria 223339
(15100034,43703,654,4714,4714,1,4194304,'',0,0,-1448.75,3274.17,183.791,3.67924,120,0,0,0,0,0), -- Pandaria 223307
(15100035,43703,654,4714,4714,1,4194304,'',0,0,-1492.13,3247.8,183.788,0.659822,120,0,0,0,0,0), -- Pandaria 223308
(15100036,43703,654,4714,4714,1,4194304,'',0,0,-1469.15,3249.14,178.637,2.14335,120,0,0,0,0,0), -- Pandaria 223335
(15100037,43767,654,4714,4714,1,4194304,'',0,0,-1492.48,3297.94,124.019,4.90097,120,0,0,0,0,0), -- Pandaria 223310
(15100038,43791,654,4714,4714,1,4194304,'',0,0,-1499.84,3248.22,103.942,0.450382,120,0,0,0,0,0), -- Pandaria 220393
(15100039,43791,654,4714,4714,1,4194304,'',0,0,-1442.63,3269.33,103.259,3.67924,120,0,0,0,0,0); -- Pandaria 220394

DELETE FROM creature_text WHERE comment='Endgame';
DELETE FROM creature_text WHERE CreatureID=43749 AND GroupID IN (0,1,2);
DELETE FROM creature_text WHERE CreatureID=43566 AND GroupID BETWEEN 10 AND 17;
DELETE FROM creature_text WHERE CreatureID=43767 AND GroupID=0;
INSERT INTO creature_text (CreatureID,GroupID,ID,Text,Type,Language,Probability,Emote,Duration,Sound,BroadcastTextID,comment) VALUES
(43749,0,0,'We must wait for the right time to strike!',12,0,100,0,0,0,43815,'Endgame'),
(43749,0,1,'We must bide our time.  They won''t know what hit them.',12,0,100,0,0,0,43816,'Endgame'),
(43749,0,2,'We''ll set flight once everyone is ready.',12,0,100,0,0,0,43837,'Endgame'),
(43749,0,3,'Patience, friends.  We will strike soon.',12,0,100,0,0,0,43838,'Endgame'),
(43749,0,4,'Hold your horses, friend.  We''ll hit them when we''re all ready.',12,0,100,0,0,0,43839,'Endgame'),
(43749,0,5,'Let''s give everyone time to gather.  We''ll need a handful of people to come with us.',12,0,100,0,0,0,43840,'Endgame'),
(43749,1,0,'Hop on a hippogryph, now''s our chance!',12,0,100,0,0,16419,43814,'Endgame'),
(43749,2,0,'Time to go!',12,0,100,0,0,0,43813,'Endgame'),
(43566,10,0,'Secure the rafters!',14,0,100,0,0,19688,43697,'Endgame'),
(43566,11,0,'I want two sharpshooters to stay behind and cover the deck.  Everyone else, use the ropes to rappel down.  Let''s give them hell!',14,0,100,0,0,19689,43698,'Endgame'),
(43566,12,0,'Hands up, greenskins!  My men will give you your new bearing.  You try anything funny and we''ll fill you with lead.',14,0,100,0,0,19690,43817,'Endgame'),
(43566,13,0,'The rest of you, follow me downstairs!',14,0,100,0,0,19691,43818,'Endgame'),
(43566,14,0,'We''ve got the explosives  in the furnace room.  Just hold them off now!',12,0,100,0,0,19692,43699,'Endgame'),
(43566,15,0,'That''s... one big orc.',12,0,100,0,0,19693,44221,'Endgame'),
(43566,16,0,'It''s about to blow, jump on the Wyverns!',14,0,100,0,0,19694,44222,'Endgame'),
(43566,17,0,'Attack!',14,0,100,0,0,0,0,'Endgame'),
(43767,0,0,'Dabu?',12,1,100,0,0,0,0,'Endgame');

-- 24904 The Battle for Gilneas City: gaps found against a retail run (8.1.2 video).
-- 1) The battle content of Gilneas City stood in phase 65536, which no spell_area aura grants, so nobody saw it:
--    Forsaken Crossbowman 38210, Vile Abomination 38420, Gorerot 38331, Damaged Catapult 38377 and 38348/38464.
--    They move to the battle phase 262144 (69485, from 24676), where the Forsaken Infantry 38192 already stands.
UPDATE `creature` SET `phaseMask` = 262144 WHERE `map` = 654 AND `phaseMask` = 65536 AND `id` IN (38210, 38348, 38377, 38331, 38420, 38464);

-- 2) Gorerot: script (Smash 71774, Thunderclap 8078); his yell in a new group, group 0 holds EN+DE sniffed rows.
UPDATE `creature_template` SET `AIName` = '', `ScriptName` = 'npc_gorerot' WHERE `entry` = 38331;
DELETE FROM `creature_text` WHERE `CreatureID` = 38331 AND `GroupID` = 1;
INSERT INTO `creature_text` (`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Language`,`Probability`,`Emote`,`Duration`,`Sound`,`BroadcastTextID`,`comment`) VALUES
(38331, 1, 0, 'Gorerot crush puny worgen!!', 14, 0, 100, 0, 0, 0, 38251, 'Gorerot - Battle for Gilneas City');

-- 3) Prince Liam: battle shouts while the army fights at a checkpoint (BT 38494 / 38493).
DELETE FROM `creature_text` WHERE `CreatureID` = 38218 AND `GroupID` = 35;
INSERT INTO `creature_text` (`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Language`,`Probability`,`Emote`,`Duration`,`Sound`,`BroadcastTextID`,`comment`) VALUES
(38218, 35, 0, 'Your time is up, Forsaken scum!', 12, 0, 100, 0, 0, 0, 38494, 'Prince Liam Greymane - Battle for Gilneas City'),
(38218, 35, 1, 'Gilneas will prevail!', 12, 0, 100, 0, 0, 0, 38493, 'Prince Liam Greymane - Battle for Gilneas City');

-- Duskhaven phase 4096 (spell 68481) was only cast once by King Genn Greymane 36332 when 14375 Last Chance at
-- Humanity is turned in (npc_king_genn_greymane_c2). The aura does not survive a relog or server restart, and the
-- only spell_area row (area -654, autocast 0) never applies it, so after a relog Duskhaven lost its 4096 NPCs and
-- objects, e.g. the Crate of Mandrake Essence 196394 that ends 14320 In Need of Ingredients.
-- Keep it in Gilneas (zone 4714) from 14375 rewarded until 14321 Invasion is rewarded (phase 8192 takes over).
DELETE FROM `spell_area` WHERE `spell` = 68481 AND `area` = 4714;
INSERT INTO `spell_area` (`spell`,`area`,`quest_start`,`quest_end`,`aura_spell`,`racemask`,`classmask`,`active_event`,`gender`,`autocast`,`quest_start_status`,`quest_end_status`) VALUES
(68481, 4714, 14375, 14321, 0, 0, 0, 0, 2, 1, 64, 11);

-- Slain Watchman 36205 (Duskhaven, gives 14321 Invasion) stood upright with his sword; in retail he lies dead
-- on the ground and players take the quest from his body. Stand state 7 = dead.
DELETE FROM `creature_template_addon` WHERE `entry` = 36205;
INSERT INTO `creature_template_addon` (`entry`,`path_id`,`mount`,`bytes1`,`bytes2`,`emote`,`auras`) VALUES
(36205, 0, 0, 7, 1, 0, '');

-- 14348 You Can't Take 'Em Alone: the Horrid Abomination 36231 got the credit from SmartAI the moment the keg hit
-- and then kept walking with the keg on its head - no explosion. Now npc_gilneas_horrid_abomination: it stops,
-- explodes after 3 s (68560), gives the credit and despawns.
UPDATE `creature_template` SET `AIName` = '', `ScriptName` = 'npc_gilneas_horrid_abomination' WHERE `entry` = 36231;
DELETE FROM `smart_scripts` WHERE `entryorguid` = 36231 AND `source_type` = 0;

-- Gilnean Crow 50260 (83 spawns, Gilneas only) sat on the ground with the flying animation: bytes1 0x03000001 =
-- stand state 1 (sit) + anim tier 3 (fly), and CanFly in creature_template_movement. Keep them sitting.
UPDATE `creature_template_addon` SET `bytes1` = 1 WHERE `entry` = 50260;
UPDATE `creature_template_movement` SET `Flight` = 0 WHERE `CreatureId` = 50260;

-- Gilneas trainers all had the priest trainer menu 4466 ("I seek more training in the priestly ways."), including
-- Jack "All-Trades" Derrington, the profession trainer. Give each the menu of its own class (menus used by the same
-- class trainers elsewhere); the priest trainer 44468 keeps 4466.
UPDATE `creature_template` SET `gossip_menu_id` = 7262  WHERE `entry` = 44461;          -- hunter
UPDATE `creature_template` SET `gossip_menu_id` = 12050 WHERE `entry` = 44464;          -- rogue
UPDATE `creature_template` SET `gossip_menu_id` = 7264  WHERE `entry` IN (36631, 44465); -- mage
UPDATE `creature_template` SET `gossip_menu_id` = 2383  WHERE `entry` IN (36652, 44469); -- warlock
UPDATE `creature_template` SET `gossip_menu_id` = 7690  WHERE `entry` = 50247;          -- Jack "All-Trades" Derrington, professions

-- The rest of the Gilneas class trainers (other phases of map 654) also had the priest trainer menu 4466.
-- Same fix as 2026_11_15_36: each gets a menu of its own class.
UPDATE `creature_template` SET `gossip_menu_id` = 7263  WHERE `entry` = 35839;                -- warrior
UPDATE `creature_template` SET `gossip_menu_id` = 7262  WHERE `entry` IN (35874, 38467, 38798); -- hunter
UPDATE `creature_template` SET `gossip_menu_id` = 12050 WHERE `entry` IN (35871, 38796);        -- rogue
UPDATE `creature_template` SET `gossip_menu_id` = 7264  WHERE `entry` IN (35872, 38465, 38794); -- mage
UPDATE `creature_template` SET `gossip_menu_id` = 2383  WHERE `entry` IN (35869, 38797);        -- warlock
UPDATE `creature_template` SET `gossip_menu_id` = 3926  WHERE `entry` IN (35873, 36628);        -- druid

-- 14368 Save the Children!: the children kept npcflag 1 (gossip), so a right click opened an empty "Hello, <name>"
-- window instead of the spellclick that saves them (npc_gilneas_children adds the spellclick flag on reset, but
-- the client picks gossip first). Spellclick only, as in retail. James 36289 was also spawned twice 5 yd apart.
UPDATE `creature_template` SET `npcflag` = 16777216 WHERE `entry` IN (36287, 36288, 36289);
DELETE FROM `creature` WHERE `guid` = 149156 AND `id` = 36289;
DELETE FROM `creature_addon` WHERE `guid` = 149156;

-- Same bug as the children of 14368 (2026_11_15_38): these Gilneas spellclick NPCs kept npcflag 1 (gossip) with no
-- gossip menu, so a right click opened an empty "Hello, <name>" window instead of the spellclick.
--   36440 Drowning Watchman (14395 Gasping for Breath, spellclick 68735)
--   36459 (spellclick 68743, Duskhaven phase 8192)
--   43747 Hippogryph (26706 Endgame, spellclick 81877)
UPDATE `creature_template` SET `npcflag` = 16777216 WHERE `entry` IN (36440, 36459, 43747) AND `npcflag` = 1;

-- Quest 14386 "Leader of the Pack" (Duskhaven, Gilneas): the Mastiff Whistle releases Attack Mastiffs 36409 to take down
-- Dark Ranger Thyala 36312 ("You don't want to engage her alone"). Broken: Thyala (elite, 5x health) kept hitting the
-- player while the mastiffs bit her, so the player died. Now every 2 s in combat she multiplies her threat on each
-- mastiff within 40 yd by 11 (SMART_ACTION_THREAT_SINGLE_PCT +1000%), so the pack holds her.
-- Revert: DELETE FROM smart_scripts WHERE entryorguid=36312 AND source_type=0 AND id=1;
DELETE FROM smart_scripts WHERE entryorguid=36312 AND source_type=0 AND id=1;
INSERT INTO smart_scripts (entryorguid,source_type,id,link,event_type,event_phase_mask,event_chance,event_flags,event_param1,event_param2,event_param3,event_param4,action_type,action_param1,action_param2,target_type,target_param1,target_param2,comment) VALUES
(36312,0,1,0,0,0,100,0,1000,1000,2000,2000,13,1000,0,11,36409,40,'Dark Ranger Thyala - IC - threat on Attack Mastiffs +1000%');

-- Quest 14401 "Grandma's Cat" (Gilneas): clicking Chance the Cat 36459 summons Lucius the Cruel 36461, who drops the
-- quest item Chance 49281.
-- Broken by 2026_11_15_39 (npcflag 1 removed, spellclick only): the SmartAI summoned Lucius on GOSSIP_HELLO, which no
-- longer fires, so nothing happened on click. Now it reacts to the spellclick spell 68743 hitting the cat, once per 60 s
-- (the summon lives 60 s).
-- Revert: UPDATE smart_scripts SET event_type=64, event_param1=0, event_param3=0, event_param4=0 WHERE entryorguid=36459 AND source_type=0 AND id=0;
UPDATE smart_scripts SET event_type=8, event_param1=68743, event_param2=0, event_param3=60000, event_param4=60000
WHERE entryorguid=36459 AND source_type=0 AND id=0;

-- Gilneas, Duskhaven battle phase 8192 (spell 68482, quests 14321-14386): every spell_area row had quest_end 0, so the
-- phase was never removed. After 14386 "Leader of the Pack" the earthquake terrain swap (phase_definitions 4714/1,
-- condition: 14386 rewarded) floods the coast, but the battle spawns (Forsaken Footsoldier 36236, Forsaken Catapult
-- 36283, Forsaken Sailor 36396, invaders, abominations...) stayed visible, standing in the sea and hanging in the air.
-- 14396 "As the Land Shatters" ends with "The ocean... swallowed everything... the Forsaken... our men!".
-- Now the phase ends when 14386 is rewarded (quest_end_status 11 = none/complete/incomplete), the same switch as the
-- terrain swap and the post-earthquake phase 16384 (68483). Chance the Cat is moved to 16384 by the next update.
-- Revert: UPDATE spell_area SET quest_end=0 WHERE spell=68482;
UPDATE spell_area SET quest_end=14386, quest_end_status=11 WHERE spell=68482;

-- Greymane Manor stagecoach (quest 24438 "Exodus", Gilneas): two carriages stood one inside the other. The static
-- harness 38755 (guid 148584) carries a Stagecoach Carriage 44928 accessory in seat 2, and the static carriage spawn
-- 148523 (the one the Exodus gossip uses) stands on the same spot, so both showed, each with its own passengers.
-- Now the static harness keeps only its horses; the ride itself uses the summoned harness 43336, whose seat-2 carriage
-- is unchanged.
-- Revert:
--   INSERT INTO vehicle_template_accessory (EntryOrAura,accessory_entry,seat_id,offsetX,offsetY,offsetZ,offsetO,minion,description,summontype,summontimer)
--     VALUES (38755,44928,2,0,0,-0.0139,0,1,'38755 - 44928',8,0);
DELETE FROM vehicle_template_accessory WHERE EntryOrAura=38755 AND seat_id=2 AND accessory_entry=44928;

-- Chance the Cat 36459 (quest 14401 "Grandma's Cat", given by Grandma Wahl 36458 after the earthquake) was spawned
-- only in the Duskhaven battle phase 8192. Since 2026_11_15_43 ends that phase when 14386 is rewarded, the cat would
-- vanish before the quest is available. Move it to the post-earthquake phase 16384 (68483), where Grandma Wahl is.
-- Revert: UPDATE creature SET phaseMask=8192 WHERE guid=149276 AND id=36459;
UPDATE creature SET phaseMask=16384 WHERE guid=149276 AND id=36459;

-- Quest 14368 "Save the Children!" (Duskhaven, Gilneas): Cynthia 36287, Ashley 36288 and James 36289 stood in the
-- shared battle phase 8192, so a player who had already saved them and turned the quest in still saw them waiting.
-- They now get their own phase 2048 (spell 68480, an unused Gilneas phase aura from the 68480-68483 set; no other
-- spawn in zone 4714 uses 2048). The phase is on while 14368 is in the quest log (incomplete or complete,
-- quest_start_status 10) and ends when 14368 is rewarded; quest_end 14386 also drops it after the earthquake for a
-- player who never turned 14368 in. Trade-off: a player who has not taken 14368 does not see the children.
-- Revert: DELETE FROM spell_area WHERE spell=68480 AND area=4714; UPDATE creature SET phaseMask=8192 WHERE guid IN (149182,149149,148958);
DELETE FROM spell_area WHERE spell=68480 AND area=4714;
INSERT INTO spell_area (spell, area, quest_start, quest_end, aura_spell, racemask, classmask, active_event, gender, autocast, quest_start_status, quest_end_status) VALUES
(68480, 4714, 14368, 14386, 0, 0, 0, 0, 2, 1, 10, 11);
UPDATE creature SET phaseMask=2048 WHERE guid IN (149182,149149,148958) AND id IN (36287,36288,36289);

-- Gilneas, Tempest's Reach / Stormglen: 24677 "Flank the Forsaken" (King Genn Greymane 37876), 24674 "Slaves to No One"
-- (Marcus 37803) and 24675 "Last Meal" (Magda Whitewall 38143) had no previous quest. Their givers stand in the
-- post-earthquake phase 16384 from 14386 on, so the "!" showed on the map during Preparations / Too Close / Take Back
-- What's Ours, and Genn offered 24677 while 24592 "Betrayal at Tempest's Reach" (save him) was still in progress.
-- Wowhead storyline order: 24672 Onwards and Upwards -> 24592 Betrayal -> 24677 Flank -> 24575 Liberation Day
-- -> 24674 Slaves to No One / 24675 Last Meal (Stormglen, Lorna Crowley's camp, reached by 24677).
-- Revert: UPDATE quest_template_addon SET PrevQuestID=0 WHERE ID IN (24677,24674,24675);
UPDATE quest_template_addon SET PrevQuestID=24592 WHERE ID=24677;
UPDATE quest_template_addon SET PrevQuestID=24677 WHERE ID IN (24674,24675);

-- Gilneas 14395 "Gasping for Breath": quest_start_scripts gave one 36450 credit and marked the quest explored
-- on accept, so it completed at 1/4. Credit now only comes from carrying a watchman ashore (npc_drowning_watchman).
DELETE FROM `quest_start_scripts` WHERE `id`=14395;
UPDATE `quest_template_addon` SET `SpecialFlags`=`SpecialFlags`&~2 WHERE `ID`=14395;

-- Gilneas 24592: Tempest's Reach Watchmen 37716 (faction 16, hostile to all) stand next to Genn, Godfrey and Lord Hewell
-- and fight them. Keep them hostile to the player only.
UPDATE `creature_template` SET `unit_flags`=`unit_flags`|512 WHERE `entry`=37716; -- UNIT_FLAG_IMMUNE_TO_NPC

-- Gilneas 14404 "Not Quite Shipshape": each of the three parts has a single spawn with a 5 min respawn, so a group waits 5 min.
UPDATE `gameobject` SET `spawntimesecs`=30 WHERE `id` IN (196808,196809,196810);

-- Gilneas 26706 "Endgame" showed up right after 24677 "Flank the Forsaken"; it follows 24681 "They Have Allies, But So Do We".
UPDATE `quest_template_addon` SET `PrevQuestID`=24681 WHERE `ID`=26706;

-- Gilneas 24575 "Liberation Day": opening the Slave Shackles 201775 gave credit but the Enslaved Villager 37694 stayed put,
-- and 4 shackles had no villager at all. Opening the shackles now tells the villager next to it to thank the player and leave.
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=37694;
UPDATE `gameobject_template` SET `AIName`='SmartGameObjectAI' WHERE `entry`=201775;
DELETE FROM `smart_scripts` WHERE `entryorguid` IN (37694,201775) AND `source_type` IN (0,1);
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`link`,`event_type`,`event_phase_mask`,`event_chance`,`event_flags`,`event_param1`,`event_param2`,`event_param3`,`event_param4`,`action_type`,`action_param1`,`action_param2`,`action_param3`,`action_param4`,`action_param5`,`action_param6`,`target_type`,`target_param1`,`target_param2`,`target_param3`,`target_x`,`target_y`,`target_z`,`target_o`,`comment`) VALUES
(201775,1,0,0,70,0,100,0,0,0,0,0,45,1,1,0,0,0,0,19,37694,4,0,0,0,0,0,'Slave Shackles - On opened - Set data 1 1 on closest Enslaved Villager'),
(37694,0,0,1,38,0,100,0,1,1,0,0,1,0,0,0,0,0,0,1,0,0,0,0,0,0,0,'Enslaved Villager - On data 1 1 - Say line 0'),
(37694,0,1,0,61,0,100,0,0,0,0,0,41,3000,0,0,0,0,0,1,0,0,0,0,0,0,0,'Enslaved Villager - Linked - Despawn in 3 s');
-- new talk group 0 (group 3 holds mixed sniffed rows and stays untouched)
DELETE FROM `creature_text` WHERE `CreatureID`=37694 AND `GroupID`=0;
INSERT INTO `creature_text` (`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Language`,`Probability`,`Emote`,`Duration`,`Sound`,`BroadcastTextID`,`comment`) VALUES
(37694,0,0,'It''s true then?  Even those afflicted by the Curse are fighting the Forsaken!',12,0,100,0,0,0,37238,'Enslaved Villager - freed'),
(37694,0,1,'The Forsaken will pay for what they''ve done!',12,0,100,0,0,0,37239,'Enslaved Villager - freed');
-- shackles without a villager
DELETE FROM `gameobject` WHERE `guid` IN (47108,47110,47116,47119) AND `id`=201775;

-- Gilneas 24904 "The Battle for Gilneas City": quest_start_scripts held 140 duplicated rows (teleport to -1665,1614 + QUEST_EXPLORED).
-- Accepting the quest teleported the player ~70 times in one tick (endless loading screen) and completed it at once.
-- The battle is scripted in gilneas.cpp (Krennan Aranas 38553 / Prince Liam 38218) and gives credit 38854.
DELETE FROM `quest_start_scripts` WHERE `id`=24904;
UPDATE `quest_template_addon` SET `SpecialFlags`=`SpecialFlags`&~2 WHERE `ID`=24904;

-- Gilneas 24904 "The Battle for Gilneas City": lines used by the battle script had BroadcastTextID 0, so ruRU clients saw English.
UPDATE `creature_text` SET `BroadcastTextID`=37888 WHERE `CreatureID`=38218 AND `GroupID`=20 AND `ID`=0;
UPDATE `creature_text` SET `BroadcastTextID`=38495 WHERE `CreatureID`=38218 AND `GroupID`=27 AND `ID`=0;
UPDATE `creature_text` SET `BroadcastTextID`=38345 WHERE `CreatureID`=38218 AND `GroupID`=30 AND `ID`=0;
UPDATE `creature_text` SET `BroadcastTextID`=38360 WHERE `CreatureID`=38218 AND `GroupID`=31 AND `ID`=0;
UPDATE `creature_text` SET `BroadcastTextID`=38366 WHERE `CreatureID`=38469 AND `GroupID`=0 AND `ID`=0;
UPDATE `creature_text` SET `BroadcastTextID`=38368 WHERE `CreatureID`=38469 AND `GroupID`=1 AND `ID`=0;
UPDATE `creature_text` SET `BroadcastTextID`=38364 WHERE `CreatureID`=38470 AND `GroupID`=0 AND `ID`=0;

-- Gilneas 24904: Rapier of the Gilnean Patriots 50334 (on use 71388) said "wrong zone". Its only spell_area row allowed
-- Livery Outpost (4842) after 24904 was REWARDED, i.e. never during the battle. Allow it in Gilneas City and the
-- Gilneas zone while 24904 is incomplete or complete.
DELETE FROM `spell_area` WHERE `spell`=71388;
INSERT INTO `spell_area` (`spell`,`area`,`quest_start`,`quest_end`,`aura_spell`,`racemask`,`classmask`,`active_event`,`gender`,`autocast`,`quest_start_status`,`quest_end_status`) VALUES
(71388,4755,24904,0,0,0,0,0,2,0,10,0),
(71388,4714,24904,0,0,0,0,0,2,0,10,0);

-- Gilnean Militia 38221: script npc_gilnean_militia_battle (24904 army: no evade home, picks next Forsaken, holds aggro).
UPDATE `creature_template` SET `AIName` = '', `ScriptName` = 'npc_gilnean_militia_battle' WHERE `entry` = 38221;

-- 24904: the vehicle bar is built from creature_template.spell1..8; the cannon and the catapult had their spells
-- only in creature_template_spell, so the player saw an empty bar.
UPDATE `creature_template` SET `spell1` = 72013 WHERE `entry` = 38424; -- Emberstone Cannon -> Emberstone Cannon (missile 72009)
UPDATE `creature_template` SET `spell1` = 72051 WHERE `entry` = 38377; -- Damaged Catapult -> Fiery Boulder (triggers 72050)
-- Darius Crowley 38415: battle lines had no BroadcastTextID, so they were always English. Groups 3/4 left as they are.
UPDATE `creature_text` SET `BroadcastTextID` = 38662 WHERE `CreatureID` = 38415 AND `GroupID` = 0 AND `ID` = 0;
UPDATE `creature_text` SET `BroadcastTextID` = 38361 WHERE `CreatureID` = 38415 AND `GroupID` = 1 AND `ID` = 0;

-- 24904: Gorerot 38331 was level 83 (HpMulti 190 -> millions of HP); catapult boulders and level 10-13 players
-- missed/resisted and could not bring him down before Liam's 3 min cap. Same level as the other abominations.
UPDATE `creature_template` SET `minlevel` = 12, `maxlevel` = 12 WHERE `entry` = 38331;

-- 24904: Liam 38218 outran the players. Unit::UpdateSpeed re-applies the template speed_run (1.38571) on every
-- aura/combat change, so the script's SetSpeed(1.0) only held until the first buff. Player pace in the template.
UPDATE `creature_template` SET `speed_run` = 1 WHERE `entry` = 38218;

-- 14434 "Rut'theran Village" (last Gilneas quest) had no previous quest and showed up during the city battle.
-- It follows 26706 "Endgame".
UPDATE `quest_template_addon` SET `PrevQuestID` = 26706 WHERE `ID` = 14434;

-- 24904: Genn 38470, Darius 38415 and Lorna 38426 get a plain script; the default AI looped their sniffed timed
-- lines (e.g. Genn "LIAM!! NO!!!", Darius "He's too strong!" in EN/DE) in every fight. Liam's script makes them talk.
UPDATE `creature_template` SET `AIName` = '', `ScriptName` = 'npc_gilneas_battle_no_autotalk' WHERE `entry` IN (38470, 38415, 38426);

-- 24904: once the battle is won (complete or rewarded) the battle phase 262144 (aura 69485) ends and the
-- post-battle phase 524288 (aura 69486: Genn mourning Liam, Lorna for the turn-in and 24902) starts. Before, 69485
-- stayed on forever and the Forsaken at Greymane Court kept respawning after the credit, while 69486 only came
-- with 24903. spell_area quest_end_status lists the statuses that KEEP the aura: 9 = none|incomplete.
UPDATE `spell_area` SET `quest_end` = 24904, `quest_end_status` = 9 WHERE `spell` = 69485 AND `area` IN (4714, 4755) AND `quest_start` = 24676;
DELETE FROM `spell_area` WHERE `spell` = 69486 AND `area` IN (4714, 4755) AND `quest_start` = 24904;
INSERT INTO `spell_area` (`spell`, `area`, `quest_start`, `quest_end`, `aura_spell`, `racemask`, `classmask`, `active_event`, `gender`, `autocast`, `quest_start_status`, `quest_end_status`) VALUES
(69486, 4714, 24904, 0, 0, 0, 0, 0, 2, 1, 66, 0),
(69486, 4755, 24904, 0, 0, 0, 0, 0, 2, 1, 66, 0);

-- 24902 "The Hunt For Sylvanas": Tobias Mistmantle 38507 moves to the C++ script npc_tobias_mistmantle_hunt (same route,
-- waits for the player, slower leaps). His smart_scripts rows stay in the table but are no longer used.
UPDATE `creature_template` SET `AIName` = '', `ScriptName` = 'npc_tobias_mistmantle_hunt' WHERE `entry` = 38507;

-- Gilneas: aura 67789 (phase 1024) started at 14222 and never ended, so the fight in the Cathedral of Dawn
-- (Frenzied Stalker 35627 vs Northgate Rebel 41015) was still there during 24902 "The Hunt For Sylvanas". Phase 1024
-- only holds that fight and Genn/Godfrey/Krennan for 14375 "Last Chance at Humanity" (they start and end it), so it
-- ends once 14375 is rewarded. quest_end_status lists the statuses that KEEP the aura: 11 = none|complete|incomplete.
UPDATE `spell_area` SET `quest_end` = 14375, `quest_end_status` = 11 WHERE `spell` = 67789 AND `area` IN (4714, 4755) AND `quest_start` = 14222;

-- 24681 "They Have Allies, But So Do We": Orc Raider 37916, Orcish War Machine 37921, Wolfmaw Outrider 37938 evaded
-- out of the Glaive Thrower's reach and healed to full after every shot. The script keeps their health on evade and
-- turns off their regeneration. RegenHealth stays 1: with 0 the core spawns them at creature.curhealth (12).
UPDATE `creature_template` SET `AIName` = '', `ScriptName` = 'npc_gilneas_orc_invader', `RegenHealth` = 1 WHERE `entry` IN (37916, 37921, 37938);

-- 14434 "Rut'theran Village": the player stayed in Gilneas after the turn-in. Admiral Nightwind 36616 teleports him to
-- Rut'theran in C++ (npc_admiral_nightwind_gilneas, only on map 654); the end script keeps only the aura removal (its
-- teleport row was there 139 times). Reward spell 78107 binds the hearthstone and had no target position
-- ("Spell::EffectBind - unknown teleport coordinates for spell ID 78107"): Rut'theran Village.
UPDATE `creature_template` SET `AIName` = '', `ScriptName` = 'npc_admiral_nightwind_gilneas' WHERE `entry` = 36616;
DELETE FROM `quest_end_scripts` WHERE `id` = 14434 AND `command` = 6;
DELETE FROM `spell_target_position` WHERE `id` = 78107;
INSERT INTO `spell_target_position` (`id`, `target_map`, `target_position_x`, `target_position_y`, `target_position_z`, `target_orientation`) VALUES
(78107, 1, 8287.74, 983.735, 12.8264, 6.14469);

-- Gilneas 14098 "Evacuate the Merchant Square": every house showed two doors (Merchant Square Door 195327).
-- 14 doors sit at the Cata 4.3.4 positions (13 in phaseMask 170, 46908 in 171); 12 more phase-1 copies
-- (46909-46920) stand on top of them. Before 14222 Gilneas City gives phase 1 (phase_definitions 4755/1)
-- and 59073 the 170 bits, so both copies were visible. Drop the copies and give the 14 doors phase 1 too,
-- so each door is seen once in every phase where one was seen before.
DELETE FROM `gameobject` WHERE `id`=195327 AND `guid` BETWEEN 46909 AND 46920 AND `phaseMask`=1;
UPDATE `gameobject` SET `phaseMask`=171 WHERE `id`=195327 AND `guid` IN (46908,46922,46923,46924,46925,46926,46927,46928,46929,46930,46931,46934,46935,47149);

-- 26706 "Endgame": the 7.3.5 client crashed (ERROR #132, null read) while flying the hippogryph towards the static
-- Horde gunship. GO 800100 used display 8253 (the transport WMO, FileDataID 115250) as a generic type 5 object; WMO
-- models are shown through type 14 MAP_OBJECT (the 393 building templates already use it). Revert: type=5.
UPDATE `gameobject_template` SET `type`=14 WHERE `entry`=800100 AND `type`=5;

-- 24438 "Exodus": clicking the Stagecoach Harness (38755 static, 43336 summoned) ran 46598 Ride Vehicle Hardcoded and
-- seated the player in the harness' free carriage seat 2 between the horses (the static harness lost its carriage
-- accessory in 2026_11_15_43). 72767 on 38755 summoned a ride for anyone, without the quest. The ride starts from the
-- carriage 44928 gossip (npc_stagecoach_carriage_exodus), so the harnesses are not clickable.
-- Revert: INSERT INTO npc_spellclick_spells VALUES (38755,46598,1,0,1),(38755,72767,1,0,1),(43336,46598,1,0,1);
DELETE FROM `npc_spellclick_spells` WHERE `npc_entry` IN (38755,43336) AND `spell_id` IN (46598,72767);

-- 26706 "Endgame": the client draws the parked gunship 204423 about 15 yd along the hull and 44 yd above the place
-- the server keeps it at, so everything spawned in world coordinates (2026_11_18_13) showed up one deck off: Lorna on
-- the main-deck dome instead of the balcony, Korm under the keel, fights out of range. Players were fine: they ride
-- the transport in its own frame.
-- The scene now rides the transport too, as on retail (203428 carries it on its spawn map 749): 204423 gets the
-- same spawn map and the 67 creatures and 5 ropes move to map 749 with transport-local coordinates (the values match
-- the Cata 4.3.4 passengers: Lorna 6.84 0.08 84.80, Korm -34.26 -12.94 11.59).
-- Revert: UPDATE gameobject_template SET Data6=0 WHERE entry=204423; then the world positions:
--   UPDATE `creature` SET `map`=654,`position_x`=-1411.26,`position_y`=3195.71,`position_z`=63.1322,`orientation`=3.2379 WHERE `guid`=149789 AND `id`=43567;
--   UPDATE `creature` SET `map`=654,`position_x`=-1436.02,`position_y`=3235.53,`position_z`=86.4282,`orientation`=2.19326 WHERE `guid`=149790 AND `id`=43793;
--   UPDATE `creature` SET `map`=654,`position_x`=-1433.61,`position_y`=3234.31,`position_z`=86.3742,`orientation`=2.19326 WHERE `guid`=149791 AND `id`=43793;
--   UPDATE `creature` SET `map`=654,`position_x`=-1436.08,`position_y`=3230.25,`position_z`=86.1952,`orientation`=2.19326 WHERE `guid`=149792 AND `id`=43793;
--   UPDATE `creature` SET `map`=654,`position_x`=-1461.71,`position_y`=3198.48,`position_z`=141.54,`orientation`=2.24562 WHERE `guid`=149793 AND `id`=43651;
--   UPDATE `creature` SET `map`=654,`position_x`=-1432.51,`position_y`=3259.2,`position_z`=141.392,`orientation`=4.7938 WHERE `guid`=149794 AND `id`=43651;
--   UPDATE `creature` SET `map`=654,`position_x`=-1431.44,`position_y`=3233.4,`position_z`=86.4002,`orientation`=2.19326 WHERE `guid`=149795 AND `id`=43793;
--   UPDATE `creature` SET `map`=654,`position_x`=-1473.75,`position_y`=3259.4,`position_z`=81.7212,`orientation`=5.54429 WHERE `guid`=149796 AND `id`=43764;
--   UPDATE `creature` SET `map`=654,`position_x`=-1460.2,`position_y`=3217.05,`position_z`=86.3162,`orientation`=2.19326 WHERE `guid`=149797 AND `id`=43793;
--   UPDATE `creature` SET `map`=654,`position_x`=-1459.8,`position_y`=3219.45,`position_z`=86.3212,`orientation`=2.19326 WHERE `guid`=149798 AND `id`=43793;
--   UPDATE `creature` SET `map`=654,`position_x`=-1463.19,`position_y`=3218.95,`position_z`=86.5532,`orientation`=2.19326 WHERE `guid`=149799 AND `id`=43793;
--   UPDATE `creature` SET `map`=654,`position_x`=-1450.83,`position_y`=3220.81,`position_z`=136.339,`orientation`=2.19326 WHERE `guid`=149800 AND `id`=43793;
--   UPDATE `creature` SET `map`=654,`position_x`=-1456.97,`position_y`=3238.8,`position_z`=83.7802,`orientation`=2.19326 WHERE `guid`=149801 AND `id`=43793;
--   UPDATE `creature` SET `map`=654,`position_x`=-1458.11,`position_y`=3216.21,`position_z`=86.2062,`orientation`=2.19326 WHERE `guid`=149802 AND `id`=43793;
--   UPDATE `creature` SET `map`=654,`position_x`=-1443.91,`position_y`=3225.42,`position_z`=136.339,`orientation`=2.19326 WHERE `guid`=149803 AND `id`=43793;
--   UPDATE `creature` SET `map`=654,`position_x`=-1461.64,`position_y`=3214.79,`position_z`=86.3762,`orientation`=2.19326 WHERE `guid`=149804 AND `id`=43793;
--   UPDATE `creature` SET `map`=654,`position_x`=-1460.13,`position_y`=3189.47,`position_z`=61.4832,`orientation`=0.65737 WHERE `guid`=149805 AND `id`=43791;
--   UPDATE `creature` SET `map`=654,`position_x`=-1434.67,`position_y`=3258.81,`position_z`=141.388,`orientation`=0.48284 WHERE `guid`=149806 AND `id`=42141;
--   UPDATE `creature` SET `map`=654,`position_x`=-1440.79,`position_y`=3221.65,`position_z`=136.339,`orientation`=2.19326 WHERE `guid`=149807 AND `id`=43651;
--   UPDATE `creature` SET `map`=654,`position_x`=-1437.19,`position_y`=3233.48,`position_z`=86.2942,`orientation`=2.19326 WHERE `guid`=149808 AND `id`=43793;
--   UPDATE `creature` SET `map`=654,`position_x`=-1433.84,`position_y`=3236.62,`position_z`=86.5162,`orientation`=2.19326 WHERE `guid`=149809 AND `id`=43793;
--   UPDATE `creature` SET `map`=654,`position_x`=-1433.05,`position_y`=3231.36,`position_z`=86.2982,`orientation`=2.19326 WHERE `guid`=149810 AND `id`=43793;
--   UPDATE `creature` SET `map`=654,`position_x`=-1460,`position_y`=3200.36,`position_z`=141.536,`orientation`=3.88623 WHERE `guid`=149811 AND `id`=42141;
--   UPDATE `creature` SET `map`=654,`position_x`=-1406.82,`position_y`=3204.89,`position_z`=85.5612,`orientation`=1.4303 WHERE `guid`=149812 AND `id`=42141;
--   UPDATE `creature` SET `map`=654,`position_x`=-1414.64,`position_y`=3224.82,`position_z`=141.559,`orientation`=5.0556 WHERE `guid`=149813 AND `id`=42141;
--   UPDATE `creature` SET `map`=654,`position_x`=-1437.74,`position_y`=3218.04,`position_z`=136.339,`orientation`=2.19326 WHERE `guid`=149814 AND `id`=43703;
--   UPDATE `creature` SET `map`=654,`position_x`=-1419.78,`position_y`=3172.71,`position_z`=87.0092,`orientation`=5.35231 WHERE `guid`=149815 AND `id`=43718;
--   UPDATE `creature` SET `map`=654,`position_x`=-1501.38,`position_y`=3214.59,`position_z`=157.215,`orientation`=5.35231 WHERE `guid`=149816 AND `id`=43718;
--   UPDATE `creature` SET `map`=654,`position_x`=-1421.65,`position_y`=3184.52,`position_z`=94.4282,`orientation`=5.35231 WHERE `guid`=149817 AND `id`=43718;
--   UPDATE `creature` SET `map`=654,`position_x`=-1446.99,`position_y`=3209.33,`position_z`=57.3131,`orientation`=5.35231 WHERE `guid`=149818 AND `id`=43718;
--   UPDATE `creature` SET `map`=654,`position_x`=-1454.58,`position_y`=3171.23,`position_z`=84.3892,`orientation`=5.35231 WHERE `guid`=149819 AND `id`=43718;
--   UPDATE `creature` SET `map`=654,`position_x`=-1454.22,`position_y`=3233.8,`position_z`=61.2032,`orientation`=5.35231 WHERE `guid`=149820 AND `id`=43718;
--   UPDATE `creature` SET `map`=654,`position_x`=-1462.51,`position_y`=3230.62,`position_z`=58.8952,`orientation`=5.35231 WHERE `guid`=149821 AND `id`=43718;
--   UPDATE `creature` SET `map`=654,`position_x`=-1523.1,`position_y`=3211.27,`position_z`=143.704,`orientation`=5.35231 WHERE `guid`=149822 AND `id`=43718;
--   UPDATE `creature` SET `map`=654,`position_x`=-1452.45,`position_y`=3261.24,`position_z`=91.4312,`orientation`=5.35231 WHERE `guid`=149823 AND `id`=43718;
--   UPDATE `creature` SET `map`=654,`position_x`=-1458.68,`position_y`=3179.59,`position_z`=146.472,`orientation`=5.35231 WHERE `guid`=149824 AND `id`=43718;
--   UPDATE `creature` SET `map`=654,`position_x`=-1443.7,`position_y`=3223.92,`position_z`=86.0602,`orientation`=5.35231 WHERE `guid`=149825 AND `id`=43718;
--   UPDATE `creature` SET `map`=654,`position_x`=-1498.97,`position_y`=3166.62,`position_z`=149.075,`orientation`=5.35231 WHERE `guid`=149826 AND `id`=43718;
--   UPDATE `creature` SET `map`=654,`position_x`=-1455.15,`position_y`=3218.94,`position_z`=57.7102,`orientation`=5.35231 WHERE `guid`=149827 AND `id`=43718;
--   UPDATE `creature` SET `map`=654,`position_x`=-1411.22,`position_y`=3153.19,`position_z`=94.6342,`orientation`=5.35231 WHERE `guid`=149828 AND `id`=43718;
--   UPDATE `creature` SET `map`=654,`position_x`=-1445.8,`position_y`=3221.51,`position_z`=136.339,`orientation`=2.19326 WHERE `guid`=15100013 AND `id`=43566;
--   UPDATE `creature` SET `map`=654,`position_x`=-1427.6,`position_y`=3239.31,`position_z`=141.491,`orientation`=0.15123 WHERE `guid`=15100014 AND `id`=42141;
--   UPDATE `creature` SET `map`=654,`position_x`=-1469.36,`position_y`=3212.44,`position_z`=141.48,`orientation`=5.841 WHERE `guid`=15100015 AND `id`=42141;
--   UPDATE `creature` SET `map`=654,`position_x`=-1450.34,`position_y`=3212.95,`position_z`=136.422,`orientation`=5.0556 WHERE `guid`=15100016 AND `id`=42141;
--   UPDATE `creature` SET `map`=654,`position_x`=-1436.37,`position_y`=3225.04,`position_z`=136.803,`orientation`=5.0556 WHERE `guid`=15100017 AND `id`=42141;
--   UPDATE `creature` SET `map`=654,`position_x`=-1462.33,`position_y`=3201.38,`position_z`=141.531,`orientation`=5.0556 WHERE `guid`=15100018 AND `id`=42141;
--   UPDATE `creature` SET `map`=654,`position_x`=-1458.1,`position_y`=3247.22,`position_z`=61.9182,`orientation`=5.0556 WHERE `guid`=15100019 AND `id`=42141;
--   UPDATE `creature` SET `map`=654,`position_x`=-1473.48,`position_y`=3219.44,`position_z`=87.2732,`orientation`=2.19326 WHERE `guid`=15100020 AND `id`=42141;
--   UPDATE `creature` SET `map`=654,`position_x`=-1447.62,`position_y`=3196.97,`position_z`=61.1772,`orientation`=2.19326 WHERE `guid`=15100021 AND `id`=42141;
--   UPDATE `creature` SET `map`=654,`position_x`=-1458.74,`position_y`=3207.14,`position_z`=60.7832,`orientation`=2.19326 WHERE `guid`=15100022 AND `id`=42141;
--   UPDATE `creature` SET `map`=654,`position_x`=-1435.85,`position_y`=3238.55,`position_z`=61.2042,`orientation`=2.19326 WHERE `guid`=15100023 AND `id`=42141;
--   UPDATE `creature` SET `map`=654,`position_x`=-1467.5,`position_y`=3241.99,`position_z`=61.8042,`orientation`=5.68392 WHERE `guid`=15100024 AND `id`=42141;
--   UPDATE `creature` SET `map`=654,`position_x`=-1421.23,`position_y`=3175.43,`position_z`=63.9682,`orientation`=2.19326 WHERE `guid`=15100025 AND `id`=42141;
--   UPDATE `creature` SET `map`=654,`position_x`=-1430.82,`position_y`=3202.33,`position_z`=58.3752,`orientation`=2.19326 WHERE `guid`=15100026 AND `id`=42141;
--   UPDATE `creature` SET `map`=654,`position_x`=-1419.12,`position_y`=3217.75,`position_z`=61.1442,`orientation`=2.19326 WHERE `guid`=15100027 AND `id`=42141;
--   UPDATE `creature` SET `map`=654,`position_x`=-1437.22,`position_y`=3246.95,`position_z`=87.2352,`orientation`=2.19326 WHERE `guid`=15100028 AND `id`=42141;
--   UPDATE `creature` SET `map`=654,`position_x`=-1459.13,`position_y`=3201.25,`position_z`=86.0212,`orientation`=2.19326 WHERE `guid`=15100029 AND `id`=42141;
--   UPDATE `creature` SET `map`=654,`position_x`=-1447.81,`position_y`=3200.71,`position_z`=85.5282,`orientation`=2.19326 WHERE `guid`=15100030 AND `id`=42141;
--   UPDATE `creature` SET `map`=654,`position_x`=-1422.5,`position_y`=3214.68,`position_z`=85.4752,`orientation`=2.19326 WHERE `guid`=15100031 AND `id`=42141;
--   UPDATE `creature` SET `map`=654,`position_x`=-1447.5,`position_y`=3217.11,`position_z`=136.339,`orientation`=2.24562 WHERE `guid`=15100032 AND `id`=43651;
--   UPDATE `creature` SET `map`=654,`position_x`=-1412.55,`position_y`=3221.13,`position_z`=141.571,`orientation`=2.24562 WHERE `guid`=15100033 AND `id`=43651;
--   UPDATE `creature` SET `map`=654,`position_x`=-1425.9,`position_y`=3239.52,`position_z`=141.493,`orientation`=3.72915 WHERE `guid`=15100034 AND `id`=43703;
--   UPDATE `creature` SET `map`=654,`position_x`=-1467.91,`position_y`=3211.01,`position_z`=141.49,`orientation`=0.70973 WHERE `guid`=15100035 AND `id`=43703;
--   UPDATE `creature` SET `map`=654,`position_x`=-1445.02,`position_y`=3213.5,`position_z`=136.339,`orientation`=2.19326 WHERE `guid`=15100036 AND `id`=43703;
--   UPDATE `creature` SET `map`=654,`position_x`=-1470.76,`position_y`=3261.07,`position_z`=81.7212,`orientation`=4.95088 WHERE `guid`=15100037 AND `id`=43767;
--   UPDATE `creature` SET `map`=654,`position_x`=-1475.63,`position_y`=3211.05,`position_z`=61.6442,`orientation`=0.50029 WHERE `guid`=15100038 AND `id`=43791;
--   UPDATE `creature` SET `map`=654,`position_x`=-1419.54,`position_y`=3234.99,`position_z`=60.9612,`orientation`=3.72915 WHERE `guid`=15100039 AND `id`=43791;
--   UPDATE `gameobject` SET `map`=654,`position_x`=-1443.57,`position_y`=3225.09,`position_z`=136.256,`orientation`=2.19326 WHERE `guid`=47147 AND `id`=204428;
--   UPDATE `gameobject` SET `map`=654,`position_x`=-1450.85,`position_y`=3219.49,`position_z`=136.256,`orientation`=2.19326 WHERE `guid`=47208 AND `id`=204428;
--   UPDATE `gameobject` SET `map`=654,`position_x`=-1473.03,`position_y`=3259.59,`position_z`=61.9892,`orientation`=2.19326,`rotation2`=0.889674,`rotation3`=0.456597 WHERE `guid`=15100014 AND `id`=204458;
--   UPDATE `gameobject` SET `map`=654,`position_x`=-1471.28,`position_y`=3260.89,`position_z`=61.9972,`orientation`=2.19326,`rotation2`=0.889674,`rotation3`=0.456597 WHERE `guid`=15100015 AND `id`=204458;
--   UPDATE `gameobject` SET `map`=654,`position_x`=-1474.45,`position_y`=3257.92,`position_z`=61.9792,`orientation`=2.19326,`rotation2`=0.889674,`rotation3`=0.456597 WHERE `guid`=15100016 AND `id`=204458;

UPDATE `gameobject_template` SET `Data6`=749 WHERE `entry`=204423;

UPDATE `creature` SET `map`=749,`position_x`=-34.2680,`position_y`=-12.9425,`position_z`=11.5900,`orientation`=1.04464 WHERE `guid`=149789 AND `id`=43567;
UPDATE `creature` SET `map`=749,`position_x`=12.5195,`position_y`=-16.0430,`position_z`=34.8860,`orientation`=0.00000 WHERE `guid`=149790 AND `id`=43793;
UPDATE `creature` SET `map`=749,`position_x`=10.1232,`position_y`=-17.2897,`position_z`=34.8320,`orientation`=0.00000 WHERE `guid`=149791 AND `id`=43793;
UPDATE `creature` SET `map`=749,`position_x`=8.2648,`position_y`=-12.9158,`position_z`=34.6530,`orientation`=0.00000 WHERE `guid`=149792 AND `id`=43793;
UPDATE `creature` SET `map`=749,`position_x`=-2.6033,`position_y`=26.4303,`position_z`=89.9978,`orientation`=0.05236 WHERE `guid`=149793 AND `id`=43651;
UPDATE `creature` SET `map`=749,`position_x`=29.7036,`position_y`=-32.6952,`position_z`=89.8498,`orientation`=2.60054 WHERE `guid`=149794 AND `id`=43651;
UPDATE `creature` SET `map`=749,`position_x`=8.1187,`position_y`=-18.5221,`position_z`=34.8580,`orientation`=0.00000 WHERE `guid`=149795 AND `id`=43793;
UPDATE `creature` SET `map`=749,`position_x`=53.9106,`position_y`=0.6934,`position_z`=30.1790,`orientation`=3.35103 WHERE `guid`=149796 AND `id`=43764;
UPDATE `creature` SET `map`=749,`position_x`=11.6034,`position_y`=14.3764,`position_z`=34.7740,`orientation`=0.00000 WHERE `guid`=149797 AND `id`=43793;
UPDATE `creature` SET `map`=749,`position_x`=13.3201,`position_y`=12.6522,`position_z`=34.7790,`orientation`=0.00000 WHERE `guid`=149798 AND `id`=43793;
UPDATE `creature` SET `map`=749,`position_x`=14.8904,`position_y`=15.6979,`position_z`=35.0110,`orientation`=0.00000 WHERE `guid`=149799 AND `id`=43793;
UPDATE `creature` SET `map`=749,`position_x`=9.1952,`position_y`=4.5716,`position_z`=84.7968,`orientation`=0.00000 WHERE `guid`=149800 AND `id`=43793;
UPDATE `creature` SET `map`=749,`position_x`=27.3909,`position_y`=-0.9288,`position_z`=32.2380,`orientation`=0.00000 WHERE `guid`=149801 AND `id`=43793;
UPDATE `creature` SET `map`=749,`position_x`=9.7024,`position_y`=13.1682,`position_z`=34.6640,`orientation`=0.00000 WHERE `guid`=149802 AND `id`=43793;
UPDATE `creature` SET `map`=749,`position_x`=8.9059,`position_y`=-3.7383,`position_z`=84.7968,`orientation`=0.00000 WHERE `guid`=149803 AND `id`=43793;
UPDATE `creature` SET `map`=749,`position_x`=10.6069,`position_y`=16.8640,`position_z`=34.8340,`orientation`=0.00000 WHERE `guid`=149804 AND `id`=43793;
UPDATE `creature` SET `map`=749,`position_x`=-10.8446,`position_y`=30.3998,`position_z`=9.9410,`orientation`=4.74730 WHERE `guid`=149805 AND `id`=43791;
UPDATE `creature` SET `map`=749,`position_x`=30.6461,`position_y`=-30.7130,`position_z`=89.8458,`orientation`=4.57277 WHERE `guid`=149806 AND `id`=42141;
UPDATE `creature` SET `map`=749,`position_x`=4.0239,`position_y`=-4.0751,`position_z`=84.7968,`orientation`=0.00000 WHERE `guid`=149807 AND `id`=43651;
UPDATE `creature` SET `map`=749,`position_x`=11.5362,`position_y`=-13.8972,`position_z`=34.7520,`orientation`=0.00000 WHERE `guid`=149808 AND `id`=43793;
UPDATE `creature` SET `map`=749,`position_x`=12.1341,`position_y`=-18.4497,`position_z`=34.9740,`orientation`=0.00000 WHERE `guid`=149809 AND `id`=43793;
UPDATE `creature` SET `map`=749,`position_x`=7.4000,`position_y`=-16.0247,`position_z`=34.7560,`orientation`=0.00000 WHERE `guid`=149810 AND `id`=43793;
UPDATE `creature` SET `map`=749,`position_x`=-2.0729,`position_y`=23.9449,`position_z`=89.9938,`orientation`=1.69297 WHERE `guid`=149811 AND `id`=42141;
UPDATE `creature` SET `map`=749,`position_x`=-29.3985,`position_y`=-21.9021,`position_z`=34.0190,`orientation`=5.52023 WHERE `guid`=149812 AND `id`=42141;
UPDATE `creature` SET `map`=749,`position_x`=-8.6471,`position_y`=-27.1687,`position_z`=90.0168,`orientation`=2.86234 WHERE `guid`=149813 AND `id`=42141;
UPDATE `creature` SET `map`=749,`position_x`=-0.6873,`position_y`=-4.4483,`position_z`=84.7968,`orientation`=0.00000 WHERE `guid`=149814 AND `id`=43703;
UPDATE `creature` SET `map`=749,`position_x`=-47.9868,`position_y`=7.3894,`position_z`=35.4670,`orientation`=3.15905 WHERE `guid`=149815 AND `id`=43718;
UPDATE `creature` SET `map`=749,`position_x`=33.6144,`position_y`=49.2672,`position_z`=105.6728,`orientation`=3.15905 WHERE `guid`=149816 AND `id`=43718;
UPDATE `creature` SET `map`=749,`position_x`=-37.3015,`position_y`=2.0230,`position_z`=42.8860,`orientation`=3.15905 WHERE `guid`=149817 AND `id`=43718;
UPDATE `creature` SET `map`=749,`position_x`=-2.3706,`position_y`=8.1451,`position_z`=5.7709,`orientation`=3.15905 WHERE `guid`=149818 AND `id`=43718;
UPDATE `creature` SET `map`=749,`position_x`=-28.8994,`position_y`=36.5253,`position_z`=32.8470,`orientation`=3.15905 WHERE `guid`=149819 AND `id`=43718;
UPDATE `creature` SET `map`=749,`position_x`=21.7253,`position_y`=-0.2479,`position_z`=9.6610,`orientation`=3.15905 WHERE `guid`=149820 AND `id`=43718;
UPDATE `creature` SET `map`=749,`position_x`=23.9751,`position_y`=8.3414,`position_z`=7.3530,`orientation`=3.15905 WHERE `guid`=149821 AND `id`=43718;
UPDATE `creature` SET `map`=749,`position_x`=43.5806,`position_y`=68.8492,`position_z`=92.1618,`orientation`=3.15905 WHERE `guid`=149822 AND `id`=43718;
UPDATE `creature` SET `map`=749,`position_x`=42.9868,`position_y`=-17.6845,`position_z`=39.8890,`orientation`=3.15905 WHERE `guid`=149823 AND `id`=43718;
UPDATE `creature` SET `map`=749,`position_x`=-19.7170,`position_y`=34.9822,`position_z`=94.9298,`orientation`=3.15905 WHERE `guid`=149824 AND `id`=43718;
UPDATE `creature` SET `map`=749,`position_x`=7.5648,`position_y`=-3.0344,`position_z`=34.5180,`orientation`=3.15905 WHERE `guid`=149825 AND `id`=43718;
UPDATE `creature` SET `map`=749,`position_x`=-6.7637,`position_y`=75.2775,`position_z`=97.5328,`orientation`=3.15905 WHERE `guid`=149826 AND `id`=43718;
UPDATE `creature` SET `map`=749,`position_x`=10.1946,`position_y`=9.1717,`position_z`=6.1680,`orientation`=3.15905 WHERE `guid`=149827 AND `id`=43718;
UPDATE `creature` SET `map`=749,`position_x`=-68.8365,`position_y`=11.8158,`position_z`=43.0920,`orientation`=3.15905 WHERE `guid`=149828 AND `id`=43718;
UPDATE `creature` SET `map`=749,`position_x`=6.8312,`position_y`=0.0769,`position_z`=84.7968,`orientation`=0.00000 WHERE `guid`=15100013 AND `id`=43566;
UPDATE `creature` SET `map`=749,`position_x`=10.6814,`position_y`=-25.0877,`position_z`=89.9488,`orientation`=4.24116 WHERE `guid`=15100014 AND `id`=42141;
UPDATE `creature` SET `map`=749,`position_x`=13.1987,`position_y`=24.5062,`position_z`=89.9378,`orientation`=3.64774 WHERE `guid`=15100015 AND `id`=42141;
UPDATE `creature` SET `map`=749,`position_x`=2.5237,`position_y`=8.7562,`position_z`=84.8798,`orientation`=2.86234 WHERE `guid`=15100016 AND `id`=42141;
UPDATE `creature` SET `map`=749,`position_x`=4.2011,`position_y`=-9.6426,`position_z`=85.2608,`orientation`=2.86234 WHERE `guid`=15100017 AND `id`=42141;
UPDATE `creature` SET `map`=749,`position_x`=0.1143,`position_y`=25.2432,`position_z`=89.9888,`orientation`=2.86234 WHERE `guid`=15100018 AND `id`=42141;
UPDATE `creature` SET `map`=749,`position_x`=34.8905,`position_y`=-4.9200,`position_z`=10.3760,`orientation`=2.86234 WHERE `guid`=15100019 AND `id`=42141;
UPDATE `creature` SET `map`=749,`position_x`=21.2879,`position_y`=23.7722,`position_z`=35.7310,`orientation`=0.00000 WHERE `guid`=15100020 AND `id`=42141;
UPDATE `creature` SET `map`=749,`position_x`=-12.0451,`position_y`=15.8633,`position_z`=9.6350,`orientation`=0.00000 WHERE `guid`=15100021 AND `id`=42141;
UPDATE `creature` SET `map`=749,`position_x`=2.7009,`position_y`=18.9682,`position_z`=9.2410,`orientation`=0.00000 WHERE `guid`=15100022 AND `id`=42141;
UPDATE `creature` SET `map`=749,`position_x`=14.8740,`position_y`=-17.9419,`position_z`=9.6620,`orientation`=0.00000 WHERE `guid`=15100023 AND `id`=42141;
UPDATE `creature` SET `map`=749,`position_x`=36.1220,`position_y`=5.7663,`position_z`=10.2620,`orientation`=3.49066 WHERE `guid`=15100024 AND `id`=42141;
UPDATE `creature` SET `map`=749,`position_x`=-44.9315,`position_y`=6.9815,`position_z`=12.4260,`orientation`=0.00000 WHERE `guid`=15100025 AND `id`=42141;
UPDATE `creature` SET `map`=749,`position_x`=-17.4854,`position_y`=-0.9108,`position_z`=6.8330,`orientation`=0.00000 WHERE `guid`=15100026 AND `id`=42141;
UPDATE `creature` SET `map`=749,`position_x`=-11.7791,`position_y`=-19.4069,`position_z`=9.6020,`orientation`=0.00000 WHERE `guid`=15100027 AND `id`=42141;
UPDATE `creature` SET `map`=749,`position_x`=22.4973,`position_y`=-21.7264,`position_z`=35.6930,`orientation`=0.00000 WHERE `guid`=15100028 AND `id`=42141;
UPDATE `creature` SET `map`=749,`position_x`=-1.8570,`position_y`=22.7191,`position_z`=34.4790,`orientation`=0.00000 WHERE `guid`=15100029 AND `id`=42141;
UPDATE `creature` SET `map`=749,`position_x`=-8.8958,`position_y`=13.8371,`position_z`=33.9860,`orientation`=0.00000 WHERE `guid`=15100030 AND `id`=42141;
UPDATE `creature` SET `map`=749,`position_x`=-12.3026,`position_y`=-14.8709,`position_z`=33.9330,`orientation`=0.00000 WHERE `guid`=15100031 AND `id`=42141;
UPDATE `creature` SET `map`=749,`position_x`=4.2476,`position_y`=4.0234,`position_z`=84.7968,`orientation`=0.05236 WHERE `guid`=15100032 AND `id`=43651;
UPDATE `creature` SET `map`=749,`position_x`=-12.8636,`position_y`=-26.7153,`position_z`=90.0288,`orientation`=0.05236 WHERE `guid`=15100033 AND `id`=43651;
UPDATE `creature` SET `map`=749,`position_x`=9.8608,`position_y`=-26.5913,`position_z`=89.9508,`orientation`=1.53589 WHERE `guid`=15100034 AND `id`=43703;
UPDATE `creature` SET `map`=749,`position_x`=11.1915,`position_y`=24.1619,`position_z`=89.9478,`orientation`=4.79966 WHERE `guid`=15100035 AND `id`=43703;
UPDATE `creature` SET `map`=749,`position_x`=-0.1313,`position_y`=4.1133,`position_z`=84.7968,`orientation`=0.00000 WHERE `guid`=15100036 AND `id`=43703;
UPDATE `creature` SET `map`=749,`position_x`=53.5241,`position_y`=-2.7095,`position_z`=30.1790,`orientation`=2.75762 WHERE `guid`=15100037 AND `id`=43767;
UPDATE `creature` SET `map`=749,`position_x`=15.7251,`position_y`=30.4107,`position_z`=10.1020,`orientation`=4.59022 WHERE `guid`=15100038 AND `id`=43791;
UPDATE `creature` SET `map`=749,`position_x`=2.4723,`position_y`=-29.1173,`position_z`=9.4190,`orientation`=1.53589 WHERE `guid`=15100039 AND `id`=43791;
UPDATE `gameobject` SET `map`=749,`position_x`=8.4396,`position_y`=-3.8221,`position_z`=84.7138,`orientation`=0.00000 WHERE `guid`=47147 AND `id`=204428;
UPDATE `gameobject` SET `map`=749,`position_x`=8.1344,`position_y`=5.3575,`position_z`=84.7138,`orientation`=0.00000 WHERE `guid`=47208 AND `id`=204428;
UPDATE `gameobject` SET `map`=749,`position_x`=53.6452,`position_y`=-0.0024,`position_z`=10.4470,`orientation`=0.00000,`rotation2`=0.000000,`rotation3`=1.000000 WHERE `guid`=15100014 AND `id`=204458;
UPDATE `gameobject` SET `map`=749,`position_x`=53.6811,`position_y`=-2.1821,`position_z`=10.4550,`orientation`=0.00000,`rotation2`=0.000000,`rotation3`=1.000000 WHERE `guid`=15100015 AND `id`=204458;
UPDATE `gameobject` SET `map`=749,`position_x`=53.1163,`position_y`=2.1250,`position_z`=10.4370,`orientation`=0.00000,`rotation2`=0.000000,`rotation3`=1.000000 WHERE `guid`=15100016 AND `id`=204458;

-- 26706 "Endgame": the gunship rope 204428 (goober, script go_gilneas_gunship_rope) kept the sniffed flag 16
-- GO_FLAG_NOT_SELECTABLE, so the client did not let the player click it and nobody could get down to the main deck.
-- Revert: UPDATE gameobject_template SET flags=flags|16 WHERE entry=204428;
UPDATE `gameobject_template` SET `flags`=`flags`&~16 WHERE `entry`=204428;

-- Sacrifices (14212), Cathedral of Light's Dawn: the Northgate Rebels (36057) had four smart_scripts rows but an empty
-- AIName, so the rows never ran and the rebels stood idle while the Bloodfang Stalkers chased the player to the door.
-- Cata 4.3.4 SmartAI: in combat Shoot (6660) every 2.3-3.9 s, Cleave (15496) at 0-5 yards every 12-14.5 s.
UPDATE creature_template SET AIName='SmartAI' WHERE entry=36057 AND ScriptName='';
DELETE FROM smart_scripts WHERE entryorguid=36057 AND source_type=0;
INSERT INTO smart_scripts (entryorguid,source_type,id,link,Difficulties,event_type,event_phase_mask,event_chance,event_flags,event_param1,event_param2,event_param3,event_param4,event_param5,action_type,action_param1,action_param2,action_param3,action_param4,action_param5,action_param6,target_type,target_param1,target_param2,target_param3,target_param4,target_x,target_y,target_z,target_o,comment) VALUES
(36057,0,0,0,'',0,0,100,0,0,0,2300,3900,0,11,6660,64,0,0,0,0,2,0,0,0,0,0,0,0,0,'Northgate Rebel - In Combat - Cast Shoot'),
(36057,0,1,0,'',9,0,100,0,0,5,12000,14500,0,11,15496,0,0,0,0,0,2,0,0,0,0,0,0,0,0,'Northgate Rebel - Within 0-5 Range - Cast Cleave');

-- Sacrifices (14212), Cathedral of Light's Dawn: the Northgate Rebels (36057) shot only what attacked them, so the
-- Bloodfang Stalkers (35229, npc_bloodfang_stalker_c1) that chased the player to the door stayed on the player.
-- Now every rebel attacks the closest stalker within 25 yards and, every 3-4 s, taunts (37548, NPC Taunt) every
-- stalker within 10 yards. The stalker AI fakes its swings at a rebel below 90% health, so the fight holds.
-- Plus 2 rebels at the door by Tobias Mistmantle (Cata 4.3.4 positions, not in our DB). All in phase 8, the
-- phase the player has during 14212 (spell_area 72872 from 14293 to 14221), like the stalkers and Tobias.
DELETE FROM creature WHERE guid IN (15100040,15100041);
INSERT INTO creature (guid,id,map,zoneId,areaId,spawnMask,phaseMask,PhaseId,modelid,equipment_id,position_x,position_y,position_z,orientation,spawntimesecs,spawndist,MovementType) VALUES
(15100040,36057,654,4755,4759,1,8,'',0,0,-1521.9,1579.77,26.62,5.609,300,0,0),
(15100041,36057,654,4755,4759,1,8,'',0,0,-1526.02,1585.35,26.62,1.502,300,0,0);
DELETE FROM smart_scripts WHERE entryorguid=36057 AND source_type=0 AND id IN (2,3);
INSERT INTO smart_scripts (entryorguid,source_type,id,link,Difficulties,event_type,event_phase_mask,event_chance,event_flags,event_param1,event_param2,event_param3,event_param4,event_param5,action_type,action_param1,action_param2,action_param3,action_param4,action_param5,action_param6,target_type,target_param1,target_param2,target_param3,target_param4,target_x,target_y,target_z,target_o,comment) VALUES
(36057,0,2,0,'',1,0,100,0,1000,2000,2000,2000,0,49,0,0,0,0,0,0,19,35229,25,0,0,0,0,0,0,'Northgate Rebel - OOC every 2 s - Attack the closest Bloodfang Stalker'),
(36057,0,3,0,'',60,0,100,0,1000,2000,3000,4000,0,11,37548,2,0,0,0,0,9,35229,0,10,0,0,0,0,0,'Northgate Rebel - Every 3-4 s - Taunt Bloodfang Stalkers within 10 yards');

-- 14399 "Grandma's Lost It Alright" / 14400 "I Can't Wear This": Linen-Wrapped Book 196473 and Grandma's Good Clothes
-- 196472 have one spawn each and a 5 minute respawn, so players on the quest wait for each other. 30 s like the
-- 14404 ship repair parts (2026_11_16_05).
-- Revert: UPDATE `gameobject` SET `spawntimesecs`=300 WHERE `guid` IN (47007,47162);
UPDATE `gameobject` SET `spawntimesecs`=30 WHERE `guid` IN (47007,47162) AND `id` IN (196473,196472);

-- 14465 "To Greymane Manor" opened after any one of 14402 "Ready to Go", 14405 "Escape By Sea" and 14463
-- "Horses for Duskhaven" (all three point NextQuestID at it). Wowhead puts the three in one step before the manor and
-- all of them are needed: each-from-all exclusive group, the core then requires every quest of the group rewarded.
-- Revert: UPDATE `quest_template_addon` SET `ExclusiveGroup`=0 WHERE `ID` IN (14402,14405,14463);
UPDATE `quest_template_addon` SET `ExclusiveGroup`=-14402 WHERE `ID` IN (14402,14405,14463);

-- Gilneas quests without a previous quest whose giver stands in the same phase earlier in the storyline, so they could
-- be taken out of order (Wowhead storyline order; the giver is the turn-in NPC of the previous quest):
--   14398 Grandma Wahl, 14403 The Hayward Brothers  <- 14397 Evacuation (Gwen Armstead 36452)
--   14404 Not Quite Shipshape, 14412 Washed Up      <- 14403 The Hayward Brothers (Sebastian Hayward 36456)
--   24495 Pieces of the Past, 24578 The Blackwald   <- 24501 Queen-Sized Troubles (37815 stands next to 37102 in Stormglen)
--   24628 Preparations, 24646 Take Back What's Ours <- 24627 At Our Doorstep (Tal'doren, 37873 next to 37195)
-- Revert: UPDATE `quest_template_addon` SET `PrevQuestID`=0 WHERE `ID` IN (14398,14403,14404,14412,24495,24578,24628,24646);
UPDATE `quest_template_addon` SET `PrevQuestID`=14397 WHERE `ID` IN (14398,14403) AND `PrevQuestID`=0;
UPDATE `quest_template_addon` SET `PrevQuestID`=14403 WHERE `ID` IN (14404,14412) AND `PrevQuestID`=0;
UPDATE `quest_template_addon` SET `PrevQuestID`=24501 WHERE `ID` IN (24495,24578) AND `PrevQuestID`=0;
UPDATE `quest_template_addon` SET `PrevQuestID`=24627 WHERE `ID` IN (24628,24646) AND `PrevQuestID`=0;

-- 14366 "Holding Steady" opened after either 14347 "Hold the Line" or 14348 "You Can't Take 'Em Alone" (both point
-- NextQuestID at it). Wowhead puts both in one step before it: each-from-all exclusive group, both needed.
-- Revert: UPDATE `quest_template_addon` SET `ExclusiveGroup`=0 WHERE `ID` IN (14347,14348);
UPDATE `quest_template_addon` SET `ExclusiveGroup`=-14347 WHERE `ID` IN (14347,14348);

-- 14400 "I Can't Wear This" (Grandma's Good Clothes 196472 -> 49279) and 14404 "Not Quite Shipshape" (crates 196810,
-- 196809, 196808 -> 49337, 49338, 49339): the loot rows had QuestRequired 0, so the item dropped for anyone and a
-- quest-only looter (our bots) did not see it as quest loot. Marked quest loot like the book 196473 -> 49280 of 14399.
-- Revert: UPDATE `gameobject_loot_template` SET `QuestRequired`=0 WHERE `Entry` IN (196472,196808,196809,196810);
UPDATE `gameobject_loot_template` SET `QuestRequired`=1 WHERE (`Entry`,`Item`) IN ((196472,49279),(196810,49337),(196809,49338),(196808,49339));

-- More Gilneas quest objective items whose loot rows had QuestRequired 0 (see 2026_11_19_07): they dropped for anyone
-- and a quest-only looter did not see them as quest loot.
-- 14401 Grandma's Cat: npc 36461 -> 49281; 24628 Preparations: npc 37757 -> 50017; 24602 Laid to Rest: npc 37884 and
-- object 201871 -> 49921; 24646 Take Back What's Ours: object 201939 -> 50086.
-- Revert: set QuestRequired back to 0 for the same (Entry, Item) pairs.
UPDATE `creature_loot_template` SET `QuestRequired`=1 WHERE (`Entry`,`Item`) IN ((36461,49281),(37757,50017),(37884,49921));
UPDATE `gameobject_loot_template` SET `QuestRequired`=1 WHERE (`Entry`,`Item`) IN ((201871,49921),(201939,50086));

-- 24438 "Exodus": the summoned Stagecoach Harness 43336 ran off alone - no horses, no carriage - and the player stayed
-- behind. ObjectMgr::LoadVehicleTemplateAccessories skips every accessory of a vehicle that has no npc_spellclick_spells
-- row, and the rows of 38755/43336 (2026_11_18_14) and 44928 (2026_11_15_15) were deleted to stop the click from
-- seating the player. So the harnesses lost their horses 43338 and the carriage 44928, and the carriage lost its driver
-- 38853, Lorna 51409 and passengers.
-- Now the rows are back without the spellclick npc flag (add_npc_flag 0: the carriage keeps its gossip) and with a
-- condition "clicker is not a player": Vehicle::InstallAccessory boards the accessories through this same spellclick,
-- so they still take their seats, while a player's click does nothing (the script seats the player via EnterVehicle).
-- Revert:
--   DELETE FROM npc_spellclick_spells WHERE npc_entry IN (38755,43336,44928) AND spell_id=46598;
--   DELETE FROM conditions WHERE SourceTypeOrReferenceId=18 AND SourceGroup IN (38755,43336,44928) AND SourceEntry=46598;
DELETE FROM `npc_spellclick_spells` WHERE `npc_entry` IN (38755,43336,44928);
INSERT INTO `npc_spellclick_spells` (`npc_entry`,`spell_id`,`cast_flags`,`user_type`,`add_npc_flag`) VALUES
(38755,46598,1,0,0),
(43336,46598,1,0,0),
(44928,46598,1,0,0);

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=18 AND `SourceGroup` IN (38755,43336,44928) AND `SourceEntry`=46598;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(18,38755,46598,0,0,32,0,16,0,0,1,0,'','Stagecoach Harness - spellclick seats the accessories, not players'),
(18,43336,46598,0,0,32,0,16,0,0,1,0,'','Stagecoach Harness (Exodus) - spellclick seats the accessories, not players'),
(18,44928,46598,0,0,32,0,16,0,0,1,0,'','Stagecoach Carriage - spellclick seats the accessories, not players');

-- 24904 "The Battle for Gilneas City": Gorerot 38331 killed level 10-13 players with one blow. 2026_11_17_06 moved
-- him from level 83 to 12 but kept the level 83 weapon damage (1007-1355), and Smash 71774 is weapon damage + 274.
-- Cata has him as a normal level 13 with DamageModifier 1: use the level 12 damage of the abominations next to him.
-- Revert: UPDATE creature_template SET mindmg=1007, maxdmg=1354.7 WHERE entry=38331;
UPDATE `creature_template` SET `mindmg`=32.3, `maxdmg`=41.8 WHERE `entry`=38331;

-- 24904 "The Battle for Gilneas City": the Damaged Catapult 38377 throws its boulder (72051, TRIGGER_MISSILE on a
-- trajectory) in an arc, but the cast was refused with "Target not in line of sight" whenever a wall stood on the
-- straight line to the aim point: from the catapult west of the jail (guid 148054, spawned as sniffed) Gorerot could
-- not be hit. The arc goes over the walls, so the straight-line check is skipped for this spell.
-- Revert: DELETE FROM `disables` WHERE `sourceType`=0 AND `entry`=72051;
DELETE FROM `disables` WHERE `sourceType`=0 AND `entry`=72051;
INSERT INTO `disables` (`sourceType`,`entry`,`flags`,`params_0`,`params_1`,`comment`) VALUES
(0,72051,64,'','','Damaged Catapult boulder - an arc, ignore LOS');

-- Gilneas City: phase 2 (aura 59073, quests 14091..14159) was cast only in area 4755. The class trainers of the
-- 14099 follow-ups stand in areas 4714 (warlock 35869, rogue 35871, hunter 35874) and 4757 (warrior, priest, mage,
-- shaman): a player walking there lost the phase and could not turn in e.g. 14273 "Twisted Sister". The Cataclysm 4.3.4
-- world DB (TDB 434.22011) has 59073 in 4714 and 4757 too; same quest window as our 4755 row.
DELETE FROM `spell_area` WHERE `spell` = 59073 AND `area` IN (4714, 4757);
INSERT INTO `spell_area` (`spell`, `area`, `quest_start`, `quest_end`, `aura_spell`, `racemask`, `classmask`, `active_event`, `gender`, `autocast`, `quest_start_status`, `quest_end_status`) VALUES
(59073, 4714, 14091, 14159, 0, 0, 0, 0, 2, 1, 74, 11),
(59073, 4757, 14091, 14159, 0, 0, 0, 0, 2, 1, 74, 11);

-- Gilneas City: 14375 "Last Chance at Humanity" sends the player to Duskhaven by its reward spell 68639 (teleport,
-- spell_target_position). When the server stopped before the new position was saved, the player logged back in the
-- city (area 4755) with 14375 done: the city has nothing left for him and nothing brings him back (a softlock, seen
-- with a bot after a restart). Entering or logging in to 4755 with 14375 rewarded and 14313 "Among Humans Again" not
-- yet taken now casts the same teleport.
DELETE FROM `spell_area` WHERE `spell` = 68639 AND `area` = 4755;
INSERT INTO `spell_area` (`spell`, `area`, `quest_start`, `quest_end`, `aura_spell`, `racemask`, `classmask`, `active_event`, `gender`, `autocast`, `quest_start_status`, `quest_end_status`) VALUES
(68639, 4755, 14375, 14313, 0, 0, 0, 0, 2, 1, 64, 1);

-- Duskhaven: 14368 "Save the Children!" could be skipped. Its targets (children 36287-36289, phase 2048) are seen only
-- through aura 68480, which ends when 14386 "Leader of the Pack" is rewarded; a player who turned in 14386 first kept
-- 14368 in the log for good (seen with two bots). In the Cataclysm 4.3.4 DB 14368, 14369 and 14382 form an each-from-all
-- group that 14386 needs. Here the chain is 14369 -> 14382 -> 14386, so 14368 and 14382 share the group: 14386 is
-- offered only when both are rewarded.
UPDATE `quest_template_addon` SET `ExclusiveGroup` = -14382 WHERE `ID` IN (14368, 14382);

-- Gilneas City: the phase auras of the stage after 14159 (72870, 72872, 76642; phase 4) were cast only in area 4755,
-- not in 4757 where e.g. Lord Darius Crowley 35378 takes 14204 "From the Shadows": the player lost the phase there and
-- could not turn the quest in (seen with a bot). The Cataclysm 4.3.4 DB has all three in 4757 too; same quest windows
-- as our 4755 rows. (Same kind of gap as 59073, 2026_11_20_02.)
DELETE FROM `spell_area` WHERE `spell` IN (72870, 72872, 76642) AND `area` = 4757;
INSERT INTO `spell_area` (`spell`, `area`, `quest_start`, `quest_end`, `aura_spell`, `racemask`, `classmask`, `active_event`, `gender`, `autocast`, `quest_start_status`, `quest_end_status`) VALUES
(72870, 4757, 14159, 14293, 0, 0, 0, 0, 2, 1, 64, 11),
(72872, 4757, 14293, 14221, 0, 0, 0, 0, 2, 1, 64, 11),
(76642, 4757, 14221, 14222, 0, 0, 0, 0, 2, 1, 64, 11);
