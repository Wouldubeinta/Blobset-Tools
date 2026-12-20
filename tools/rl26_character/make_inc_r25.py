"""Builds src/core/r25_character_data.inc from r25_character.json and r25_textures.json (Rugby 25's scripts).

    lua export.lua "<R25 decompiled scripts>/script-game/"      (Lua 5.4; writes rl26_character.json: rename it
                                                                 r25_character.json)
    lua export_tex.lua "<R25 decompiled scripts>/script-game/"  (writes rl26_textures.json: rename r25_textures.json)
    python make_inc_r25.py r25_character.json r25_textures.json ../../src/core/r25_character_data.inc

The same tools as Rugby League 26's (tools/rl26_character): the data has the same shape. Rugby 25's items keep a few
more fields (the hair top's sides and textures, the helmets' base items, the tops' kits).
"""
import json, sys, zlib, struct, re
d = json.load(open(sys.argv[1]))
M = d['maps']; O = d['options']
slotmaps = ['tier1head', 'head', 'body', 'uniformTop', 'uniformBottom', 'uniformSocks', 'shoes', 'hairTop', 'hairSide',
            'hairSide2', 'hairCap', 'moustache', 'chinhair', 'sideburns', 'helmet', 'sex', 'hairGear', 'topType', 'sockType',
            'sockHeight', 'sleeve', 'eyewear']
lists = set(slotmaps)
for k, v in O.items():
    if v.get('kind') == 'match': lists.add(v['list'])
    if v.get('type') == 'guid' and k in M: lists.add(k)
keep = ['guid', 'name', 'modelName', 'sex', 'permutations', 'noModel', 'noModelMissingPermutations', 'backupPermutations',
        'noSocks', 'gear', 'headwearBlendshape', 'ears_pinned', 'ears_headstrapping', 'noLayer', 'hidden', 'uiName',
        'colTexture', 'colTexture2', 'colTexture3', 'matTexture', 'matTexture2', 'matTexture3', 'nrmTexture', 'nrmTexture2',
        'dirTexture', 'dirTexture2', 'dirTexture3', 'colTexture_cap', 'hairBand', 'hairTie', 'tier1', 'tier2',
        'headStrapping', 'collarLayer', 'side', 'side2', 'baseItemName', 'sleeve', 'variants', 'uniformBottom',
        'uniformSocks', 'academy']
maps = {}
for l in sorted(x for x in lists if x in M):
    m = M[l]
    o = {k: m[k] for k in ('basePath', 'namePrefix', 'permutationOrder', 'permutationMap', 'backupPermutations') if m.get(k) is not None}
    o['items'] = [{k: it[k] for k in keep if k in it} for it in m['items']]
    maps[l] = o
# The game's licensed kits, for the 3D viewer's kit pick: each top with its own texture, with the shorts and socks its
# item names (uniformBottom / uniformSocks guids).
leagues = {'rwc', 'srp', 'urc', 'eur', 'mlr', 'top14', 'prod2', 'npc', 'int', 'nz', 'rsa', 'epr', 'wxv'}
def kitName(n):
    words = re.sub(r'^[mf]_', '', n)
    words = re.sub(r'_col$', '', words)
    words = re.sub(r'(^|_)top_', r'\1', words).split('_')
    out = []
    for w in words:
        w = re.sub(r'([a-z])([A-Z])', r'\1 \2', w)
        out.append(w.upper() if w in leagues else ('20' + w if re.fullmatch(r'2\d', w) else w[:1].upper() + w[1:]))
    return ' '.join(out)
kits = []
for t in M['uniformTop']['items']:
    if not t.get('colTexture') or t.get('hidden'):
        continue
    k = {'name': kitName(t['colTexture']), 'sex': t.get('sex', 'm'), 'uniformTop': t['guid']}
    for part in ('uniformBottom', 'uniformSocks'):
        if isinstance(t.get(part), int): k[part] = t[part]
    kits.append(k)
opts = {}
for k, v in O.items():
    if v.get('derived'):
        opts[k] = {kk: v[kk] for kk in ('kind', 'option', 'list', 'name', 'in', 'out', 'scale') if kk in v}
    else:
        opts[k] = {kk: v[kk] for kk in ('type', 'default', 'range', 'byteSize', 'noSave') if v.get(kk) is not None}
out = {'maps': maps, 'options': opts, 'blendShapes': [{'option': b['option'], 'name': b['name']} for b in d['blendShapes']],
       'textures': json.load(open(sys.argv[2])), 'kits': kits}
js = json.dumps(out, separators=(',', ':')).encode()
comp = struct.pack('>I', len(js)) + zlib.compress(js, 9)   # qCompress format
lines = ['    ' + ', '.join('0x%02X' % b for b in comp[i:i + 24]) + ',' for i in range(0, len(comp), 24)]
inc = ('// Generated from Rugby 25\'s character scripts (design/characters/assetmapitems.lua and assetmap.lua): the model\n'
       '// item maps, the player appearance options, the blend shapes and the skin texture layers, as qCompress\'d JSON.\n'
       '// Read by rl26_character.cpp (Rl26Character::Game::R25). Regenerate with tools/rl26_character (export.lua,\n'
       '// export_tex.lua, make_inc_r25.py); don\'t edit by hand.\n'
       '// clang-format off\nstatic const unsigned char kR25CharacterData[] = {\n' + '\n'.join(lines) + '\n};\n// clang-format on\n')
open(sys.argv[3], 'w', newline='\r\n').write(inc)
print(len(maps), 'maps,', len(kits), 'kits,', len(js), 'bytes of JSON,', len(comp), 'compressed')
