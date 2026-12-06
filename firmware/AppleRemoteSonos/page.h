/**
 * The web page the board serves at http://apple-remote.local.
 */

#pragma once

const char PAGE[] = R"page(<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Apple Remote</title>
<link rel="preconnect" href="https://fonts.googleapis.com">
<link rel="stylesheet" href="https://fonts.googleapis.com/css2?family=Instrument+Sans:wght@400;500;600&family=Inter:wght@400;500&family=JetBrains+Mono:wght@400;500&display=swap">
<style>
:root {
  --bg: #f7f7f5;
  --surface: #ffffff;
  --ink: #141414;
  --muted: #6b6a66;
  --line: #e4e3df;
  --beam: #c4472b;
  --alu: #dededb;
  --alu-edge: #b9b9b5;
  --good: #2f7d4f;
  --display: "Instrument Sans", "Helvetica Neue", Arial, sans-serif;
  --body: "Inter", -apple-system, "Segoe UI", sans-serif;
  --mono: "JetBrains Mono", ui-monospace, Menlo, monospace;
  color-scheme: light;
}
@media (prefers-color-scheme: dark) {
  :root {
    --bg: #121212; --surface: #1b1b1a; --ink: #f2f1ee; --muted: #9a9893; --line: #2c2c2a;
    --beam: #ff7a5c; --alu: #4a4a47; --alu-edge: #63635f; --good: #6cc790; color-scheme: dark;
  }
}
* { box-sizing: border-box; }
html, body { height: 100%; }
body { margin: 0; background: var(--bg); color: var(--ink); font: 14px/1.5 var(--body); }
main { height: 100%; display: grid; grid-template-columns: minmax(260px, 340px) minmax(0, 1fr); }

.stage { display: grid; place-items: center; padding: 32px 16px; border-right: 1px solid var(--line); }
.stage svg { height: min(78vh, 620px); width: auto; touch-action: none; user-select: none; -webkit-user-select: none; }
.body { fill: var(--alu); stroke: var(--alu-edge); stroke-width: .6; }
.window { fill: var(--ink); transition: fill .08s ease; }
.window.is-sending { fill: var(--beam); }
.key { fill: var(--surface); stroke: var(--alu-edge); stroke-width: .6; cursor: pointer; transition: fill .08s ease; }
.key:hover { fill: color-mix(in srgb, var(--surface) 85%, var(--ink)); }
.key.is-down { fill: var(--ink); }
.key:focus { outline: none; }
.key:focus-visible { stroke: var(--ink); stroke-width: 1.2; }
.glyph { fill: var(--ink); font: 500 9px var(--body); text-anchor: middle; dominant-baseline: central; pointer-events: none; }
.glyph.small { font-size: 5px; letter-spacing: .06em; }
.glyph.is-down { fill: var(--surface); }

.panel { display: grid; grid-template-rows: auto auto auto minmax(0, 1fr); min-width: 0; }
.speaker { padding: 28px 32px 24px; display: grid; gap: 18px; border-bottom: 1px solid var(--line); }
.head { display: flex; align-items: center; justify-content: space-between; gap: 16px; flex-wrap: wrap; }
.head h1 { margin: 0; font: 500 22px var(--display); letter-spacing: -0.01em; }
.head h1 small { margin-left: 10px; font: 13px var(--mono); color: var(--muted); letter-spacing: 0; }
.status { display: inline-flex; align-items: center; gap: 8px; font: 12px var(--mono); color: var(--muted); }
.status::before { content: ""; width: 8px; height: 8px; border-radius: 50%; background: var(--muted); }
.status[data-state="live"]::before { background: var(--good); }
.status[data-state="down"]::before { background: var(--beam); }

.readout { display: grid; grid-template-columns: auto minmax(0, 1fr); gap: 8px 28px; align-items: end; }
.volume { font: 500 64px/0.9 var(--display); font-variant-numeric: tabular-nums; letter-spacing: -0.03em; min-width: 2.2ch; }
.volume.is-muted { color: var(--muted); text-decoration: line-through; text-decoration-thickness: 3px; }
.meter { display: grid; gap: 8px; padding-bottom: 6px; }
.track { height: 8px; border-radius: 4px; background: var(--line); overflow: hidden; }
.fill { height: 100%; width: 0; background: var(--ink); border-radius: 4px; transition: width .18s ease; }
.facts { display: flex; gap: 8px 20px; flex-wrap: wrap; font: 12px var(--mono); color: var(--muted); }
.facts b { color: var(--ink); font-weight: 500; }

.speakers { padding: 20px 32px 22px; border-bottom: 1px solid var(--line); display: grid; gap: 14px; }
.together { display: flex; align-items: center; justify-content: space-between; gap: 20px; }
.together h2 { margin: 0; font: 500 16px var(--display); letter-spacing: -0.005em; }
.together p { margin: 2px 0 0; font-size: 12.5px; color: var(--muted); }
.switch { position: relative; flex: none; width: 48px; height: 28px; padding: 0; border: 0; border-radius: 14px; background: var(--line); cursor: pointer; transition: background .2s ease, opacity .2s ease; }
.switch::after { content: ""; position: absolute; top: 3px; left: 3px; width: 22px; height: 22px; border-radius: 50%; background: #fff; box-shadow: 0 1px 3px rgb(0 0 0 / .28); transition: transform .2s ease; }
.switch[aria-checked="true"] { background: var(--good); }
.switch[aria-checked="true"]::after { transform: translateX(20px); }
.switch[aria-busy="true"] { cursor: progress; animation: thinking 1s ease-in-out infinite alternate; }
.switch:disabled { opacity: .4; cursor: default; }
.switch:focus { outline: none; }
.switch:focus-visible { outline: 2px solid var(--ink); outline-offset: 3px; }
@keyframes thinking { to { opacity: .45; } }
.groups { display: flex; flex-wrap: wrap; gap: 8px; min-height: 28px; }
.group { display: inline-flex; align-items: stretch; border: 1px solid var(--line); border-radius: 999px; background: var(--surface); font-size: 12.5px; line-height: 26px; overflow: hidden; }
.group.is-here { border-color: var(--ink); }
.group span { padding: 0 12px; color: var(--muted); }
.group span:first-child { color: var(--ink); font-weight: 500; }
.group span + span { border-left: 1px solid var(--line); }

.keys { padding: 14px 32px; border-bottom: 1px solid var(--line); display: flex; flex-wrap: wrap; gap: 8px 18px; font-size: 12.5px; color: var(--muted); }
kbd { font: 11.5px var(--mono); color: var(--ink); border: 1px solid var(--line); border-bottom-width: 2px; border-radius: 4px; padding: 0 5px; background: var(--surface); }

.log { overflow: auto; padding: 16px 32px 32px; font: 12.5px/1.7 var(--mono); }
.log p { margin: 0; white-space: pre-wrap; overflow-wrap: anywhere; }
.log time { color: var(--muted); margin-right: 12px; }
.log .press { color: var(--ink); font-weight: 500; }
.log .ok { color: var(--good); }
.log .fail { color: var(--beam); }
.log .empty { color: var(--muted); }

@media (max-width: 760px) {
  main { grid-template-columns: minmax(0, 1fr); height: auto; }
  .stage { border-right: 0; border-bottom: 1px solid var(--line); }
  .stage svg { height: 460px; }
  .speaker, .speakers, .keys, .log { padding-left: 16px; padding-right: 16px; }
}
@media (prefers-reduced-motion: reduce) {
  .fill, .key, .window, .switch, .switch::after { transition: none; animation: none; }
}
</style>
</head>
<body>
<main>
  <div class="stage">
    <svg id="remote" viewBox="0 0 70 300" role="group" aria-label="Apple Remote"></svg>
  </div>

  <section class="panel">
    <div class="speaker">
      <div class="head">
        <h1 id="label">Connecting…</h1>
        <span class="status" id="status" data-state="wait">connecting to the board</span>
      </div>
      <div class="readout">
        <div class="volume" id="volume">–</div>
        <div class="meter">
          <div class="track"><div class="fill" id="fill"></div></div>
          <div class="facts">
            <span>playback <b id="playback">–</b></span>
            <span>mute <b id="muted">–</b></span>
            <span>wi-fi <b id="wifi">–</b></span>
          </div>
        </div>
      </div>
    </div>

    <div class="speakers">
      <div class="together">
        <div>
          <h2 id="togetherLabel">All speakers together</h2>
          <p id="layoutNote">Reading the speakers…</p>
        </div>
        <button class="switch" id="switch" role="switch" aria-checked="false" aria-labelledby="togetherLabel" disabled></button>
      </div>
      <div class="groups" id="groups"></div>
    </div>

    <div class="keys">
      <span><kbd>↑</kbd> <kbd>↓</kbd> volume, hold to ramp</span>
      <span><kbd>←</kbd> <kbd>→</kbd> skip</span>
      <span><kbd>Space</kbd> play/pause</span>
      <span><kbd>Enter</kbd> centre, mute</span>
      <span><kbd>M</kbd> menu, all speakers together</span>
    </div>

    <div class="log" id="log" aria-live="polite"><p class="empty">The board's log shows up here.</p></div>
  </section>
</main>

<script>
const svgNs = "http://www.w3.org/2000/svg";
const remote = document.getElementById("remote");
const log = document.getElementById("log");

const KEYBOARD = {
  ArrowUp: "up",
  ArrowDown: "down",
  ArrowLeft: "previous",
  ArrowRight: "next",
  Enter: "center",
  " ": "play",
  m: "menu",
  M: "menu",
};

const PLAYBACK = {
  PLAYING: "playing",
  PAUSED_PLAYBACK: "paused",
  STOPPED: "stopped",
  TRANSITIONING: "loading",
};

const RING = { x: 35, y: 96, outer: 26, inner: 10 };

const WEDGES = [
  { button: "up", from: -135, glyph: "+" },
  { button: "next", from: -45, glyph: "⏭" },
  { button: "down", from: 45, glyph: "−" },
  { button: "previous", from: 135, glyph: "⏮" },
];

const CODES = {
  menu: 0x01,
  next: 0x03,
  previous: 0x04,
  up: 0x05,
  down: 0x06,
  center: 0x2E,
  play: 0x2F,
};

const REPEAT_EVERY_MS = 108;
const POLL_EVERY_MS = 700;
const SWITCH_PATIENCE_MS = 12000;

const keys = {};
let sendingTimer = null;
let nextLine = 0;
let switching = null;


const draw = (name, attrs, parent = remote) => {
  const el = document.createElementNS(svgNs, name);
  Object.entries(attrs).forEach(([key, value]) => el.setAttribute(key, value));
  parent.append(el);
  return el;
};

const point = (radius, degrees) => {
  const angle = degrees * Math.PI / 180;
  return [RING.x + radius * Math.cos(angle), RING.y + radius * Math.sin(angle)];
};

const wedgePath = from => {
  const to = from + 90;
  const [ax, ay] = point(RING.outer, from);
  const [bx, by] = point(RING.outer, to);
  const [cx, cy] = point(RING.inner, to);
  const [dx, dy] = point(RING.inner, from);
  return `M${ax} ${ay} A${RING.outer} ${RING.outer} 0 0 1 ${bx} ${by} L${cx} ${cy} A${RING.inner} ${RING.inner} 0 0 0 ${dx} ${dy} Z`;
};

const addKey = (button, shape, attrs, glyph, glyphAt, glyphClass = "glyph") => {
  const key = draw(shape, { ...attrs, class: "key", tabindex: "0", role: "button", "aria-label": button });
  const label = draw("text", { x: glyphAt[0], y: glyphAt[1], class: glyphClass });
  label.textContent = glyph;
  keys[button] = { key, label };

  key.addEventListener("pointerdown", event => {
    key.setPointerCapture(event.pointerId);
    press(button);
  });
  ["pointerup", "pointercancel", "lostpointercapture"].forEach(type => key.addEventListener(type, () => release(button)));
};


const drawRemote = () => {
  draw("rect", { x: 7, y: 4, width: 56, height: 292, rx: 13, class: "body" });
  window.irWindow = draw("path", { d: "M7 17 a13 13 0 0 1 13 -13 h30 a13 13 0 0 1 13 13 v5 h-56 z", class: "window" });

  WEDGES.forEach(({ button, from, glyph }) => {
    addKey(button, "path", { d: wedgePath(from) }, glyph, point((RING.outer + RING.inner) / 2, from + 45));
  });

  addKey("center", "circle", { cx: RING.x, cy: RING.y, r: RING.inner - 1.5 }, "", [RING.x, RING.y]);
  addKey("menu", "circle", { cx: 24, cy: 150, r: 8 }, "MENU", [24, 150], "glyph small");
  addKey("play", "circle", { cx: 46, cy: 150, r: 8 }, "⏯", [46, 150]);
};


const flashWindow = () => {
  window.irWindow.classList.add("is-sending");
  clearTimeout(sendingTimer);
  sendingTimer = setTimeout(() => window.irWindow.classList.remove("is-sending"), 140);
};

const sendFrame = (button, isRepeat) => {
  flashWindow();
  fetch(`/frame?button=${CODES[button]}&repeat=${isRepeat ? 1 : 0}`, { method: "POST" })
    .catch(() => setStatus("down", "board unreachable"));
};

let held = null;
let repeating = null;

const press = button => {
  if (held) return;
  held = button;
  keys[button].key.classList.add("is-down");
  keys[button].label.classList.add("is-down");
  sendFrame(button, false);
  repeating = setInterval(() => sendFrame(button, true), REPEAT_EVERY_MS);
};

const release = button => {
  if (held !== button) return;
  held = null;
  keys[button].key.classList.remove("is-down");
  keys[button].label.classList.remove("is-down");
  clearInterval(repeating);
};


const setStatus = (state, text) => {
  const status = document.getElementById("status");
  status.dataset.state = state;
  status.textContent = text;
};

const tone = line => {
  if (line.startsWith("Button")) return "press";
  if (/-> 200 in/.test(line) || /^Found /.test(line)) return "ok";
  if (/-> -?\d+ in/.test(line) || /down|failed|no speaker|none of/i.test(line)) return "fail";
  return "";
};

const appendLog = ({ at, text: line }) => {
  log.querySelector(".empty")?.remove();
  const isAtBottom = log.scrollHeight - log.scrollTop - log.clientHeight < 40;
  const row = document.createElement("p");
  const stamp = document.createElement("time");
  stamp.textContent = at;
  const text = document.createElement("span");
  text.className = tone(line);
  text.textContent = line;
  row.append(stamp, text);
  log.append(row);
  if (log.children.length > 400) log.firstElementChild.remove();
  if (isAtBottom) log.scrollTop = log.scrollHeight;
};

const clock = ms => new Date(ms).toTimeString().slice(0, 8);

const LAYOUT_NOTES = {
  together: room => `Every speaker plays with the ${room.leader}.`,
  home: room => `${room.name} plays with the ${room.leader}, the rest on their own.`,
  mixed: () => "Grouped another way. Switch on to bring every speaker together.",
};

const sameGroups = (list, groups) => list.dataset.groups === JSON.stringify(groups);

const showGroups = room => {
  const list = document.getElementById("groups");
  if (sameGroups(list, room.groups)) return;

  list.dataset.groups = JSON.stringify(room.groups);
  list.replaceChildren(...room.groups.map(names => {
    const group = document.createElement("div");
    group.className = "group";
    group.classList.toggle("is-here", names.includes(room.name));
    group.title = `${names[0]} leads`;
    names.forEach(name => {
      const label = document.createElement("span");
      label.textContent = name;
      group.append(label);
    });
    return group;
  }));
};

const showLayout = room => {
  const toggle = document.getElementById("switch");
  const isTogether = room.layout === "together";
  const isSettled = switching && (isTogether === switching.wantsTogether || Date.now() > switching.until);
  if (isSettled) switching = null;

  toggle.disabled = !room.online;
  toggle.setAttribute("aria-checked", switching ? switching.wantsTogether : isTogether);
  toggle.setAttribute("aria-busy", Boolean(switching));
  document.getElementById("layoutNote").textContent = switching
    ? (switching.wantsTogether ? "Bringing every speaker together…" : "Going back home…")
    : room.online ? LAYOUT_NOTES[room.layout](room) : "Waiting for the speakers…";
  showGroups(room);
};

const switchLayout = () => {
  const toggle = document.getElementById("switch");
  if (switching || toggle.disabled) return;

  switching = { wantsTogether: toggle.getAttribute("aria-checked") !== "true", until: Date.now() + SWITCH_PATIENCE_MS };
  toggle.setAttribute("aria-checked", switching.wantsTogether);
  toggle.setAttribute("aria-busy", true);
  sendFrame("menu", false);
};

const showRoom = room => {
  const label = document.getElementById("label");
  label.textContent = room.name;
  if (room.speaker) {
    const address = document.createElement("small");
    address.textContent = room.speaker;
    label.append(address);
  }

  showLayout(room);
  if (!room.speaker) return setStatus("down", "speaker not found, press a button to search");
  if (!room.online) return setStatus("down", "speaker not answering");

  setStatus("live", "live");
  const volume = document.getElementById("volume");
  volume.textContent = room.volume;
  volume.classList.toggle("is-muted", room.muted);
  document.getElementById("fill").style.width = `${room.volume}%`;
  document.getElementById("muted").textContent = room.muted ? "on" : "off";
  document.getElementById("playback").textContent = PLAYBACK[room.playback] || "unknown";
};

const poll = async () => {
  if (document.hidden) return;
  try {
    const response = await fetch(`/state?since=${nextLine}`);
    const state = await response.json();
    const boardStartedAt = Date.now() - state.now;
    state.log.forEach(line => appendLog({ at: clock(boardStartedAt + line.at), text: line.text }));
    if (state.log.length) nextLine = state.log.at(-1).id + 1;
    showRoom(state.room);
    document.getElementById("wifi").textContent = `${state.wifi.signal} dBm, ch ${state.wifi.channel}, ${state.wifi.ap}`;
  } catch {
    setStatus("down", "board unreachable");
  }
};


document.addEventListener("keydown", event => {
  const button = KEYBOARD[event.key];
  if (!button) return;
  event.preventDefault();
  if (!event.repeat) press(button);
});

document.addEventListener("keyup", event => {
  const button = KEYBOARD[event.key];
  if (button) release(button);
});

window.addEventListener("blur", () => held && release(held));
document.getElementById("switch").addEventListener("click", switchLayout);

drawRemote();
poll();
setInterval(poll, POLL_EVERY_MS);
</script>
</body>
</html>
)page";
