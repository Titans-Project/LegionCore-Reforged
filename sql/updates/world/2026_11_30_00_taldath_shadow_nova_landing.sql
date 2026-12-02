-- By Any Means: Taldath's Grip of Agony is no longer cast, so nothing is bound to it any more
DELETE FROM `spell_script_names` WHERE `spell_id` = 191030;

-- the Shadow Nova throws the hunter further from Taldath, at the foot of the stairs
DELETE FROM `spell_target_position` WHERE `id` = 191144;
INSERT INTO `spell_target_position` (`id`, `target_map`, `target_position_x`, `target_position_y`, `target_position_z`, `target_orientation`) VALUES
(191144, 1494, 1342.29, -262.41, 38.66, 6.2715);
