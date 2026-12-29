"""Build the TradeIn item and part lookup.

Optional. From the repository root, pass the Kerosene src directory. See NOTICES.txt.
Purchase prices are read from the active game. Only items without a cash row
have a reference value here.
"""
from pathlib import Path
import re
import sys

source = Path(sys.argv[1] if len(sys.argv)>1 else 'build/ref')
def read(name):
    for key in (name, 'k_src_'+name):
        if (source/key).exists():
            return (source/key).read_text('utf-8')
    raise FileNotFoundError(name)

weapons = read('weapons_catalog.inc')
parts = read('weapon_mods_catalog.inc')
def section(data, tag):
    return data.split(tag+'[] = {',1)[1].split('};',1)[0]
def numeric(tag, count):
    for line in section(parts,tag).splitlines():
        if line.strip():
            yield [int(x.strip().rstrip('u'),0) for x in line.split('{')[1].split('}')[0].split(',')[:count]]

# Ordinary firearms, blades and clubs, including improvised melee weapons.
# No stacks of ammunition/explosives, quest/prop models or unarmed entries.
supported = set(int(k,16) for k in """
63701876 29EB8AE0 362C337E B46F4EFE 5875B5DC
58A6DAA2 9FCAD864 A0F6D6A7 63900E61 B0942FB7
796A1F2A A96D4140 40C2BFB8
78F78BAD 5EA6E528 3B209582 42A2194A 9B877501
EDDA1BF8 241C85A2 817F229B
D20C3144 298D4E30 1CDD313E 01B42DD9 5DD5E66D
B371B958 E685E32F ACBF3E81 CF339C0D 77080F3E
5694B416
73C0E6BD F238661C 2E40179C A4C51AAE 218CBD7D
8A47693C 62315124 6EE185AC DD26FA33 3A7F4DE1
F6A49C8C F6F083A9 2F824957 13A8DC79 3DB03763
C4E9D4ED D1882243 F2FB85F4 7115D13A 1FEF3CBD
9A605B86 9C7767FE CECD88AB F591E1D5
8D6185FC 98E79C22 D5B28DE0 4969611C EC26DA4A
BB98E9A9 1F1A340C 6B992EEE ED6E6008 A17B7528
3DEF9F33 8A545EC9 A856495A 29E48687 304358ED
E9578D10 D39BACD9 25DCBACC
3BB4EDF6 573FE73A F59F9D17 92B24A47 72E7B75C 2EDAFB4B 2ADA4BA0 DC972F17
FB1F3128 57DF654F CD41EFD4 027DF103 44B3E022 C64CC482 535741A4 6531E559
""".split())
# Only when the item has no acquisition row. Keep variants of the same
# tool in the same range as the bat ($50) and the standard hammer ($25).
estimates = {
    0x1F1A340C:70,0x8A545EC9:30,0x98E79C22:45,0xD39BACD9:45,0xD5B28DE0:55,
    0x3BB4EDF6:25,0xF59F9D17:25,0x92B24A47:40,0x72E7B75C:30,0x2EDAFB4B:15,
    0x2ADA4BA0:45,0xDC972F17:45,0xFB1F3128:45,0x57DF654F:45,0xCD41EFD4:45,
    0x027DF103:85,0x44B3E022:45,0xC64CC482:90,0x535741A4:25,0x6531E559:25,
}
names = {int(k,16):name for k,cat,name in
         re.findall(r'\{0x(\w+)u, (\d+), "([^"]+)"',section(weapons,'kCatalog'))
         if int(cat) in (*range(10),11,12)}
assert estimates.keys() <= supported == names.keys() and len(supported)==90
groups = {int(k,16): int(cat)
          for k,cat in re.findall(r'\{0x(\w+)u, (\d+), "',section(weapons,'kCatalog'))}
# All non-standard bases are rejected even if a future variant is not tagged.
presets = [(int(v,16), int(w,16), int(s,16),name) for v,w,s,name in re.findall(
    r'\{0x(\w+)u,\s*0x(\w+)u,\s*0x(\w+)u,\s*\d+,\s*"([^"]+)"',section(weapons,'kVariants'))]
unique = {v for v,_,_,_ in presets}
assert len(unique) == len(presets) == section(weapons,'kVariants').count('{')
slots = list(numeric('kWmSlots',6))
items = list(numeric('kWmParts',5))
bases = {w:(s,b,first,n) for w,s,b,first,n in numeric('kWmWeapons',5)}
# The baton has no upgrade slots, but its owned copy has a standard
# telescopic assembly in build 1794606036. Plain pickups may lack it.
bases.setdefault(0x304358ED, (0x0713FD51,0x85E61D93,0,0))
kinds = re.findall(r'"([^"]+)"',section(parts,'kWmKinds'))
palettes = list(numeric('kWmPalettes',3))
colors = [row[0] for row in numeric('kWmFinishes',1)]
functional = {'Barrel','Foregrip','Grip','Handguard','Iron Sights','Light / Laser','Magazine',
              'Muzzle','Optic','Stock','Handle','Trigger','Frame','Magwell','Slide','Receiver',
              'Forend','Pistol Grip','Shell Holder','Furniture'}
rows, boosts = [], []
finish_slots, finish_ids, shared = [], [], {}
for key in sorted(supported):
    family = groups[key]
    category = 0 if family<3 or key==0xF591E1D5 else 1 if family<10 else 2
    slot,base,first,n = bases.get(key,(0,0,0,0))
    assert base not in unique
    pos, paint = len(boosts), len(finish_slots)
    for s,k,finish,start,count,palette in slots[first:first+n]:
        choices = [item for item,_,_,_,flags in items[start:start+count]
                   if item and not (flags & 1) and item not in unique]
        if finish or kinds[k]=='Parts|Engraving':
            if palette>=0:
                _,at,size = palettes[palette]
                choices = colors[at:at+size]
            assert not (unique & set(choices)) and all(choices)
            if not choices:
                continue
            ids = tuple(sorted(set(choices)))
            if ids not in shared:
                shared[ids] = len(finish_ids)
                finish_ids.extend(ids)
            finish_slots.append('    {0x%08Xu,%d,%d},'%(s,shared[ids],len(ids)))
            continue
        assert palette<0 and kinds[k].removeprefix('Parts|') in functional
        boosts.extend('    {0x%08Xu,0x%08Xu},'%(s,item) for item in choices)
    rows.append('    {0x%08Xu,0x%08Xu,0x%08Xu,%d,%d,%d,"%s",%d,%d,%d,%d},' %
                (key,slot,base,estimates.get(key,0),pos,len(boosts)-pos,names[key],category,family,
                 paint,len(finish_slots)-paint))
out = ['// Generated with tools/catalog.py. Attribution in NOTICES.txt.',
       'inline constexpr Model models[] = {', *rows, '};',
       'inline constexpr Upgrade upgrades[] = {',*boosts,'};',
       'inline constexpr FinishSlot finishSlots[] = {',*finish_slots,'};']
ids = ['0x%08Xu'%i for i in finish_ids]
out += ['inline constexpr U32 finishIds[] = {']
out += ['    '+','.join(ids[i:i+7])+',' for i in range(0,len(ids),7)] + ['};']
out += ['inline constexpr Variant variants[] = {']
out += ['    {0x%08Xu,0x%08Xu,0x%08Xu,"%s"},'%row for row in sorted(presets)] + ['};']
out.append('')
Path('src/catalog.inc').write_text('\n'.join(out),encoding='utf-8',newline='\n')
print(f'{len(rows)} models, {len(boosts)} part matches, {len(finish_slots)} cosmetic slots, '
      f'{len(set(finish_ids))} finishes, {len(unique)} unique bases protected')
