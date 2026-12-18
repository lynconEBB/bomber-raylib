const fs = require('fs');
global.T = JSON.parse(fs.readFileSync('tables.json'));
eval(fs.readFileSync('model.js', 'utf8') + '\nglobal.tick = tick;');
const data = JSON.parse(fs.readFileSync('cases.json'));
let ok = 0;
for (const c of data.cases) {
  const buttons = {}; for (const b of c.buttons) buttons[b] = true;
  let x = c.x, y = c.y; const path = [[x, y]];
  for (let i = 0; i < 60; i++) { const r = tick(data.map, x, y, buttons); x = r.end.x; y = r.end.y; path.push([x, y]); }
  if (JSON.stringify(path) === JSON.stringify(c.path)) ok++; else console.log('MISMATCH', c.x, c.y, c.buttons);
}
console.log(`${ok} / ${data.cases.length} JS paths identical to the Python model`);
