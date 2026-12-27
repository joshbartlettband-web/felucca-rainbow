# Rainbow mode in Dutch: what the screen says, the friends' and hats' names, and FOLLOW's songs. Same rules as pt.py.
# The notes stay C D E F G A B, as Dutch children learn them.
DOREMI = False

PAGE = {   # its page on the site (web/make_lang_page.py)
    'lang': 'nl',
    'title': 'Rainbow mode in het Nederlands',
    'lede': 'Een muziekspeeltje voor kleine handjes, nu in het Nederlands. Gratis firmware die de M-VAVE FM-1 synthesizer verandert in iets wat een klein kind kan bespelen.',
    'install': 'Zet het op de FM-1',
    'browser_only': 'De installer voor de FM-1 is even niet beschikbaar. Je kunt nog steeds in de browser spelen.',
    'note': 'Geen FM-1? Je kunt toch spelen, met de toetsen op het scherm of het toetsenbord van je computer. De installer en de browserpagina zijn nog in het Engels, maar het speeltje spreekt Nederlands.',
    'inside': 'Wat erin zit',
    'facts': ['Alles op het scherm is in het Nederlands, en de noten heten C D E F G A B. Elke toets laat zijn noot zien, groot en in zijn eigen kleur.', '101 vriendjes, elk met een eigen tekening, geluid, lucht en lievelingsbeat, allemaal met een Nederlandse naam: EENHOORN, SNEEUWPOP, ZEEPAARDJE.', 'VOLGEN laat de volgende toets oplichten van 9 liedjes, zoals Vader Jacob, Lang zal hij leven en Altijd is Kortjakje ziek. Daarna komen de liedjes uit de andere versies, elk met zijn eigen vlag.', 'Voor grote mensen: houd HOME een seconde vast, dan OCT- of OCT+ voor het volume, of KNOB 1 naar links om de notenbalk te verbergen. HOME en SAVE samen 3 seconden vasthouden gaat terug naar de Felucca-synth.'],
    'songs': 'De liedjes',
    'source': 'De noten van elk liedje komen uit de partituur in het Wikipedia-artikel erover.',
    'footer': 'Gratis en open source (GPL-3.0), gebouwd op Felucca van Leo Kuroshita en Hügelton Instruments. Een fanproject: M-VAVE heeft het niet gemaakt en steunt het niet.',
    'try': 'Probeer het in je browser',
}

WORDS = {
    # ALGORITHM
    "1 FRIEND": "1 VRIENDJE", "3 FRIENDS": "3 VRIENDJES", "STRUM": "HARP", "ACCORDION": "ACCORDEON", "GUESS": "RADEN",
    "FOLLOW": "VOLGEN", "CHORDS": "AKKOORDEN", "COPY ME": "DOE MIJ NA",
    # the cards (ALGORITHM turned): up to 3 lines of 17
    "EVERY KEY PLAYS\\nONE NOTE\\nTRY THE KNOBS TOO": "ELKE TOETS\\nSPEELT EEN NOOT\\nDRAAI DE KNOPPEN",
    "EVERY KEY PLAYS\\nA BIG CHORD\\nFIND MAGIC ONES": "ELKE TOETS\\nSPEELT AKKOORDEN\\nVIND DE MOOISTE",
    "BLACK KEY CHORDS\\nSWEEP THE WHITE\\nKEYS TO STRUM": "ZWART KIEST HET\\nAKKOORD STRIJK\\nOVER DE WITTE",
    "HOLD A BLACK KEY\\nPLAY A TUNE ON\\nTHE WHITE KEYS": "HOUD ZWART VAST\\nSPEEL DE MELODIE\\nOP DE WITTE",
    "A FRIEND SINGS\\nFIND THE NOTE\\nPLAY HEARS AGAIN": "EEN VRIEND ZINGT\\nZOEK DE NOOT\\nPLAY NOG EEN KEER",
    "PLAY THE KEY\\nTHAT LIGHTS UP\\nSEQ PICKS A SONG": "SPEEL DE TOETS\\nDIE OPLICHT\\nSEQ ANDER LIED",
    "HOLD ALL THE KEYS\\nTHAT LIGHT UP\\nSEQ PICKS LESSONS": "HOUD DE TOETSEN\\nDIE OPLICHTEN\\nSEQ KIEST EEN LES",
    "LISTEN TO THE\\nFRIEND\\nTHEN PLAY IT BACK": "LUISTER GOED\\nEN SPEEL HET NA",
    "ECHO BEAT": "RITME ECHO",
    "HIGH OR LOW": "HOOG OF LAAG",
    "LISTEN TO THE\\nRHYTHM THEN TAP\\nIT ON ANY KEY": "LUISTER NAAR HET\\nRITME EN TIK HET\\nOP EEN TOETS",
    "TWO NOTES PLAY\\nHIGHER PRESS OCT+\\nLOWER PRESS OCT-": "TWEE NOTEN\\nHOGER DRUK OCT+\\nLAGER DRUK OCT-",
    "UP OR DOWN?": "HOOG OF LAAG?",
    # the top row's tricks
    "HICCUP": "HIK", "BACKWARDS": "ACHTERUIT", "SLEEPY": "SLAPERIG", "SQUEAKY": "PIEPSTEM", "GIANT": "REUS",
    "FREEZE": "BEVRIEZEN", "BUZZ": "ZOEMEN", "CAVE": "GROT", "UNDERWATER": "ONDERWATER", "MAGIC": "TOVERIJ", "ROBOT": "ROBOT", "RADIO": "RADIO",
    # the knobs
    "BIG": "GROOT", "SMALL": "KLEIN", "MEDIUM": "MIDDEL",
    "BUDDY": "DUET", "SOLO": "SOLO", "DAY": "DAG", "SUNSET": "AVOND", "NIGHT": "NACHT", "ECHO": "ECHO",
    "WIGGLE": "WIEBELEN", "SLOW": "LANGZAAM", "WALK": "WANDELEN", "FAST": "SNEL",
    # the beats
    "DANCE": "DANS", "MARCH": "MARS", "SPOOKY": "GRIEZELIG", "TRAIN": "TREIN", "LULLABY": "SLAAPLIEDJE",
    "HOEDOWN": "COUNTRY", "POLKA": "POLKA", "NO BEAT": "GEEN RITME",
    # games, secrets, the grown-ups' settings
    "YES!": "JA!", "TRY AGAIN": "NOG EENS", "LISTEN": "LUISTER", "YOUR TURN": "NU JIJ!", "YAY!": "JOEPIE!",
    "STAR!": "STER!", "NEW HAT!": "NIEUWE HOED!", "NEW FRIEND!": "NIEUWE VRIEND!", "NEW SKY!": "NIEUWE LUCHT!",
    "NEW SONG": "NIEUW LIEDJE", "NO HAT": "GEEN HOED", "STARS": "STERREN", "LOOK-ALIKES OFF": "TV-FIGUREN UIT",
    "STAFF ON": "NOTENBALK AAN", "STAFF OFF": "NOTENBALK UIT", "KEY": "TOONSOORT",
    "LOOK-ALIKES ON": "TV-FIGUREN AAN", "HI!": "HOI!", "HI": "HOI", "YOUR NAME": "JOUW NAAM",
    "PRESETS  LETTER": "PRESETS  LETTER", "ALGORITHM  NEXT": "ALGORITHM  VERDER", "SAVE  KEEP IT": "SAVE  BEWAAR",
    "HOME  LEAVE IT": "HOME  LAAT ZO", "SPARKLE": "GLITTER", "SPARKLE TUNE": "GLITTER MELODIE", "SPARKLE ALL": "GLITTER ALLES",
    "WRITE": "SCHRIJVEN",
    # chords and lessons
    "MAJOR": "MAJEUR", "MINOR": "MINEUR", "SEVEN": "SEPTIEM", "NINE": "NONE",
    "C_MAJOR=": "C_MAJEUR=", "F_MAJOR=": "F_MAJEUR=", "G_MAJOR=": "G_MAJEUR=", "A_MINOR=": "A_MINEUR=", "G_SEVEN=": "G_SEPTIEM=",
    "FIRST CHORDS": "EERSTE AKKOORDEN", "POP FOUR": "POP VIER", "SEVENTHS": "SEPTIEMEN",
    # the drums' names
    "KICK": "BASDRUM", "SNARE": "SNAREDRUM", "CLAP": "KLAP", "HI-HAT": "HI-HAT", "OPEN HAT": "OPEN HI-HAT", "RIM": "RAND",
    "COWBELL": "KOEBEL", "CYMBAL": "BEKKEN",
    # the friends' families (OCT held, PRESETS; MAGIC, among the tricks, is one too), and the packs'
    "DUCKS": "EENDJES", "PETS": "HUISDIEREN", "FARM": "BOERDERIJ", "ZOO": "DIERENTUIN", "BIRDS": "VOGELS",
    "POND": "VIJVER", "OCEAN": "ZEE", "DINOS": "DINOSAURUSSEN", "GARDEN": "TUIN", "FOOD": "ETEN",
    "MONSTERS": "MONSTERS", "HEROES": "HELDEN", "SPACE": "RUIMTE", "THINGS THAT GO": "VOERTUIGEN",
    "THE BAND": "DE BAND", "DANCE SQUAD": "DANSGROEP", "CHRISTMAS": "KERST", "STORYBOOK": "SPROOKJES", "PRAIRIE": "PRAIRIE",
}

NAMES = {   # the friends (and the look-alikes' stand-ins): one line of 13, or two words of 13 and 15 in all
    "DUCKY": "EENDJE", "PINK DUCKY": "ROZE EENDJE", "COOL DUCKY": "STOER EENDJE", "AXOLOTL": "AXOLOTL",
    "UNICORN": "EENHOORN", "GIRAFFE": "GIRAF", "GOO": "SLIJM", "GOOBERT": "GOOBERT", "BLUE PUP": "BLAUWE PUP",
    "RED MONSTER": "ROOD MONSTER", "BLUE MONSTER": "BLAUW MONSTER", "APRIL": "APRIL", "SCISSORS": "SCHAAR",
    "GHOST": "SPOOK", "WEB HERO": "WEBHELD", "BUTTERFLY": "VLINDER", "KITTY": "KATJE", "FROG": "KIKKER",
    "ROBOT": "ROBOT", "RAINBOW": "REGENBOOG", "PRINCESS DUCKY": "PRINSES EENDJE", "RED PUP": "RODE PUP",
    "YELLOW BIRD": "GELE VOGEL", "SLIMY": "SLIJMPJE", "BUNNY": "KONIJNTJE", "PANDA": "PANDA", "PENGUIN": "PINGUÏN",
    "OWL": "UIL", "BEE": "BIJ", "LADYBUG": "LIEVEHEERS", "DINO": "DINO", "WHALE": "WALVIS", "OCTOPUS": "OCTOPUS",
    "FISH": "VIS", "TURTLE": "SCHILDPAD", "ICE CREAM": "IJSJE", "CUPCAKE": "CUPCAKE", "ROCKET": "RAKET",
    "STRAWBERRY": "AARDBEI", "STAR": "STER", "T-REX": "T-REX", "SKELETON": "SKELET", "RANCHER": "BOER",
    "RODEO": "COWBOY", "VACUUM": "STOFZUIGER", "SPACE HERO": "ASTRONAUT", "BEAT BOT": "BEATROBOT",
    "TOY DRUM": "TROMMELTJE", "BONGO": "BONGO", "MONKEY": "AAP", "ELEPHANT": "OLIFANT", "RACE CAR": "RACEAUTO",
    "JELLYFISH": "KWAL", "BEAR": "BEER", "SNOWMAN": "SNEEUWPOP", "CRAB": "KRAB", "WOLF": "WOLF",
    "CAMEL": "KAMEEL", "SCIENTIST": "UITVINDER", "FLYTRAP": "VLIEGENVANGER", "SUNFLOWER": "ZONNEBLOEM",
    "SPIDER MOM": "SPINNENMAMA", "DRAGON DUCK": "DRAKENEEND", "SPIDER GRANDMA": "SPINNENOMA",
    "NIGHT LIGHT": "NACHTLAMPJE", "GREEN QUEEN": "GROENE KONINGIN", "KING AXOLOTL": "KONING AXOLOTL",
    "FAIRY MONSTER": "ELFENMONSTER", "MORNING GLORY": "OCHTENDGLORIE", "GROUCH": "MOPPERKONT", "TIGER CUB": "TIJGERTJE",
    "RACCOON": "WASBEER", "GOLDENROD": "GULDENROEDE", "PIANO PAL": "PIANOTJE", "FLUTE BIRD": "FLUITVOGEL",
    "SAX CAT": "SAXKAT", "COW": "KOE", "PIG": "BIGGETJE", "SHEEP": "SCHAAP", "SHARK": "HAAI",
    "SEAHORSE": "ZEEPAARDJE", "STARFISH": "ZEESTER", "SNAIL": "SLAK", "CATERPILLAR": "RUPS",
    "FIREFLY": "VUURVLIEGJE", "TRICERATOPS": "TRICERATOPS", "STEGOSAURUS": "STEGOSAURUS", "PIZZA": "PIZZA",
    "DONUT": "DONUT", "BANANA": "BANAAN", "TRAIN": "TREIN", "FIRE TRUCK": "BRANDWEERAUTO", "SCHOOL BUS": "SCHOOLBUS",
    "HELICOPTER": "HELIKOPTER", "GOLD DUCKY": "GOUDEN EENDJE", "PEACOCK": "PAUW", "WOBBLE": "DRILPUDDING", "QUEEN BUTTERFLY": "VLINDERKONINGIN", "BOOMBOX": "RADIO", "POM-POM": "POMPON", "STRETCH": "VEERTJE", "HOT DOG": "HOTDOG", "NOODLE": "NOODLE", "MANGO": "MANGO", "PIXEL": "PIXEL", "BIRD WHISTLE": "VOGELFLUITJE",
    "SPOTTY PUP": "VLEKKENHOND", "FOX": "VOS", "FUZZY": "PLUIZEBOL", "BIG BLUE": "BLAUWE REUS", "SPIDER": "SPIN",
    "PUMPKIN": "POMPOEN", "CHICK": "KUIKEN", "BAT": "VLEERMUIS", "HORSE": "PAARD", "CACTUS": "CACTUS",
    "ALIEN": "MARSMANNETJE", "RAINBOW MOM": "REGENBOOGMAMA", "GREEN GRANNY": "GROENE OMA", "PIXIE": "ELFJE",
    "ALLEY CAT": "STRAATKAT", "LION CUB": "LEEUWTJE", "SQUIRREL": "EEKHOORN",
}

HATS = {"PARTY": "FEESTHOED", "CROWN": "KROON", "TOP HAT": "HOGE HOED", "BUCKET": "VISSERSHOED", "WIZARD": "TOVERHOED",
        "BEANIE": "MUTS", "WESTERN": "COWBOY", "CHEF": "KOKSMUTS", "PROPELLER": "PROPELLERPET", "FLOWERS": "BLOEMEN",
        "STAR": "STER"}

# FOLLOW's songs: songs Dutch children sing, each taken note for note from the score in a Wikipedia article (named above
# it; the article's LilyPond rendered to MIDI and its tune read back, tools: see RAINBOW.md), and moved, where
# it says, to fit the keys at OCT 0 (F3 .. G5) with the fewest black keys. A score that repeats itself whole
# is played once. Then a few known everywhere, the same notes as kid.c's English list.
# FOLLOW's songs' pictures: a friend each (gen_kid_art.py FRIENDS), shown beside the song's name and while it plays,
# so a child who can't read yet knows which song it is (u/jrej); no two the same
FLAG = "NL"                             # where this version's songs are from, as a flag beside them in the other versions
SONG_PICS = {
    'VADER JACOB': 'BEAR',
    'LANG ZAL HIJ': 'CUPCAKE',
    'KORTJAKJE': 'STAR',
    'SLAAP KINDJE': 'PANDA',
    'HOP HOP HOP': 'HORSE',
    'O DENNENBOOM': 'PENGUIN',
    'ODE VREUGDE': 'PIANO PAL',
    'JINGLE BELLS': 'SNOWMAN',
    'STILLE NACHT': 'NIGHT LIGHT',
}

SOLFA_SONGS = []
SONGS = [
    # Frère Jacques (Vader Jacob) (fr.wikipedia.org, its score)
    ("VADER JACOB", "G4 A4 B4 G4 G4 A4 B4 G4 B4 C5 D5 B4 C5 D5 D5 E5 D5 C5 B4 G4 D5 E5 D5 C5 B4 G4 G4 D4 G4 G4 D4 G4"),
    # Lang zal hij leven (other.wikipedia.org, its score, moved +2)
    ("LANG ZAL HIJ", "G4 G4 G4 G4 D4 B4 B4 B4 B4 G4 D5 D5 D5 E5 D5 C5 B4 A4 A4 A4 D5 C5 B4 C5 D5 E5 C5 B4 A4 G4"),
    ("KORTJAKJE", "C4 C4 G4 G4 A4 A4 G4 F4 F4 E4 E4 D4 D4 C4 G4 G4 F4 F4 E4 E4 D4 G4 G4 F4 F4 E4 E4 D4 C4 C4 G4 G4 A4 A4 G4 F4 F4 E4 E4 D4 D4 C4"),   # known everywhere (as kid.c's English list)
    # Schlaf, Kindlein, schlaf (Slaap, kindje, slaap) (de.wikipedia.org, its score, moved +2)
    ("SLAAP KINDJE", "B4 A4 A4 G4 G4 B4 D5 D5 C5 C5 B4 B4 C5 C5 A4 A4 D5 D5 B4 B4 C5 C5 A4 A4 D5 D5 B4 C5 A4 A4 G4"),
    # Hopp, hopp, hopp, Pferdchen (Hop, hop, hop, paardje) (de2.wikipedia.org, its score, moved +5)
    ("HOP HOP HOP", "C5 E5 G5 G5 F5 E5 D5 C5 D5 D5 B4 G4 G5 G5 E5 C5 D5 D5 B4 G4 G5 G5 E5 C5 C5 D5 E5 F5 G5 G5 F5 E5 D5 C5"),
    # O Tannenbaum (O denneboom) (de.wikipedia.org, its score, moved -7)
    ("O DENNENBOOM", "G3 C4 C4 C4 D4 E4 E4 E4 E4 D4 E4 F4 B3 D4 C4 G4 G4 E4 A4 G4 G4 F4 F4 F4 F4 D4 G4 F4 F4 E4 E4 G3 C4 C4 C4 D4 E4 E4 E4 E4 D4 E4 F4 B3 D4 C4"),
    ("ODE VREUGDE", "E4 E4 F4 G4 G4 F4 E4 D4 C4 C4 D4 E4 E4 D4 D4 E4 E4 F4 G4 G4 F4 E4 D4 C4 C4 D4 E4 D4 C4 C4"),   # known everywhere (as kid.c's English list)
    ("JINGLE BELLS", "E4 E4 E4 E4 E4 E4 E4 G4 C4 D4 E4 F4 F4 F4 F4 F4 E4 E4 E4 E4 G4 G4 F4 D4 C4"),   # known everywhere (as kid.c's English list)
    # Stille Nacht, heilige Nacht (de.wikipedia.org, its score, moved -2)
    ("STILLE NACHT", "G4 A4 G4 E4 G4 A4 G4 E4 D5 CS5 D5 B4 C5 B4 C5 G4 A4 A4 C5 B4 A4 G4 A4 G4 E4 A4 A4 C5 B4 A4 G4 A4 G4 E4 B4 B4 B4 D5 C5 B4 C5 E5 C5 G4 E4 G4 F4 D4 C4"),
]
