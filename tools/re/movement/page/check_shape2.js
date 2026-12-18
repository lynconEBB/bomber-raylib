const fs = require('fs');
global.T = JSON.parse(fs.readFileSync('tables.json'));
eval(fs.readFileSync('model.js', 'utf8') + '\nObject.assign(global, { shapeTick, tick });');
const standard = ['#########', '#.......#', '#.#.#.#.#', '#.......#', '#.#.#.#.#', '#.......#', '#########'];
function sweep(buttons, axis, settings) {
  const out = [];
  for (let d = 0; d <= 16; d++) {
    let ox = axis === 'x' ? 23 + d : 23, oy = axis === 'y' ? 23 + d : 23;
    const body = { x: ox, y: oy, acc: 0, lastAxis: 0 };
    let a = '-', b = '-';
    for (let t = 1; t <= 80; t++) {
      if (a === '-') { const r = tick(standard, ox, oy, buttons); ox = r.end.x; oy = r.end.y; if ((buttons.down ? oy : ox) >= 39) a = t; }
      if (b === '-') { shapeTick(standard, body, buttons, settings); if ((buttons.down ? body.y : body.x) >= 39) b = t; }
    }
    out.push([a, b]);
  }
  return out;
}
const st = { speed: 256, nudge: 6, shape: 'octagon', center: process.argv[2] === 'center' };
for (const [label, buttons, axis] of [['Down, offset in x', { down: true }, 'x'], ['Right, offset in y', { right: true }, 'y']]) {
  const r = sweep(buttons, axis, st);
  console.log(label.padEnd(20), 'original:', r.map((p) => String(p[0]).padStart(3)).join(''));
  console.log(''.padEnd(20), 'octagon :', r.map((p) => String(p[1]).padStart(3)).join(''), r.every((p) => p[0] === p[1]) ? '  (identical)' : '  (DIFFERENT)');
}

// random walks on standard arenas with soft blocks: compare positions tick by tick
let seed = 12345; const rand = () => ((seed = (seed * 1103515245 + 12345) & 0x7fffffff) / 0x7fffffff);
let total = 0, same = 0, maxDev = 0, arriveDiff = 0;
const BUTTONS = [{ up: true }, { right: true }, { down: true }, { left: true }, {}];
for (let w = 0; w < 300; w++) {
  const map = [];
  for (let r = 0; r < 11; r++) {
    let line = '';
    for (let c = 0; c < 13; c++) {
      if (r === 0 || r === 10 || c === 0 || c === 12 || (r % 2 === 0 && c % 2 === 0)) line += '#';
      else line += rand() < 0.15 && !(r <= 2 && c <= 2) ? '+' : '.';
    }
    map.push(line);
  }
  let ox = 23, oy = 23; const body = { x: 23, y: 23, acc: 0, lastAxis: 0 };
  let b = BUTTONS[Math.floor(rand() * 5)];
  for (let t = 0; t < 400; t++) {
    if (rand() < 0.05) b = BUTTONS[Math.floor(rand() * 5)];
    const r = tick(map, ox, oy, b); ox = r.end.x; oy = r.end.y;
    shapeTick(map, body, b, st);
    total++;
    const dev = Math.abs(ox - body.x) + Math.abs(oy - body.y);
    if (dev === 0) same++;
    maxDev = Math.max(maxDev, dev);
  }
}
console.log(`random walks (standard arenas, single directions): ${(100 * same / total).toFixed(1)}% of ticks at the identical position, max deviation ${maxDev} px`);
