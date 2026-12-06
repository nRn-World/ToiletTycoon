// Automated playthrough of the web mirror (WebPlay/game.js) in Node.
// Simulates the browser environment, then drives the real game loop and
// asserts that every fixed system behaves like the C++ fix intends.
"use strict";
const fs = require("fs"), path = require("path"), vm = require("vm");

// ---- browser stubs ----
const store = {};
global.window = global;
global.localStorage = {
  getItem: k => (k in store ? store[k] : null),
  setItem: (k,v) => { store[k] = String(v); },
  removeItem: k => { delete store[k]; },
};
global.requestAnimationFrame = () => 0;   // harness drives tick() manually
global.performance = global.performance || { now: () => Date.now() };
const noopCtx = new Proxy({}, {
  get(t, prop){
    if (prop === "measureText") return () => ({ width: 50 });
    if (prop === "getRenderer") return () => null;
    return typeof prop === "string" ? () => {} : undefined;
  },
  set(){ return true; },
});
const listenerBox = { listeners: {} };
global.document = {
  getElementById: () => ({
    getContext: () => noopCtx,
    addEventListener: (ev, fn) => { listenerBox.listeners[ev] = fn; },
    getBoundingClientRect: () => ({ left:0, top:0, width:1600, height:900 }),
  }),
};
global.addEventListener = () => {};

// ---- load the game ----
const src = fs.readFileSync(path.join(__dirname, "..", "WebPlay", "game.js"), "utf8");
vm.runInThisContext(src, { filename: "game.js" });
const TT = global.window.__TT;
if (!TT) throw new Error("test hook missing");

let failures = 0;
function check(name, cond, extra){
  const tag = cond ? "PASS" : "FAIL";
  if (!cond) failures++;
  console.log(`  [${tag}] ${name}${extra !== undefined ? "  ->  " + extra : ""}`);
}
const STEP = 1/60;
function run(seconds, onStep){
  for (let i = 0; i < seconds/STEP; i++){
    TT.tick(STEP);
    if (onStep) onStep(i*STEP);
  }
}

console.log("== 1. Start: event & challenge rolled immediately (day-1 fix) ==");
TT.startGame();
check("game started", TT.G.started === true);
check("day 1 has an active event", TT.G.activeEvent !== null);
check("day 1 has an active challenge", TT.G.activeChallenge !== null);

console.log("== 2. Customers spawn, queue, pay the entry fee (fee unaffected by events) ==");
run(20);
check("customers spawned", TT.G.customers.length + TT.G.served > 0, `served=${TT.G.served} active=${TT.G.customers.length}`);
check("entry fee earned", TT.G.totalEarned > 0, `$${TT.G.totalEarned.toFixed(2)}`);
check("turn-away counter exists", typeof TT.G.turnedAway === "number");

console.log("== 3. Player cleaning: stand still by a dirty stall -> auto-scrub with combo ==");
const stall = TT.G.stalls[0];
stall.dirty = true; stall.cleanliness = 0.2; stall.dirtLevel = 0.8;
const p = TT.player();
p.x = stall.x; p.y = stall.y + 170;   // door area, within 650 reach
const cashBefore = TT.G.cash, cleanedBefore = TT.G.totalCleaned;
run(3);   // cleanTime = 1.5s at comfort 0
check("stall got cleaned by player", !stall.dirty);
check("clean counted", TT.G.totalCleaned === cleanedBefore + 1, `totalCleaned=${TT.G.totalCleaned}`);
check("clean bonus paid", TT.G.cash > cashBefore, `+$${(TT.G.cash-cashBefore).toFixed(2)}`);
check("combo registered", TT.G.bestCombo >= 1, `bestCombo=${TT.G.bestCombo}`);
check("first_clean achievement", TT.G.unlocked.has("first_clean"));

console.log("== 4. Hire a cleaner: staff cleaning counts via OnEmployeeCleaned ==");
TT.G.cash = 10000;
const empBefore = TT.G.employees.length;
TT.hireEmployee();
check("hired", TT.G.employees.length === empBefore + 1);
const s2 = TT.G.stalls[1];
s2.dirty = true; s2.cleanliness = 0.1; s2.dirtLevel = 0.9;
p.x = 5000; p.y = 5000;   // park the player far away
const cleanBefore2 = TT.G.totalCleaned;
run(6);   // employee walk + 2s scrub
check("staff cleaning counted", TT.G.totalCleaned > cleanBefore2, `totalCleaned=${TT.G.totalCleaned}`);
check("stall 2 cleaned", !s2.dirty);

console.log("== 5. Day rollover: upkeep, full supply restock, nolost check, new event ==");
const dayBefore = TT.G.day;
TT.G.dayTime = 89.6;                 // force the rollover to happen now
const cashBeforeRoll = TT.G.cash;
run(0.5);
check("day advanced", TT.G.day === dayBefore + 1, `day=${TT.G.day}`);
check("upkeep applied", TT.G.cash < cashBeforeRoll, `$${TT.G.cash.toFixed(2)} (was $${cashBeforeRoll.toFixed(2)})`);
// a rolled "Supply Shortage" event legitimately drains 0.25 right after restock
const expectSupplyDrain = TT.G.activeEvent && TT.G.activeEvent.id === "supply";
check("supplies restocked to full (fix)",
      expectSupplyDrain ? Math.abs(TT.G.supplies - 0.75) < 0.01 : TT.G.supplies > 0.99,
      `supplies=${TT.G.supplies.toFixed(2)}${expectSupplyDrain ? " (supply event drained 0.25)" : ""}`);
check("fresh event rolled", TT.G.activeEvent !== null);
check("fresh challenge rolled", TT.G.activeChallenge !== null);

console.log("== 6. Debt: negative cash fires the unpaid-wage consequence ==");
TT.G.cash = -50;
const empCount = TT.G.employees.length;
TT.G.dayTime = 89.6;
run(0.5);
check("employee quit over debt OR reputation hit", TT.G.employees.length < empCount || TT.G.reputation < 4.8);

console.log("== 7. Marketing: cost follows level and is capped (HUD fix) ==");
TT.G.cash = 10000;
const lvl0 = TT.G.marketingLevel;
TT.buyMarketing();
check("level incremented", TT.G.marketingLevel === lvl0 + 1);
check("timer started", TT.G.marketingTimer > 0, `${TT.G.marketingTimer.toFixed(1)}s`);
for (let i = TT.G.marketingLevel; i <= 5; i++) TT.buyMarketing();
check("cap at level 5", TT.G.marketingLevel === 5, `level=${TT.G.marketingLevel}`);
const mCash = TT.G.cash;
TT.buyMarketing();
check("no purchase past cap", TT.G.cash === mCash);

console.log("== 8. Prestige: two-click confirm, ghost cleaners removed, state reset ==");
TT.G.day = 20;   // canPrestige
TT.hireEmployee(); TT.hireEmployee();
const prePrestige = { ach: TT.G.unlocked.size, emp: TT.G.employees.length };
TT.handleButton("Prestige");
check("first click does NOT reset", TT.G.prestigeLevel === 0);
TT.handleButton("Prestige");   // within 6s of animTime
check("second click confirms", TT.G.prestigeLevel === 1);
check("prestige bonus +15%", TT.G.prestigeBonus === 0.15);
check("day reset", TT.G.day === 1);
check("employees wiped (no ghosts)", TT.G.employees.length === 0, `was ${prePrestige.emp}`);
check("2 fresh stalls", TT.G.stalls.length === 2);
check("achievements kept", TT.G.unlocked.size === prePrestige.ach);
check("marketing level kept", TT.G.marketingLevel === 5);
check("supplies reset", TT.G.supplies === 1);

console.log("== 9. Save roundtrip mirrors UTTSave ==");
TT.saveProgress();
const raw = JSON.parse(store["TTProgress"]);
check("save has prestige", raw.PrestigeLevel === 1 && raw.PrestigeBonus === 0.15);
check("save has achievements string", typeof raw.UnlockedAchievements === "string");
TT.G.cash = 123; TT.G.day = 7;
TT.clearSave(); TT.saveProgress();
// simulate reload by checking loadSave parses
const ls = TT.loadSave();
check("loadSave parses", ls && ls.Day === 7);

console.log("");
console.log(failures === 0 ? "ALL PLAYTEST CHECKS PASSED" : `${failures} CHECK(S) FAILED`);
process.exit(failures === 0 ? 0 : 1);
