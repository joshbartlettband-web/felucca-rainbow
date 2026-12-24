# SPDX-License-Identifier: GPL-3.0-only
"""The Christmas pack's pictures (tools/make_pack.py), drawn like the built-in friends (tools/gen_kid_art.py): shapes on a
48 x 48 grid, outlined, eyes and a smile where the toy can blink and sing them. Original designs. Its names, sounds,
skies and beats are in christmas.json."""
from gen_kid_art import C, Pic

C.update(ginger=(196, 118, 56), dginger=(140, 76, 34), icing=(255, 250, 240), fur=(160, 104, 60), dfur=(112, 68, 38),
         cream2=(236, 210, 170), antler=(214, 170, 110), snow=(244, 248, 255), dsnow=(196, 210, 232),
         pine=(40, 150, 80), dpine=(24, 104, 56), wood=(150, 90, 50), dwood=(104, 58, 30), gold=(255, 200, 40),
         skin=(246, 200, 160), nose=(240, 130, 120))


def reindeer():                  # a young reindeer, front on: antlers, a red nose, a bell on its collar
    p = Pic()
    for s in (-1, 1):                                            # antlers
        p.line([(24 + s * 6, 14), (24 + s * 10, 7), (24 + s * 12, 4)], "antler", 2)
        p.line([(24 + s * 10, 7), (24 + s * 15, 6)], "antler", 2)
        p.line([(24 + s * 8, 10), (24 + s * 6, 6)], "antler", 2)
    p.ball(24, 39, 13, 7, "fur", "dfur")                         # the body, sitting
    p.ell(24, 40, 7, 4, "cream2")
    p.ell(8, 18, 4, 2, "fur"); p.ell(40, 18, 4, 2, "fur")        # ears
    p.ball(24, 22, 12, 11, "fur", "dfur")                        # the head
    p.ell(24, 28, 7, 5, "cream2")                                # the muzzle
    p.ell(24, 25, 3, 2, "red")                                   # its red nose
    p.px(23, 24, "white")
    p.eye(19, 19, 3); p.eye(29, 19, 3)
    p.smile(24, 30, 2)
    p.cheek(15, 25); p.cheek(33, 25)
    p.rect(16, 33, 32, 34, "red")                                # the collar and its bell
    p.ball(24, 36, 2, 2, "gold", "dyellow")
    return p.done()


def gingerbread():               # a gingerbread friend with icing trim and buttons
    p = Pic()
    p.line([(13, 24), (5, 30)], "ginger", 6); p.line([(35, 24), (43, 30)], "ginger", 6)    # arms
    p.line([(19, 36), (14, 45)], "ginger", 7); p.line([(29, 36), (34, 45)], "ginger", 7)   # legs
    p.ball(24, 30, 11, 10, "ginger", "dginger")                  # the body
    p.ball(24, 14, 11, 10, "ginger", "dginger")                  # the head
    for x0, y0, x1, y1 in ((3, 29, 7, 31), (41, 29, 45, 31), (12, 43, 16, 44), (32, 43, 36, 44)):   # icing zigzags
        p.line([(x0, y0), (x0 + 1, y1), (x0 + 2, y0), (x0 + 3, y1), (x1, y0)], "icing", 1)
    for y, c in ((26, "red"), (31, "green"), (36, "red")):       # gumdrop buttons
        p.ball(24, y, 2, 2, c, "dred" if c == "red" else "dgreen")
    p.eye(19, 12, 3); p.eye(29, 12, 3)
    p.smile(24, 18, 3)
    p.cheek(15, 17); p.cheek(33, 17)
    return p.done()


def snowy_owl():                 # a round snowy owl in a red scarf
    p = Pic()
    p.ball(24, 30, 15, 15, "snow", "dsnow")                      # body and head in one round shape
    p.poly([(10, 17), (13, 8), (17, 15)], "snow"); p.poly([(38, 17), (35, 8), (31, 15)], "snow")   # ear tufts
    for x, y in ((14, 36), (20, 40), (28, 40), (34, 36), (24, 34), (17, 30), (31, 30)):     # speckles
        p.line([(x - 1, y), (x + 1, y)], "dgrey", 1)
    p.ell(9, 33, 4, 9, "dsnow"); p.ell(39, 33, 4, 9, "dsnow")    # wings
    p.rect(12, 25, 36, 27, "red")                                # the scarf, and its end
    p.poly([(30, 27), (35, 27), (37, 35), (32, 35)], "red")
    p.line([(32, 33), (36, 33)], "dred", 1)
    p.ell(18, 18, 5, 5, "white"); p.ell(30, 18, 5, 5, "white")   # eye rings
    p.eye(18, 18, 3); p.eye(30, 18, 3)
    p.poly([(22, 21), (26, 21), (24, 24)], "orange")             # the beak
    p.ell(18, 44, 2, 1, "orange"); p.ell(30, 44, 2, 1, "orange")   # feet
    return p.done()


def peppermint():                # a round peppermint in its wrapper, red and white swirls, with a face in the middle
    p = Pic()
    for s in (-1, 1):                                            # the wrapper's twisted ends
        p.poly([(24 + s * 14, 24), (24 + s * 22, 17), (24 + s * 20, 24), (24 + s * 22, 31)], "glass")
        p.line([(24 + s * 15, 24), (24 + s * 19, 24)], "dwhite", 1)
    p.ball(24, 24, 15, 15, "white", "dwhite")                    # the mint
    for a in range(0, 360, 45):                                  # its pinwheel of red wedges
        p.pie(24, 24, 14, a + 8, a + 38, "red")
    p.ell(24, 24, 8, 8, "white")                                 # the middle, a white circle, and the face on it
    p.dot_eye(21, 23); p.dot_eye(27, 23)
    p.smile(24, 28, 2)
    p.cheek(18, 27); p.cheek(30, 27)
    return p.done()


def stocking():                  # a Christmas stocking with a fluffy cuff, a star and a toy peeking out
    p = Pic()
    p.ball(35, 5, 4, 4, "yellow", "dyellow")                     # a toy star peeking out of the top
    p.poly([(14, 10), (34, 10), (34, 30), (40, 34), (40, 42), (34, 45), (16, 45), (10, 40), (14, 34)], "red")
    p.ell(25, 41, 15, 5, "red")                                  # the foot, rounded
    p.poly([(26, 32), (40, 34), (40, 42), (30, 40)], "dred")     # the heel's shade
    p.rect(11, 7, 37, 14, "white")                               # the cuff
    for x in range(12, 37, 4):
        p.ell(x, 7, 2, 2, "white"); p.ell(x + 2, 14, 2, 2, "white")
    p.eye(19, 21, 3); p.eye(29, 21, 3)
    p.smile(24, 27, 2)
    p.cheek(15, 26); p.cheek(33, 26)
    for x, y in ((14, 35), (22, 38), (31, 37)):                  # snowflake dots
        p.px(x, y, "white")
    return p.done()


def sleigh():                    # Santa in his red sleigh, waving, with the sack of presents behind him
    p = Pic()
    p.ball(38, 23, 8, 9, "wood", "dwood")                        # the sack
    p.rect(33, 11, 39, 17, "green"); p.rect(35, 11, 37, 17, "gold")   # a present, with its ribbon
    p.rect(40, 14, 45, 19, "blue"); p.rect(40, 16, 45, 17, "gold")
    p.ball(20, 31, 12, 8, "red", "dred")                         # Santa's coat
    p.line([(11, 29), (5, 20)], "red", 4)                        # his arm, up and waving: a cuff and a mitten
    p.rect(2, 18, 7, 19, "white"); p.rect(2, 13, 5, 17, "green"); p.rect(6, 15, 7, 16, "green")
    p.ell(20, 24, 11, 9, "white")                                # his beard
    p.ell(20, 19, 9, 8, "skin")                                  # his face
    p.ell(20, 27, 8, 4, "white")
    p.poly([(11, 11), (15, 4), (22, 1), (28, 4), (32, 13), (28, 12), (27, 9), (29, 12)], "red")   # his hat, flopped over
    p.line([(27, 6), (31, 13)], "dred", 2)
    p.ell(32, 14, 2, 2, "white")                                 # its pompom
    p.rect(10, 10, 30, 13, "white")                              # its fur
    p.eye(16, 19, 3); p.eye(24, 19, 3)
    p.rect(19, 22, 21, 23, "nose")                                # his nose, pink from the cold
    p.cheek(13, 23); p.cheek(27, 23)
    p.smile(20, 26, 2)
    p.poly([(4, 31), (42, 31), (46, 28), (46, 40), (10, 40), (6, 37)], "red")   # the sleigh's body, its back up
    p.poly([(4, 31), (1, 26), (6, 26), (10, 31)], "red")         # its curled front
    p.line([(1, 26), (5, 31), (41, 31), (46, 27)], "gold", 2)     # gold trim along the top
    p.line([(12, 40), (12, 44)], "gold", 2); p.line([(38, 40), (38, 44)], "gold", 2)
    p.line([(4, 45), (44, 45), (46, 42)], "gold", 2)             # the runners, curled up at the ends
    p.line([(4, 45), (2, 42), (4, 40)], "gold", 2)
    return p.done()


def christmas_tree():            # a Christmas tree with a star, lights, and a face
    p = Pic()
    p.rect(21, 40, 27, 44, "wood")                               # the trunk
    p.poly([(24, 6), (36, 22), (12, 22)], "pine")                # three tiers
    p.poly([(24, 14), (39, 32), (9, 32)], "pine")
    p.poly([(24, 22), (43, 42), (5, 42)], "pine")
    for pts in (((12, 22), (36, 22)), ((9, 32), (39, 32)), ((5, 42), (43, 42))):   # each tier's darker edge
        p.line(list(pts), "dpine", 1)
    p.poly([(24, 1), (26, 4), (30, 4), (27, 7), (28, 11), (24, 9), (20, 11), (21, 7), (18, 4), (22, 4)], "gold")   # the star
    for x, y, c in ((15, 29, "red"), (33, 29, "blue"), (11, 39, "gold"), (37, 39, "red"), (24, 37, "blue"),
                    (19, 19, "gold"), (29, 19, "red")):           # lights
        p.ball(x, y, 2, 2, c, "dred" if c == "red" else "dblue" if c == "blue" else "dyellow")
    p.eye(20, 27, 3); p.eye(28, 27, 3)
    p.smile(24, 33, 2)
    p.cheek(16, 32); p.cheek(32, 32)
    return p.done()


def rainbow_tree():              # a Christmas tree in rainbow stripes, red at the top, with little lights
    p = Pic()
    p.ball(24, 43, 12, 2, "red", "dred")                         # the red skirt underneath
    cone = lambda y: 17 * (y - 4) / 38                           # the tree's half width at a row
    for i, c in enumerate(("red", "orange", "yellow", "green", "blue", "purple")):   # a stripe for each colour, each
        y0, y1 = 8 + i * 6, 14 + i * 6 - (i == 5) * 2            # a little tier with its bottom flared like branches
        p.poly([(24 - cone(y0), y0), (24 + cone(y0), y0), (24 + cone(y1) + 3, y1), (24 - cone(y1) - 3, y1)], c)
    p.poly([(24, 0), (26, 3), (30, 3), (27, 6), (28, 10), (24, 8), (20, 10), (21, 6), (18, 3), (22, 3)], "gold")   # the star
    for x, y, c in ((26, 12, "lpink"), (20, 17, "lblue"), (29, 18, "lime"), (13, 33, "lime"), (35, 32, "lpink"), (9, 40, "lblue"),
                    (39, 38, "lime"), (24, 40, "lpink"), (17, 38, "lime"), (31, 38, "lblue")):   # lights
        p.ell(x, y, 1, 1, c)
    p.eye(20, 26, 3); p.eye(28, 26, 3)
    p.smile(24, 32, 2)
    p.cheek(15, 31); p.cheek(33, 31)
    return p.done()


PICTURES = {"reindeer": reindeer, "gingerbread": gingerbread, "snowy owl": snowy_owl, "peppermint": peppermint,
            "stocking": stocking, "sleigh": sleigh, "christmas tree": christmas_tree,
            "rainbow tree": rainbow_tree}
