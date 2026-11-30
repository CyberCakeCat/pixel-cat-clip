// Checks that sim/cat.js draws exactly what the firmware draws.
// Run after harness.cpp, from this folder:  node compare.js out/cat.bin
require('../../sim/cat.js');
const fs = require('fs');
const buf = fs.readFileSync(process.argv[2] || 'out/cat.bin');
const rgb565 = (h) => (((h >> 8) & 0xF800) | ((h >> 5) & 0x07E0) | ((h >> 3) & 0x001F));
let cells = 0, frames = 0;
for (let m = 0; m < 3; m++) for (let i = 0; i < 150; i++) {
  const G = PixelCat.drawCat(m, Math.fround(i * Math.fround(0.04)));
  let bad = 0;
  for (let k = 0; k < 64 * 34; k++) if (rgb565(G[k]) !== buf.readUInt16LE(((m * 150 + i) * 64 * 34 + k) * 2)) bad++;
  if (bad) { frames++; cells += bad; }
}
console.log(`450 frames compared: ${frames} frames differ, ${cells} cells differ`);
process.exit(frames ? 1 : 0);
