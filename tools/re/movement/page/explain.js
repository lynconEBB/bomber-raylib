const fs = require('fs');
global.T = JSON.parse(fs.readFileSync('tables.json'));
eval(fs.readFileSync('model.js', 'utf8') + '\nObject.assign(global, { MASKS, maskFits, shapeTick, shapeStep, nudgeSearch });');
const bits = (v) => { let s = ''; for (let i = 0; i < 16; i++) s += (v >> i) & 1 ? '#' : '.'; return s; };
console.log('OCTAGON MASK (column 0 = leftmost = bit 0):');
MASKS.octagon.forEach((v, j) => console.log(`  row ${String(j).padStart(2)} (y${j - 7 >= 0 ? '+' : ''}${j - 7})  ${bits(v)}  0x${v.toString(16).toUpperCase().padStart(4, '0')}`));

const map = ['#########', '#.......#', '#.#.#.#.#', '#.......#'];
for (const [x, y] of [[36, 24], [29, 24]]) {
  const left = x - 7, top = y - 7;
  console.log(`\nbody at x=${x}, y=${y}: covers pixels x ${left}..${left + 15}, y ${top}..${top + 15}; pillar (2,2) covers x 32..47, y 32..47`);
  const i0 = Math.max(0, 32 - left), i1 = Math.min(15, 47 - left), j0 = Math.max(0, 32 - top), j1 = Math.min(15, 47 - top);
  const cols = ((1 << (i1 + 1)) - 1) & ~((1 << i0) - 1);
  console.log(`  body columns inside the pillar: ${i0}..${i1} -> ${bits(cols)} 0x${cols.toString(16).toUpperCase()}; body rows inside: ${j0}..${j1}`);
  for (let j = j0; j <= j1; j++) {
    const r = MASKS.octagon[j] & cols;
    console.log(`  row ${j}: ${bits(MASKS.octagon[j])} AND ${bits(cols)} = ${bits(r)} -> ${r ? 'COLLISION' : 'free'}`);
  }
  console.log(`  maskFits = ${maskFits(map, x, y, MASKS.octagon)}`);
}

function trace(label, mapRows, x, y, buttons, ticks, lastAxis = 0) {
  console.log(`\n${label}`);
  const body = { x, y, acc: 0, lastAxis };
  for (let t = 1; t <= ticks; t++) {
    const before = `(${body.x},${body.y})`;
    const info = shapeTick(mapRows, body, buttons, { speed: 256, nudge: 6, shape: 'octagon', center: false });
    console.log(`  tick ${String(t).padStart(2)}: ${before} -> (${body.x},${body.y})  ${info.rule}`);
  }
}
const standard = ['#########', '#.......#', '#.#.#.#.#', '#.......#', '#.#.#.#.#', '#.......#', '#########'];
trace('Hold Down, 8 px right of the open column (row 1 center is y=23, column 1 center is x=23):', standard, 31, 23, { down: true }, 11);
const user = ['###########', '#.........#', '#.#.#.#.#.#', '#....+....#', '#.#.#.#+#.#', '#..++.....#', '#.#.#.#.#.#', '#.........#', '###########'];
trace('Your stuck case: hold Down+Right at (27,90), last moved vertically:', user, 27, 90, { down: true, right: true }, 9, 1);
