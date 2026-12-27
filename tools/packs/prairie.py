# SPDX-License-Identifier: GPL-3.0-only
"""The Prairie pack's pictures (tools/make_pack.py), drawn like the built-in friends (tools/gen_kid_art.py): shapes on a
48 x 48 grid, outlined, eyes and a smile where the toy can blink and sing them. Animals and a flower from the
Nebraska prairie. Its names, sounds, skies and beats are in prairie.json."""
import math

from gen_kid_art import C, Pic

C.update(pr_crane=(186, 192, 208), pr_dcrane=(136, 142, 166), pr_bill=(92, 84, 96), pr_leg=(104, 96, 116),
         pr_fur=(150, 92, 48), pr_dfur=(108, 62, 34), pr_mane=(82, 48, 34), pr_dmane=(58, 34, 30), pr_horn=(238, 222, 190),
         pr_muzzle=(128, 88, 74), pr_lark=(255, 214, 40), pr_dlark=(230, 168, 20), pr_wing=(176, 132, 84),
         pr_dwing=(122, 84, 50), pr_buff=(246, 228, 192), pr_dog=(220, 170, 104), pr_ddog=(178, 124, 66),
         pr_soil=(134, 88, 54), pr_dsoil=(98, 62, 42), pr_grass=(120, 190, 70), pr_hen=(190, 140, 88), pr_dhen=(120, 78, 48),
         pr_sac=(255, 150, 40), pr_dsac=(226, 104, 28), pr_prong=(222, 150, 84), pr_dprong=(176, 106, 54),
         pr_coat=(166, 160, 158), pr_dcoat=(118, 110, 112), pr_mask=(74, 62, 72), pr_petal=(226, 120, 206),
         pr_dpetal=(178, 78, 170), pr_dgrass=(70, 146, 62), pr_wood=(168, 112, 66))


def sandhill_crane():            # a sandhill crane, tall and grey with a red cap, one wing up: they dance on the Platte in March
    p = Pic()
    p.line([(21, 34), (20, 45)], "pr_leg", 2); p.line([(28, 34), (29, 45)], "pr_leg", 2)   # long legs
    p.line([(16, 45), (22, 45)], "pr_leg", 2); p.line([(26, 45), (32, 45)], "pr_leg", 2)
    p.poly([(28, 26), (33, 9), (37, 13), (40, 11), (41, 16), (44, 16), (42, 22), (44, 24), (35, 33)], "pr_dcrane")   # a wing, up
    p.line([(31, 26), (36, 15)], "pr_crane", 2); p.line([(34, 28), (40, 18)], "pr_crane", 2)
    p.ball(27, 30, 11, 7, "pr_crane", "pr_dcrane")               # the body
    p.poly([(34, 27), (43, 32), (42, 36), (38, 35), (36, 38), (30, 35)], "pr_dcrane")   # the bustle of tail feathers
    p.line([(20, 30), (15, 23), (16, 14)], "pr_crane", 5)        # the long neck
    p.ball(16, 11, 7, 7, "pr_crane", "pr_dcrane")                # the head
    p.poly([(10, 11), (0, 14), (10, 16)], "pr_bill")             # the bill
    p.ell(15, 13, 5, 3, "white")                                 # white cheeks
    p.ell(15, 5, 5, 2, "red"); p.rect(11, 5, 19, 7, "red")       # the red cap
    p.eye(15, 10, 2)
    return p.done()


def bison():                     # a bison: a great shaggy head and hump, small horns, a beard
    p = Pic()
    p.rect(12, 38, 17, 45, "pr_dfur"); p.rect(31, 38, 36, 45, "pr_dfur")   # legs
    p.rect(12, 44, 17, 45, "black"); p.rect(31, 44, 36, 45, "black")       # hooves
    p.ball(24, 23, 20, 19, "pr_fur", "pr_dfur")                  # the hump and shoulders
    p.poly([(9, 17), (4, 14), (3, 7), (7, 9), (13, 14)], "pr_horn")        # horns
    p.poly([(39, 17), (44, 14), (45, 7), (41, 9), (35, 14)], "pr_horn")
    p.ball(24, 25, 15, 13, "pr_mane", "pr_dmane")                # the head, darker
    for x, y in ((14, 14), (19, 11), (24, 10), (29, 11), (34, 14)):        # a mop of curls on top
        p.ball(x, y, 4, 4, "pr_mane", "pr_dmane")
    p.poly([(17, 36), (31, 36), (27, 43), (24, 45), (21, 43)], "pr_dmane")   # the beard
    p.ell(24, 31, 9, 6, "pr_muzzle")                             # the muzzle
    p.ell(20, 29, 1, 1, "black"); p.ell(28, 29, 1, 1, "black")   # nostrils
    p.eye(17, 21, 3); p.eye(31, 21, 3)
    p.smile(24, 33, 3)
    p.cheek(12, 27); p.cheek(36, 27)
    return p.done()


def meadowlark():                # a western meadowlark, Nebraska's state bird, on a fence post: yellow, with a black V
    p = Pic()
    p.rect(18, 38, 30, 46, "pr_wood"); p.rect(27, 38, 30, 46, "pr_dsoil")  # the fence post
    p.line([(22, 41), (22, 46)], "pr_dsoil", 1)
    p.poly([(33, 28), (44, 38), (40, 41), (30, 36)], "pr_dwing")   # the tail
    p.line([(36, 32), (42, 39)], "white", 1)                     # .. white at its edge
    p.ball(24, 26, 14, 13, "pr_wing", "pr_dwing")                # the back and wings
    p.ball(23, 27, 10, 12, "pr_lark", "pr_dlark")                # the yellow breast
    p.line([(15, 23), (23, 31), (31, 23)], "black", 3)           # the black V
    p.ball(24, 13, 11, 10, "pr_wing", "pr_dwing")                # the head
    p.ell(24, 17, 8, 5, "pr_lark")                               # a yellow throat
    p.rect(23, 3, 25, 9, "pr_buff")                              # the stripe on its crown
    p.line([(15, 8), (20, 7)], "pr_buff", 2); p.line([(28, 7), (33, 8)], "pr_buff", 2)   # pale brows
    p.poly([(21, 15), (27, 15), (24, 19)], "pr_bill")            # the bill
    p.line([(20, 38), (20, 40)], "pr_sac", 2); p.line([(27, 38), (27, 40)], "pr_sac", 2)   # feet
    p.eye(18, 13, 3); p.eye(30, 13, 3)
    return p.done()


def prairie_dog():               # a prairie dog, up on its hind legs at the door of its burrow
    p = Pic()
    p.ell(24, 44, 21, 5, "pr_dsoil"); p.ell(23, 43, 19, 4, "pr_soil")      # the mound
    p.ell(13, 9, 3, 3, "pr_ddog"); p.ell(35, 9, 3, 3, "pr_ddog")           # small round ears
    p.ball(24, 32, 11, 13, "pr_dog", "pr_ddog")                  # the body
    p.ell(24, 34, 7, 10, "pr_buff")                              # the tummy
    p.ball(24, 15, 13, 11, "pr_dog", "pr_ddog")                  # the head
    p.ell(24, 20, 7, 4, "pr_buff")                               # the muzzle
    p.ell(24, 17, 2, 1, "black")                                 # the nose
    p.line([(15, 28), (21, 32)], "pr_ddog", 4); p.line([(33, 28), (27, 32)], "pr_ddog", 4)   # paws together
    p.ell(22, 32, 2, 2, "pr_dog"); p.ell(26, 32, 2, 2, "pr_dog")
    p.eye(18, 13, 3); p.eye(30, 13, 3)
    p.smile(24, 21, 2)
    p.rect(23, 23, 25, 24, "white")                              # two front teeth
    p.cheek(14, 19); p.cheek(34, 19)
    for x in (7, 11, 37, 41):                                    # grass
        p.line([(x, 44), (x - 1, 39)], "pr_grass", 1); p.line([(x, 44), (x + 2, 40)], "pr_grass", 1)
    return p.done()


def prairie_chicken():           # a greater prairie chicken, dancing: orange cheeks puffed out, neck feathers and tail up
    p = Pic()
    for a in range(-60, 61, 20):                                 # the tail, fanned
        x, y = 24 + 21 * math.sin(math.radians(a)), 27 - 21 * math.cos(math.radians(a))
        p.line([(24, 27), (x, y)], "pr_dhen", 6)
    p.line([(19, 40), (17, 45)], "pr_dsac", 2); p.line([(29, 40), (31, 45)], "pr_dsac", 2)   # stamping feet
    p.line([(13, 45), (19, 45)], "pr_dsac", 2); p.line([(29, 45), (35, 45)], "pr_dsac", 2)
    p.ball(24, 32, 15, 11, "pr_hen", "pr_dhen")                  # the body
    for y in (35, 39):                                           # .. barred
        p.line([(14, y), (24, y + 2), (34, y)], "pr_buff", 1)
    p.poly([(17, 13), (12, 1), (20, 7)], "pr_dhen"); p.poly([(31, 13), (36, 1), (28, 7)], "pr_dhen")   # neck feathers, up
    p.ball(24, 17, 10, 11, "pr_hen", "pr_dhen")                  # the head and neck
    p.ball(12, 25, 6, 6, "pr_sac", "pr_dsac"); p.ball(36, 25, 6, 6, "pr_sac", "pr_dsac")     # the air sacs, puffed out
    p.px(10, 22, "white"); p.px(34, 22, "white")
    p.line([(16, 10), (21, 9)], "pr_sac", 2); p.line([(27, 9), (32, 10)], "pr_sac", 2)       # orange brows
    p.poly([(21, 19), (27, 19), (24, 23)], "pr_bill")            # the beak
    p.eye(19, 15, 3); p.eye(29, 15, 3)
    return p.done()


def pronghorn():                 # a pronghorn, the fastest runner in North America: black horns with a prong, a striped throat
    p = Pic()
    for s in (-1, 1):
        p.line([(24 + s * 6, 14), (24 + s * 9, 6), (24 + s * 6, 1)], "pr_bill", 3)   # a horn, hooked at the tip
        p.line([(24 + s * 9, 8), (24 + s * 14, 5)], "pr_bill", 3)  # .. and its prong
        p.poly([(24 + s * 9, 17), (24 + s * 20, 12), (24 + s * 17, 20), (24 + s * 10, 22)], "pr_prong")   # an ear
        p.poly([(24 + s * 11, 18), (24 + s * 17, 14), (24 + s * 15, 19)], "pink")
    p.poly([(16, 30), (32, 30), (37, 45), (11, 45)], "pr_prong")   # the neck and chest
    p.poly([(29, 30), (32, 30), (37, 45), (33, 45)], "pr_dprong")
    p.rect(16, 35, 32, 37, "white"); p.rect(15, 41, 33, 45, "white")       # white bands on the throat
    p.ball(24, 20, 11, 11, "pr_prong", "pr_dprong")              # the face
    p.ball(24, 27, 7, 7, "white", "pr_buff")                     # a white muzzle
    p.ell(24, 25, 3, 2, "black")                                 # the nose
    p.eye(17, 19, 3); p.eye(31, 19, 3)
    p.smile(24, 29, 2)
    p.cheek(15, 25); p.cheek(33, 25)
    return p.done()


def badger():                    # an American badger at its digging: a flat, wide, grey coat and a white stripe down its face
    p = Pic()
    p.ell(24, 44, 21, 4, "pr_dsoil"); p.ell(23, 43, 18, 3, "pr_soil")      # the dirt it dug
    p.ball(24, 32, 18, 12, "pr_coat", "pr_dcoat")                # the wide, low body
    p.ell(24, 36, 10, 7, "pr_buff")                              # a pale belly
    for s in (-1, 1):                                            # front paws, with long digging claws
        p.ell(24 + s * 12, 39, 4, 4, "pr_mask")
        for k in (-3, 0, 3):
            p.line([(24 + s * 12 + k, 41), (24 + s * 12 + k, 45)], "pr_buff", 1)
        p.ell(24 + s * 12, 10, 4, 4, "pr_mask"); p.ell(24 + s * 12, 10, 2, 2, "pr_buff")   # small round ears
    p.ball(24, 19, 15, 12, "white", "pr_buff")                   # a white face
    for s in (-1, 1):                                            # a dark patch over each eye, and a badge on each cheek
        p.poly([(24 + s * 4, 7), (24 + s * 10, 8), (24 + s * 13, 14), (24 + s * 12, 23), (24 + s * 6, 26), (24 + s * 3, 20)], "pr_mask")
    p.ell(24, 26, 6, 5, "pr_buff")                               # the snout
    p.ell(24, 23, 3, 2, "black")                                 # the nose
    p.eye(17, 17, 3); p.eye(31, 17, 3)
    p.smile(24, 27, 3)
    p.cheek(13, 25); p.cheek(35, 25)
    return p.done()


def coneflower():                # a purple coneflower: petals that hang down, a spiky orange cone, two leaves for arms
    p = Pic()
    p.line([(24, 28), (24, 46)], "pr_dgrass", 3)                 # the stem
    p.poly([(24, 43), (14, 41), (7, 33), (17, 35)], "pr_grass"); p.poly([(24, 41), (34, 39), (41, 31), (31, 33)], "pr_dgrass")
    for x, y, c in ((5, 27, "pr_dpetal"), (43, 27, "pr_dpetal"), (12, 32, "pr_petal"), (36, 32, "pr_petal"),
                    (19, 34, "pr_dpetal"), (29, 34, "pr_dpetal"), (24, 35, "pr_petal")):      # the petals, drooping
        p.line([(24 + (x - 24) * 0.45, 17), (x, y)], c, 7); p.ell(x, y, 3, 3, c)
    for k in range(-5, 6):                                       # the cone's spikes
        a = math.radians(k * 17)
        p.line([(24, 16), (24 + 15 * math.sin(a), 16 - 14 * math.cos(a))], "pr_dsac", 2)
    p.ball(24, 16, 13, 12, "pr_sac", "pr_dsac")                  # the cone, and its face
    for x, y in ((19, 7), (24, 6), (29, 7), (16, 10), (32, 10), (21, 9), (27, 9)):
        p.px(x, y, "pr_lark")
    p.eye(19, 15, 3); p.eye(29, 15, 3)
    p.smile(24, 21, 3)
    p.cheek(14, 20); p.cheek(34, 20)
    return p.done()


PICTURES = {"sandhill crane": sandhill_crane, "bison": bison, "meadowlark": meadowlark, "prairie dog": prairie_dog,
            "prairie chicken": prairie_chicken, "pronghorn": pronghorn, "badger": badger, "coneflower": coneflower}
