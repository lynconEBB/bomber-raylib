const fs = require('fs');
global.T = JSON.parse(fs.readFileSync('tables.json'));
eval(fs.readFileSync('model.js', 'utf8') + '\nObject.assign(global, { shapeTick, maskFits, MASKS });');
const map = ['###########', '#.........#', '#.#.#.#.#.#', '#....+....#', '#.#.#.#+#.#', '#..++.....#', '#.#.#.#.#.#', '#.........#', '###########'];
const st = { speed: 256, nudge: 6, shape: 'octagon', center: false };
for (const lastAxis of [0, 1]) {
  const body = { x: 16 + 11, y: 80 + 10, acc: 0, lastAxis };
  const path = [];
  let rule = '';
  for (let t = 0; t < 20; t++) { const i = shapeTick(map, body, { down: true, right: true }, st); if (t === 0) rule = i.rule; path.push(`(${body.x},${body.y})`); }
  console.log(`your case, last moved ${lastAxis === 0 ? 'horizontally' : 'vertically'}: first tick "${rule}"`);
  console.log('   ', path.filter((_, i) => i % 3 === 0).join(' '));
}
// circle loop example
let seed = 4242; const rand = () => ((seed = (seed * 1103515245 + 12345) & 0x7fffffff) / 0x7fffffff);
