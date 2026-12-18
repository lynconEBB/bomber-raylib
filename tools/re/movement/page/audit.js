const fs = require('fs');
global.T = JSON.parse(fs.readFileSync('tables.json'));
eval(fs.readFileSync('model.js', 'utf8') + '\nObject.assign(global, { shapeStep, shapeTick, maskFits, MASKS, nudgeSearch, bodyFitsAt });');
let seed = 4242; const rand = () => ((seed = (seed * 1103515245 + 12345) & 0x7fffffff) / 0x7fffffff);
const DIRS = [[0, -1], [1, -1], [1, 0], [1, 1], [0, 1], [-1, 1], [-1, 0], [-1, -1]];
function makeMap(kind) {
  const rows = [];
  for (let r = 0; r < 11; r++) {
    let line = '';
    for (let c = 0; c < 13; c++) {
      const border = r === 0 || r === 10 || c === 0 || c === 12;
      const pillar = kind === 'standard' && r % 2 === 0 && c % 2 === 0;
      if (border || pillar) line += '#';
      else line += rand() < (kind === 'standard' ? 0.2 : 0.12) ? (rand() < 0.5 ? '+' : '#') : '.';
    }
    rows.push(line);
  }
  return rows;
}
const settingsList = process.argv[2] === 'raylib'
  ? [6, 10].map((nudge) => ({ speed: 256, nudge, shape: 'raylibCircle', radius: 7.99, center: false }))
  : ['octagon', 'circle', 'diamond', 'box'].map((shape) => ({ speed: 256, nudge: 6, shape, center: false }));
for (const settings of settingsList) {
  let checked = 0, badStuck = 0, examples = [];
  let jitter = 0;
  for (let m = 0; m < 60; m++) {
    const map = makeMap(m % 2 ? 'open' : 'standard');
    for (let y = 16; y < 160; y++) for (let x = 16; x < 192; x++) {
      if (!bodyFitsAt(map, x, y, settings)) continue;
      for (const [ix, iy] of DIRS) {
        for (const lastAxis of [0, 1]) {
          checked++;
          const body = { x, y, acc: 0, lastAxis };
          const s = shapeStep(map, body, ix, iy, settings);
          if (s.dx || s.dy) continue;
          // legit only if no held direction has forward room or an opening within reach
          const fits = (dx, dy) => bodyFitsAt(map, x + dx, y + dy, settings);
          const held = ix && iy ? [[ix, 0], [0, iy]] : [[ix, iy]];
          const helpable = held.some(([hx, hy]) => fits(hx, hy) || nudgeSearch(fits, hx || hy, settings.nudge, hx ? 1 : 0) !== 0);
          if (helpable) { badStuck++; if (examples.length < 3) examples.push({ x, y, ix, iy, sub: [x & 15, y & 15] }); }
        }
      }
    }
    // jitter: hold each input from random positions, look for no net progress while moving
    for (let k = 0; k < 40; k++) {
      let x, y;
      do { x = 16 + Math.floor(rand() * 176); y = 16 + Math.floor(rand() * 144); } while (!bodyFitsAt(map, x, y, settings));
      const [ix, iy] = DIRS[Math.floor(rand() * 8)];
      const b = { up: iy < 0, down: iy > 0, left: ix < 0, right: ix > 0 };
      const body = { x, y, acc: 0, lastAxis: 0 };
      const recent = [];
      let steps = 0;
      for (let t = 0; t < 400; t++) {
        const info = shapeTick(map, body, b, settings);
        if (t >= 300) { recent.push(`${body.x},${body.y}`); steps += info.steps; }
      }
      if (steps > 0 && new Set(recent).size <= 3) jitter++;
    }
  }
  console.log(`${settings.shape.padEnd(12)} reach=${settings.nudge} decisions checked: ${checked}, stuck while an opening was within reach: ${badStuck}, oscillating (moving but stuck in place): ${jitter}`, examples.length ? JSON.stringify(examples) : '');
}
