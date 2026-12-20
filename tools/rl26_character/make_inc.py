"""Builds src/core/rl26_character_data.inc from rl26_character.json (written by export.lua).

    lua export.lua "<RL26 decompiled scripts>/script-game/"     (Lua 5.4; writes rl26_character.json)
    lua export_tex.lua "<RL26 decompiled scripts>/script-game/"  (writes rl26_textures.json)
    python make_inc.py rl26_character.json rl26_textures.json ../../src/core/rl26_character_data.inc
"""
import json, sys, zlib, struct
d = json.load(open(sys.argv[1]))
M = d['maps']; O = d['options']
slotmaps = ['tier1head', 'head', 'body', 'uniformTop', 'uniformBottom', 'uniformSocks', 'shoes', 'hairTop', 'hairSide',
            'hairSide2', 'hairTop_gear', 'hairSide_gear', 'hairCap', 'hairCap_col', 'moustache', 'chinhair', 'sideburns',
            'helmet', 'sex', 'hairGear', 'topType', 'sockType', 'sockHeight']
lists = set(slotmaps)
for k, v in O.items():
    if v.get('kind') == 'match': lists.add(v['list'])
    if v.get('type') == 'guid' and k in M: lists.add(k)
keep = ['guid', 'name', 'modelName', 'sex', 'permutations', 'noModel', 'noModelMissingPermutations', 'backupPermutations',
        'noSocks', 'gear', 'gear_top', 'gear_side', 'headwearBlendshape', 'ears_pinned', 'ears_headstrapping', 'noLayer',
        'hidden', 'uiName', 'colTexture', 'colTexture2', 'colTexture3', 'hairBand', 'matTexture', 'nrmTexture', 'dirTexture', 'colTexture_cap', 'tier2', 'headStrapping',
        'collarLayer', 'matTexture2', 'nrmTexture2']
# The beard / hair presets' parts (item names in the moustache, chinhair, ... maps), kept for those two lists only.
presetKeep = ['moustache', 'chinhair', 'sideburns', 'hairTop', 'hairSide', 'hairSide2', 'hairTexture_cap']
maps = {}
for l in sorted(x for x in lists if x in M):
    m = M[l]
    o = {k: m[k] for k in ('basePath', 'namePrefix', 'permutationOrder', 'permutationMap', 'backupPermutations') if m.get(k) is not None}
    k2 = keep + presetKeep if l in ('beard', 'hair') else keep
    o['items'] = [{k: it[k] for k in k2 if k in it} for it in m['items']]
    maps[l] = o
# The game's licensed kits, for the 3D viewers' kit pick: each top with its own texture (colTexture), with the shorts
# and socks of the same kit (by texture name, else the same guid in the same team's block, else the team's first).
import re
def core(n): return re.sub(r'^([mf])_(top|shorts|bottom|socks)_', r'\1_', n)
def team(n):
    p = core(n).split('_')
    return '_'.join(p[:3]) if len(p) > 3 else core(n)
leagues = {'nrl', 'nrlw', 'sl', 'wsl', 'nsw', 'qld', 'bfc', 'rfl', 'rlwc', 'int', 'nz', 'nswrl', 'qrl'}
def kitName(n):
    words = re.sub(r'^[mf]_', '', core(n))
    words = re.sub(r'_col$', '', words).split('_')
    out = []
    for w in words:
        w = re.sub(r'([a-z])([A-Z])', r'\1 \2', w)
        out.append(w.upper() if w in leagues else ('20' + w if re.fullmatch(r'2\d', w) else w[:1].upper() + w[1:]))
    return ' '.join(out)
def partOf(mapName, top):
    items = [i for i in M[mapName]['items'] if i.get('colTexture')]
    byName = {core(i['colTexture']): i for i in items}
    byGuid = {i['guid']: i for i in items}
    c = core(top['colTexture'])
    if c in byName: return byName[c]['guid']
    g = byGuid.get(top['guid'])
    if g and team(g['colTexture']) == team(top['colTexture']): return g['guid']
    for i in items:
        if team(i['colTexture']) == team(top['colTexture']): return i['guid']
    return None
kits = []
for t in M['uniformTop']['items']:
    if not t.get('colTexture'): continue
    k = {'name': kitName(t['colTexture']), 'sex': t.get('sex', 'm'), 'uniformTop': t['guid']}
    for part in ('uniformBottom', 'uniformSocks'):
        g = partOf(part, t)
        if g is not None: k[part] = g
    kits.append(k)
opts = {}
for k, v in O.items():
    if v.get('derived'):
        opts[k] = {kk: v[kk] for kk in ('kind', 'option', 'list', 'name', 'in', 'out', 'scale') if kk in v}
    else:
        opts[k] = {kk: v[kk] for kk in ('type', 'default', 'range', 'byteSize', 'noSave') if v.get(kk) is not None}
out = {'maps': maps, 'options': opts, 'blendShapes': [{'option': b['option'], 'name': b['name']} for b in d['blendShapes']],
       'textures': json.load(open(sys.argv[2])), 'kits': kits}   # Skin layer groups, texture item maps, hair colour swatches.
js = json.dumps(out, separators=(',', ':')).encode()
comp = struct.pack('>I', len(js)) + zlib.compress(js, 9)   # qCompress format
lines = ['    ' + ', '.join('0x%02X' % b for b in comp[i:i + 24]) + ',' for i in range(0, len(comp), 24)]
inc = ('// Generated from Rugby League 26\'s character scripts (design/characters/assetmapitems.lua, assetmap.lua and\n'
       '// blendshapes.lua): the model item maps, the player appearance options and the blend shapes, as qCompress\'d JSON.\n'
       '// Read by rl26_character.cpp. Regenerate with tools/rl26_character (export.lua, make_inc.py); don\'t edit by hand.\n'
       '// clang-format off\nstatic const unsigned char kRl26CharacterData[] = {\n' + '\n'.join(lines) + '\n};\n// clang-format on\n')
open(sys.argv[3], 'w', newline='\r\n').write(inc)
print(len(maps), 'maps,', len(js), 'bytes of JSON,', len(comp), 'compressed')
