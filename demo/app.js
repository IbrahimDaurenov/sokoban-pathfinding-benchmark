"use strict";

const byId = (id) => document.getElementById(id);
const data = window.SOKOBAN_DEMO;
const ui = {
  map: byId("map-select"), manual: byId("manual"), board: byId("board"),
  stage: byId("board-stage"), title: byId("level-title"), dim: byId("dimensions"),
  boxes: byId("boxes"), status: byId("board-status"), timeline: byId("timeline"),
  timelineLabel: byId("timeline-label"), progress: byId("progress"), play: byId("play"),
  playLabel: byId("play-label"), back: byId("back"), next: byId("next"), reset: byId("reset"),
  speed: byId("speed"), speedValue: byId("speed-value"), pad: byId("manual-pad"),
  algo: byId("algorithm-picker"), cards: byId("cards"),
};

const algorithmNames = {astar: "A*", dijkstra: "Dijkstra", bfs: "BFS"};
const statusNames = {
  solved: "Solved", unsolvable: "No solution", timeout: "Timed out",
  invalid: "Invalid map", unsupported: "Unsupported", error: "Solver error",
};
const direction = {U: [0, -1], D: [0, 1], L: [-1, 0], R: [1, 0]};
const integer = new Intl.NumberFormat("en-US");
const rounded = new Intl.NumberFormat("en-US", {maximumFractionDigits: 3});
const reducedMotion = matchMedia("(prefers-reduced-motion: reduce)");

let level, tiles, targets, start;
let selected = "astar", currentIndex = 0, playbackIndex = 0, manual = false;
let solution = [], history = [], moving = null, playing = false, frame = 0, nextAt = 0;
let tileSize = 1, pixelRatio = 1, followPlayer = true;
const ctx = ui.board.getContext("2d");
const background = document.createElement("canvas");
const bg = background.getContext("2d");

function point(cell) {
  return [cell % level.cols, Math.floor(cell / level.cols)];
}

function advance(state, move) {
  if (!direction[move] || state.player < 0) return null;
  const [dx, dy] = direction[move];
  const [x, y] = point(state.player);
  if (x + dx < 0 || x + dx >= level.cols || y + dy < 0 || y + dy >= level.rows) return null;
  const offset = dy * level.cols + dx;
  const player = state.player + offset;
  if (tiles[player] === "#") return null;
  const index = state.boxes.indexOf(player);
  const boxes = state.boxes.slice();
  if (index >= 0) {
    if (x + 2 * dx < 0 || x + 2 * dx >= level.cols ||
        y + 2 * dy < 0 || y + 2 * dy >= level.rows) return null;
    const destination = player + offset;
    if (tiles[destination] === "#" || boxes.includes(destination)) return null;
    boxes[index] = destination;
  }
  return {player, boxes, facing: move};
}

function countPlaced(state) {
  return state.boxes.filter((cell) => targets.has(cell)).length;
}

function createTrack() {
  const run = level.runs[selected];
  solution = [start];
  if (run.status === "solved") {
    for (const move of run.move_sequence) {
      const next = advance(solution.at(-1), move);
      if (!next) break;
      solution.push(next);
    }
  }
  if (!manual) currentIndex = 0;
}

function metric(label, value, className = "") {
  const wrapper = document.createElement("div");
  if (className) wrapper.className = className;
  const term = document.createElement("dt");
  const detail = document.createElement("dd");
  term.textContent = label;
  detail.textContent = value;
  wrapper.append(term, detail);
  return wrapper;
}

function numeric(value) {
  return typeof value === "number" ? integer.format(value) : "—";
}

function cards() {
  const bfs = level.runs.bfs;
  const baseline = bfs.stats.runtime_ms;
  ui.cards.replaceChildren();
  for (const [algorithm, name] of Object.entries(algorithmNames)) {
    const {status, stats} = level.runs[algorithm];
    const card = document.createElement("article");
    card.dataset.algo = algorithm;
    card.className = algorithm === selected ? "algorithm-card selected" : "algorithm-card";
    const header = document.createElement("div");
    header.className = "card-heading";
    const title = document.createElement("strong");
    title.textContent = name;
    const pill = document.createElement("span");
    pill.className = "card-status";
    pill.dataset.status = status;
    pill.textContent = statusNames[status];
    header.append(title, pill);
    const metrics = document.createElement("dl");
    metrics.className = "metrics";
    const ms = status === "timeout" ? `≥${integer.format(data.time_limit_seconds * 1000)} ms`
      : stats.runtime_ms == null ? "—" : `${rounded.format(stats.runtime_ms)} ms`;
    metrics.append(metric("Expanded states", numeric(stats.expanded_states)), metric("Runtime", ms));
    const details = document.createElement("dl");
    details.className = "card-detail";
    const timedBaseline = bfs.status === "timeout";
    const ratio = (timedBaseline ? data.time_limit_seconds * 1000 : baseline) / stats.runtime_ms;
    const speedup = (bfs.status === "solved" || timedBaseline) && status === "solved" &&
      Number.isFinite(ratio) && ratio > 0
      ? `${timedBaseline ? "≥" : ""}${rounded.format(ratio)}×` : "—";
    details.append(metric("Moves", numeric(stats.moves)), metric("Cost", numeric(stats.weighted_cost)),
                   metric("Speedup vs BFS", speedup, "speedup"));
    card.append(header, metrics, details);
    ui.cards.append(card);
  }
  for (const button of ui.algo.querySelectorAll("button")) {
    button.setAttribute("aria-pressed", String(button.dataset.algo === selected));
  }
}

const track = () => manual ? history : solution;
const interval = () => 540 / Number(ui.speed.value);
const formatLevel = (text) => text.replaceAll("_", " ").replace(/^([a-z])/, (x) => x.toUpperCase());

function updateControls(notice = "") {
  const last = track().length - 1;
  const run = level.runs[selected];
  const state = track()[currentIndex];
  ui.timeline.max = last;
  ui.timeline.value = currentIndex;
  ui.timeline.disabled = last === 0;
  ui.timeline.style.setProperty("--fill", `${last ? 100 * currentIndex / last : 0}%`);
  ui.timelineLabel.textContent = manual ? "Move history" : "Solution timeline";
  ui.progress.value = `${currentIndex} / ${last} moves`;
  ui.playLabel.textContent = playing ? "Pause" : "Play";
  ui.play.querySelector(".icon").classList.toggle("is-paused", playing);
  ui.play.disabled = manual || last === 0;
  ui.back.disabled = currentIndex === 0;
  ui.next.disabled = currentIndex === last;
  ui.back.setAttribute("aria-label", manual ? "Undo move" : "Step backward");
  ui.next.setAttribute("aria-label", manual ? "Redo move" : "Step forward");
  ui.speed.closest("label").hidden = manual;
  ui.pad.hidden = !manual;
  byId("play-keys").hidden = manual;
  byId("step-keys").hidden = manual;
  byId("manual-keys").hidden = !manual;

  const placed = countPlaced(state);
  const solved = run.status !== "invalid" && placed === state.boxes.length && placed === targets.size;
  const warning = !manual && run.status !== "solved";
  ui.status.dataset.state = solved ? "solved" : (warning || notice ? "warning" : "");
  ui.status.textContent = notice || (solved ? "Puzzle solved" :
    warning ? statusNames[run.status] : `${placed} of ${state.boxes.length} crates on targets`);
  ui.board.setAttribute("aria-label",
    `Sokoban board, move ${currentIndex}, ${placed} crates on targets`);
}

function chooseLevel(id) {
  level = data.levels.find((entry) => entry.id === id);
  tiles = level.grid.join("").split("");
  targets = new Set();
  start = {player: -1, facing: "D", boxes: []};
  tiles.forEach((tile, cell) => {
    if (tile === "B" || tile === "R") start.boxes.push(cell);
    if (tile === "T" || tile === "R") targets.add(cell);
    if (tile === "S") start.player = cell;
  });
  history = [start];
  currentIndex = playbackIndex = 0;
  playing = false;
  moving = null;
  followPlayer = true;
  ui.title.textContent = formatLevel(level.label);
  ui.dim.textContent = `${level.cols} × ${level.rows}`;
  ui.boxes.textContent = `${level.boxes} crate${level.boxes === 1 ? "" : "s"}`;
  createTrack();
  cards();
  updateControls();
  resize();
}

function goTo(index, duration = 0) {
  const states = track();
  const previous = states[currentIndex];
  currentIndex = Math.max(0, Math.min(index, states.length - 1));
  const current = states[currentIndex];
  moving = duration && !reducedMotion.matches && previous !== current
    ? {from: previous, to: current, duration, start: performance.now()} : null;
  followPlayer = true;
  updateControls();
  drawSoon();
}

function setPlaying(value) {
  playing = value;
  if (value) {
    if (manual || solution.length <= 1) {
      playing = false;
    } else {
      if (currentIndex === solution.length - 1) goTo(0);
      nextAt = performance.now();
    }
  }
  updateControls();
  drawSoon();
}

function manualMove(move) {
  const next = advance(history[currentIndex], move);
  if (!next) {
    updateControls("Blocked move");
    return;
  }
  history = history.slice(0, currentIndex + 1);
  history.push(next);
  goTo(currentIndex + 1, 108);
}

function resize() {
  if (!level) return;
  const cols = Math.max(1, level.cols);
  const rows = Math.max(1, level.rows);
  tileSize = Math.max(16, Math.min(55,
    Math.floor((ui.stage.clientWidth - 38) / cols),
    Math.floor((ui.stage.clientHeight - 38) / rows)));
  pixelRatio = Math.min(window.devicePixelRatio || 1, 3);
  const width = cols * tileSize;
  const height = rows * tileSize;
  for (const canvas of [ui.board, background]) {
    canvas.width = Math.round(width * pixelRatio);
    canvas.height = Math.round(height * pixelRatio);
  }
  ui.board.style.width = `${width}px`;
  ui.board.style.height = `${height}px`;
  bg.setTransform(pixelRatio, 0, 0, pixelRatio, 0, 0);
  ctx.setTransform(pixelRatio, 0, 0, pixelRatio, 0, 0);
  paintBoard();
  drawSoon();
}

function roundedRect(context, x, y, w, h, radius, fill, stroke = null, lineWidth = 1) {
  context.beginPath();
  context.roundRect(x, y, w, h, radius);
  context.fillStyle = fill;
  context.fill();
  if (stroke) {
    context.strokeStyle = stroke;
    context.lineWidth = lineWidth;
    context.stroke();
  }
}

function line(context, x1, y1, x2, y2, color, width) {
  context.beginPath();
  context.moveTo(x1, y1);
  context.lineTo(x2, y2);
  context.strokeStyle = color;
  context.lineWidth = width;
  context.lineCap = "round";
  context.stroke();
}

function disk(context, x, y, radius, fill, stroke = null, width = 1) {
  context.beginPath();
  context.arc(x, y, radius, 0, Math.PI * 2);
  context.fillStyle = fill;
  context.fill();
  if (stroke) {
    context.strokeStyle = stroke;
    context.lineWidth = width;
    context.stroke();
  }
}

function paintBoard() {
  const size = tileSize;
  bg.fillStyle = "#121f2e";
  bg.fillRect(0, 0, background.width / pixelRatio, background.height / pixelRatio);
  tiles.forEach((tile, cell) => {
    const [col, row] = point(cell);
    bg.save();
    bg.translate(col * size, row * size);
    bg.scale(size, size);
    if (tile === "#") {
      bg.fillStyle = "#293b52";
      bg.fillRect(0, 0, 1, 1);
      roundedRect(bg, .043, .038, .914, .905, .11,
        (col + row) % 3 === 0 ? "#506580" : "#465a74", "#25374a", .025);
      line(bg, .15, .18, .84, .18, "#7189a2", .033);
      line(bg, .15, .79, .85, .79, "#35485e", .027);
      line(bg, .23, .52, .7, .52, "#586e87", .019);
    } else {
      bg.fillStyle = (col + row) % 2 ? "#223247" : "#26374b";
      bg.fillRect(.014, .014, .972, .972);
      line(bg, .1, .10, .9, .10, "#31455c", .015);
      if (targets.has(cell)) {
        const glow = bg.createRadialGradient(.5, .5, .05, .5, .5, .48);
        glow.addColorStop(0, "#61eacb60");
        glow.addColorStop(1, "#61eacb00");
        disk(bg, .5, .5, .48, glow);
        disk(bg, .5, .5, .295, "#2f5d60", "#57d5b4", .04);
        disk(bg, .5, .5, .105, "#7eedcb");
      }
    }
    bg.restore();
  });
}

function crate(x, y, placed) {
  ctx.save();
  ctx.translate(x * tileSize, y * tileSize);
  ctx.scale(tileSize, tileSize);
  if (placed) {
    const glow = ctx.createRadialGradient(.5, .5, .11, .5, .5, .64);
    glow.addColorStop(0, "#4ef3be80");
    glow.addColorStop(1, "#4ef3be00");
    disk(ctx, .5, .5, .64, glow);
  }
  roundedRect(ctx, .12, .15, .80, .80, .12, "#0b1825a0");
  roundedRect(ctx, .10, .10, .80, .80, .11,
    placed ? "#327e6b" : "#a3683e", placed ? "#8af0ce" : "#ecc28c", .031);
  roundedRect(ctx, .192, .19, .616, .62, .064,
    placed ? "#4bb395" : "#bc8251", placed ? "#246658" : "#774c34", .029);
  for (const y of [.35, .54, .70]) {
    line(ctx, .22, y, .78, y, placed ? "#347f70" : "#9a633d", .027);
  }
  line(ctx, .26, .71, .73, .30, placed ? "#2c6f61" : "#8f5837", .145);
  line(ctx, .25, .68, .74, .27, placed ? "#6cd0b1" : "#d49d65", .108);
  for (const x of [.24, .76]) {
    for (const y of [.24, .76]) disk(ctx, x, y, .026, placed ? "#194f49" : "#784c35");
  }
  ctx.restore();
}

function player(x, y, facing) {
  ctx.save();
  ctx.translate(x * tileSize, y * tileSize);
  ctx.scale(tileSize, tileSize);
  disk(ctx, .53, .58, .38, "#0b1623a0");
  disk(ctx, .50, .50, .365, "#276898", "#94d6f8", .04);
  disk(ctx, .49, .45, .285, "#75bdec", "#458fca", .035);
  const [dx, dy] = direction[facing] || direction.D;
  const eye = [.49 + .15 * dx, .46 + .15 * dy];
  for (const side of [-1, 1]) {
    disk(ctx, eye[0] + .10 * dy * side, eye[1] - .10 * dx * side, .043, "#122939");
  }
  disk(ctx, .36, .31, .045, "#d3f3ff");
  ctx.restore();
}

function draw(now) {
  const state = track()[currentIndex];
  const raw = moving ? Math.min(1, (now - moving.start) / moving.duration) : 1;
  const progress = 1 - Math.pow(1 - Math.max(0, raw), 2);
  const before = moving ? moving.from : state;
  const after = moving ? moving.to : state;
  const coordinates = (from, to) => {
    const [ax, ay] = point(from);
    const [bx, by] = point(to);
    return [ax + (bx - ax) * progress, ay + (by - ay) * progress];
  };
  ctx.clearRect(0, 0, ui.board.width / pixelRatio, ui.board.height / pixelRatio);
  ctx.drawImage(background, 0, 0, background.width / pixelRatio, background.height / pixelRatio);
  after.boxes.forEach((cell, i) => {
    const origin = before.boxes[i];
    const [x, y] = coordinates(origin, cell);
    crate(x, y, targets.has(raw === 1 || origin === cell ? cell : origin));
  });
  if (after.player >= 0) {
    const [x, y] = coordinates(before.player, after.player);
    player(x, y, after.facing);
    if (followPlayer) {
      const px = ui.board.offsetLeft + (x + .5) * tileSize;
      const py = ui.board.offsetTop + (y + .5) * tileSize;
      const guard = 2 * tileSize;
      if (px < ui.stage.scrollLeft + guard || px > ui.stage.scrollLeft + ui.stage.clientWidth - guard) {
        ui.stage.scrollLeft = px - ui.stage.clientWidth / 2;
      }
      if (py < ui.stage.scrollTop + guard || py > ui.stage.scrollTop + ui.stage.clientHeight - guard) {
        ui.stage.scrollTop = py - ui.stage.clientHeight / 2;
      }
    }
  }
  if (raw === 1) {
    moving = null;
    followPlayer = false;
  }
}

function loop(now) {
  frame = 0;
  if (playing && now >= nextAt) {
    goTo(currentIndex + 1, Math.min(230, interval() * .89));
    nextAt = now + interval();
    if (currentIndex === solution.length - 1) {
      playing = false;
      updateControls();
    }
  }
  draw(now);
  if (playing || moving) drawSoon();
}

function drawSoon() {
  if (!frame) frame = requestAnimationFrame(loop);
}

function step(delta) {
  setPlaying(false);
  goTo(currentIndex + delta, 125);
}

function init() {
  if (!data?.levels?.length) {
    byId("load-error").hidden = false;
    byId("keyboard-help").hidden = true;
    ui.map.disabled = true;
    ui.manual.disabled = true;
    return;
  }

  for (const [label, prefix] of [["Benchmark suite", "test_cases/"], ["Sample maps", "maps/"]]) {
    const group = document.createElement("optgroup");
    group.label = label;
    for (const item of data.levels.filter((map) => map.id.startsWith(prefix))) {
      const option = document.createElement("option");
      option.value = item.id;
      option.textContent = formatLevel(item.label);
      group.append(option);
    }
    if (group.children.length) ui.map.append(group);
  }
  const defaultLevel = data.levels.find((item) => item.id === "test_cases/big_8.in") ||
    data.levels.find((item) => item.grid.length > 0) || data.levels[0];
  ui.map.value = defaultLevel.id;
  byId("workspace").hidden = false;
  chooseLevel(ui.map.value);

  ui.map.addEventListener("change", () => chooseLevel(ui.map.value));
  ui.algo.addEventListener("click", (event) => {
    const button = event.target.closest("button[data-algo]");
    if (!button || selected === button.dataset.algo) return;
    selected = button.dataset.algo;
    playbackIndex = 0;
    setPlaying(false);
    createTrack();
    if (!manual) goTo(0);
    cards();
  });
  ui.manual.addEventListener("change", () => {
    playing = false;
    if (ui.manual.checked) {
      playbackIndex = currentIndex;
      manual = true;
      history = [start];
      currentIndex = 0;
    } else {
      manual = false;
      currentIndex = Math.min(playbackIndex, solution.length - 1);
    }
    goTo(currentIndex);
  });
  ui.timeline.addEventListener("input", () => {
    playing = false;
    goTo(Number(ui.timeline.value));
  });
  ui.speed.addEventListener("input", () => {
    ui.speedValue.value = `${ui.speed.value}×`;
    ui.speed.style.setProperty("--fill", `${100 * (Number(ui.speed.value) - 1) / 19}%`);
    if (playing) nextAt = performance.now() + interval();
  });
  ui.play.addEventListener("click", () => setPlaying(!playing));
  ui.back.addEventListener("click", () => step(-1));
  ui.next.addEventListener("click", () => step(1));
  ui.reset.addEventListener("click", () => {
    playing = false;
    if (manual) {
      history = [start];
      currentIndex = 0;
    }
    goTo(0);
  });
  ui.pad.addEventListener("click", (event) => {
    const button = event.target.closest("button[data-move]");
    if (button) manualMove(button.dataset.move);
  });

  const keys = {w: "U", a: "L", s: "D", d: "R", arrowup: "U", arrowleft: "L",
    arrowdown: "D", arrowright: "R"};
  document.addEventListener("keydown", (event) => {
    if (event.defaultPrevented || event.ctrlKey || event.metaKey || event.altKey) return;
    const element = event.target;
    if (element.closest("input:not([type='checkbox']), select, textarea, [contenteditable]")) return;
    const key = event.key.toLowerCase();
    if (manual && Object.hasOwn(keys, key)) {
      event.preventDefault();
      manualMove(keys[key]);
    } else if (!manual && key === " " && !element.closest("button, input")) {
      event.preventDefault();
      setPlaying(!playing);
    } else if (!manual && (key === "arrowleft" || key === "arrowright")) {
      event.preventDefault();
      step(key === "arrowright" ? 1 : -1);
    }
  });

  new ResizeObserver(resize).observe(ui.stage);
}

init();
