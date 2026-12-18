const fs = require('fs');
global.T = JSON.parse(fs.readFileSync('tables.json'));
eval(fs.readFileSync('model.js', 'utf8') + '\nObject.assign(global, { shapeTick });');
const open = ['###########', '#.........#', '#.........#', '#.........#', '#....+....#', '#.........#', '#.........#', '#.........#', '###########'];
function run(x, y, buttons, ticks, settings) {
  const body = { x, y, acc: 0, lastAxis: 0 }; const pts = [[x, y]]; const rules = new Set();
  for (let t = 0; t < ticks; t++) { const i = shapeTick(open, body, buttons, settings); pts.push([body.x, body.y]); rules.add(i.rule.split(':')[0]); }
  return { pts, rules: [...rules] };
}
const base = { speed: 256, nudge: 6, shape: 'octagon', center: false };
const show = (label, r, every = 8) => console.log(label.padEnd(52), r.pts.filter((_, i) => i % every === 0).map((p) => `(${p[0]},${p[1]})`).join(' '), '|', r.rules.join(', '));
show('Right, 5 px above the lane (centering off):', run(23, 18, { right: true }, 40, base));
show('Right, 5 px above the lane (centering on):', run(23, 18, { right: true }, 40, { ...base, center: true }));
show('Down+Right toward the bottom wall:', run(23, 23, { down: true, right: true }, 140, base), 16);
show('Right into the soft block, on its row:', run(39, 71, { right: true }, 40, base));
show('Right into the soft block, 5 px above its row:', run(39, 66, { right: true }, 40, base));
show('Right, speed level 5 (1.5 px/tick):', run(23, 23, { right: true }, 16, { ...base, speed: 384 }), 4);
show('Down+Right, speed 1 (diagonal normalized):', run(23, 23, { down: true, right: true }, 32, base), 8);
console.log('--- valid start, tile (3,2), 5 px above the lane center');
show('Right, 5 px above the lane (centering off):', run(55, 34, { right: true }, 40, base));
show('Right, 5 px above the lane (centering on):', run(55, 34, { right: true }, 40, { ...base, center: true }));
