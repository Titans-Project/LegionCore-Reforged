-- Living creatures stand up: the feign death flag and a template-wide death aura laid every spawn of them down
UPDATE `creature_template` SET `unit_flags2` = `unit_flags2` & ~0x1 WHERE `entry` IN (
26160, 26291, 55632, 56873, 57257, 58533, 58546, 58611, 58887, 58893, 58955, 59136, 59151, 59895, 60355, 60455,
60593, 60694, 60899, 60925, 60929, 61561, 61680, 61754, 61806, 61808, 61810, 62204, 62229, 62231, 62249, 63503,
63576, 63974, 65915, 66419, 66896, 67065, 69656, 70069, 71737, 72162, 72251, 72278, 72400, 73297, 73619, 74001,
74058, 74098, 74349, 74649, 74890, 74891, 74952, 75072, 75120, 75214, 75313, 75329, 75644, 76055, 76201, 76202,
76326, 76552, 76575, 76838, 77038, 77046, 77397, 77536, 77538, 77540, 77615, 77880, 77886, 77892, 78035, 78232,
78234, 78235, 78368, 78548, 78574, 78594, 78603, 78627, 78628, 78977, 78980, 79160, 79301, 79437, 79575, 79723,
79761, 79946, 80000, 80047, 80049, 80070, 80137, 80179, 80226, 80230, 80233, 80261, 80309, 80320, 80433, 80515,
80598, 80793, 81135, 81209, 81490, 81515, 81523, 81552, 81591, 81592, 81593, 81659, 81665, 81675, 81676, 81721,
81878, 81991, 82031, 82063, 82193, 82215, 82217, 82250, 82327, 82329, 82330, 82331, 82332, 82381, 82387, 82388,
82390, 82392, 82393, 82394, 82396, 82435, 82629, 82705, 82706, 82707, 82742, 82753, 82771, 82777, 82837, 82879,
82887, 82948, 82949, 82963, 83052, 83388, 83470, 83489, 83494, 83560, 83596, 83598, 83599, 83615, 83657, 83821,
83822, 83827, 83828, 83829, 83850, 83853, 83861, 83865, 83868, 83880, 83941, 84042, 84043, 84044, 84393, 84402,
84426, 84427, 84430, 84458, 84497, 84503, 84680, 84736, 84867, 85031, 85227, 85266, 85267, 85371, 85424, 85473,
85499, 85574, 85738, 85908, 85909, 85969, 85974, 85975, 86022, 86063, 86083, 86105, 86111, 86302, 86610, 86701,
86728, 86889, 86890, 86980, 88249, 88440, 88442, 88479, 88828, 88844, 88875, 88876, 88877, 88878, 88879, 88942,
88961, 89102, 89103, 89813, 89985, 90373, 90482, 90528, 90533, 90890, 91311, 91312, 91382, 92844, 92856, 92859,
92863, 92864, 93010, 93037, 93167, 93190, 93213, 93283, 93284, 97581, 97769, 99291, 99294, 99295, 102319, 102320,
102321, 102716, 103398, 104988, 104989, 104990, 104991, 105096, 105649, 106813, 106903, 107313, 107336, 108601,
109774, 111979, 112907);
UPDATE `creature_template_addon` SET `auras` = TRIM(REPLACE(CONCAT(' ', `auras`, ' '), ' 29266 ', ' ')) WHERE `entry` IN (
56873, 58533, 60355, 60593, 61806, 61808, 61810, 65915, 66896, 67065, 78977, 86610);
UPDATE `creature_template_addon` SET `auras` = TRIM(REPLACE(CONCAT(' ', `auras`, ' '), ' 31261 ', ' ')) WHERE `entry` IN (
26291);
UPDATE `creature_template_addon` SET `auras` = TRIM(REPLACE(CONCAT(' ', `auras`, ' '), ' 35356 ', ' ')) WHERE `entry` IN (
62229, 62231, 62249);
UPDATE `creature_template_addon` SET `auras` = TRIM(REPLACE(CONCAT(' ', `auras`, ' '), ' 57685 ', ' ')) WHERE `entry` IN (
106813);
UPDATE `creature_template_addon` SET `auras` = TRIM(REPLACE(CONCAT(' ', `auras`, ' '), ' 70628 ', ' ')) WHERE `entry` IN (
63503, 86889, 86890, 88440, 88442, 88942);
UPDATE `creature_template_addon` SET `auras` = TRIM(REPLACE(CONCAT(' ', `auras`, ' '), ' 96733 ', ' ')) WHERE `entry` IN (
58546, 58887, 59136, 60899, 66419);
UPDATE `creature_template_addon` SET `auras` = TRIM(REPLACE(CONCAT(' ', `auras`, ' '), ' 108806 ', ' ')) WHERE `entry` IN (
58955);
UPDATE `creature_template_addon` SET `auras` = TRIM(REPLACE(CONCAT(' ', `auras`, ' '), ' 113368 ', ' ')) WHERE `entry` IN (
59151);
UPDATE `creature_template_addon` SET `auras` = TRIM(REPLACE(CONCAT(' ', `auras`, ' '), ' 114371 ', ' ')) WHERE `entry` IN (
60694, 61680, 73619, 74001, 83494);
UPDATE `creature_template_addon` SET `auras` = TRIM(REPLACE(CONCAT(' ', `auras`, ' '), ' 115162 ', ' ')) WHERE `entry` IN (
82063);
UPDATE `creature_template_addon` SET `auras` = TRIM(REPLACE(CONCAT(' ', `auras`, ' '), ' 119073 ', ' ')) WHERE `entry` IN (
55632, 59895, 60455, 60925, 60929, 61561, 61754, 62204, 63576, 63974, 72278, 74098, 76552, 83052);
UPDATE `creature_template_addon` SET `auras` = TRIM(REPLACE(CONCAT(' ', `auras`, ' '), ' 129074 ', ' ')) WHERE `entry` IN (
60455);
UPDATE `creature_template_addon` SET `auras` = TRIM(REPLACE(CONCAT(' ', `auras`, ' '), ' 130966 ', ' ')) WHERE `entry` IN (
72162, 72251, 72400, 74349, 75214, 76575, 77038, 77880, 78035, 78548, 78594, 78627, 78628, 79761, 80070, 81591,
81592, 81593, 83853, 88828, 88961, 90482, 90528, 90533, 97581, 102716, 103398);
UPDATE `creature_template_addon` SET `auras` = TRIM(REPLACE(CONCAT(' ', `auras`, ' '), ' 131041 ', ' ')) WHERE `entry` IN (
112907);
UPDATE `creature_template_addon` SET `auras` = TRIM(REPLACE(CONCAT(' ', `auras`, ' '), ' 138767 ', ' ')) WHERE `entry` IN (
74058, 76201, 76202, 82031);
UPDATE `creature_template_addon` SET `auras` = TRIM(REPLACE(CONCAT(' ', `auras`, ' '), ' 144184 ', ' ')) WHERE `entry` IN (
71737);
UPDATE `creature_template_addon` SET `auras` = TRIM(REPLACE(CONCAT(' ', `auras`, ' '), ' 145362 ', ' ')) WHERE `entry` IN (
79301, 79946, 80137);
UPDATE `creature_template_addon` SET `auras` = TRIM(REPLACE(CONCAT(' ', `auras`, ' '), ' 145363 ', ' ')) WHERE `entry` IN (
74649, 74952, 75072, 75120, 75313, 75644, 76055, 76326, 76838, 77046, 77536, 77538, 77540, 77892, 78368, 79160,
80047, 80049, 80226, 80230, 80233, 80320, 81135, 82629, 82963, 83599, 85969, 91382, 92859, 93190);
UPDATE `creature_template_addon` SET `auras` = TRIM(REPLACE(CONCAT(' ', `auras`, ' '), ' 150090 ', ' ')) WHERE `entry` IN (
83615);
UPDATE `creature_template_addon` SET `auras` = TRIM(REPLACE(CONCAT(' ', `auras`, ' '), ' 150092 ', ' ')) WHERE `entry` IN (
80179, 81209);
UPDATE `creature_template_addon` SET `auras` = TRIM(REPLACE(CONCAT(' ', `auras`, ' '), ' 151607 ', ' ')) WHERE `entry` IN (
75329);
UPDATE `creature_template_addon` SET `auras` = TRIM(REPLACE(CONCAT(' ', `auras`, ' '), ' 153706 ', ' ')) WHERE `entry` IN (
83596);
UPDATE `creature_template_addon` SET `auras` = TRIM(REPLACE(CONCAT(' ', `auras`, ' '), ' 153971 ', ' ')) WHERE `entry` IN (
80309);
UPDATE `creature_template_addon` SET `auras` = TRIM(REPLACE(CONCAT(' ', `auras`, ' '), ' 154470 ', ' ')) WHERE `entry` IN (
77397, 78232, 78234, 78235, 82742, 86728, 89102, 89103, 93010, 93037, 106903);
UPDATE `creature_template_addon` SET `auras` = TRIM(REPLACE(CONCAT(' ', `auras`, ' '), ' 159474 ', ' ')) WHERE `entry` IN (
74890, 74891, 77615, 77886, 78574, 78603, 78980, 79437, 79575, 79723, 80000, 80261, 80598, 80793, 81490, 81515,
81523, 81552, 81659, 81665, 81675, 81676, 81721, 81878, 81991, 82193, 82215, 82217, 82250, 82327, 82329, 82330,
82331, 82332, 82381, 82387, 82388, 82390, 82392, 82393, 82394, 82396, 82435, 82705, 82706, 82707, 82753, 82771,
82777, 82837, 83470, 83489, 83560, 83598, 83657, 83821, 83822, 83827, 83828, 83829, 83850, 83861, 83865, 83868,
83880, 83941, 84042, 84043, 84044, 84393, 84402, 84426, 84427, 84430, 84497, 84503, 84680, 84736, 84867, 85031,
85227, 85266, 85267, 85424, 85473, 85738, 85908, 85909, 85974, 85975, 86022, 86063, 86083, 86105, 86111, 86302,
86701, 86980, 88249, 88479, 88875, 88876, 88877, 88878, 88879, 89813, 89985, 90373, 90890, 91311, 91312, 92844,
92863, 93167, 93213, 93283, 93284, 102319, 102320, 102321, 104988, 104989, 104990, 104991, 107313, 107336, 108601);
UPDATE `creature_template_addon` SET `auras` = TRIM(REPLACE(CONCAT(' ', `auras`, ' '), ' 162084 ', ' ')) WHERE `entry` IN (
80433);
UPDATE `creature_template_addon` SET `auras` = TRIM(REPLACE(CONCAT(' ', `auras`, ' '), ' 162323 ', ' ')) WHERE `entry` IN (
85371);
UPDATE `creature_template_addon` SET `auras` = TRIM(REPLACE(CONCAT(' ', `auras`, ' '), ' 163090 ', ' ')) WHERE `entry` IN (
80515);
UPDATE `creature_template_addon` SET `auras` = TRIM(REPLACE(CONCAT(' ', `auras`, ' '), ' 166794 ', ' ')) WHERE `entry` IN (
82879, 82887);
UPDATE `creature_template_addon` SET `auras` = TRIM(REPLACE(CONCAT(' ', `auras`, ' '), ' 166880 ', ' ')) WHERE `entry` IN (
82948);
UPDATE `creature_template_addon` SET `auras` = TRIM(REPLACE(CONCAT(' ', `auras`, ' '), ' 166883 ', ' ')) WHERE `entry` IN (
82949);
UPDATE `creature_template_addon` SET `auras` = TRIM(REPLACE(CONCAT(' ', `auras`, ' '), ' 167084 ', ' ')) WHERE `entry` IN (
83388, 85499);
UPDATE `creature_template_addon` SET `auras` = TRIM(REPLACE(CONCAT(' ', `auras`, ' '), ' 167503 ', ' ')) WHERE `entry` IN (
85574);
UPDATE `creature_template_addon` SET `auras` = TRIM(REPLACE(CONCAT(' ', `auras`, ' '), ' 169093 ', ' ')) WHERE `entry` IN (
84458);
UPDATE `creature_template_addon` SET `auras` = TRIM(REPLACE(CONCAT(' ', `auras`, ' '), ' 175792 ', ' ')) WHERE `entry` IN (
88844);
UPDATE `creature_template_addon` SET `auras` = TRIM(REPLACE(CONCAT(' ', `auras`, ' '), ' 192921 ', ' ')) WHERE `entry` IN (
106903, 111979);
UPDATE `creature_template_addon` SET `auras` = TRIM(REPLACE(CONCAT(' ', `auras`, ' '), ' 195137 ', ' ')) WHERE `entry` IN (
92856, 92864, 99291, 99294, 99295, 105096);
UPDATE `creature_template_addon` SET `auras` = TRIM(REPLACE(CONCAT(' ', `auras`, ' '), ' 218423 ', ' ')) WHERE `entry` IN (
109774);
