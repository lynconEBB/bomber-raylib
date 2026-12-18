const VEC = [[0, -1], [1, -1], [1, 0], [1, 1], [0, 1], [-1, 1], [-1, 0], [-1, -1], [0, 0]];
const CLASS_OF_INDEX = [1, 3, 0, 2];

function isBlocked(map, col, row) {
  if (row < 0 || row >= map.length || col < 0 || col >= map[0].length) return true;
  return map[row][col] !== '.';
}

function tileClass(col, row) {
  return CLASS_OF_INDEX[((row & 1) << 1) | (1 - (col & 1))];
}

function scan(map, x, y) {
  const col = x >> 4, row = y >> 4;
  let mask = 0;
  for (let n = 0; n < 8; n++) {
    if (isBlocked(map, col + VEC[n][0], row + VEC[n][1])) mask |= 1 << n;
  }
  return { col, row, cls: tileClass(col, row), mask };
}

function inputDir(buttons) {
  const bits = (buttons.up ? 8 : 0) | (buttons.down ? 4 : 0) | (buttons.left ? 2 : 0) | (buttons.right ? 1 : 0);
  return T.input[bits];
}

function tick(map, x, y, buttons) {
  const s = scan(map, x, y);
  const zone = T.zone[(y & 15) * 16 + (x & 15)];
  const din = inputDir(buttons);
  let d = 8, flag = 0, flagBlocked = false, fallback = false, tableOut = null;
  if (din !== 8) {
    tableOut = T.dir[s.cls][zone * 8 + din];
    d = tableOut & 15;
    flag = tableOut >> 4;
    if (flag && ((s.mask >> flag) & 1)) {
      flagBlocked = true;
      d = 8;
      if (s.cls !== 0) {
        d = T.dir[s.cls][13 * 8 + din] & 15;
        fallback = true;
      }
    }
  }
  const tx = x + VEC[d][0], ty = y + VEC[d][1];
  let s2 = s, rescanned = false;
  if ((tx >> 4) !== (x >> 4) || (ty >> 4) !== (y >> 4)) {
    s2 = scan(map, tx, ty);
    rescanned = true;
  }
  const sx = tx & 15, sy = ty & 15;
  let cx = 0, cy = 0;
  const reasons = [];
  if (s2.mask & 0x01) { cy = Math.max(0, 7 - sy); if (cy) reasons.push('the tile above is blocked'); }
  if (cy === 0 && (s2.mask & 0x10)) { cy = Math.min(0, 7 - sy); if (cy) reasons.push('the tile below is blocked'); }
  if (s2.mask & 0x04) { cx = Math.min(0, 7 - sx); if (cx) reasons.push('the tile to the right is blocked'); }
  if (cx === 0 && (s2.mask & 0x40)) { cx = Math.max(0, 7 - sx); if (cx) reasons.push('the tile to the left is blocked'); }
  let corner = false;
  if (s2.cls === 0 && cx === 0 && cy === 0) {
    [cx, cy] = T.corner[sy * 16 + sx];
    if (cx || cy) { corner = true; reasons.push('outside the diamond (corner cut)'); }
  }
  return {
    start: { x, y, col: s.col, row: s.row, cls: s.cls, mask: s.mask, sx: x & 15, sy: y & 15 },
    zone, din, tableOut, flag, flagBlocked, fallback, dir: d,
    tentative: { x: tx, y: ty }, rescanned, mask2: s2.mask, cls2: s2.cls,
    push: { cx, cy, reasons, corner },
    end: { x: tx + cx, y: ty + cy },
  };
}

const VERTICAL_DOMINANT = new Set([0, 3, 4, 7, 8, 10]);
const HORIZONTAL_DOMINANT = new Set([1, 2, 5, 6, 9, 11]);

function combine(vertical, horizontal) {
  if (vertical === 0) return horizontal === 2 ? 1 : 7;
  return horizontal === 2 ? 3 : 5;
}

function isHard(map, col, row) {
  if (row < 0 || row >= map.length || col < 0 || col >= map[0].length) return true;
  return map[row][col] === '#';
}

function neighborBlocked(map, col, row) {
  const blocked = [];
  for (let n = 0; n < 8; n++) blocked.push(isBlocked(map, col + VEC[n][0], row + VEC[n][1]));
  return blocked;
}

function genericDecide(map, x, y, din) {
  const col = x >> 4, row = y >> 4;
  const blocked = neighborBlocked(map, col, row);
  const sx = x & 15, sy = y & 15, dx = sx - 7, dy = sy - 7;
  const zone = T.zone[sy * 16 + sx];
  if (din === 8) return { dir: 8, rule: 'no input' };
  if (din % 2 === 1) return { dir: din, rule: 'two directions held: move diagonally, collisions decide' };
  const horizontal = din === 2 || din === 6;
  const perp = horizontal ? dy : dx;
  if (blocked[din] && Math.abs(perp) >= 4) {
    const side = horizontal ? (perp < 0 ? 0 : 4) : (perp < 0 ? 6 : 2);
    const diagonal = horizontal ? combine(side, din) : combine(din, side);
    if (!blocked[diagonal]) return { dir: side, rule: 'corner slide', slide: true };
    const opposite = (din + 4) % 8;
    if (isHard(map, col + VEC[din][0], row + VEC[din][1]) && isHard(map, col + VEC[opposite][0], row + VEC[opposite][1])) {
      return { dir: 8, rule: 'solid corridor and no slide possible: stop' };
    }
  }
  const dominant = horizontal ? VERTICAL_DOMINANT : HORIZONTAL_DOMINANT;
  if (dominant.has(zone)) {
    const toward = horizontal ? (perp < 0 ? 4 : 0) : (perp < 0 ? 2 : 6);
    return { dir: horizontal ? combine(toward, din) : combine(din, toward), rule: 'lane alignment' };
  }
  return { dir: din, rule: 'straight' };
}

function genericPush(map, x, y) {
  const blocked = neighborBlocked(map, x >> 4, y >> 4);
  const sx = x & 15, sy = y & 15;
  let cx = 0, cy = 0;
  const reasons = [];
  if (blocked[0]) { cy = Math.max(0, 7 - sy); if (cy) reasons.push('the tile above is blocked'); }
  if (cy === 0 && blocked[4]) { cy = Math.min(0, 7 - sy); if (cy) reasons.push('the tile below is blocked'); }
  if (blocked[2]) { cx = Math.min(0, 7 - sx); if (cx) reasons.push('the tile to the right is blocked'); }
  if (cx === 0 && blocked[6]) { cx = Math.max(0, 7 - sx); if (cx) reasons.push('the tile to the left is blocked'); }
  let corner = false;
  if (cx === 0 && cy === 0 && sx !== 7 && sy !== 7) {
    const quadrant = sx > 7 ? (sy < 7 ? 1 : 3) : (sy < 7 ? 7 : 5);
    if (blocked[quadrant]) {
      [cx, cy] = T.corner[sy * 16 + sx];
      if (cx || cy) { corner = true; reasons.push('in a corner next to a blocked diagonal tile (corner cut)'); }
    }
  }
  return { cx, cy, reasons, corner };
}

function genericTick(map, x, y, buttons) {
  const din = inputDir(buttons);
  const decision = genericDecide(map, x, y, din);
  const tx = x + VEC[decision.dir][0], ty = y + VEC[decision.dir][1];
  const push = genericPush(map, tx, ty);
  return {
    start: { x, y, col: x >> 4, row: y >> 4, sx: x & 15, sy: y & 15 },
    zone: T.zone[(y & 15) * 16 + (x & 15)], din, dir: decision.dir, rule: decision.rule, slide: !!decision.slide,
    tentative: { x: tx, y: ty }, push, end: { x: tx + push.cx, y: ty + push.cy },
  };
}

function nudgeSearch(fits, along, maxPx, perpAxis) {
  let negativeOpen = true, positiveOpen = true;
  for (let k = 1; k <= maxPx; k++) {
    const shift = (s) => (perpAxis === 0 ? [s, 0] : [0, s]);
    const step = perpAxis === 0 ? [0, along] : [along, 0];
    const [nx, ny] = shift(-k), [px, py] = shift(k);
    negativeOpen = negativeOpen && fits(nx, ny);
    positiveOpen = positiveOpen && fits(px, py);
    const negativeGo = negativeOpen && fits(nx + step[0], ny + step[1]);
    const positiveGo = positiveOpen && fits(px + step[0], py + step[1]);
    if (negativeGo && positiveGo) return 0;
    if (negativeGo) return -k;
    if (positiveGo) return k;
    if (!negativeOpen && !positiveOpen) return 0;
  }
  return 0;
}


/* ---------- Pixel-mask body + candidate moves (integer only) ---------- */

const SHAPES = {
  box: () => true,
  octagon: (u, v) => Math.abs(u) + Math.abs(v) <= 9,
  diamond: (u, v) => Math.abs(u) + Math.abs(v) <= 8.5,
  circle: (u, v) => u * u + v * v <= 8.6 * 8.6,
};

function buildMask(shape) {
  const rows = [];
  for (let j = -7; j <= 8; j++) {
    let bits = 0;
    for (let i = -7; i <= 8; i++) {
      if (SHAPES[shape](i - 0.5, j - 0.5)) bits |= 1 << (i + 7);
    }
    rows.push(bits);
  }
  return rows;
}

const MASKS = Object.fromEntries(Object.keys(SHAPES).map((s) => [s, buildMask(s)]));

function maskFits(map, x, y, mask) {
  const left = x - 7, top = y - 7;
  for (let row = top >> 4; row <= (top + 15) >> 4; row++) {
    for (let col = left >> 4; col <= (left + 15) >> 4; col++) {
      if (!isBlocked(map, col, row)) continue;
      const i0 = Math.max(0, col * 16 - left), i1 = Math.min(15, col * 16 + 15 - left);
      const j0 = Math.max(0, row * 16 - top), j1 = Math.min(15, row * 16 + 15 - top);
      const columns = ((1 << (i1 + 1)) - 1) & ~((1 << i0) - 1);
      for (let j = j0; j <= j1; j++) {
        if (mask[j] & columns) return false;
      }
    }
  }
  return true;
}

// Exact copy of raylib's CheckCollisionCircleRec (rshapes.c), every operation rounded to 32-bit float like in C.
function raylibCheckCollisionCircleRec(cx, cy, radius, rx, ry, rw, rh) {
  const f = Math.fround;
  const recCenterX = f(rx + f(rw / 2)), recCenterY = f(ry + f(rh / 2));
  const dx = Math.abs(f(cx - recCenterX)), dy = Math.abs(f(cy - recCenterY));
  const hw = f(rw / 2), hh = f(rh / 2);
  if (dx <= f(hw + radius) && dy <= f(hh + radius)) {
    if (dx <= hw) return true;
    if (dy <= hh) return true;
    const a = f(dx - hw), b = f(dy - hh);
    return f(f(a * a) + f(b * b)) <= f(radius * radius);
  }
  return false;
}

function raylibCircleFits(map, x, y, radius) {
  const r = Math.fround(radius);
  const cx = Math.fround(x + 1), cy = Math.fround(y + 1);
  for (let row = Math.floor((cy - r) / 16) - 1; row <= Math.floor((cy + r) / 16); row++) {
    for (let col = Math.floor((cx - r) / 16) - 1; col <= Math.floor((cx + r) / 16); col++) {
      if (!isBlocked(map, col, row)) continue;
      if (raylibCheckCollisionCircleRec(cx, cy, r, col * 16, row * 16, 16, 16)) return false;
    }
  }
  return true;
}

function bodyFitsAt(map, x, y, settings) {
  if (settings.shape === 'raylibCircle') return raylibCircleFits(map, x, y, settings.radius || 7.99);
  return maskFits(map, x, y, MASKS[settings.shape]);
}

function shapeSingleStep(fits, body, ix, iy, settings) {
  const perpAxis = ix ? 1 : 0;
  const along = ix || iy;
  const offset = (perpAxis === 0 ? body.x : body.y) & 15;
  const towardCenter = offset < 7 ? 1 : offset > 7 ? -1 : 0;
  const cdx = perpAxis === 0 ? towardCenter : 0, cdy = perpAxis === 1 ? towardCenter : 0;
  if (fits(ix, iy)) {
    if (settings.center && towardCenter) {
      const alongOffset = Math.abs(((perpAxis === 0 ? body.y : body.x) & 15) - 7);
      if (Math.abs(offset - 7) > alongOffset && fits(ix + cdx, iy + cdy)) {
        return { dx: ix + cdx, dy: iy + cdy, rule: 'lane centering: diagonal back toward the lane', center: true };
      }
    }
    return { dx: ix, dy: iy, rule: 'straight' };
  }
  const found = nudgeSearch(fits, along, settings.nudge, perpAxis);
  if (!found) {
    if (settings.center && towardCenter && fits(cdx, cdy)) return { dx: cdx, dy: cdy, rule: 'lane centering: blocked, drift toward the tile center', center: true };
    return { dx: 0, dy: 0, rule: 'blocked: no opening within reach' };
  }
  const side = Math.sign(found);
  const sdx = perpAxis === 0 ? side : 0, sdy = perpAxis === 1 ? side : 0;
  if (fits(ix + sdx, iy + sdy)) return { dx: ix + sdx, dy: iy + sdy, rule: `corner: diagonal toward an opening ${Math.abs(found)} px away`, corner: true };
  if (fits(sdx, sdy)) return { dx: sdx, dy: sdy, rule: `corner: sideways toward an opening ${Math.abs(found)} px away`, corner: true };
  return { dx: 0, dy: 0, rule: 'blocked' };
}

function shapeStep(map, body, ix, iy, settings) {
  const fits = (dx, dy) => bodyFitsAt(map, body.x + dx, body.y + dy, settings);
  if (!(ix && iy)) return shapeSingleStep(fits, body, ix, iy, settings);
  if (fits(ix, iy)) { body.commit = null; return { dx: ix, dy: iy, rule: 'diagonal' }; }
  if (body.commit) {
    const [cx, cy] = body.commit;
    const s = shapeSingleStep(fits, body, cx, cy, settings);
    if (s.dx || s.dy) {
      if (!s.corner) body.commit = null;
      return { ...s, rule: `diagonal and both axes blocked → still helping ${cx ? (cx > 0 ? 'Right' : 'Left') : (cy > 0 ? 'Down' : 'Up')}: ${s.rule}` };
    }
    body.commit = null;
  }
  const singles = body.lastAxis === 0 ? [[0, iy], [ix, 0]] : [[ix, 0], [0, iy]];
  for (const [dx, dy] of singles) {
    if (fits(dx, dy)) return { dx, dy, rule: 'diagonal blocked: slide along the free axis' };
  }
  const helps = singles
    .map(([dx, dy], order) => ({ dx, dy, order, distance: Math.abs(nudgeSearch(fits, dx || dy, settings.nudge, dx ? 1 : 0)) }))
    .filter((h) => h.distance > 0)
    .sort((a, b) => a.distance - b.distance || a.order - b.order);
  for (const h of helps) {
    const s = shapeSingleStep(fits, body, h.dx, h.dy, settings);
    if (s.dx || s.dy) {
      if (s.corner) body.commit = [h.dx, h.dy];
      return { ...s, rule: `diagonal and both axes blocked → corner help for ${h.dx ? (h.dx > 0 ? 'Right' : 'Left') : (h.dy > 0 ? 'Down' : 'Up')} (nearest opening): ${s.rule}` };
    }
  }
  return { dx: 0, dy: 0, rule: 'blocked: no opening within reach for either direction' };
}

function shapeTick(map, body, buttons, settings) {
  const ix = (buttons.right ? 1 : 0) - (buttons.left ? 1 : 0);
  const iy = (buttons.down ? 1 : 0) - (buttons.up ? 1 : 0);
  const info = { rule: 'no input', steps: 0, corner: false };
  const input = ix * 3 + iy;
  if (body.lastInput !== input) { body.commit = null; body.lastInput = input; }
  if (!ix && !iy) { body.acc = 0; return info; }
  info.rule = 'moving (less than a pixel this tick)';
  body.acc += settings.speed;
  while (body.acc >= 256) {
    const s = shapeStep(map, body, ix, iy, settings);
    if (!s.dx && !s.dy) { info.rule = s.rule; body.acc = 0; break; }
    const cost = s.dx === ix && s.dy === iy && ix && iy ? 362 : 256;
    if (body.acc < cost) break;
    info.rule = s.rule;
    body.x += s.dx; body.y += s.dy;
    if (s.dx && !s.dy) body.lastAxis = 0;
    if (s.dy && !s.dx) body.lastAxis = 1;
    info.corner = info.corner || !!s.corner;
    info.steps++;
    body.acc -= cost;
  }
  return info;
}
