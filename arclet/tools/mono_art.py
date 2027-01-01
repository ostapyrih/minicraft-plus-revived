"""Original 8×8 Mono artwork. Each pair of hex digits is one row, MSB left.
Terrain covers the tile. Cutouts have a one-pixel black keyline on transparent
background. White marks use SDK ink 7, black 0, transparent 15.
"""

# Quiet ground, horizontal ripples and heavier silhouettes for solid obstacles.
TERRAIN = {
    'grass': '00 00 04 00 00 00 00 00',
    'dirt': '00 20 08 00 01 00 60 00',
    'sand': '88 22 00 44 11 00 88 00',
    'ashed': '00 24 10 00 08 42 00 00',
    'hole': '3c 42 81 80 80 81 42 3c',
    'rock': '1e 31 61 81 83 46 3c 00',
    'hardrock': '7e c3 a5 99 81 42 3c 00',
    'lavastone': '72 8c 88 70 0e 11 11 0e',
    'stairsdown': 'e0 20 38 08 0e 02 03 00',
    'stairsup': '07 04 1c 10 70 40 c0 00',
    'ironore': '3c 42 99 99 81 4a 30 00',
    'goldore': '3c 42 99 85 a5 42 3c 00',
    'gemore': '3c 5a a5 99 99 5a 3c 00',
    'lapis': '3c 42 a9 95 a9 42 3c 00',
    'farmland': '00 7e 00 00 00 7e 00 00',
    'moistsoil': '00 7e 24 00 00 7e 42 00',
    'floorplank': '00 10 00 7f 00 01 00 f7',
    'wallplank': 'ff 40 5c 40 ff 04 74 04',
    'door': '7e 42 5a 5a 42 46 42 7e',
    'fence': '00 42 e7 a5 ff a5 42 00',
    'cloud': '00 38 44 82 01 00 00 10',
    'fall': '00 00 00 10 00 00 00 00',
    'obsidian': '18 24 42 81 81 42 24 18',
    'obsidianwall': 'ff 81 a5 81 ff 18 5a 18',
    'rawobsidian': '80 40 00 00 08 04 00 00',
    'ornateobsidian': 'ff 81 99 a5 a5 99 81 ff',
    'obsidiandoor': '3c 7e c3 db db c3 c3 ff',
    'openobsidiandoor': '3c 7e c3 81 81 81 81 81',
    'cloudcactus': '18 3c 99 db 7e 18 3c 66',
    'cactus': '18 18 59 5b 7e 18 18 3c',
    'flower': '00 18 24 18 10 54 38 10',
}

# Use sparse white shapes with a dark margin, including between adjoining items.
# Paired exposed and joined canopy masks in TreeType order.
CANOPIES = [
    ('3c 7e db ff 7e 3c 18 3c','bd ff 77 df fb ef fe b7'),
    ('18 3c 18 7e 3c 7e 18 18','db 7e ff bd db 7e ff bd'),
    ('18 3c 76 7e 3c 18 10 18','f7 bd ef fb 7e df fb de'),
    ('24 7e ff b5 7e 18 18 3c','bb f7 de 7f db fe ef 7b'),
    ('18 3c 3c 7e 7e 3c 18 18','ee ff bb f7 dd ff 77 db'),
    ('18 18 3c 18 7e 3c ff 18','db ff bd 7e db ff bd 7e'),
    ('3c 7e ff db db 99 18 3c','ed ff db db ff b7 b7 ff'),
]
OBJECTS = {
    'tree': CANOPIES[0][0],
    'torch': '08 18 34 1c 08 08 08 08',
    'sapling': '00 62 36 1c 08 08 1c 00',
    'workbench': '00 34 08 7e ff 42 42 00',
    'furnace': '3c 42 7e 42 5a 5a 7e 00',
    'anvil': '00 07 fe 7c 38 38 7c 00',
    'oven': '18 3c 66 42 7e 52 7e 00',
    'chest': '00 3c 42 7e 5a 42 7e 00',
    'dyevat': '24 18 7e 42 5a 66 3c 00',
    'loom': '42 7e 56 6a 56 7e 42 00',
    'enchanter': '08 2a 1c 08 00 7e 24 00',
    'white_bed': '00 40 70 4e 7e 42 00 00',
    'lantern': '18 24 7e 42 5a 42 7e 00',
    'iron_lantern': '18 24 7e 42 5a 5a 7e 00',
    'gold_lantern': '18 24 7e 5a db 5a 7e 00',
    'boat': '10 18 1c 10 7e 24 18 00',
    'knight_statue': '18 3c 24 7e 5a 18 3c 7e',
    'potato0': '00 00 00 00 00 10 00 00',
    'potato1': '00 00 00 00 14 08 00 00',
    'potato2': '00 00 00 04 34 18 00 00',
    'potato3': '00 00 40 66 3c 18 00 00',
    'potato4': '00 18 42 66 3c 18 24 00',
    'potato5': '00 18 5a 66 3c 18 66 00',
    'wheat0': '00 00 00 00 00 24 00 00',
    'wheat1': '00 00 00 00 24 24 00 00',
    'wheat2': '00 00 00 08 2a 2a 00 00',
    'wheat3': '00 00 08 2a 2a 2a 00 00',
    'wheat4': '00 08 2a 5d 2a 2a 00 00',
    'wheat5': '08 2a 5d 2a 5d 2a 2a 00',
}

# The explorer has a bright helmet, dark visor and separate feet. The renderer
# mirrors the front/back poses and selects the two side poses while walking.
ACTORS = {
    'hero': (
        '3c 7e ff 42 3c 5a 3c 64',
        '3c 7e ff 7e 24 5a 3c 26',
        '38 7c 7e 44 38 6c 38 24',
        '38 7c 7e 44 38 36 38 18',
    ),
    'slime': ('00 00 00 38 7c 54 7c 00', '00 38 7c 54 7c 38 00 00'),
    'creeper': ('00 24 18 7e 5a 3c 24 00', '24 18 7e 5a 3c 5a 42 00'),
}

# Four animation poses retain a stable face and change the limbs or hem.
BODIES = {
    'pig': '00 24 7e 5a 7e 3c',
    'cow': '42 24 7e 42 5a 3c',
    'sheep': '00 34 7e db 7e 3c',
    'zombie': '00 3c 54 3c 1f 38',
    'skeleton': '3c 5a 7e 18 3c 18',
    'obsidian_knight_armored': '42 7e 5a 3c 7e 5a',
    'obsidian_knight_broken': '42 76 52 3c 76 52',
    'air_wizard': '08 18 3c 7e 24 18',
}


# Extra frames are spatial variants of one static tile. The same world cell
# must keep the same marks throughout a pan and after reopening a save.
GRASS_VARIANTS = ('00 00 00 00 40 00 00 00', '00 00 00 00 00 14 08 00',
                  '00 00 00 00 00 00 00 00')


def rows(label, count):
    if label in TERRAIN or label in OBJECTS:
        return [bytes.fromhex(TERRAIN.get(label) or OBJECTS[label])]
    if label in ACTORS:
        return [bytes.fromhex(frame) for frame in ACTORS[label]]
    if label in BODIES:
        body = bytes.fromhex(BODIES[label])
        poses = [body + bytes((feet, 0)) for feet in (0x24, 0x42, 0x18, 0x42)]
        if label == 'sheep':
            poses += [bytes.fromhex('00 24 7e 42 5a 3c') + p[-2:] for p in poses]
        return poses
    if label in ('water', 'lava'):
        wave = bytes.fromhex('00 70 08 00 00 03 00 00' if label == 'water'
                             else '44 8a 11 a2 44 89 10 22')
        return [bytes(((r << i) | (r >> (8-i))) & 255 for r in wave) for i in range(8)]
    raise ValueError(f'{label} needs dedicated Mono artwork ({count} frames)')


def sprites(label, count):
    masks = rows(label, count)
    if len(masks) != count or any(len(mask) != 8 for mask in masks):
        raise ValueError(f'{label} needs {count} complete Mono frames')
    if label == 'grass':
        masks += [bytes.fromhex(v) for v in GRASS_VARIANTS]
    cutout = label in OBJECTS or label in ACTORS or label in BODIES or label in (
        'flower','stairsdown','stairsup','cactus','cloudcactus','ironore','goldore','gemore','lapis')
    for mask in masks:
        yield raster(mask,cutout)

def raster(mask,cutout):
    pixels = []
    for y, row in enumerate(mask):
        halo = row | row >> 1 | row << 1
        if y:
            halo |= mask[y-1]
        if y < 7:
            halo |= mask[y+1]
        for x in range(8):
            bit = 128 >> x
            pixels.append(7 if row & bit else 15 if cutout and not halo & bit else 0)
    return pixels
# Keep a distinct silhouette at 8 pixels. The cape trails both side poses.
SKINS = (
    ACTORS['hero'],
    ('3c 7e ff 42 3c 5a 7e 64','3c 7e ff 7e 7e 5a 7e 26','38 7c 7e 44 38 ec b8 24','38 7c 7e 44 38 f6 b8 18'),
    ('7e 7e 42 5a 3c 7e 24 64','7e 7e 7e 3c 7e 66 3c 26','7c 7c 46 3c 38 6c 38 24','7c 7c 46 3c 38 36 38 18'),
    ('3c 7e 72 42 7e 5a 3c 64','3c 7e 7e 7e 7e 5a 3c 26','38 7c 66 64 78 6c 38 24','38 7c 66 64 78 76 38 18'),
)

# Inventory symbols occupy one 8-pixel row. The name beside each symbol
# distinguishes materials that share the same tool silhouette.
ITEM_MASKS = {
 'potion':'181818245a7e3c00','dye':'00183c66423c1800','claymore':'060e1c3870285400',
 'wateringcan':'00384cfe5a3c0000','tnt':'08147e5a667e7e00','totemofair':'005a7e3c183c1800',
 'petals':'185a3c7e18582c00','wood':'00060d1b366c3800','stone':'001c3261427e0000','coal':'00183c767e3c1800',
 'acorn':'08183c7e24241800','apple':'08103c7e5e3c2400','gem':'183c5a7e3c180800',
 'slime':'00183c7e5a7e3c00','plank':'007e42027e407e00','plankwall':'007e247e487e0000',
 'wooddoor':'3c24243c2c243c00','woodfence':'00247e247e242400','pickaxe':'003c0e1a30408000',
 'sword':'0003060c58182440','axe':'000c1e3e18306000','shovel':'000e0e1c30205000',
 'hoe':'001e021428408000','boat':'0010181c107e3c00','ingot':'00003c427e7c0000',
 'lapis':'00183c663c180000','meat':'001c3a221c206000','leather':'00663c24243c6600',
 'brick':'00007e527e4a7e00','seed':'0008104224080000','bread':'000c1a366c380000',
 'shard':'00040c1c18302000','obsidianheart':'0066ffff7e3c1800','armor':'0066ffbd3c243c00',
 'whitewool':'003c7e7e7e7e3c00','string':'003c425a34403c00','shears':'004224183c5a2400',
 'bow':'000c121212322c00','arrow':'00070b1520502000','bone':'0005260810645000',
 'book':'003e42427e407e00','fishingrod':'000c141424444e00','fish':'00021d7a1d020000',
 'cloth':'001e3262627c0000','gunpowder':'001018243c427e00','goldapple':'08103c7e5a7e3c00',
 'emptybucket':'007e424224243c00','waterbucket':'007e427e3c243c00','lavabucket':'007e5a663c243c00',
 'glass':'007e464a52627e00','glassbottle':'001818243c423c00','potato':'000c1e367e3c0000',
 'bakedpotato':'00240c1e367e3c00','clothes':'0066ffbd24243c00','lantern':'183c425a5a427e00'
}
def item_mask(name):
    key={'iron':'ingot','gold':'ingot','antidious':'book','whitebed':'white_bed',
         'obsidianpoppet':'knight_statue','wheat':'wheat5','obsidianbrick':'brick',
         'wheatseeds':'seed','grassseeds':'seed','rawpork':'meat','cookedpork':'meat',
         'rawbeef':'meat','steak':'meat','ironore':'ironore','goldore':'goldore',
         'cloudore':'gemore'}.get(name,name)
    for suffix in ('pickaxe','sword','axe','hoe','shovel','bow','fishingrod','armor','clothes','fish','lantern'):
        if key.endswith(suffix):
            key=suffix
            break
    if name.endswith('claymore'):key='claymore'
    elif name.endswith('potion'):key='potion'
    elif name.endswith('bed'):key='white_bed'
    elif name.endswith('dye'):key='dye'
    elif name.endswith('wool'):key='whitewool'
    elif name.endswith('door'):key='wooddoor'
    elif name.endswith('wall'):key='plankwall'
    elif name.endswith('fence'):key='woodfence'
    elif name in ('stonebrick','ornatestone','ornateobsidian','rawobsidian'):key='brick'
    elif name=='ornatewood':key='plank'
    elif name in 'allium blueorchid cornflower dandelion hydrangea iris orangetulip oxeyedaisy peony periwinkle pinklily pinktulip poppy redtulip rose sunflower violet whitelily whitetulip'.split():key='petals'
    elif name=='scale':key='shard'
    if key=='potion':
        # Short silhouettes with a distinct central glyph for each effect.
        glyph={'speed':(0x24,0x12),'health':(0x18,0x3c),'light':(0x24,0x18),
               'swim':(0x00,0x2a),'energy':(0x08,0x1c),'regen':(0x18,0x24),
               'haste':(0x12,0x24),'escape':(0x38,0x08),'lava':(0x14,0x3e),'awkward':(0,0)}
        a,b=glyph[name[:-6]]
        return bytes([0x3c,0x18,0x18,0x24,0x42|a,0x42|b,0x42,0x3c])
    data=bytes.fromhex((TERRAIN|OBJECTS|ITEM_MASKS)[key])
    for suffix in ('wool','bed','dye','clothes'):
        if name.endswith(suffix):
            colors='white black blue brown cyan gray green lightblue lightgray lime magenta orange pink purple red yellow reg'.split()
            index=colors.index(name[:-len(suffix)])
            data=data[:7]+bytes([index<<2])
            break
    assert len(data)==8
    return data


def placed_mask(name):
    """Eight-pixel world materials. The stitch on cloth identifies its dye."""
    masks={'stonebrick':'ff1191ff4444ff11','ornatestone':'ff81a59999a581ff',
           'ornatewood':'ff089462299408ff','stonedoor':'7e42427e4642427e',
           'stonewall':'ff8899ff2222ff88','stonefence':'0042ff42ff424200',
           'obsidianfence':'0066ff24ff666600','cactus':'0018185a5a7e1818',
           'tnt':'04087e5a667e5a7e'}
    if name in masks: return bytes.fromhex(masks[name])
    if name.endswith('wool'):
        return bytes([0xaa,0x55,0xaa,0, item_mask(name)[7],0,0xaa,0x55])
    return item_mask(name)
