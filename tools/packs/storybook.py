# SPDX-License-Identifier: GPL-3.0-only
"""The Storybook pack's pictures (tools/make_pack.py), drawn like the built-in friends (tools/gen_kid_art.py): shapes on a
48 x 48 grid, outlined, eyes and a smile where the toy can blink and sing them. Original designs of figures from old
nursery rhymes, fables and fairy tales, all of them public domain; none follows a film's or a studio's look. Its names,
sounds, skies and beats are in storybook.json."""
from gen_kid_art import C, Pic

C.update(sb_egg=(255, 240, 206), sb_degg=(222, 196, 150), sb_brick=(196, 84, 60), sb_dbrick=(140, 52, 40),
         sb_mortar=(232, 206, 180), sb_hare=(196, 148, 98), sb_dhare=(146, 100, 60), sb_belly=(246, 230, 204),
         sb_wicker=(210, 160, 90), sb_dwicker=(160, 110, 54), sb_bowl=(120, 170, 236), sb_oat=(244, 226, 180),
         sb_fiddle=(190, 96, 40), sb_dfiddle=(124, 56, 24), sb_cat=(150, 156, 178), sb_dcat=(104, 108, 132),
         sb_swan=(252, 252, 255), sb_dswan=(206, 214, 236), sb_pond=(110, 176, 240), sb_beak=(255, 140, 40),
         sb_gold=(255, 200, 40), sb_dgold=(222, 150, 24), sb_frog=(96, 200, 90), sb_dfrog=(52, 140, 60),
         sb_lfrog=(200, 240, 150))


def humpty_dumpty():             # an egg in a bow tie, sitting on a brick wall, legs dangling over the front
    p = Pic()
    p.ball(24, 19, 13, 16, "sb_egg", "sb_degg")                  # the egg
    p.line([(12, 22), (5, 17)], "sb_egg", 3); p.line([(36, 22), (43, 17)], "sb_egg", 3)   # arms out, for balance
    p.ell(5, 16, 2, 2, "white"); p.ell(43, 16, 2, 2, "white")    # white gloves
    p.rect(4, 32, 44, 46, "sb_brick")                            # the wall
    for y in (36, 41):                                           # mortar between the rows
        p.line([(4, y), (44, y)], "sb_mortar", 1)
    for y0, y1, xs in ((32, 36, (12, 24, 36)), (36, 41, (6, 18, 30, 42)), (41, 46, (12, 24, 36))):
        for x in xs:
            p.line([(x, y0), (x, y1)], "sb_mortar", 1)
    p.rect(4, 44, 44, 46, "sb_dbrick")
    p.line([(19, 32), (18, 40)], "sb_egg", 3); p.line([(29, 32), (30, 40)], "sb_egg", 3)   # legs over the edge
    p.ell(17, 41, 3, 2, "black"); p.ell(31, 41, 3, 2, "black")   # shoes
    p.poly([(17, 26), (24, 29), (31, 26), (31, 32), (24, 29), (17, 32)], "blue")   # the bow tie
    p.ell(24, 29, 2, 2, "dblue")
    p.eye(19, 15, 3); p.eye(29, 15, 3)
    p.smile(24, 22, 3)
    p.cheek(15, 21); p.cheek(33, 21)
    return p.done()


def little_red():                # a girl in a red hooded cape, carrying a basket to her grandmother's
    p = Pic()
    p.poly([(24, 12), (40, 45), (8, 45)], "red")                 # the cape
    p.poly([(24, 12), (40, 45), (34, 45)], "dred")               # .. its shaded side
    p.ell(24, 18, 13, 13, "red")                                 # the hood
    p.ball(24, 19, 9, 9, "tan", "dtan")                          # the face
    p.ell(24, 11, 8, 3, "dbrown")                                # a fringe of hair
    p.line([(18, 30), (30, 30)], "white", 2)                     # the hood's ribbon, tied
    p.ell(24, 30, 2, 2, "white")
    p.line([(28, 37), (31, 28), (40, 28), (42, 37)], "sb_dwicker", 2)   # the basket's handle
    p.ball(35, 39, 8, 5, "sb_wicker", "sb_dwicker")              # the basket
    p.line([(28, 39), (42, 39)], "sb_dwicker", 1)
    p.poly([(29, 34), (41, 34), (39, 37), (31, 37)], "white")    # a cloth over the treats
    p.rect(33, 34, 35, 37, "red")
    p.ell(30, 36, 2, 2, "tan")                                   # a hand on the basket
    p.eye(20, 19, 3); p.eye(28, 19, 3)
    p.smile(24, 24, 2)
    p.cheek(17, 23); p.cheek(31, 23)
    return p.done()


def goldilocks():                # a girl with a mop of golden curls and a bowl of porridge (just right)
    p = Pic()
    p.poly([(15, 30), (33, 30), (38, 45), (10, 45)], "blue")     # a blue dress
    p.poly([(29, 30), (33, 30), (38, 45), (33, 45)], "dblue")
    for x, y in ((11, 12), (37, 12), (9, 20), (39, 20), (10, 28), (38, 28), (14, 7), (34, 7), (20, 5), (28, 5), (24, 5)):
        p.ball(x, y, 5, 5, "sb_gold", "sb_dgold")                # curls all round
    p.ball(24, 18, 11, 11, "tan", "dtan")                        # the face
    p.ell(18, 8, 5, 3, "sb_gold"); p.ell(30, 8, 5, 3, "sb_gold"); p.ell(24, 7, 4, 3, "sb_gold")   # a fringe of curls
    p.ball(24, 36, 9, 4, "sb_bowl", "dblue")                     # the porridge bowl, held in front
    p.ell(24, 33, 8, 2, "sb_oat")                                # .. full of porridge
    p.line([(28, 33), (33, 26)], "silver", 2)                    # a spoon
    p.ell(15, 36, 2, 2, "tan"); p.ell(33, 36, 2, 2, "tan")       # hands
    p.eye(19, 18, 3); p.eye(29, 18, 3)
    p.smile(24, 24, 2)
    p.cheek(15, 23); p.cheek(33, 23)
    return p.done()


def hare():                      # the hare from the race with the tortoise: long ears, long feet, a number on its vest
    p = Pic()
    p.ell(17, 11, 3, 9, "sb_hare"); p.ell(31, 11, 3, 9, "sb_hare")   # ears, tall
    p.ell(17, 11, 1, 6, "pink"); p.ell(31, 11, 1, 6, "pink")
    p.ell(15, 44, 7, 2, "sb_hare"); p.ell(33, 44, 7, 2, "sb_hare")   # long feet
    p.ball(24, 34, 10, 10, "sb_hare", "sb_dhare")                # the body
    p.ell(24, 35, 6, 7, "sb_belly")
    p.rect(19, 31, 29, 39, "white")                              # its racing number
    p.line([(23, 33), (25, 32), (25, 38)], "red", 2); p.line([(23, 38), (27, 38)], "red", 1)   # a 1
    p.ball(24, 20, 11, 10, "sb_hare", "sb_dhare")                # the head
    p.ell(24, 25, 5, 3, "sb_belly")                              # the muzzle
    p.ell(24, 23, 2, 1, "pink")                                  # the nose
    for s in (-1, 1):                                            # whiskers
        p.line([(24 + s * 5, 25), (24 + s * 11, 24)], "sb_dhare", 1)
    p.eye(19, 18, 3); p.eye(29, 18, 3)
    p.smile(24, 27, 2)
    p.cheek(15, 23); p.cheek(33, 23)
    return p.done()


def frog_prince():               # a frog in a little gold crown, with the golden ball from the well
    p = Pic()
    p.ball(38, 40, 6, 6, "sb_gold", "sb_dgold")                  # the golden ball
    p.px(36, 37, "white"); p.px(37, 37, "white")
    p.ell(10, 42, 6, 3, "sb_frog"); p.ell(30, 42, 6, 3, "sb_frog")   # feet
    p.ball(20, 32, 15, 11, "sb_frog", "sb_dfrog")                # the body and head, one round shape
    p.ell(20, 35, 9, 6, "sb_lfrog")                              # the pale tummy
    p.ball(12, 20, 6, 6, "sb_frog", "sb_dfrog"); p.ball(28, 20, 6, 6, "sb_frog", "sb_dfrog")   # eye bumps
    p.poly([(14, 15), (14, 7), (17, 11), (20, 5), (23, 11), (26, 7), (26, 15)], "sb_gold")     # the crown
    p.rect(14, 13, 26, 15, "sb_dgold")
    p.px(20, 8, "red")
    p.eye(12, 20, 3); p.eye(28, 20, 3)
    p.smile(20, 29, 5)
    p.cheek(8, 28); p.cheek(32, 28)
    return p.done()


def fiddle_cat():                # the cat with the fiddle, from "Hey Diddle Diddle", playing it
    p = Pic()
    p.ell(17, 44, 4, 2, "sb_cat"); p.ell(31, 44, 4, 2, "sb_cat")   # feet
    p.ball(24, 35, 10, 10, "sb_cat", "sb_dcat")                  # the body
    p.ell(24, 37, 5, 6, "white")                                 # a white chest
    p.line([(33, 38), (42, 34), (43, 28)], "sb_cat", 3)          # the tail, curling up
    p.poly([(13, 13), (14, 2), (21, 9)], "sb_cat"); p.poly([(35, 13), (34, 2), (27, 9)], "sb_cat")   # ears
    p.poly([(15, 11), (15, 5), (19, 9)], "pink"); p.poly([(33, 11), (33, 5), (29, 9)], "pink")
    p.ball(24, 17, 12, 10, "sb_cat", "sb_dcat")                  # the head
    p.ell(24, 22, 5, 3, "white")                                 # the muzzle
    p.poly([(23, 20), (25, 20), (24, 21)], "pink")               # the nose
    p.poly([(4, 30), (14, 25), (22, 29), (20, 33), (12, 36), (6, 36)], "sb_fiddle")   # the fiddle, under its chin
    p.poly([(4, 30), (8, 28), (10, 30), (8, 33)], "sb_dfiddle")
    p.line([(9, 31), (20, 28)], "sb_dfiddle", 1)                 # its strings and neck
    p.line([(20, 28), (27, 25)], "black", 2)
    p.line([(4, 22), (21, 38)], "tan", 1)                        # the bow, across the strings
    p.ell(21, 38, 2, 2, "sb_cat")                                # the paw holding it
    p.eye(19, 16, 3); p.eye(29, 16, 3)
    p.smile(24, 24, 2)
    p.cheek(15, 21); p.cheek(33, 21)
    return p.done()


def swan():                      # the ugly duckling, grown into a swan, on the pond
    p = Pic()
    p.ell(24, 44, 22, 2, "sb_pond")                              # the pond
    p.ball(24, 36, 17, 8, "sb_swan", "sb_dswan")                 # the body
    p.poly([(26, 32), (44, 22), (40, 36)], "sb_swan")            # the tail and a raised wing
    for x, y in ((30, 33), (34, 31), (38, 29)):                  # feathers
        p.line([(x, y), (x + 4, y - 2)], "sb_dswan", 1)
    p.line([(14, 34), (9, 26), (10, 17), (15, 12)], "sb_swan", 5)    # the long curved neck
    p.ball(15, 11, 6, 5, "sb_swan", "sb_dswan")                  # the head
    p.poly([(10, 10), (1, 14), (10, 15)], "sb_beak")             # the beak, and its little black knob
    p.rect(9, 10, 10, 11, "black")
    p.dot_eye(16, 9)
    for x, y in ((5, 41), (40, 41)):                             # ripples
        p.line([(x - 2, y), (x + 2, y)], "white", 1)
    return p.done()


PICTURES = {"humpty dumpty": humpty_dumpty, "little red": little_red, "goldilocks": goldilocks, "hare": hare,
            "frog prince": frog_prince, "fiddle cat": fiddle_cat, "swan": swan}
