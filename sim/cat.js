// Pixel Cat Clip: the same drawing code as firmware/PixelCatClip, ported to JavaScript
// so you can see the cat in a browser. Grid: 64 x 34 cells, 5 x 5 px each = 320 x 170.
// Solder & Sugar, November 2026. GPL-3.0, like the firmware.
(function (root) {
  const GW = 64, GH = 34, CELL = 5, f = Math.fround;
  const hex = (h) => '#' + h.toString(16).padStart(6, '0');
  // the firmware stores colours as RGB565; this makes the browser show the same shades
  const to565 = (h) => {
    const r = (h >> 19) & 31, g = (h >> 10) & 63, b = (h >> 3) & 31;
    return [(r << 3) | (r >> 2), (g << 2) | (g >> 4), (b << 3) | (b >> 2)];
  };
  const C = {
    INK: 0x1d1838, HEAD: 0xf9cf98, SPOT: 0xe3954d, INNER: 0xf7a8bf, MUZZLE: 0xfff4e2,
    NOSE: 0xef7f9f, BLUSH: 0xf7a0be, TEAR: 0x78c3f0, COFFEE: 0x96603c, HEART: 0xef5a82,
    CLOUD: 0xa6a6c4, STEAM: 0x8a84a8, BG_GOOD: 0xcdf2d2, BG_OK: 0xffecaa, BG_BAD: 0xf7d6e6,
  };
  const G = new Int32Array(GW * GH);
  const rnd = (v) => Math.floor(f(v + 0.5));
  const setc = (x, y, c) => {
    const xi = rnd(x), yi = rnd(y);
    if (xi >= 0 && yi >= 0 && xi < GW && yi < GH) G[yi * GW + xi] = c;
  };
  const rectc = (x, y, w, h, c) => {
    x = Math.trunc(x); y = Math.trunc(y);
    for (let j = 0; j < h; j++) for (let i = 0; i < w; i++) setc(x + i, y + j, c);
  };
  const linec = (fx0, fy0, fx1, fy1, c) => {
    let x0 = rnd(fx0), y0 = rnd(fy0); const x1 = rnd(fx1), y1 = rnd(fy1);
    const dx = Math.abs(x1 - x0), dy = -Math.abs(y1 - y0);
    const sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1; let e = dx + dy;
    for (;;) {
      setc(x0, y0, c);
      if (x0 === x1 && y0 === y1) break;
      const e2 = 2 * e;
      if (e2 >= dy) { e += dy; x0 += sx; }
      if (e2 <= dx) { e += dx; y0 += sy; }
    }
  };
  const inBlob = (cx, cy, rx, ry, x, y) => {
    const u = f(f(f(x + 0.5) - cx) / rx), v = f(f(f(y + 0.5) - cy) / ry);
    return f(f(u * u) + f(v * v)) < 1;
  };
  const blob = (cx, cy, rx, ry, fill, ink) => {
    cx = f(cx); cy = f(cy); rx = f(rx); ry = f(ry);
    for (let y = 0; y < GH; y++) for (let x = 0; x < GW; x++) {
      if (!inBlob(cx, cy, rx, ry, x, y)) continue;
      const edge = !inBlob(cx, cy, rx, ry, x + 1, y) || !inBlob(cx, cy, rx, ry, x - 1, y) ||
        !inBlob(cx, cy, rx, ry, x, y + 1) || !inBlob(cx, cy, rx, ry, x, y - 1);
      G[y * GW + x] = edge ? ink : fill;
    }
  };
  const triD = (px, py, ax, ay, bx, by) => f(f(f(px - bx) * f(ay - by)) - f(f(ax - bx) * f(py - by)));
  const inTri = (t, x, y) => {
    const px = f(x + 0.5), py = f(y + 0.5);
    const d1 = triD(px, py, t[0], t[1], t[2], t[3]);
    const d2 = triD(px, py, t[2], t[3], t[4], t[5]);
    const d3 = triD(px, py, t[4], t[5], t[0], t[1]);
    const neg = d1 < 0 || d2 < 0 || d3 < 0, pos = d1 > 0 || d2 > 0 || d3 > 0;
    return !(neg && pos);
  };
  const tri = (ax, ay, bx, by, cx, cy, fill, outline, ink) => {
    const t = [ax, ay, bx, by, cx, cy].map(f);
    for (let y = 0; y < GH; y++) for (let x = 0; x < GW; x++) {
      if (!inTri(t, x, y)) continue;
      const edge = !inTri(t, x + 1, y) || !inTri(t, x - 1, y) || !inTri(t, x, y + 1) || !inTri(t, x, y - 1);
      G[y * GW + x] = (edge && outline) ? ink : fill;
    }
  };
  const heart = (x, y, c) => {
    rectc(x, y, 2, 1, c); rectc(x + 3, y, 2, 1, c); rectc(x, y + 1, 5, 2, c);
    rectc(x + 1, y + 3, 3, 1, c); setc(x + 2, y + 4, c);
  };
  const fmod = (a, b) => f(a - b * Math.trunc(a / b));
  const fl = (v) => Math.floor(f(v));

  // mood: 0 = slept well, 1 = so-so, 2 = rough night; t = seconds.
  // stage (optional, for the guide): how many steps of the drawing to do, 1..8
  function drawCat(mood, t, stage = 99) {
    t = f(t);
    const bg = mood === 0 ? C.BG_GOOD : (mood === 1 ? C.BG_OK : C.BG_BAD);
    G.fill(bg);
    const bob = (fl(f(t * f(2.2))) % 2) ? 1 : 0;
    const cy = 17 + bob;
    if (stage >= 1) { // ears
      tri(18, cy - 3, 21, cy - 16, 29, cy - 8, C.HEAD, true, C.INK);
      tri(46, cy - 3, 43, cy - 16, 35, cy - 8, C.HEAD, true, C.INK);
      tri(20.5, cy - 6, 22, cy - 13, 26.5, cy - 8, C.INNER, false, 0);
      tri(43.5, cy - 6, 42, cy - 13, 37.5, cy - 8, C.INNER, false, 0);
    }
    if (stage >= 2) blob(32, cy, 14.2, 10.6, C.HEAD, C.INK);           // head
    if (stage >= 3) {                                                   // tabby stripes
      rectc(29, cy - 10, 1, 3, C.SPOT); rectc(31, cy - 10, 2, 4, C.SPOT); rectc(34, cy - 10, 1, 3, C.SPOT);
      rectc(18, cy - 2, 3, 1, C.SPOT); rectc(18, cy, 2, 1, C.SPOT);
      rectc(43, cy - 2, 3, 1, C.SPOT); rectc(44, cy, 2, 1, C.SPOT);
    }
    if (stage >= 4) { blob(32, cy + 4, 5.2, 3.2, C.MUZZLE, C.MUZZLE); rectc(31, cy + 2, 2, 1, C.NOSE); }
    if (stage >= 5) {                                                   // whiskers
      linec(23, cy + 3, 15, cy + 2, C.INK); linec(23, cy + 5, 15, cy + 6, C.INK);
      linec(41, cy + 3, 49, cy + 2, C.INK); linec(41, cy + 5, 49, cy + 6, C.INK);
    }
    const ex = [26, 38], ey = cy - 1;
    if (mood === 0) {
      if (stage >= 6) {
        const blink = fmod(t, f(3.2)) < f(0.15);
        for (let i = 0; i < 2; i++) {
          const x = ex[i];
          if (blink) linec(x - 2, ey + 1, x + 2, ey + 1, C.INK);
          else { linec(x - 2, ey + 1, x, ey - 1, C.INK); linec(x, ey - 1, x + 2, ey + 1, C.INK); }
        }
        rectc(21, cy + 1, 3, 1, C.BLUSH); rectc(40, cy + 1, 3, 1, C.BLUSH);
        setc(32, cy + 3, C.INK);
        linec(29, cy + 4, 30, cy + 5, C.INK); linec(30, cy + 5, 31, cy + 5, C.INK);
        setc(32, cy + 4, C.INK);
        linec(33, cy + 5, 34, cy + 5, C.INK); linec(34, cy + 5, 35, cy + 4, C.INK);
      }
      if (stage >= 7) for (let i = 0; i < 2; i++) {
        const k = fmod(f(f(t * f(0.55)) + i * 0.5), 1);
        heart(i ? 55 : 4, rnd(f(27 - f(k * 22))), C.HEART);
      }
    } else if (mood === 1) {
      if (stage >= 6) {
        for (let i = 0; i < 2; i++) linec(ex[i] - 2, ey, ex[i] + 2, ey, C.INK);
        setc(32, cy + 3, C.INK); linec(30, cy + 5, 34, cy + 5, C.INK);
      }
      if (stage >= 7) {
        rectc(54, 25, 6, 6, C.COFFEE);
        setc(60, 26, C.COFFEE); setc(61, 27, C.COFFEE); setc(61, 28, C.COFFEE); setc(60, 29, C.COFFEE);
        rectc(53, 31, 8, 1, C.INK);
        for (let i = 0; i < 2; i++) {
          const k = fmod(f(f(t * f(1.4)) + i * 0.5), 1);
          if (k < f(0.8)) {
            setc(55 + i * 3 + (fl(k * 6) % 2), f(23 - f(k * 6)), C.STEAM);
            setc(55 + i * 3 + (fl(f(k * 6) + 1) % 2), f(22 - f(k * 6)), C.STEAM);
          }
        }
      }
    } else {
      if (stage >= 6) {
        for (let i = 0; i < 2; i++) {
          const x = ex[i];
          linec(x - 2, ey - 2, x + 2, ey + 2, C.INK); linec(x + 2, ey - 2, x - 2, ey + 2, C.INK);
        }
        const w = fl(t * 4) % 2;
        for (let i = 0; i < 7; i++) setc(29 + i, cy + 5 + ((i + w) % 2), C.INK);
      }
      if (stage >= 7) {
        for (let j = 0; j < 2; j++) {
          const x = ex[j];
          rectc(x - 1, ey + 3, 2, 2, C.TEAR);
          const k = fmod(f(f(t * f(1.2)) + f(j * f(0.45))), 1);
          rectc(x - 1 + (j ? 3 : -3), rnd(f(f(ey + 5) + f(k * 10))), 2, 2, C.TEAR);
        }
        const cx = rnd(f(5 + f(f(Math.sin(t)) * 1.5)));
        rectc(cx, 4, 9, 3, C.CLOUD); rectc(cx + 2, 2, 5, 2, C.CLOUD);
        for (let i = 0; i < 3; i++) {
          const k = fmod(f(f(t * 2) + f(i * f(0.33))), 1);
          rectc(cx + 1 + i * 3, rnd(f(8 + f(k * 8))), 1, 2, C.TEAR);
        }
      }
    }
    return G;
  }

  // the bonus screen from firmware/PixelCatClip_WeSurvived (5 x 7 dot letters, Doto style)
  const GLYPHS = {
    A: [0x04, 0x0A, 0x11, 0x11, 0x1F, 0x11, 0x11], C: [0x0E, 0x11, 0x10, 0x10, 0x10, 0x11, 0x0E],
    D: [0x1E, 0x09, 0x09, 0x09, 0x09, 0x09, 0x1E], E: [0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x1F],
    H: [0x11, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11], I: [0x0E, 0x04, 0x04, 0x04, 0x04, 0x04, 0x0E],
    L: [0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x1F], N: [0x11, 0x11, 0x19, 0x15, 0x13, 0x11, 0x11],
    O: [0x0E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E], P: [0x1E, 0x11, 0x11, 0x1E, 0x10, 0x10, 0x10],
    R: [0x1E, 0x11, 0x11, 0x1E, 0x14, 0x12, 0x11], S: [0x0E, 0x11, 0x10, 0x0E, 0x01, 0x11, 0x0E],
    T: [0x1F, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04], U: [0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E],
    V: [0x11, 0x11, 0x11, 0x0A, 0x0A, 0x0A, 0x04], W: [0x11, 0x11, 0x11, 0x15, 0x15, 0x1B, 0x11],
    Y: [0x11, 0x11, 0x0A, 0x04, 0x04, 0x04, 0x04],
  };
  function drawSurvived(ctx, t) {
    const R = [['WE SURVIVED', 4, 4, 3, 3, false], ['ANOTHER', 4, 4, 3, 3, false], ['APOCALYPSE', 5, 5, 4, 4, true]];
    const gaps = [8, 12];
    ctx.fillStyle = hex(0xd9c6ff); ctx.fillRect(0, 0, 320, 170);
    let total = gaps[0] + gaps[1]; for (const r of R) total += 7 * r[2];
    let y0 = Math.trunc((170 - total) / 2);
    R.forEach((r, k) => {
      const [text, px, py, dw, dh, accent] = r;
      let w = 0; for (const ch of text) w += ch === ' ' ? 3 : 6; w -= 1;
      const x0 = Math.trunc((320 - ((w - 1) * px + dw)) / 2);
      let x = 0;
      ctx.fillStyle = hex(accent ? 0xe0262f : 0x1d1838);
      for (const ch of text) {
        if (ch === ' ') { x += 3; continue; }
        const g = GLYPHS[ch];
        for (let j = 0; j < 7; j++) for (let i = 0; i < 5; i++)
          if (g[j] & (0x10 >> i)) ctx.fillRect(x0 + (x + i) * px, y0 + j * py, dw, dh);
        x += 6;
      }
      y0 += 7 * py + (k < 2 ? gaps[k] : 0);
    });
    const phase = Math.floor(t * 1.6) % 4;
    [[22, 40], [290, 40], [52, 72], [262, 72]].forEach(([cx, cy], i) => {
      ctx.fillStyle = hex(i === phase ? 0xeed7ff : 0xffb84d);
      for (const [dx, dy] of [[0, 0], [1, 0], [-1, 0], [0, 1], [0, -1]]) ctx.fillRect(cx + dx * 3, cy + dy * 3, 3, 3);
    });
  }

  // paint the grid onto a 320 x 170 canvas context
  const cache = new Map();
  function paint(ctx, mood, t, stage) {
    drawCat(mood, t, stage);
    for (let y = 0; y < GH; y++) for (let x = 0; x < GW; x++) {
      const c = G[y * GW + x];
      let s = cache.get(c); if (!s) { const [r, g, b] = to565(c); s = `rgb(${r},${g},${b})`; cache.set(c, s); }
      ctx.fillStyle = s; ctx.fillRect(x * CELL, y * CELL, CELL, CELL);
    }
  }
  root.PixelCat = { GW, GH, CELL, COLOURS: C, drawCat, drawSurvived, paint, to565, MOODS: ['Slept well', 'So-so', 'Rough night'] };
})(typeof window !== 'undefined' ? window : globalThis);
