/**
 * The web page the board serves at http://apple-remote.local.
 */

#pragma once

const char PAGE[] = R"page(<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1, viewport-fit=cover">
<meta name="apple-mobile-web-app-capable" content="yes">
<meta name="mobile-web-app-capable" content="yes">
<meta name="apple-mobile-web-app-status-bar-style" content="black-translucent">
<meta name="theme-color" content="#dededb" media="(prefers-color-scheme: light)">
<meta name="theme-color" content="#4a4a47" media="(prefers-color-scheme: dark)">
<title>Apple Remote</title>
<link rel="apple-touch-icon" href="data:image/png;base64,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">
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
main { height: 100%; display: grid; grid-template-columns: minmax(260px, 340px) minmax(0, 1fr); grid-template-rows: minmax(0, 1fr); }

.stage { display: grid; place-items: center; padding: 32px 16px; border-right: 1px solid var(--line); }
.stage svg { height: min(78vh, 620px); width: auto; touch-action: none; user-select: none; -webkit-user-select: none; }
.body { fill: var(--alu); stroke: var(--alu-edge); stroke-width: .6; }
.window { fill: var(--ink); transition: fill .08s ease; }
#remote.is-thinking .window { fill: var(--beam); }
.led, .led-glow { display: none; }
.led { fill: color-mix(in srgb, var(--alu) 75%, var(--ink)); transition: fill .12s ease; }
.led-glow { fill: var(--beam); opacity: 0; transition: opacity .12s ease; }
#remote.is-thinking .led { fill: var(--beam); }
#remote.is-thinking .led-glow { opacity: .7; }
.key { fill: var(--surface); stroke: var(--alu-edge); stroke-width: .6; cursor: pointer; transition: fill .08s ease; }
.key:hover { fill: color-mix(in srgb, var(--surface) 85%, var(--ink)); }
.key.is-down { fill: var(--ink); }
.key:focus { outline: none; }
.key:focus-visible { stroke: var(--ink); stroke-width: 1.2; }
.glyph { fill: var(--ink); font: 500 9px var(--body); text-anchor: middle; dominant-baseline: central; pointer-events: none; }
.glyph.small { font-size: 4.2px; letter-spacing: .06em; }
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

@media (max-width: 760px), (display-mode: standalone) {
  html, body { background: var(--alu); overscroll-behavior: none; }
  body { user-select: none; -webkit-user-select: none; -webkit-touch-callout: none; -webkit-tap-highlight-color: transparent; }
  main { display: block; }
  .panel { display: none; }
  .stage { height: 100%; border: 0; padding: env(safe-area-inset-top) 16px env(safe-area-inset-bottom); }
  .stage svg { width: 100%; height: 100%; }
  .body { stroke: none; }
  .key { stroke-width: .3; }
  .key:focus-visible { stroke-width: .6; }
  .led, .led-glow { display: inline; }
}
@media (prefers-reduced-motion: reduce) {
  .fill, .key, .window, .led, .led-glow, .switch, .switch::after { transition: none; animation: none; }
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
  { button: "next", from: -45 },
  { button: "down", from: 45, glyph: "−" },
  { button: "previous", from: 135 },
];

const ICONS = {
  next: "M-3.1 -2 l2.6 2 -2.6 2z M-0.5 -2 l2.6 2 -2.6 2z M2.3 -2 h0.8 v4 h-0.8z",
  previous: "M3.1 -2 l-2.6 2 2.6 2z M0.5 -2 l-2.6 2 2.6 2z M-2.3 -2 h-0.8 v4 h0.8z",
  play: "M-3 -2 l2.8 2 -2.8 2z M0.5 -2 h1 v4 h-1z M2.1 -2 h1 v4 h-1z",
};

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
const THINKING_POLL_MS = 200;
const THINKING_PATIENCE_MS = 8000;
const PHONE = matchMedia("(max-width: 760px), (display-mode: standalone)");
const VIEWS = { phone: "7 42 56 128", desk: "0 0 70 300" };
const SWITCH_PATIENCE_MS = 12000;

const keys = {};
let thinkingTimer = null;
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

const drawGlyph = (button, glyph, [x, y], className) => {
  if (ICONS[button]) return draw("path", { d: ICONS[button], transform: `translate(${x} ${y})`, class: className });

  const text = draw("text", { x, y, class: className });
  text.textContent = glyph;
  return text;
};

const addKey = (button, shape, attrs, glyph, glyphAt, glyphClass = "glyph") => {
  const key = draw(shape, { ...attrs, class: "key", tabindex: "0", role: "button", "aria-label": button });
  const label = drawGlyph(button, glyph, glyphAt, glyphClass);
  keys[button] = { key, label };

  key.addEventListener("pointerdown", event => {
    key.setPointerCapture(event.pointerId);
    press(button);
  });
  ["pointerup", "pointercancel", "lostpointercapture"].forEach(type => key.addEventListener(type, () => release(button)));
};


const drawRemote = () => {
  draw("rect", { x: 7, y: 4, width: 56, height: 292, rx: 13, class: "body" });
  draw("path", { d: "M7 17 a13 13 0 0 1 13 -13 h30 a13 13 0 0 1 13 13 v5 h-56 z", class: "window" });

  const glow = draw("filter", { id: "glow", x: "-2", y: "-2", width: "5", height: "5" }, draw("defs", {}));
  draw("feGaussianBlur", { stdDeviation: 1.2 }, glow);
  draw("circle", { cx: 35, cy: 54, r: 2.4, class: "led-glow", filter: "url(#glow)" });
  draw("circle", { cx: 35, cy: 54, r: 1.2, class: "led" });

  WEDGES.forEach(({ button, from, glyph }) => {
    addKey(button, "path", { d: wedgePath(from) }, glyph, point((RING.outer + RING.inner) / 2, from + 45));
  });

  addKey("center", "circle", { cx: RING.x, cy: RING.y, r: RING.inner - 1.5 }, "", [RING.x, RING.y]);
  addKey("menu", "circle", { cx: 24, cy: 150, r: 8 }, "MENU", [24, 150], "glyph small");
  addKey("play", "circle", { cx: 46, cy: 150, r: 8 }, "", [46, 150]);
};


const fitRemote = () => remote.setAttribute("viewBox", PHONE.matches ? VIEWS.phone : VIEWS.desk);

const isThinking = () => remote.classList.contains("is-thinking");

const setThinking = thinking => {
  remote.classList.toggle("is-thinking", thinking);
  clearTimeout(thinkingTimer);
  if (thinking) thinkingTimer = setTimeout(() => setThinking(false), THINKING_PATIENCE_MS);
};

const followLog = line => {
  if (line.startsWith("Button")) setThinking(true);
  if (line.startsWith("Done in")) setThinking(false);
};

const sendFrame = (button, isRepeat) => {
  setThinking(true);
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
  navigator.vibrate?.(8);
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
  if (/-> 200 in/.test(line) || /^(Found|Done) /.test(line)) return "ok";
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
    const isLive = nextLine > 0;
    state.log.forEach(line => {
      appendLog({ at: clock(boardStartedAt + line.at), text: line.text });
      if (isLive) followLog(line.text);
    });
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
remote.addEventListener("contextmenu", event => event.preventDefault());
PHONE.addEventListener("change", fitRemote);
document.getElementById("switch").addEventListener("click", switchLayout);

const pollForever = async () => {
  await poll();
  setTimeout(pollForever, isThinking() ? THINKING_POLL_MS : POLL_EVERY_MS);
};

drawRemote();
fitRemote();
pollForever();
</script>
</body>
</html>
)page";
