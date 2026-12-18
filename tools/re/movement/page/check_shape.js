const fs = require('fs');
global.T = JSON.parse(fs.readFileSync('tables.json'));
eval(fs.readFileSync('model.js', 'utf8') + '\nObject.assign(global, { shapeTick, tick, MASKS });');
const standard = ['#########', '#.......#', '#.#.#.#.#', '#.......#', '#.#.#.#.#', '#.......#', '#########'];
const down = { down: true };
function run(model, d, settings) {
  let x = 23 + d, y = 23;
  const body = { x, y, acc: 0, lastAxis: 0 };
  for (let t = 1; t <= 80; t++) {
    if (model === 'original') { const r = tick(standard, x, y, down); x = r.end.x; y = r.end.y; }
    else { shapeTick(standard, body, down, settings); x = body.x; y = body.y; }
    if (y >= 39) return t;
  }
  return '-';
}
console.log('d          ' + [...Array(17).keys()].map((d) => String(d).padStart(3)).join(''));
console.log('original   ' + [...Array(17).keys()].map((d) => String(run('original', d)).padStart(3)).join(''));
for (const shape of ['octagon', 'diamond', 'circle', 'box']) {
  const st = { speed: 256, nudge: 12, shape };
  console.log(shape.padEnd(11) + [...Array(17).keys()].map((d) => String(run('shape', d, st)).padStart(3)).join(''));
}
console.log('octagon mask (# = body pixel):');
for (const r of MASKS.octagon) { let s = '  '; for (let i = 0; i < 16; i++) s += (r >> i) & 1 ? '#' : '.'; console.log(s); }
