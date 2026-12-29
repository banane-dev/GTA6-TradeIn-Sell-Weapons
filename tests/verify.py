"""Optional read-only compatibility checks. Run at the repository root with pefile installed."""
from pathlib import Path
import json
import argparse
import re
import struct
import pefile
from zipfile import ZipFile

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--image", type=Path, required=True, help="Local 1794606036 game image")
parser.add_argument("--vicehook", type=Path, required=True, help="Local ViceHook.dll")
parser.add_argument("--natives", type=Path, required=True, help="ViceHook natives-1794606036.json")
parser.add_argument("--zip", type=Path, help="Optional TradeIn installation ZIP")
options = parser.parse_args()
exe, vice = options.image, options.vicehook
game=pefile.PE(str(exe),fast_load=True)
loader=pefile.PE(str(vice),fast_load=True)
loader.parse_data_directories(directories=[0])
exports={x.name.decode('ascii') for x in loader.DIRECTORY_ENTRY_EXPORT.symbols}
header=Path('src/runtime.hpp').read_text(encoding='utf-8')
requested=set(re.findall(r'load\(dll,"(\w+)"',header))
optional={'hudPromptFor','hudPromptShown','hudPromptPressed','hudPromptDelete','drawText'}
assert optional<=requested and (requested-optional)<=exports, (requested-optional)-exports
assert not requested.intersection({'showNotification','drawRect','drawImage','createTexture'})
assert game.FILE_HEADER.TimeDateStamp==1794606036 and game.OPTIONAL_HEADER.SizeOfImage==0xb06d000
print(f'Verified build {game.FILE_HEADER.TimeDateStamp} and {len(requested&exports)} ViceHook exports')
engine=''.join(Path('src',s).read_text(encoding='utf-8') for s in ('engine.hpp','widgets.hpp','store.hpp','showcase.hpp','retail.hpp','wheel.hpp','map.hpp','mapcard.hpp'))
signatures=re.findall(r'\{0x([A-Fa-f\d]+),\{(0x[^\}]+)\}\}',engine)
assert len(signatures)==62, len(signatures)
for address,raw in signatures:
    expected=bytes(int(v,16) for v in raw.split(','))
    assert len(expected)==16 and game.get_data(int(address,16),16)==expected,address
print(f'Verified all {len(signatures)} game menu, prompt, wallet, clock and HUD signatures')
def relative(displacement):
    return displacement+4+struct.unpack('<i',game.get_data(displacement,4))[0]
# Text resolver and lock used for the shop's pause-map description.
assert relative(0xb85cfe)==0xab444b8 and relative(0xb85d0e)==0x4b40
assert relative(0xb85d1e)==0x375d280 and relative(0x375d28d)==0x37580d0
assert relative(0xb85d3d)==0x4d9dab0
assert struct.unpack('<QQ',game.get_data(0x6501a20,16))==tuple(
    game.OPTIONAL_HEADER.ImageBase+rva for rva in (0x3756740,0x3756770))
assert relative(0x3756750)==0x58a37e0 and relative(0x58a37e5)==0x4d9c130
assert relative(0x4fb5c1b)==0x4d9c140 and relative(0x4fb0755)==0x4d9c130
print('Checked location description accessor, text lock, allocation and release')
# Check both call sites including the carried-set offset and the game's reason.
assert relative(0x2ee6af0)==0x4dd470 and relative(0x2ee6c9f)==0x2ec0d10
assert relative(0x2ec0d67)==0x1794d60
assert game.get_data(0x2ee6c91,13)==bytes.fromhex('41 b9 4f de 86 8f 48 81 c1 90 01 00 00')
assert relative(0x44f8611)==0x375e010 and relative(0x44f861c)==0xc1b770 and relative(0x44f8624)==0xc1b950
# Check the HUD's font override in the installed build, independently of
# the mock UI. The parser selects "fo", tests the exact spelling of FontSize,
# reads the value after '=', and supplies the size for the next text run.
assert relative(0x1562899)==0x5de0ca0
assert game.get_data(0x5de0d07,6)==b'\x81\xf9fo\0\0'
assert game.get_data(0x5de0d9a,8)==b'FontSize' and relative(0x5de0daa)==0x5de0e3a
assert game.get_data(0x5de0e3d,4)==b'\x48\x8d\x43\x09'
assert game.get_data(0x5de0f84,5)==b'\xc5\xfa\x11\x76\x08'
assert game.get_data(0x15628cb,9)==b'\xc5\xfa\x10\xb4\x24\x20\x01\0\0'
print('Checked native HUD font override and size parameter')
builder=0x44f2520
ctor=relative(builder+0x37)
assert ctor==0x23c0400
assert [relative(builder+n) for n in (0x19,0x26,0x58)]==[0x1390610,0x4f97130,0x1ca1cd0]
assert [relative(ctor+n) for n in (0x21,0x28,0x36,0x4f,0xff)]==[
    0x58b8960,0x61c9710,0x61c97c8,0x58e5090,0xc1b970]
print('Checked HUD hint constructor, text, dispatch and vtable references')
db=json.loads(options.natives.read_bytes())['natives']
ids={int(e['id'],16):e for e in db.values()}
numbers={int(v,16) for v in re.findall(r'0x[0-9A-Fa-f]{16}\b',header)}
assert len(numbers)==85, len(numbers)
assert int(db['DRAW_LIGHT_WITH_RANGE']['id'],16) not in numbers
assert 0xBF7F4C4E327D05E8 not in numbers
assert 0x6E7EEB7AAE3C48EA not in numbers and 0x370F26D5ED02CF31 in numbers
# The sale may use a preview prop but must never control actors or attach it.
excluded = {
    'GET_PED_BONE_INDEX', 'GET_WORLD_POSITION_OF_ENTITY_BONE', 'SET_IK_TARGET',
    'DOES_ANIM_DICT_EXIST', 'REQUEST_ANIM_DICT', 'HAS_ANIM_DICT_LOADED',
    'REMOVE_ANIM_DICT', 'PLAY_ENTITY_SCRIPTED_ANIM', 'STOP_ANIM_TASK',
    'IS_ENTITY_PLAYING_ANIM', 'GET_ENTITY_ANIM_CURRENT_TIME',
    'ATTACH_ENTITY_TO_ENTITY', 'IS_ENTITY_ATTACHED_TO_ENTITY', 'DETACH_ENTITY',
}
excluded_ids = {int(db[name]['id'],16) for name in excluded}
assert numbers.isdisjoint(excluded_ids)
assert {0xB7CB1BED799F158E,0xFB7667553B540AC9,0x57FC07D866552144,0x19A22EB794602C16}<=numbers
assert {0x99E3B31A96BBCDB7,0x868B9264EC2C9BAA,0x2C6E0E183E98C78F,0x147BAA06E0592E15}<=numbers
assert 0x045C4FA1175DA798 not in numbers
assert not numbers.intersection({0x09692FFDAAB262AC,0xB8555AB50D3C3625,
    0x480014E54CD33903,0x4B5929AFD4A6BC22,0xC663AE0D5D968A80,0xF7049FB4CE6EA969})
for number in numbers:
    call=ids[number]
    offset=int(call['rva'],16)
    assert game.get_section_by_rva(offset).Characteristics&0x20000000,call
print(f'Checked {len(numbers)} numeric IDs against the build-specific native table and code locations')
dist=Path('dist/mods')
binary=dist/'TradeIn.asi'
asi=pefile.PE(str(binary))
plugin_bytes=binary.read_bytes()
assert len(excluded_ids)==14 and all(struct.pack('<Q',key) not in plugin_bytes for key in excluded_ids)
print('Verified absence of all 14 actor, clip and attachment calls from the ASI')
assert asi.FILE_HEADER.Machine==0x8664 and asi.FILE_HEADER.Characteristics&0x2000
assert asi.OPTIONAL_HEADER.DllCharacteristics&0x4140==0x4140
imports={lib.dll.decode().lower() for lib in asi.DIRECTORY_ENTRY_IMPORT}
assert 'vicehook.dll' in imports and imports<={'kernel32.dll','user32.dll','vicehook.dll'},imports
assert (Path('NOTICES.txt').read_bytes() in plugin_bytes)
assert b'~fo|FontSize=54~' in plugin_bytes and b'~fo~' in plugin_bytes
assert b'drawText\0' in plugin_bytes and b'hudPromptFor\0' in plugin_bytes
for removed in (b'drawRect\0',b'drawImage\0',b'showNotification\0',b'<html',b'WebView2'):
    assert removed not in plugin_bytes,removed
assert plugin_bytes==Path('build/test/TradeIn.asi').read_bytes()
assert (dist/'TradeIn.ini').read_bytes()==Path('TradeIn.ini').read_bytes()
print(f'Checked x64 ASI, imported DLLs {sorted(imports)}, embedded notices and test binary identity')
assert b"TradeIn 1.0.1: wheel=" in plugin_bytes
assert (asi.VS_FIXEDFILEINFO[0].FileVersionMS, asi.VS_FIXEDFILEINFO[0].FileVersionLS) == (0x10000, 0x10000)
if options.zip:
    files = {f"TradeIn.{ext}": dist / f"TradeIn.{ext}" for ext in ("asi", "ini")}
    files.update({"INSTALL.txt": Path("docs/INSTALL.txt"), "NOTICES.txt": Path("NOTICES.txt")})
    files.update({f"Localization/TradeIn/{p.name}": p for p in Path("locales").glob("*.ini")})
    with ZipFile(options.zip) as z:
        assert sorted(z.namelist()) == sorted(files) and z.testzip() is None
        for key, path in files.items():
            assert z.read(key) == path.read_bytes(), key
    print("Release archive: ASI, settings, documentation, translations, CRC and bytes OK.")
