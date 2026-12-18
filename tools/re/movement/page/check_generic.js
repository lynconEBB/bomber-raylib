const fs = require('fs');
global.T = JSON.parse(fs.readFileSync('tables.json'));
eval(fs.readFileSync('model.js', 'utf8') + '\nglobal.genericTick = genericTick;');
const data = JSON.parse(fs.readFileSync('generic_cases.json'));
const BITS = [8, 9, 1, 5, 4, 6, 2, 10, 0];
let ok = 0;
for (const c of data.cases) {
  const map = data.maps[c.map];
  let x = 23, y = 23; const path = [[x, y]];
  for (const din of c.inputs) {
    const b = BITS[din];
    const buttons = { up: !!(b & 8), down: !!(b & 4), left: !!(b & 2), right: !!(b & 1) };
    const r = genericTick(map, x, y, buttons); x = r.end.x; y = r.end.y; path.push([x, y]);
  }
  if (JSON.stringify(path) === JSON.stringify(c.path)) ok++; else console.log('MISMATCH case', c.map);
}
console.log(`${ok} / ${data.cases.length} JS neighbor-based paths identical to Python (standard + open maps, 300 ticks each)`);
