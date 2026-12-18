const fs = require('fs');
global.T = JSON.parse(fs.readFileSync('tables.json'));
eval(fs.readFileSync('model.js', 'utf8') + '\nObject.assign(global, { raylibCircleFits, shapeTick, tick, bodyFitsAt });');
const map = ['#########', '#.......#', '#.#.#.#.#', '#.......#', '#.#.#.#.#', '#.......#', '#########'];
for (const r of ['8', '7.99']) {
  const c = fs.readFileSync('/tmp/claude-1000/-home-lync-Projects-BomberC/373496fb-2e2f-4032-94ef-f416e3ddac9a/scratchpad/rlcircle/native_' + r + '.txt', 'utf8').trim().split('\n');
  let diff = 0;
  for (let y = 0; y < c.length; y++) for (let x = 0; x < c[y].length; x++) if ((c[y][x] === '1') !== raylibCircleFits(map, x, y, parseFloat(r))) diff++;
  console.log('radius ' + r + ': JS copy vs real raylib (C), positions that differ: ' + diff);
}
function ticks(settings, d, buttons) {
  let x = buttons.down ? 23 + d : 23, y = buttons.down ? 23 : 23 + d;
  const body = { x, y, acc: 0, lastAxis: 0 };
  for (let t = 1; t <= 80; t++) {
    if (!settings) { const r = tick(map, x, y, buttons); x = r.end.x; y = r.end.y; }
    else { shapeTick(map, body, buttons, settings); x = body.x; y = body.y; }
    if ((buttons.down ? y : x) >= 39) return t;
  }
  return '-';
}
console.log('Ticks through an opening holding Down from d px off-center (reach 6 px):');
console.log('d                 ' + [...Array(17).keys()].map((d) => String(d).padStart(3)).join(''));
const rows = [['original', null], ['octagon (mask)', { speed: 256, nudge: 6, shape: 'octagon' }],
  ['circle (mask)', { speed: 256, nudge: 6, shape: 'circle' }], ['circle (raylib)', { speed: 256, nudge: 6, shape: 'raylibCircle', radius: 7.99 }],
  ['raylib, reach 10', { speed: 256, nudge: 10, shape: 'raylibCircle', radius: 7.99 }]];
for (const [label, st] of rows) console.log(label.padEnd(18) + [...Array(17).keys()].map((d) => String(ticks(st, d, { down: true })).padStart(3)).join(''));
