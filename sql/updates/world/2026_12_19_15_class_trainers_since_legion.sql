-- Class trainers: no class training, talent unlearning or dual specialization since Legion, as in the 7.3.5 data

-- class abilities are learned on their own: the class trainers that no longer train lose their trainer flags
UPDATE `creature_template` SET `npcflag` = `npcflag` & ~48 WHERE `entry` IN (
    198, 328, 354, 373, 375, 377, 459, 460, 542, 837, 895, 906, 911, 912, 913, 915, 916, 917, 919, 925,
    926, 927, 944, 985, 986, 987, 988, 1226, 1228, 1229, 1231, 1232, 1234, 1403, 1404, 1406, 1408, 1409, 1411, 1901,
    2119, 2122, 2123, 2124, 2126, 2127, 2128, 2129, 2130, 2131, 2217, 2218, 2219, 2485, 2489, 2492, 3030, 3031, 3032, 3033,
    3034, 3036, 3038, 3039, 3040, 3041, 3042, 3043, 3044, 3045, 3046, 3047, 3048, 3049, 3059, 3060, 3061, 3062, 3063, 3064,
    3065, 3066, 3153, 3154, 3155, 3156, 3157, 3169, 3170, 3171, 3172, 3173, 3324, 3325, 3326, 3344, 3401, 3406, 3407, 3408,
    3593, 3594, 3595, 3596, 3597, 3598, 3599, 3600, 3601, 3602, 3706, 3707, 3963, 4087, 4089, 4090, 4091, 4092, 4138, 4146,
    4163, 4165, 4205, 4214, 4215, 4217, 4218, 4219, 4563, 4564, 4565, 4566, 4567, 4568, 4582, 4583, 4584, 4593, 4594, 4595,
    4606, 4607, 4608, 4985, 4986, 4987, 4988, 4989, 4990, 4991, 4992, 4993, 5039, 5113, 5114, 5115, 5116, 5117, 5141, 5142,
    5143, 5144, 5145, 5146, 5147, 5148, 5149, 5165, 5166, 5167, 5171, 5172, 5173, 5501, 5612, 5880, 5882, 5883, 5884, 5885,
    5958, 5959, 5960, 5961, 5962, 5963, 5964, 5965, 5966, 5967, 5968, 5969, 5970, 5971, 5972, 5973, 5994, 6014, 6018, 6707,
    7312, 7315, 7488, 8140, 8141, 8142, 8308, 9465, 10291, 10930, 11401, 11406, 12042, 15279, 15280, 15283, 15284, 15285, 15513, 16266,
    16269, 16270, 16275, 16276, 16279, 16499, 16500, 16501, 16502, 16503, 16646, 16647, 16648, 16651, 16652, 16653, 16654, 16655, 16658, 16659,
    16660, 16661, 16672, 16673, 16674, 16679, 16680, 16681, 16684, 16685, 16686, 16721, 16738, 16749, 16756, 16759, 16761, 16770, 16771, 17089,
    17105, 17110, 17120, 17121, 17122, 17204, 17212, 17219, 17480, 17481, 17482, 17483, 17504, 17505, 17509, 17510, 17511, 17513, 17514, 17519,
    17520, 17844, 18270, 19247, 19340, 20406, 20791, 23103, 23127, 23534, 26324, 26325, 26326, 26327, 26328, 26329, 26330, 26331, 26332, 27704,
    27705, 28471, 28472, 28474, 28956, 28958, 29156, 29194, 29195, 29196, 34600, 34673, 34689, 34692, 34693, 34695, 34696, 34697, 35281, 35758,
    35778, 35780, 35786, 35805, 35806, 35807, 35839, 35869, 35870, 35871, 35872, 35873, 35874, 36518, 36519, 36520, 36521, 36523, 36524, 36525,
    36628, 36629, 36630, 36631, 36632, 36651, 36652, 36664, 36699, 36700, 36702, 36703, 36704, 36705, 37115, 37121, 37724, 37737, 38037, 38122,
    38242, 38243, 38244, 38245, 38246, 38247, 38465, 38466, 38467, 38513, 38514, 38515, 38516, 38517, 38518, 38793, 38794, 38795, 38796, 38797,
    38798, 38799, 38911, 39100, 39116, 39206, 39214, 42323, 42324, 42331, 42366, 42618, 43001, 43004, 43005, 43006, 43008, 43009, 43010, 43011,
    43012, 43013, 43015, 43278, 43455, 43464, 43795, 43796, 43870, 43881, 43883, 43892, 43909, 44128, 44129, 44250, 44380, 44396, 44455, 44459,
    44461, 44464, 44465, 44468, 44469, 45139, 46983, 47253, 48612, 48613, 48614, 48615, 48616, 48618, 49713, 49715, 49716, 49718, 49720, 49730,
    49736, 49741, 49745, 49749, 49760, 49769, 49781, 49782, 49784, 49786, 49791, 49793, 49806, 49808, 49870, 49894, 49895, 49896, 49900, 49901,
    49902, 49909, 49915, 49916, 49923, 49927, 49939, 49940, 49942, 49945, 49946, 49949, 49950, 49952, 49954, 49955, 49957, 49958, 49959, 49961,
    49962, 49963, 49964, 49966, 49968, 49997, 49998, 50001, 50002, 50004, 50006, 50007, 50010, 50011, 50012, 50013, 50015, 50016, 50017, 50018,
    50019, 50020, 50021, 50022, 50023, 50024, 50025, 50027, 50028, 50029, 50031, 50032, 50033, 50034, 50035, 50127, 50128, 50130, 50136, 50137,
    50142, 50144, 50147, 50148, 50149, 50150, 50151, 50152, 50153, 50155, 50156, 50157, 50158, 50160, 50163, 50166, 50171, 50174, 50492, 50497,
    50498, 50499, 50500, 50501, 50502, 50505, 50506, 50507, 50609, 50690, 50714, 50715, 50716, 50717, 50720, 50723, 50729, 50732, 51638, 51639,
    51640, 52290, 52292, 52299, 52317, 52318, 53404, 62321, 62393, 62425, 62450, 62462, 62463, 62464, 63238, 63258, 63272, 63285, 63296, 63310,
    63327, 63331, 63332, 63335, 88255);

-- their own greeting instead of the old trainer menu
UPDATE `creature_template` SET `gossip_menu_id` = 63 WHERE `entry` IN (2128, 48613);
UPDATE `creature_template` SET `gossip_menu_id` = 64 WHERE `entry` IN (5880);
UPDATE `creature_template` SET `gossip_menu_id` = 141 WHERE `entry` IN (3155, 3170, 47233);
UPDATE `creature_template` SET `gossip_menu_id` = 410 WHERE `entry` IN (1234);
UPDATE `creature_template` SET `gossip_menu_id` = 523 WHERE `entry` IN (985, 3169, 50033);
UPDATE `creature_template` SET `gossip_menu_id` = 655 WHERE `entry` IN (3408);
UPDATE `creature_template` SET `gossip_menu_id` = 2304 WHERE `entry` IN (5149);
UPDATE `creature_template` SET `gossip_menu_id` = 2384 WHERE `entry` IN (3326);
UPDATE `creature_template` SET `gossip_menu_id` = 3642 WHERE `entry` IN (11406, 49784);
UPDATE `creature_template` SET `gossip_menu_id` = 3643 WHERE `entry` IN (11397);
UPDATE `creature_template` SET `gossip_menu_id` = 3644 WHERE `entry` IN (3706, 50001, 50031);
UPDATE `creature_template` SET `gossip_menu_id` = 3645 WHERE `entry` IN (2129);
UPDATE `creature_template` SET `gossip_menu_id` = 3921 WHERE `entry` IN (3033);
UPDATE `creature_template` SET `gossip_menu_id` = 3923 WHERE `entry` IN (3602);
UPDATE `creature_template` SET `gossip_menu_id` = 3925 WHERE `entry` IN (9465);
UPDATE `creature_template` SET `gossip_menu_id` = 3984 WHERE `entry` IN (6707);
UPDATE `creature_template` SET `gossip_menu_id` = 4007 WHERE `entry` IN (1231);
UPDATE `creature_template` SET `gossip_menu_id` = 4009 WHERE `entry` IN (3601);
UPDATE `creature_template` SET `gossip_menu_id` = 4010 WHERE `entry` IN (3352);
UPDATE `creature_template` SET `gossip_menu_id` = 4011 WHERE `entry` IN (3038);
UPDATE `creature_template` SET `gossip_menu_id` = 4017 WHERE `entry` IN (3171);
UPDATE `creature_template` SET `gossip_menu_id` = 4023 WHERE `entry` IN (3039);
UPDATE `creature_template` SET `gossip_menu_id` = 4091 WHERE `entry` IN (8141);
UPDATE `creature_template` SET `gossip_menu_id` = 4092 WHERE `entry` IN (3963, 8308);
UPDATE `creature_template` SET `gossip_menu_id` = 4101 WHERE `entry` IN (987);
UPDATE `creature_template` SET `gossip_menu_id` = 4104 WHERE `entry` IN (986, 3173, 50022);
UPDATE `creature_template` SET `gossip_menu_id` = 4105 WHERE `entry` IN (45029);
UPDATE `creature_template` SET `gossip_menu_id` = 4463 WHERE `entry` IN (1228, 5144, 5145, 5497, 44726, 49968);
UPDATE `creature_template` SET `gossip_menu_id` = 4466 WHERE `entry` IN (376);
UPDATE `creature_template` SET `gossip_menu_id` = 4467 WHERE `entry` IN (5489);
UPDATE `creature_template` SET `gossip_menu_id` = 4468 WHERE `entry` IN (5484);
UPDATE `creature_template` SET `gossip_menu_id` = 4470 WHERE `entry` IN (928, 5491, 5492);
UPDATE `creature_template` SET `gossip_menu_id` = 4472 WHERE `entry` IN (5517);
UPDATE `creature_template` SET `gossip_menu_id` = 4473 WHERE `entry` IN (5516);
UPDATE `creature_template` SET `gossip_menu_id` = 4474 WHERE `entry` IN (5515);
UPDATE `creature_template` SET `gossip_menu_id` = 4475 WHERE `entry` IN (914);
UPDATE `creature_template` SET `gossip_menu_id` = 4481 WHERE `entry` IN (5480);
UPDATE `creature_template` SET `gossip_menu_id` = 4482 WHERE `entry` IN (5479);
UPDATE `creature_template` SET `gossip_menu_id` = 4484 WHERE `entry` IN (5498);
UPDATE `creature_template` SET `gossip_menu_id` = 4486 WHERE `entry` IN (331);
UPDATE `creature_template` SET `gossip_menu_id` = 4502 WHERE `entry` IN (918);
UPDATE `creature_template` SET `gossip_menu_id` = 4503 WHERE `entry` IN (461);
UPDATE `creature_template` SET `gossip_menu_id` = 4504 WHERE `entry` IN (5496);
UPDATE `creature_template` SET `gossip_menu_id` = 4505 WHERE `entry` IN (5495);
UPDATE `creature_template` SET `gossip_menu_id` = 4509 WHERE `entry` IN (3353);
UPDATE `creature_template` SET `gossip_menu_id` = 4511 WHERE `entry` IN (3354);
UPDATE `creature_template` SET `gossip_menu_id` = 4512 WHERE `entry` IN (3328);
UPDATE `creature_template` SET `gossip_menu_id` = 4513 WHERE `entry` IN (3327);
UPDATE `creature_template` SET `gossip_menu_id` = 4515 WHERE `entry` IN (3403);
UPDATE `creature_template` SET `gossip_menu_id` = 4518 WHERE `entry` IN (5883);
UPDATE `creature_template` SET `gossip_menu_id` = 4519 WHERE `entry` IN (5885);
UPDATE `creature_template` SET `gossip_menu_id` = 4520 WHERE `entry` IN (5882);
UPDATE `creature_template` SET `gossip_menu_id` = 4521 WHERE `entry` IN (6018, 45137);
UPDATE `creature_template` SET `gossip_menu_id` = 4522 WHERE `entry` IN (5994);
UPDATE `creature_template` SET `gossip_menu_id` = 4523 WHERE `entry` IN (6014);
UPDATE `creature_template` SET `gossip_menu_id` = 4524 WHERE `entry` IN (3040);
UPDATE `creature_template` SET `gossip_menu_id` = 4525 WHERE `entry` IN (3042);
UPDATE `creature_template` SET `gossip_menu_id` = 4526 WHERE `entry` IN (3041);
UPDATE `creature_template` SET `gossip_menu_id` = 4527 WHERE `entry` IN (3043);
UPDATE `creature_template` SET `gossip_menu_id` = 4528 WHERE `entry` IN (3030);
UPDATE `creature_template` SET `gossip_menu_id` = 4529 WHERE `entry` IN (3032);
UPDATE `creature_template` SET `gossip_menu_id` = 4530 WHERE `entry` IN (3031);
UPDATE `creature_template` SET `gossip_menu_id` = 4531 WHERE `entry` IN (3045);
UPDATE `creature_template` SET `gossip_menu_id` = 4532 WHERE `entry` IN (3046);
UPDATE `creature_template` SET `gossip_menu_id` = 4533 WHERE `entry` IN (3044);
UPDATE `creature_template` SET `gossip_menu_id` = 4534 WHERE `entry` IN (3047);
UPDATE `creature_template` SET `gossip_menu_id` = 4535 WHERE `entry` IN (3049);
UPDATE `creature_template` SET `gossip_menu_id` = 4536 WHERE `entry` IN (3048);
UPDATE `creature_template` SET `gossip_menu_id` = 4544 WHERE `entry` IN (45339);
UPDATE `creature_template` SET `gossip_menu_id` = 4553 WHERE `entry` IN (7312);
UPDATE `creature_template` SET `gossip_menu_id` = 4556 WHERE `entry` IN (5148);
UPDATE `creature_template` SET `gossip_menu_id` = 4558 WHERE `entry` IN (5142);
UPDATE `creature_template` SET `gossip_menu_id` = 4560 WHERE `entry` IN (5143);
UPDATE `creature_template` SET `gossip_menu_id` = 4570 WHERE `entry` IN (5113);
UPDATE `creature_template` SET `gossip_menu_id` = 4572 WHERE `entry` IN (4092);
UPDATE `creature_template` SET `gossip_menu_id` = 4573 WHERE `entry` IN (4091);
UPDATE `creature_template` SET `gossip_menu_id` = 4574 WHERE `entry` IN (4090);
UPDATE `creature_template` SET `gossip_menu_id` = 4575 WHERE `entry` IN (4215);
UPDATE `creature_template` SET `gossip_menu_id` = 4577 WHERE `entry` IN (4214);
UPDATE `creature_template` SET `gossip_menu_id` = 4578 WHERE `entry` IN (4089);
UPDATE `creature_template` SET `gossip_menu_id` = 4579 WHERE `entry` IN (7315);
UPDATE `creature_template` SET `gossip_menu_id` = 4602 WHERE `entry` IN (50028);
UPDATE `creature_template` SET `gossip_menu_id` = 4603 WHERE `entry` IN (3324);
UPDATE `creature_template` SET `gossip_menu_id` = 4604 WHERE `entry` IN (3325);
UPDATE `creature_template` SET `gossip_menu_id` = 4606 WHERE `entry` IN (3034);
UPDATE `creature_template` SET `gossip_menu_id` = 4607 WHERE `entry` IN (3036);
UPDATE `creature_template` SET `gossip_menu_id` = 4621 WHERE `entry` IN (4138);
UPDATE `creature_template` SET `gossip_menu_id` = 4642 WHERE `entry` IN (988);
UPDATE `creature_template` SET `gossip_menu_id` = 4643 WHERE `entry` IN (3156);
UPDATE `creature_template` SET `gossip_menu_id` = 4646 WHERE `entry` IN (8142);
UPDATE `creature_template` SET `gossip_menu_id` = 4649 WHERE `entry` IN (913);
UPDATE `creature_template` SET `gossip_menu_id` = 4656 WHERE `entry` IN (2127);
UPDATE `creature_template` SET `gossip_menu_id` = 4658 WHERE `entry` IN (1411);
UPDATE `creature_template` SET `gossip_menu_id` = 4662 WHERE `entry` IN (8140);
UPDATE `creature_template` SET `gossip_menu_id` = 4664 WHERE `entry` IN (927);
UPDATE `creature_template` SET `gossip_menu_id` = 4666 WHERE `entry` IN (49749);
UPDATE `creature_template` SET `gossip_menu_id` = 4667 WHERE `entry` IN (906);
UPDATE `creature_template` SET `gossip_menu_id` = 4674 WHERE `entry` IN (10930);
UPDATE `creature_template` SET `gossip_menu_id` = 4676 WHERE `entry` IN (916);
UPDATE `creature_template` SET `gossip_menu_id` = 4677 WHERE `entry` IN (1232);
UPDATE `creature_template` SET `gossip_menu_id` = 4679 WHERE `entry` IN (837);
UPDATE `creature_template` SET `gossip_menu_id` = 4681 WHERE `entry` IN (460);
UPDATE `creature_template` SET `gossip_menu_id` = 4682 WHERE `entry` IN (5612);
UPDATE `creature_template` SET `gossip_menu_id` = 4683 WHERE `entry` IN (1229);
UPDATE `creature_template` SET `gossip_menu_id` = 4686 WHERE `entry` IN (944);
UPDATE `creature_template` SET `gossip_menu_id` = 4688 WHERE `entry` IN (3597);
UPDATE `creature_template` SET `gossip_menu_id` = 4692 WHERE `entry` IN (3595);
UPDATE `creature_template` SET `gossip_menu_id` = 4694 WHERE `entry` IN (5501);
UPDATE `creature_template` SET `gossip_menu_id` = 4695 WHERE `entry` IN (3596);
UPDATE `creature_template` SET `gossip_menu_id` = 4697 WHERE `entry` IN (3598);
UPDATE `creature_template` SET `gossip_menu_id` = 4801 WHERE `entry` IN (11401);
UPDATE `creature_template` SET `gossip_menu_id` = 4822 WHERE `entry` IN (2485);
UPDATE `creature_template` SET `gossip_menu_id` = 4825 WHERE `entry` IN (5957);
UPDATE `creature_template` SET `gossip_menu_id` = 4826 WHERE `entry` IN (5958);
UPDATE `creature_template` SET `gossip_menu_id` = 5061 WHERE `entry` IN (13283);
UPDATE `creature_template` SET `gossip_menu_id` = 5123 WHERE `entry` IN (13417);
UPDATE `creature_template` SET `gossip_menu_id` = 6647 WHERE `entry` IN (16679, 23128);
UPDATE `creature_template` SET `gossip_menu_id` = 6649 WHERE `entry` IN (45337);
UPDATE `creature_template` SET `gossip_menu_id` = 7260 WHERE `entry` IN (35281);
UPDATE `creature_template` SET `gossip_menu_id` = 7263 WHERE `entry` IN (50025);
UPDATE `creature_template` SET `gossip_menu_id` = 7264 WHERE `entry` IN (50021);
UPDATE `creature_template` SET `gossip_menu_id` = 7265 WHERE `entry` IN (50024);
UPDATE `creature_template` SET `gossip_menu_id` = 7357 WHERE `entry` IN (23127, 50019, 50174);
UPDATE `creature_template` SET `gossip_menu_id` = 7366 WHERE `entry` IN (17105);
UPDATE `creature_template` SET `gossip_menu_id` = 7377 WHERE `entry` IN (17204);
UPDATE `creature_template` SET `gossip_menu_id` = 8110 WHERE `entry` IN (20407);
UPDATE `creature_template` SET `gossip_menu_id` = 9578 WHERE `entry` IN (27705);
UPDATE `creature_template` SET `gossip_menu_id` = 9580 WHERE `entry` IN (27704);
UPDATE `creature_template` SET `gossip_menu_id` = 9581 WHERE `entry` IN (27703);
UPDATE `creature_template` SET `gossip_menu_id` = 9692 WHERE `entry` IN (28472);
UPDATE `creature_template` SET `gossip_menu_id` = 9792 WHERE `entry` IN (29194);
UPDATE `creature_template` SET `gossip_menu_id` = 9793 WHERE `entry` IN (29195);
UPDATE `creature_template` SET `gossip_menu_id` = 10371 WHERE `entry` IN (29196);
UPDATE `creature_template` SET `gossip_menu_id` = 10373 WHERE `entry` IN (4219);
UPDATE `creature_template` SET `gossip_menu_id` = 10549 WHERE `entry` IN (35758);
UPDATE `creature_template` SET `gossip_menu_id` = 10552 WHERE `entry` IN (35786);
UPDATE `creature_template` SET `gossip_menu_id` = 10675 WHERE `entry` IN (34673);
UPDATE `creature_template` SET `gossip_menu_id` = 10681 WHERE `entry` IN (34696);
UPDATE `creature_template` SET `gossip_menu_id` = 10683 WHERE `entry` IN (34689);
UPDATE `creature_template` SET `gossip_menu_id` = 10684 WHERE `entry` IN (34695);
UPDATE `creature_template` SET `gossip_menu_id` = 10685 WHERE `entry` IN (34692);
UPDATE `creature_template` SET `gossip_menu_id` = 10686 WHERE `entry` IN (34693);
UPDATE `creature_template` SET `gossip_menu_id` = 10694 WHERE `entry` IN (35839, 44455);
UPDATE `creature_template` SET `gossip_menu_id` = 10696 WHERE `entry` IN (35873, 44459);
UPDATE `creature_template` SET `gossip_menu_id` = 10697 WHERE `entry` IN (35874, 44461);
UPDATE `creature_template` SET `gossip_menu_id` = 10698 WHERE `entry` IN (35872, 44465);
UPDATE `creature_template` SET `gossip_menu_id` = 10699 WHERE `entry` IN (35871, 44464);
UPDATE `creature_template` SET `gossip_menu_id` = 10700 WHERE `entry` IN (35870, 44468);
UPDATE `creature_template` SET `gossip_menu_id` = 10702 WHERE `entry` IN (35869, 44469);
UPDATE `creature_template` SET `gossip_menu_id` = 10821 WHERE `entry` IN (34697);
UPDATE `creature_template` SET `gossip_menu_id` = 10834 WHERE `entry` IN (36628, 38799);
UPDATE `creature_template` SET `gossip_menu_id` = 10835 WHERE `entry` IN (36629, 38798);
UPDATE `creature_template` SET `gossip_menu_id` = 10836 WHERE `entry` IN (36651, 38793);
UPDATE `creature_template` SET `gossip_menu_id` = 10837 WHERE `entry` IN (36631, 38465, 38794);
UPDATE `creature_template` SET `gossip_menu_id` = 10838 WHERE `entry` IN (36632, 38795);
UPDATE `creature_template` SET `gossip_menu_id` = 10840 WHERE `entry` IN (38797);
UPDATE `creature_template` SET `gossip_menu_id` = 10843 WHERE `entry` IN (38796);
UPDATE `creature_template` SET `gossip_menu_id` = 10878 WHERE `entry` IN (37121);
UPDATE `creature_template` SET `gossip_menu_id` = 10879 WHERE `entry` IN (37115);
UPDATE `creature_template` SET `gossip_menu_id` = 10977 WHERE `entry` IN (38037);
UPDATE `creature_template` SET `gossip_menu_id` = 10985 WHERE `entry` IN (38244);
UPDATE `creature_template` SET `gossip_menu_id` = 10986 WHERE `entry` IN (38245);
UPDATE `creature_template` SET `gossip_menu_id` = 10987 WHERE `entry` IN (38246);
UPDATE `creature_template` SET `gossip_menu_id` = 11620 WHERE `entry` IN (42331);
UPDATE `creature_template` SET `gossip_menu_id` = 11621 WHERE `entry` IN (42366);
UPDATE `creature_template` SET `gossip_menu_id` = 11645 WHERE `entry` IN (42618);
UPDATE `creature_template` SET `gossip_menu_id` = 11766 WHERE `entry` IN (37724, 43004, 43015, 43796, 43870, 44735);
UPDATE `creature_template` SET `gossip_menu_id` = 11767 WHERE `entry` IN (37737, 43001, 43013, 43795, 44725, 50035);
UPDATE `creature_template` SET `gossip_menu_id` = 11810 WHERE `entry` IN (43006);
UPDATE `creature_template` SET `gossip_menu_id` = 11817 WHERE `entry` IN (43011, 43277, 44247, 44249, 46983, 50497);
UPDATE `creature_template` SET `gossip_menu_id` = 11824 WHERE `entry` IN (44380);
UPDATE `creature_template` SET `gossip_menu_id` = 11829 WHERE `entry` IN (44395);
UPDATE `creature_template` SET `gossip_menu_id` = 11831 WHERE `entry` IN (43455);
UPDATE `creature_template` SET `gossip_menu_id` = 11875 WHERE `entry` IN (44723);
UPDATE `creature_template` SET `gossip_menu_id` = 11877 WHERE `entry` IN (50034);
UPDATE `creature_template` SET `gossip_menu_id` = 11878 WHERE `entry` IN (44740);
UPDATE `creature_template` SET `gossip_menu_id` = 11879 WHERE `entry` IN (44743);
UPDATE `creature_template` SET `gossip_menu_id` = 11906 WHERE `entry` IN (44978);
UPDATE `creature_template` SET `gossip_menu_id` = 11912 WHERE `entry` IN (45019, 50006);
UPDATE `creature_template` SET `gossip_menu_id` = 11913 WHERE `entry` IN (45023);
UPDATE `creature_template` SET `gossip_menu_id` = 11932 WHERE `entry` IN (45138, 49998);
UPDATE `creature_template` SET `gossip_menu_id` = 11933 WHERE `entry` IN (7311, 50002);
UPDATE `creature_template` SET `gossip_menu_id` = 12004 WHERE `entry` IN (45306);
UPDATE `creature_template` SET `gossip_menu_id` = 12010 WHERE `entry` IN (45347);
UPDATE `creature_template` SET `gossip_menu_id` = 12048 WHERE `entry` IN (45713);
UPDATE `creature_template` SET `gossip_menu_id` = 12049 WHERE `entry` IN (45714, 49896);
UPDATE `creature_template` SET `gossip_menu_id` = 12050 WHERE `entry` IN (45095, 50015);
UPDATE `creature_template` SET `gossip_menu_id` = 12051 WHERE `entry` IN (45717);
UPDATE `creature_template` SET `gossip_menu_id` = 12052 WHERE `entry` IN (45718, 49900);
UPDATE `creature_template` SET `gossip_menu_id` = 12053 WHERE `entry` IN (45720, 49895);
UPDATE `creature_template` SET `gossip_menu_id` = 12151 WHERE `entry` IN (46667);
UPDATE `creature_template` SET `gossip_menu_id` = 12233 WHERE `entry` IN (47246, 47247, 47248, 50029);
UPDATE `creature_template` SET `gossip_menu_id` = 12235 WHERE `entry` IN (47253);
UPDATE `creature_template` SET `gossip_menu_id` = 12341 WHERE `entry` IN (47767, 47788, 50032);
UPDATE `creature_template` SET `gossip_menu_id` = 12344 WHERE `entry` IN (45709);
UPDATE `creature_template` SET `gossip_menu_id` = 12513 WHERE `entry` IN (49736, 50500);
UPDATE `creature_template` SET `gossip_menu_id` = 12516 WHERE `entry` IN (49741, 50160);
UPDATE `creature_template` SET `gossip_menu_id` = 12517 WHERE `entry` IN (49745, 50498);
UPDATE `creature_template` SET `gossip_menu_id` = 12521 WHERE `entry` IN (49760);
UPDATE `creature_template` SET `gossip_menu_id` = 12522 WHERE `entry` IN (49769, 50156);
UPDATE `creature_template` SET `gossip_menu_id` = 12523 WHERE `entry` IN (49781);
UPDATE `creature_template` SET `gossip_menu_id` = 12524 WHERE `entry` IN (49782);
UPDATE `creature_template` SET `gossip_menu_id` = 12525 WHERE `entry` IN (49786);
UPDATE `creature_template` SET `gossip_menu_id` = 12526 WHERE `entry` IN (49791);
UPDATE `creature_template` SET `gossip_menu_id` = 12527 WHERE `entry` IN (49793);
UPDATE `creature_template` SET `gossip_menu_id` = 12528 WHERE `entry` IN (49806);
UPDATE `creature_template` SET `gossip_menu_id` = 12529 WHERE `entry` IN (43464, 49808);
UPDATE `creature_template` SET `gossip_menu_id` = 12533 WHERE `entry` IN (50155);
UPDATE `creature_template` SET `gossip_menu_id` = 12535 WHERE `entry` IN (50157);
UPDATE `creature_template` SET `gossip_menu_id` = 12536 WHERE `entry` IN (49939, 50158);
UPDATE `creature_template` SET `gossip_menu_id` = 12537 WHERE `entry` IN (49940);
UPDATE `creature_template` SET `gossip_menu_id` = 12539 WHERE `entry` IN (49942, 50171, 50505, 50506, 50507);
UPDATE `creature_template` SET `gossip_menu_id` = 12543 WHERE `entry` IN (50027);
UPDATE `creature_template` SET `gossip_menu_id` = 12606 WHERE `entry` IN (50690);
UPDATE `creature_template` SET `gossip_menu_id` = 12670 WHERE `entry` IN (5750, 5815, 6027, 6328, 6373, 6374, 12776, 15494, 23535);
UPDATE `creature_template` SET `gossip_menu_id` = 12714 WHERE `entry` IN (50163, 50501);
UPDATE `creature_template` SET `gossip_menu_id` = 13895 WHERE `entry` IN (63332);
UPDATE `creature_template` SET `gossip_menu_id` = 14136 WHERE `entry` IN (15279);
UPDATE `creature_template` SET `gossip_menu_id` = 14137 WHERE `entry` IN (15280);
UPDATE `creature_template` SET `gossip_menu_id` = 14138 WHERE `entry` IN (15283);
UPDATE `creature_template` SET `gossip_menu_id` = 14139 WHERE `entry` IN (15284);
UPDATE `creature_template` SET `gossip_menu_id` = 14140 WHERE `entry` IN (15285);
UPDATE `creature_template` SET `gossip_menu_id` = 14141 WHERE `entry` IN (15513);
UPDATE `creature_template` SET `gossip_menu_id` = 14144 WHERE `entry` IN (16270);
UPDATE `creature_template` SET `gossip_menu_id` = 14199 WHERE `entry` IN (43010, 43012);

-- talents are changed freely and the second specialization is gone: the old options are removed
DELETE `l` FROM `gossip_menu_option_locale` AS `l` JOIN `gossip_menu_option` AS `o` ON `o`.`MenuID` = `l`.`MenuID` AND `o`.`OptionID` = `l`.`OptionID` WHERE `o`.`OptionText` IN ('I wish to unlearn my talents.', 'Learn about Dual Talent Specialization.', 'I wish to know about Dual Talent Specialization.', 'Purchase a Dual Talent Specialization', 'Purchase a Dual Talent Specialization.', 'How to learn dual specialization?');
DELETE FROM `gossip_menu_option` WHERE `OptionText` IN ('I wish to unlearn my talents.', 'Learn about Dual Talent Specialization.', 'I wish to know about Dual Talent Specialization.', 'Purchase a Dual Talent Specialization', 'Purchase a Dual Talent Specialization.', 'How to learn dual specialization?');

-- Gilneas profession trainers: their 7.3.5 greeting
UPDATE `creature_template` SET `gossip_menu_id` = 12180 WHERE `entry` = 50247;
UPDATE `creature_template` SET `gossip_menu_id` = 5853 WHERE `entry` = 50567;
UPDATE `creature_template` SET `gossip_menu_id` = 5665 WHERE `entry` = 50570;
UPDATE `creature_template` SET `gossip_menu_id` = 5855 WHERE `entry` = 50574;
