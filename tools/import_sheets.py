#!/usr/bin/env python3
"""Importa as folhas de sprites 8-bit (assets/sheets/*.jpg, fundo ciano) e gera sprites do jogo.
Recorta cada sprite, remove o fundo, reduz para o tamanho do jogo e devolve arrays RGBA.
Os nomes seguem o padrao do jogo: <skin>_down/_up/_right (+1, +2) e extras (_atk, _hurt, _dead ...)."""
import numpy as np, os
from PIL import Image, ImageFilter
from scipy import ndimage as ndi

HERE = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.dirname(HERE)
SHEETS = os.path.join(ROOT, 'assets', 'sheets')
OUT = (20, 12, 24)
NEAR = 2

def load(name): return np.array(Image.open(os.path.join(SHEETS, name)).convert('RGB'))

def fg_mask(rgb, tight=False, strong=False):
    r, g, b = [rgb[..., i].astype(int) for i in range(3)]
    if not tight: return ~((g > 165) & (b > 165) & (r < 160))
    bg = (r < 55) & (g > 225) & (b > 225)
    if strong:
        near = ndi.binary_dilation(bg, iterations=4)
        tinted = (g > 135) & (b > 135) & (r < 150) & ((g - r) > 45)
    else:
        near = ndi.binary_dilation(bg, iterations=2)
        tinted = (g > 150) & (b > 150) & (r < 135)
    return ~bg & ~(near & tinted)

def find_cells(name, label_x, top=75, min_area=120, dil=5, tight=False):
    im = load(name); m = fg_mask(im, tight); m[:, :label_x] = False; m[:top, :] = False
    m = ndi.binary_opening(m, iterations=1)
    lab, n = ndi.label(ndi.binary_dilation(m, iterations=dil))
    objs = []
    for i, sl in enumerate(ndi.find_objects(lab)):
        sub = (lab[sl] == i + 1) & m[sl]
        if sub.sum() < min_area: continue
        ys, xs = np.nonzero(sub)
        objs.append((sl[1].start + xs.min(), sl[0].start + ys.min(), sl[1].start + xs.max() + 1, sl[0].start + ys.max() + 1))
    objs.sort(key=lambda o: (o[1] + o[3]) / 2)
    rows = []
    for o in objs:
        cy = (o[1] + o[3]) / 2
        for r in rows:
            ry = np.mean([(q[1] + q[3]) / 2 for q in r]); rh = np.mean([q[3] - q[1] for q in r])
            if abs(cy - ry) < rh * 0.55: r.append(o); break
        else: rows.append([o])
    return im, m, [sorted(r) for r in rows]

def crop_rgba(im, m, bb, pad=2):
    x0, y0, x1, y1 = bb
    sub_m = m[y0:y1, x0:x1].copy()
    # remove franjas ciano do JPEG: erode 1px nas bordas
    core = ndi.binary_erosion(sub_m, iterations=1)
    keep = core | (sub_m & ~ndi.binary_dilation(~sub_m, iterations=1))
    # componentes soltos (texto/rebarbas) fora do principal
    lab, n = ndi.label(ndi.binary_dilation(keep, iterations=3))
    if n > 1:
        sizes = ndi.sum(keep, lab, range(1, n + 1)); big = np.argmax(sizes) + 1
        keep &= (lab == big)
    return im[y0:y1, x0:x1].copy(), keep

def resize_masked(rgb, mask, scale):
    h, w = mask.shape; nw, nh = max(1, round(w * scale)), max(1, round(h * scale))
    mk = Image.fromarray((mask * 255).astype(np.uint8)).resize((nw, nh), Image.BOX)
    pm = np.array(rgb, np.float32) * mask[..., None]
    chans = [np.array(Image.fromarray(pm[..., c]).resize((nw, nh), Image.BOX)) for c in range(3)]
    a = np.array(mk, np.float32) / 255.0
    out = np.zeros((nh, nw, 4), np.uint8)
    for c in range(3): out[..., c] = np.clip(np.where(a > 0.01, chans[c] / np.maximum(a, 0.01), 0), 0, 255)
    out[..., 3] = np.where(a >= 0.34, 255, 0)
    return out

def contrast(a, boost=1.18):
    o = a.copy().astype(np.float32); m = a[..., 3] > 0
    for c in range(3): o[..., c][m] = np.clip((o[..., c][m] - 128) * boost + 128 + 6, 0, 255)
    o[..., :3][~m] = 0
    return o.astype(np.uint8)

def edge_outline(a):
    """escurece o contorno interno (1px) para manter leitura em tamanho pequeno"""
    m = a[..., 3] > 0; h, w = m.shape
    pad = np.pad(m, 1)
    nb = pad[:-2, 1:-1].astype(int) + pad[2:, 1:-1] + pad[1:-1, :-2] + pad[1:-1, 2:]
    edge = m & (nb == 3)      # so borda 'normal'; pixels finos (armas) mantem a cor
    o = a.copy()
    for c in range(3): o[..., c][edge] = (o[..., c][edge].astype(np.float32) * 0.42 + OUT[c] * 0.5).astype(np.uint8)
    return o

def place(sp, cw, ch, anchor='feet'):
    """coloca sprite no canvas cw x ch, pes embaixo, corpo (pernas) centralizado"""
    h, w = sp.shape[:2]; m = sp[..., 3] > 0
    if anchor == 'feet':
        band = m[int(h * 0.62):, :]
        xs = np.nonzero(band.any(axis=0))[0]
        cx = (xs.min() + xs.max() + 1) / 2 if len(xs) else w / 2
        ys = np.nonzero(m.any(axis=1))[0]; bottom = ys.max() + 1
    else:
        xs = np.nonzero(m.any(axis=0))[0]; cx = (xs.min() + xs.max() + 1) / 2
        ys = np.nonzero(m.any(axis=1))[0]; bottom = ys.max() + 1
    ox = int(round(cw / 2 - cx)); oy = ch - bottom
    out = np.zeros((ch, cw, 4), np.uint8)
    for y in range(h):
        for x in range(w):
            if sp[y, x, 3] == 0: continue
            X, Y = x + ox, y + oy
            if 0 <= X < cw and 0 <= Y < ch: out[Y, X] = sp[y, x]
    return out

def flip(a): return a[:, ::-1].copy()

def make_sprite(im, m, bb, scale, cw, ch, anchor='feet', face=None):
    rgb, keep = crop_rgba(im, m, bb)
    sp = resize_masked(rgb, keep, scale)
    sp = edge_outline(contrast(sp))
    return place(sp, cw, ch, anchor)

def frames_to_set(prefix, F, B, S, atk=None):
    """monta down/up/right (frames 0,1,2) a partir de listas de sprites"""
    out = {}
    d = [F[0], F[1] if len(F) > 1 else flip(F[0]), F[2] if len(F) > 2 else flip(F[0])]
    u = [B[0], B[1] if len(B) > 1 else B[0], flip(B[0]) if len(B) < 3 else B[2]]
    r = [S[0], S[0], S[1] if len(S) > 1 else S[0]]
    for i in range(3):
        sfx = '' if i == 0 else str(i)
        out['%s_down%s' % (prefix, sfx)] = d[i]; out['%s_up%s' % (prefix, sfx)] = u[i]; out['%s_right%s' % (prefix, sfx)] = r[i]
    if atk is not None: out['%s_atk' % prefix] = atk
    return out


def facing(sp):
    """-1 olhando p/ esquerda, +1 direita, 0 incerto (compara cabeca x pernas)"""
    m = sp[..., 3] > 0; h = m.shape[0]
    ys = np.nonzero(m.any(axis=1))[0]; top, bot = ys.min(), ys.max() + 1; H = bot - top
    def cx(a, b):
        mm = m[top + int(H * a): top + int(H * b)]; xs = np.nonzero(mm.any(axis=0))[0]
        w = mm.sum(axis=0); return (w * np.arange(len(w))).sum() / max(1, w.sum())
    d = cx(0.0, 0.28) - cx(0.5, 0.85)
    return (1 if d > 0.5 else -1 if d < -0.5 else 0), d

def explicit_set(prefix, F, B, S):
    """F,B,S: listas de 3 sprites (frames 0,1,2)"""
    out = {}
    for i in range(3):
        sfx = '' if i == 0 else str(i)
        out['%s_down%s' % (prefix, sfx)] = F[i]; out['%s_up%s' % (prefix, sfx)] = B[i]; out['%s_right%s' % (prefix, sfx)] = S[i]
    return out

def side_right(sp):
    f, _ = facing(sp)
    return flip(sp) if f < 0 else sp

def cells_for(name, lx, top=75, tight=False):
    im, m, rows = find_cells(name, lx, top, tight=tight)
    return im, m, rows

def build_survivors(sheet, lx, names, cw=28, ch=24, ref=96.0, cols=7, extra_row=None):
    im, m, rows = cells_for(sheet, lx)
    sc = ch / ref; out = {}
    mk = lambda bb, c=cw: make_sprite(im, m, bb, sc, c, ch)
    for r, nm in zip(rows, names):
        sp = [mk(bb) for bb in r]
        F = [sp[0], sp[1], sp[2]]; B = [sp[3], flip(sp[3]), sp[3]]
        S = [sp[4], sp[4], sp[5]]
        out.update(explicit_set(nm, F, B, S))
        out[nm + '_atk'] = sp[6]
    if extra_row is not None and len(rows) > len(names):
        er = rows[len(names)]
        out['__actions_' + extra_row] = [mk(bb, 32) for bb in er]
    return out

def build_counselors_a(sheet='counselors_a.jpg', lx=290, names=('chad', 'jenny', 'nerd', 'mark', 'sarah'), pre='npc_'):
    im, m, rows = cells_for(sheet, lx); sc = 24 / 92.0; out = {}
    mk = lambda bb: make_sprite(im, m, bb, sc, 24, 24)
    for r, nm in zip(rows, names):
        sp = [mk(bb) for bb in r]
        out.update(explicit_set(pre + nm, [sp[0], sp[1], sp[2]], [sp[3], flip(sp[3]), sp[3]], [sp[5], flip(sp[4]), sp[5]]))
    out['__panic_a'] = [make_sprite(im, m, bb, sc, 28, 24) for bb in rows[len(names)]] if len(rows) > len(names) else []
    return out

def build_counselors_b(sheet='counselors_b.jpg', lx=520, names=('chad2', 'jenny2', 'nerd2', 'leader', 'tourist'), pre='npc_'):
    im, m, rows = cells_for(sheet, lx); sc = 24 / 92.0; out = {}
    mk = lambda bb: make_sprite(im, m, bb, sc, 24, 24)
    for r, nm in zip(rows, names):
        sp = [mk(bb) for bb in r]
        out.update(explicit_set(pre + nm, [sp[1], sp[0], flip(sp[0])], [sp[2], flip(sp[2]), sp[2]], [sp[3], sp[3], sp[4]]))
    out['__panic_b'] = [make_sprite(im, m, bb, sc, 28, 24) for bb in rows[len(names)]] if len(rows) > len(names) else []
    return out

def to_right(sp, f): return flip(sp) if f < 0 else sp

def jason_form(row, im, m, sc, cw=32, ch=28, face=(-1, 1)):
    """linha de 6 sprites: frente, frente2, costas, costas2, lado, lado2. face = lado p/ onde olham col4/col5"""
    sp = [make_sprite(im, m, bb, sc, cw, ch) for bb in row]
    F = [sp[0], sp[1], flip(sp[1])]
    B = [sp[2], sp[3], flip(sp[3])]
    s4 = to_right(sp[4], face[0]); s5 = to_right(sp[5], face[1]) if face[1] else s4
    S = [s5 if face[1] else s4, s4, s5]
    return sp, F, B, S

if __name__ == '__main__':
    pass

def build_jason_all():
    out = {}
    # --- Jason classico (folha base): 4 quadros por direcao, ataques e dano/morte
    im, m, rows = cells_for('jason_base.jpg', 480)
    sc = 28 / 79.0; mk = lambda bb, c=32: make_sprite(im, m, bb, sc, c, 28)
    R = [[mk(bb) for bb in r] for r in rows]
    F, B, Lw, Rw = R[0], R[1], R[2], R[3]
    out.update(explicit_set('jason', [F[0], F[1], F[3]], [B[0], B[1], B[3]], [Rw[0], Rw[1], Rw[3]]))
    out['jason_atk'] = R[4][0]; out['jason_atk2'] = R[4][1]; out['jason_atkup'] = R[4][2]; out['jason_atkup2'] = R[4][3]
    out['jason_atkr'] = R[5][2]; out['jason_atkr2'] = R[5][3]
    out['jason_hurt'] = R[6][0]; out['jason_fall'] = R[6][1]; out['jason_dead'] = R[6][2]; out['jason_dead2'] = R[6][3]
    # --- formas dos filmes
    FACE = {'jnes': (1, 1), 'junmask': (1, 0), 'jsack': (1, 1), 'jundead': (1, 1)}
    def forms(sheet, lx, names, ref, tight=False):
        im, m, rows = cells_for(sheet, lx, tight=tight); sc = 28 / ref
        m_loose = fg_mask(im, False)
        for r, nm in zip(rows, names):
            mm = m if nm == 'jnes' else (m_loose if tight else m)
            sp, Fm, Bm, Sm = jason_form(r, im, mm, sc, face=FACE.get(nm, (-1, 1)))
            if nm == 'junmask': out['junmask_scream'] = make_sprite(im, mm, r[5], sc, 32, 28)
            out.update(explicit_set(nm, Fm, Bm, Sm))
            out[nm + '_atk'] = Fm[1]; out[nm + '_atkup'] = Bm[1]; out[nm + '_atkr'] = Sm[2]
        return rows, im, m, sc
    forms('jason_movies.jpg', 385, ['jpart3', 'jpart6', 'jpart8', 'jasonx', 'jfvj', 'jreboot'], 95.0)
    rows, im, m, sc = forms('jason_exp.jpg', 295, ['jnes', 'junmask', 'jsack', 'jundead'], 93.0, tight=True)
    # ataques especiais e estados de chefe (folha de expansao)
    spec = ['jx_overhead', 'jx_lunge', 'jx_grab', 'jx_spear', 'jx_door', 'jx_water', 'jx_stomp']
    for bb, nm in zip(rows[4], spec): out[nm] = make_sprite(im, m, bb, sc, 36, 28)
    st = ['jx_ghost', 'jx_rage', 'jx_stun', 'jx_flinch', 'jx_maskoff', 'jx_kneel', 'jx_dead']
    for bb, nm in zip(rows[5], st): out[nm] = make_sprite(im, m, bb, sc, 36, 28, anchor='feet')
    # atk do saco e da Part 7: usa pose com picareta / corrente do lado
    return out

def build_pamela():
    im, m, rows = cells_for('pamela.jpg', 285); sc = 24 / 112.0; out = {}
    mk = lambda bb, c=28: make_sprite(im, m, bb, sc, c, 24)
    R = [[mk(bb) for bb in r] for r in rows]
    out.update(explicit_set('pamela', [R[0][0], R[0][1], R[0][3]], [R[1][0], R[1][1], R[1][3]], [R[2][3], R[2][2], flip(R[2][1])]))
    out['pamela_atk'] = R[3][0]; out['pamela_atk2'] = R[3][1]; out['pamela_atkr'] = R[3][2]
    out['pamela_bow'] = R[3][3]; out['pamela_axe'] = R[3][4]; out['pamela_laugh'] = R[3][5]
    out['pamela_cheer'] = R[4][0]; out['pamela_mask'] = R[4][1]; out['pamela_hurt'] = R[4][2]; out['pamela_hit'] = R[4][3]
    out['pamela_fall'] = R[4][4]; out['pamela_dead'] = R[4][5]
    # retrato (ultimo sprite da linha cinematica): 'portrait' em 32x32
    bb = rows[4][6]; rgb, keep = crop_rgba(im, m, bb); 
    return out, (im, bb)

# ====================================================================== TILESET
def tile_cells():
    im = load('tileset.jpg'); m = fg_mask(im, tight=True); m[:70, :] = False
    m = ndi.binary_opening(m, iterations=1)
    lab, n = ndi.label(ndi.binary_dilation(m, iterations=2))
    objs = []
    for i, sl in enumerate(ndi.find_objects(lab)):
        h = sl[0].stop - sl[0].start; w = sl[1].stop - sl[1].start
        area = ((lab[sl] == i + 1) & m[sl]).sum()
        if area < 500 or h < 20 or w < 20: continue
        objs.append((sl[1].start, sl[0].start, sl[1].stop, sl[0].stop))
    objs.sort(key=lambda o: (o[0] >= 660, round(o[1] / 40), o[0]))
    return im, m, objs

def _fit(sp, bw, bh, stretch=1.0):
    """encaixa sprite RGBA (recortado) numa caixa bw x bh, base embaixo, centralizado"""
    ys, xs = np.nonzero(sp[..., 3] > 0); sp = sp[ys.min():ys.max() + 1, xs.min():xs.max() + 1]
    h, w = sp.shape[:2]
    sy = bh / h; sx = min(bw / w, sy * stretch)
    return sx, sy, sp

def resize_xy(rgb, mask, sx, sy):
    h, w = mask.shape; nw, nh = max(1, round(w * sx)), max(1, round(h * sy))
    mk = Image.fromarray((mask * 255).astype(np.uint8)).resize((nw, nh), Image.BOX)
    pm = np.array(rgb, np.float32) * mask[..., None]
    ch = [np.array(Image.fromarray(pm[..., c]).resize((nw, nh), Image.BOX)) for c in range(3)]
    a = np.array(mk, np.float32) / 255.0
    out = np.zeros((nh, nw, 4), np.uint8)
    for c in range(3): out[..., c] = np.clip(np.where(a > 0.01, ch[c] / np.maximum(a, 0.01), 0), 0, 255)
    out[..., 3] = np.where(a >= 0.4, 255, 0)
    return out

def tile_img(im, bb, inset=0.06, n=16):
    x0, y0, x1, y1 = bb; w, h = x1 - x0, y1 - y0
    dx, dy = int(w * inset), int(h * inset)
    c = Image.fromarray(im[y0 + dy:y1 - dy, x0 + dx:x1 - dx]).resize((n, n), Image.BOX)
    a = np.array(c); out = np.zeros((n, n, 4), np.uint8); out[..., :3] = a; out[..., 3] = 255
    return contrast(out, 1.08)

def obj_on(base, im, m, bb, bw=15, bh=15, stretch=1.7, ybias=0):
    """objeto da folha (fundo ciano) sobre um tile base 16x16"""
    x0, y0, x1, y1 = bb
    rgb, keep = crop_rgba(im, m, (x0, y0, x1, y1))
    full = np.dstack([rgb, np.where(keep, 255, 0).astype(np.uint8)])
    sx, sy, full = _fit(full, bw, bh, stretch)
    sp = resize_xy(full[..., :3], full[..., 3] > 0, sx, sy)
    sp = edge_outline(contrast(sp, 1.1))
    out = base.copy(); h, w = sp.shape[:2]
    ox = (16 - w) // 2; oy = 16 - h + ybias
    for y in range(h):
        for x in range(w):
            if not sp[y, x, 3] or not (0 <= ox + x < 16 and 0 <= oy + y < 16): continue
            r, g, b = [int(v) for v in sp[y, x, :3]]
            if r < 120 and g > 120 and b > 120 and g - r > 40: continue   # resto do fundo ciano
            out[oy + y, ox + x] = sp[y, x]
    return out

def roll(t, dx, dy): return np.roll(np.roll(t, dx, axis=1), dy, axis=0)

def build_tiles():
    im, m, c = tile_cells()
    m = fg_mask(im, True, strong=True)
    T = lambda i, **k: tile_img(im, c[i], **k)
    def dk(t, f):
        o = t.copy(); o[..., :3] = np.clip(o[..., :3].astype(np.float32) * f, 0, 255).astype(np.uint8); return o
    grass = dk(tile_img(im, c[7], inset=0.12), 0.80)
    dirt = tile_img(im, c[5], inset=0.28)
    out = {}
    out['grass'] = grass; out['grass2'] = roll(grass, 8, 5)
    out['dirt'] = dirt; out['flowers'] = dk(T(8, inset=0.1), 0.85)
    out['cobble'] = T(4, inset=0.1)
    w1 = T(18); out['water0'] = w1; out['water1'] = roll(w1, 3, 2)
    out['shore0'] = T(20); out['shore1'] = T(21)
    out['wall'] = T(52); out['window'] = T(72); out['door'] = T(67)
    out['floor'] = T(64); out['floor2'] = T(65); out['brick'] = T(77)
    out['dock'] = T(29)
    out['fireplace'] = obj_on(tile_img(im, c[64]), im, m, c[76], 14, 16, 1.2, 0)
    # objetos sobre grama
    mid = (c[38][0] + c[38][2]) // 2
    birch = (c[38][0], c[38][1], mid, c[38][3]); oak = (mid, c[38][1], c[38][2], c[38][3])
    out['pine'] = obj_on(grass, im, m, c[37], 15, 16, 1.9)
    out['tree'] = obj_on(grass, im, m, oak, 16, 16, 1.4)
    out['birch'] = obj_on(grass, im, m, birch, 15, 16, 1.5)
    out['stump'] = obj_on(grass, im, m, c[39], 14, 12, 1.4, 0)
    out['log'] = obj_on(grass, im, m, c[40], 16, 10, 2.5, 0)
    out['rock'] = obj_on(grass, im, m, c[42], 15, 13, 1.5, 0)
    out['rocks'] = obj_on(grass, im, m, c[43], 15, 10, 1.8, 0)
    out['bush'] = obj_on(grass, im, m, c[44], 15, 12, 1.5, 0)
    out['bramble'] = obj_on(grass, im, m, c[46], 15, 14, 1.4, 0)
    out['mush'] = obj_on(grass, im, m, c[47], 13, 12, 1.4, 0)
    out['tall'] = obj_on(grass, im, m, c[48], 14, 16, 1.2, 0)
    out['fence'] = obj_on(grass, im, m, c[93], 16, 14, 1.8, 0)
    out['lamp'] = obj_on(grass, im, m, c[103], 8, 16, 1.0, 0)
    out['sign'] = obj_on(grass, im, m, c[84], 16, 14, 1.6, 0)
    out['barrel'] = obj_on(grass, im, m, c[106], 12, 14, 1.0, 0)
    out['table'] = obj_on(grass, im, m, c[94], 16, 15, 1.4, 0)
    out['bench'] = obj_on(grass, im, m, c[96], 16, 10, 2.0, 0)
    out['generator'] = obj_on(grass, im, m, c[105], 16, 14, 1.4, 0)
    out['canoe'] = obj_on(grass, im, m, c[100], 16, 11, 2.2, 0)
    out['trash'] = obj_on(grass, im, m, c[107], 15, 12, 1.6, 0)
    out['target'] = obj_on(grass, im, m, c[99], 13, 16, 1.0, 0)
    return out

# ====================================================================== ITENS (16x16)
ITEM_NAMES = [['machete', 'axe', 'pitchfork', 'harpoon', 'kitchenknife', 'sledge', 'chainsaw', 'crowbar'],
              ['flashlight', 'lantern', 'medkit', 'bandage', 'gascan', 'battery', 'sparkplug', 'propeller'],
              ['key', 'carkeys', 'keycard', 'map', 'walkie', 'fuse', 'padlock', 'toolbox'],
              ['signpost', 'campfire', 'sleepbag', 'lifering', 'paddle', 'beartrap', 'phone', 'cooler'],
              ['mask', 'locket', 'vhs', 'walkman', 'trophy', 'bloodvial', 'skull', 'warning']]

def build_items():
    im, m, rows = find_cells('items.jpg', 0, top=75, min_area=300, dil=3, tight=True)
    m = fg_mask(im, True, strong=True)
    rows = [[o for o in r if (o[3] - o[1]) > 30 and (o[2] - o[0]) > 30] for r in rows]
    rows = [r for r in rows if len(r) >= 6]
    out = {}
    for r, names in zip(rows, ITEM_NAMES):
        for bb, nm in zip(r, names):
            rgb, keep = crop_rgba(im, m, bb)
            full = np.dstack([rgb, np.where(keep, 255, 0).astype(np.uint8)])
            sx, sy, full = _fit(full, 15, 15, 1.0)
            s = min(sx, sy)
            sp = resize_xy(full[..., :3], full[..., 3] > 0, s, s)
            sp = edge_outline(contrast(sp, 1.1))
            can = np.zeros((16, 16, 4), np.uint8); h, w = sp.shape[:2]
            ox, oy = (16 - w) // 2, (16 - h) // 2
            can[oy:oy + h, ox:ox + w] = sp[:16 - oy, :16 - ox] if False else sp[:min(h, 16 - oy), :min(w, 16 - ox)]
            out[nm] = can
    return out

# ====================================================================== CAPA
def build_cover():
    im = Image.open(os.path.join(SHEETS, 'cover.jpg')).convert('RGB')
    return im

NEAR = 2

# ====================================================================== celulas genericas (tilesets novos)
def grid_cells(name, label_x, top=70, min_area=500, minside=22):
    im = load(name); m = fg_mask(im, tight=True); m[:top, :] = False; m[:, :label_x] = False
    m = ndi.binary_opening(m, iterations=1)
    lab, n = ndi.label(ndi.binary_dilation(m, iterations=2))
    objs = []
    for i, sl in enumerate(ndi.find_objects(lab)):
        h = sl[0].stop - sl[0].start; w = sl[1].stop - sl[1].start
        if ((lab[sl] == i + 1) & m[sl]).sum() < min_area or h < minside or w < minside: continue
        objs.append((sl[1].start, sl[0].start, sl[1].stop, sl[0].stop))
    # leitura: por faixa vertical (linha de 100px) e depois x
    objs.sort(key=lambda o: (round(((o[1] + o[3]) / 2) / 95), o[0]))
    return im, m, objs

# ====================================================================== sprites novos: corrida, finalizacoes, NPCs, animais
def _row_scale(row, target_h):
    hs = sorted(o[3] - o[1] for o in row); return target_h / float(hs[len(hs) // 2])

def build_run():
    im, m, rows = find_cells('run_front.jpg', 330, top=75)
    out = {}
    spec = [('jason', 28, 32), ('tommy', 24, 28), ('vanessa', 24, 28), ('mark', 24, 28), ('jenny', 24, 28), ('pamela', 24, 28)]
    for r, (nm, th, cw) in zip(rows, spec):
        sc = _row_scale(r, th)
        for i, bb in enumerate(r[:8]): out['run_%s_%d' % (nm, i)] = make_sprite(im, m, bb, sc, cw, th)
    return out

def _objs(name, label_x, top=75, dil=5):
    im, m, rows = find_cells(name, label_x, top, dil=dil)
    return im, m, [o for r in rows for o in r]

def _assign(objs, ycenters, xcenters=None, gap=18):
    """agrupa celulas por linha (centro y mais proximo) e coluna (centro x mais proximo, ou por gap)"""
    out = [[] for _ in ycenters]
    for o in objs:
        cy = (o[1] + o[3]) / 2; r = min(range(len(ycenters)), key=lambda k: abs(ycenters[k] - cy)); out[r].append(o)
    res = []
    for r in out:
        r.sort()
        if xcenters:
            cols = [[] for _ in xcenters]
            for o in r:
                cx = (o[0] + o[2]) / 2; c = min(range(len(xcenters)), key=lambda k: abs(xcenters[k] - cx)); cols[c].append(o)
        else:
            cols = []
            for o in r:
                if cols and o[0] - max(q[2] for q in cols[-1]) < gap: cols[-1].append(o)
                else: cols.append([o])
        res.append([(min(q[0] for q in c), min(q[1] for q in c), max(q[2] for q in c), max(q[3] for q in c)) for c in cols if c])
    return res

def _win_bboxes(m, ywins, xwins, min_px=60):
    out = []
    for (y0, y1) in ywins:
        row = []
        for (x0, x1) in xwins:
            sub = m[y0:y1, x0:x1]
            if sub.sum() < min_px: row.append(None); continue
            ys, xs = np.nonzero(sub); row.append((x0 + xs.min(), y0 + ys.min(), x0 + xs.max() + 1, y0 + ys.max() + 1))
        out.append(row)
    return out

def build_finishers():
    im = load('jason_finish.jpg'); m = fg_mask(im); m[:, :385] = False; m[:75, :] = False
    m = ndi.binary_opening(m, iterations=1)
    ywins = [(78, 200), (200, 305), (308, 417), (418, 523), (526, 630), (632, 740)]
    xwins = [(390, 505), (505, 607), (607, 726), (726, 845), (845, 966), (966, 1080)]
    boxes = _win_bboxes(m, ywins, xwins)
    out = {}
    for r, nm in zip(boxes, ['jpart3', 'jpart6', 'jpart8', 'jasonx', 'jfvj', 'jreboot']):
        for i, bb in enumerate(r):
            if bb is not None: out['fin_%s_%d' % (nm, i)] = make_sprite(im, m, bb, 0.30, 44, 32)
    return out

def build_npcs_exp():
    im, m, objs = _objs('npcs_exp.jpg', 340, dil=3)
    rows = _assign(objs, [150, 255, 365, 470, 590, 695], None, gap=14)
    out = {}
    names = [['x_chef', 'x_doctor', 'x_mechanic', 'x_sheriff', 'x_cop', 'x_ralph'],
             ['w_bear', 'w_wolf', 'w_snake', 'w_crows', 'w_deer', 'w_leech'],
             ['jn_axeup', 'jn_axehit', 'jn_spear', 'jn_kick', 'jn_grab', 'jn_drag'],
             ['st_tree', 'st_grass', 'st_vent', 'st_ladder', 'st_swim', 'st_gen']]
    for r, row_names in zip(rows[:4], names):
        sc = (28.0 / 70.0) if row_names[0].startswith('jn') else (24.0 / 70.0)
        if row_names[0].startswith('w_'): sc = 0.3
        for bb, nm in zip(r, row_names):
            cw = 44 if nm.startswith('jn') else 32
            out[nm] = make_sprite(im, m, bb, sc, cw, 28 if nm.startswith('jn') else 26)
    return out, rows[4:], im

def build_hud_icons():
    """linha de props (10) e linha de HUD (8) da folha de NPCs -> icones 16x16"""
    global NEAR
    im, m0, objs = _objs('npcs_exp.jpg', 340, dil=3)
    rows = _assign(objs, [150, 255, 365, 470, 590, 695], None, gap=14)
    m = fg_mask(im, True, strong=True)
    icons = {}
    def icon(bb):
        rgb, keep = crop_rgba(im, m, bb)
        full = np.dstack([rgb, np.where(keep, 255, 0).astype(np.uint8)])
        sx, sy, full = _fit(full, 15, 15, 1.0); s = min(sx, sy)
        sp = edge_outline(contrast(resize_xy(full[..., :3], full[..., 3] > 0, s, s), 1.1))
        can = np.zeros((16, 16, 4), np.uint8); h, w = sp.shape[:2]
        ox, oy = (16 - w) // 2, (16 - h) // 2
        can[oy:oy + h, ox:ox + w] = sp[:min(h, 16 - oy), :min(w, 16 - ox)]
        return can
    env = ['e_window', 'e_chaindoor', 'e_doorbroken', 'radio_gen', 'e_genbroken', 'radio', 'extinguisher', 'trapitem', 'gascan2', 'bell']
    hud = ['h_mask', 'h_heart', 'boot', 'h_flash', 'pack', 'h_key', 'compass', 'h_star']
    for bb, nm in zip(rows[4], env): icons[nm] = icon(bb)
    for bb, nm in zip(rows[5], hud): icons[nm] = icon(bb)
    return icons

# ====================================================================== tiles novos (3 folhas)
TILE2 = [
    # nome, folha, indice, tipo, base, (bw, bh, stretch), solido
    ('checker', 'I', 0, 'full', None, None, 0), ('checker2', 'I', 1, 'full', None, None, 0),
    ('bloodfloor', 'E', 3, 'full', None, None, 0), ('floor3', 'E', 2, 'full', None, None, 0),
    ('webfloor', 'E', 106, 'full', None, None, 0), ('cavefloor', 'E', 107, 'full', None, None, 0),
    ('rug', 'E', 14, 'obj', 'floor', (16, 16, 1.0), 0),
    ('kitchen', 'E', 19, 'obj', 'floor', (16, 14, 1.6), 1), ('shelf', 'I', 12, 'obj', 'floor', (14, 16, 1.0), 1),
    ('bunk', 'I', 13, 'obj', 'floor', (16, 16, 1.0), 1), ('stove', 'E', 13, 'obj', 'floor', (11, 16, 1.0), 1),
    ('wardrobe', 'E', 11, 'obj', 'floor', (12, 16, 1.0), 1), ('chest', 'E', 18, 'obj', 'floor', (14, 12, 1.3), 1),
    ('dresser', 'I', 16, 'obj', 'floor', (14, 13, 1.2), 1), ('brickfire', 'I', 5, 'obj', 'floor', (14, 16, 1.0), 1),
    ('bed2', 'E', 6, 'obj', 'floor', (12, 16, 1.0), 1), ('table2', 'I', 14, 'obj', 'floor', (16, 15, 1.3), 1),
    ('tent2', 'I', 65, 'obj', 'grass', (16, 15, 1.3), 1), ('tent3', 'E', 71, 'obj', 'grass', (16, 15, 1.3), 1),
    ('bbq', 'M', 24, 'obj', 'grass', (15, 14, 1.3), 1), ('hay', 'I', 53, 'obj', 'grass', (16, 13, 1.5), 1),
    ('totem', 'M', 5, 'obj', 'grass', (9, 16, 1.0), 1), ('board', 'M', 15, 'obj', 'grass', (15, 14, 1.3), 1),
    ('flag', 'I', 69, 'obj', 'grass', (10, 16, 1.0), 1), ('outhouse', 'I', 60, 'obj', 'grass', (11, 16, 1.0), 1),
    ('pump', 'M', 16, 'obj', 'grass', (12, 16, 1.0), 1), ('pole', 'E', 28, 'obj', 'grass', (9, 16, 1.0), 1),
    ('gaspump', 'E', 35, 'obj', 'grass', (14, 16, 1.0), 1), ('truck', 'E', 21, 'obj', 'grass', (14, 16, 1.0), 1),
    ('truckw', 'E', 24, 'obj', 'grass', (14, 16, 1.0), 1), ('moto', 'M', 2, 'obj', 'grass', (16, 15, 1.3), 1),
    ('rowboat', 'E', 26, 'obj', 'grass', (11, 16, 1.0), 1), ('sandbag', 'E', 83, 'obj', 'grass', (16, 9, 2.5), 1),
    ('barricade', 'E', 97, 'obj', 'grass', (16, 15, 1.2), 1), ('barbed', 'M', 23, 'obj', 'grass', (16, 14, 1.6), 1),
    ('trap', 'E', 93, 'obj', 'grass', (14, 10, 1.6), 0), ('trapopen', 'E', 94, 'obj', 'grass', (14, 10, 1.6), 0),
    ('shrine', 'M', 0, 'obj', 'grass', (14, 16, 1.0), 1), ('skullbush', 'M', 7, 'obj', 'grass', (15, 14, 1.2), 1),
    ('hewatch', 'M', 8, 'obj', 'grass', (16, 16, 1.2), 1), ('danger', 'M', 12, 'obj', 'grass', (14, 16, 1.0), 1),
    ('cross2', 'M', 14, 'obj', 'grass', (10, 16, 1.0), 1), ('watchtower', 'M', 21, 'obj', 'grass', (11, 16, 1.0), 1),
    ('lifeguard', 'M', 28, 'obj', 'grass', (12, 16, 1.0), 1), ('swing', 'M', 30, 'obj', 'grass', (16, 14, 1.3), 1),
    ('firewood', 'M', 20, 'obj', 'grass', (15, 14, 1.3), 1), ('cauldron', 'M', 25, 'obj', 'grass', (15, 16, 1.0), 1),
    ('kayak', 'I', 87, 'obj', 'grass', (16, 14, 1.4), 1), ('phone', 'M', 19, 'obj', 'grass', (9, 16, 1.0), 1),
    ('sleepbag', 'E', 103, 'obj', 'grass', (8, 15, 1.0), 0), ('blood', 'E', 100, 'obj', 'grass', (15, 8, 2.0), 0),
    ('body', 'M', 48, 'obj', 'grass', (16, 10, 2.0), 0), ('lantern', 'M', 43, 'obj', 'grass', (8, 16, 1.0), 1),
    ('berry', 'E', 49, 'obj', 'grass', (13, 12, 1.2), 1), ('fern', 'E', 51, 'obj', 'grass', (13, 12, 1.2), 0),
    ('mudpuddle', 'E', 37, 'full', None, None, 0), ('forestfloor', 'E', 36, 'full', None, None, 0),
    ('leaffloor', 'E', 38, 'full', None, None, 0), ('trail', 'E', 39, 'full', None, None, 0),
    ('stonepath', 'I', 45, 'full', None, None, 0), ('stepping', 'I', 44, 'full', None, None, 0),
    ('marsh', 'I', 42, 'full', None, None, 0), ('lily', 'E', 61, 'full', None, None, 0),
    ('cliff', 'E', 54, 'full', None, None, 1), ('roofmetal', 'I', 22, 'full', None, None, 1),
    ('door2', 'I', 27, 'obj', 'wall', (12, 16, 1.0), 0), ('doorbroken', 'I', 28, 'obj', 'wall', (12, 16, 1.0), 0),
    ('window2', 'I', 29, 'obj', 'wall', (14, 14, 1.0), 1), ('windowbroken', 'I', 30, 'obj', 'wall', (14, 14, 1.0), 1),
    ('windowboard', 'I', 31, 'obj', 'wall', (14, 14, 1.0), 1), ('wall2', 'I', 21, 'full', None, None, 1),
    ('bridge', 'I', 46, 'full', None, None, 0), ('stream', 'I', 43, 'full', None, None, 1),
    ('bloodtrail', 'E', 101, 'obj', 'grass', (16, 8, 2.5), 0), ('cobwebdark', 'E', 106, 'full', None, None, 0),
]

def build_tiles2(base):
    srcs = {}
    for code, nm, lx in (('I', 'tileset_int.jpg', 135), ('E', 'tileset_exp.jpg', 195), ('M', 'map_details.jpg', 258)):
        im, m, objs = grid_cells(nm, lx)
        srcs[code] = (im, fg_mask(im, True, strong=True), objs)
    out = {}
    for name, code, idx, kind, bs, box, solid in TILE2:
        im, m, objs = srcs[code]
        if kind == 'full': out[name] = tile_img(im, objs[idx], inset=0.17 if name in ('marsh', 'cliff', 'roofmetal', 'stream', 'bridge') else 0.06)
        else: out[name] = obj_on(base[bs], im, m, objs[idx], *box)
    for nm in ('checker', 'checker2', 'cobwebdark', 'webfloor'):      # pisos de alto contraste: suaviza p/ nao dar moire sob a luz
        t = out[nm].astype(np.float32); mean = t[..., :3].reshape(-1, 3).mean(axis=0)
        t[..., :3] = (t[..., :3] * 0.40 + mean * 0.60) * 0.78; out[nm] = np.clip(t, 0, 255).astype(np.uint8)
    return out

def build_menu_art():
    return Image.open(os.path.join(SHEETS, 'camp_concept.jpg')).convert('RGB')
