// =============================================================================
// Toilet Tycoon: Restroom Empire — playable web mirror of the C++ game.
// Logic faithfully follows Source/ToiletTycoon/*.cpp including every fix from
// commit e807521 (supplies rebalance, fee/tip separation, challenge checks,
// two-click prestige, employee counting, spawn floor, debt, load order...).
// =============================================================================
"use strict";

// ---------------------------------------------------------------- constants
const DAY_LENGTH = 90.0, MAX_QUEUE = 8, MAX_STALLS = 6, STALL_PRICE = 80, START_CASH = 75;
const SUPPLY_COST_PER_DAY = 5, SUPPLY_DECAY_PER_STALL = 0.0015;
const MARKETING_BASE = 25, MARKETING_DURATION = 30, MARKETING_MAX_LEVEL = 5;
const COMBO_WINDOW = 4, PRESTIGE_MIN_DAYS = 20;

const CUSTOMER_TYPES = [
  { name:"Student",        color:"#3b82f5", maxPrice:2.0,  patience:18, mess:0.15, tip:0.05, weight:30, satBonus:1.0 },
  { name:"Office Worker",  color:"#485469", maxPrice:3.5,  patience:12, mess:0.08, tip:0.20, weight:25, satBonus:1.1 },
  { name:"Tourist",        color:"#0fba82", maxPrice:4.5,  patience:25, mess:0.12, tip:0.35, weight:20, satBonus:1.2 },
  { name:"Clean Freak",    color:"#05b5d4", maxPrice:5.0,  patience:15, mess:0.01, tip:0.50, weight:12, satBonus:1.0 },
  { name:"Partygoer",      color:"#f59e04", maxPrice:6.0,  patience:30, mess:0.60, tip:0.25, weight:10, satBonus:0.8 },
  { name:"Impatient",      color:"#f04545", maxPrice:3.0,  patience:6,  mess:0.10, tip:0.10, weight:10, satBonus:0.9 },
  { name:"VIP",            color:"#8c5cf5", maxPrice:15.0, patience:15, mess:0.05, tip:0.90, weight:4,  satBonus:1.5 },
  { name:"Health Inspector",color:"#d92626",maxPrice:8.0,  patience:8,  mess:0.00, tip:0.00, weight:3,  satBonus:0.5 },
  { name:"Influencer",     color:"#f266bf", maxPrice:7.0,  patience:20, mess:0.05, tip:0.60, weight:6,  satBonus:1.3 },
  { name:"Elderly",        color:"#998c66", maxPrice:2.5,  patience:35, mess:0.10, tip:0.15, weight:8,  satBonus:1.1 },
  { name:"Food Critic",    color:"#b33380", maxPrice:10.0, patience:10, mess:0.02, tip:0.70, weight:3,  satBonus:1.4 },
  { name:"Regular",        color:"#73a659", maxPrice:3.0,  patience:22, mess:0.08, tip:0.30, weight:15, satBonus:1.2 },
];
const EVENTS = [
  { id:"sunny",      title:"Sunny Day!",         desc:"Beautiful weather brings extra visitors.",                 cash:0,   spawn:1.4, tip:1.0, mess:1.0, rep:0.1,  weight:20 },
  { id:"rain",       title:"Rainy Day",          desc:"Everyone needs the restroom! Rush hour!",                  cash:0,   spawn:1.8, tip:0.8, mess:1.2, rep:0.0,  weight:18 },
  { id:"festival",   title:"Street Festival!",   desc:"A festival nearby brings a crowd! Big tips too.",          cash:20,  spawn:2.0, tip:1.5, mess:0.8, rep:0.2,  weight:12 },
  { id:"inspection", title:"Health Inspection!", desc:"Inspector is here. Keep it clean or lose stars!",          cash:0,   spawn:0.5, tip:0.5, mess:0.0, rep:-0.5, weight:8 },
  { id:"viral",      title:"Going Viral!",       desc:"An influencer posted about you! Customers flock!",         cash:0,   spawn:2.2, tip:1.3, mess:0.7, rep:0.3,  weight:8 },
  { id:"pipeburst",  title:"Pipe Burst!",        desc:"A pipe burst! Extra mess everywhere.",                     cash:-15, spawn:1.0, tip:0.8, mess:2.0, rep:-0.3, weight:7 },
  { id:"supply",     title:"Supply Shortage",    desc:"Supplies cost extra today.",                              cash:-10, spawn:0.8, tip:0.9, mess:1.0, rep:0.0,  weight:6 },
  { id:"celebrity",  title:"Celebrity Visit!",   desc:"A celebrity stops by! Huge tips if satisfied.",            cash:0,   spawn:0.7, tip:2.5, mess:0.5, rep:0.4,  weight:5 },
  { id:"cold",       title:"Cold Snap",          desc:"Freezing weather. Fewer customers but patient.",           cash:0,   spawn:0.6, tip:1.0, mess:0.9, rep:0.1,  weight:8 },
  { id:"bonus",      title:"Lucky Day!",         desc:"Everything goes right! Bonus cash and happy customers.",   cash:30,  spawn:1.3, tip:1.4, mess:0.6, rep:0.3,  weight:4 },
];
const ACHIEVEMENTS = [
  { id:"first_clean",        title:"Squeaky Clean",   desc:"Clean your first stall",                  req:1 },
  { id:"ten_clean",          title:"Scrub Master",    desc:"Clean 10 stalls",                         req:10 },
  { id:"fifty_clean",        title:"Hygiene Hero",    desc:"Clean 50 stalls",                         req:50 },
  { id:"hundred_served",     title:"Century Club",    desc:"Serve 100 customers",                     req:100 },
  { id:"fivehundred_served", title:"Toilet Titan",    desc:"Serve 500 customers",                     req:500 },
  { id:"thousand_cash",      title:"Money Talks",     desc:"Earn $1000 total",                        req:1000, cash:true },
  { id:"fivethousand_cash",  title:"Rolling in It",   desc:"Earn $5000 total",                        req:5000, cash:true },
  { id:"five_stars",         title:"Five Star Fame",  desc:"Reach 5-star reputation",                 req:4.95, stars:true },
  { id:"full_house",         title:"Full House",      desc:"Have 6 stalls at once",                   req:6, stalls:true },
  { id:"team_leader",        title:"Team Leader",     desc:"Hire 4 cleaners",                         req:4, team:true },
  { id:"combo3",             title:"Combo King",      desc:"Get a 3x cleaning combo",                 req:3, combo:true },
  { id:"combo5",             title:"Combo Legend",    desc:"Get a 5x cleaning combo",                 req:5, combo:true },
  { id:"day10",              title:"Veteran",         desc:"Survive 10 days",                         req:10, day:true },
  { id:"day30",              title:"Tycoon",          desc:"Survive 30 days",                         req:30, day:true },
  { id:"no_loss_day",        title:"Perfect Day",     desc:"Finish a day with zero lost customers",   req:0, special:"no_loss_day" },
  { id:"vip_served",         title:"VIP Treatment",   desc:"Serve 10 VIPs",                           req:10, vip:true },
];
const CHALLENGE_POOL = [
  { desc:"Serve 15 customers today",     target:15, reward:40, type:"serve" },
  { desc:"Serve 25 customers today",     target:25, reward:70, type:"serve" },
  { desc:"Clean 8 stalls today",         target:8,  reward:35, type:"clean" },
  { desc:"Clean 15 stalls today",        target:15, reward:60, type:"clean" },
  { desc:"Earn $80 in fees today",       target:80, reward:30, type:"earn" },
  { desc:"Earn $150 in fees today",      target:150, reward:55, type:"earn" },
  { desc:"Lose no customers today",      target:0,  reward:50, type:"nolost" },
  { desc:"Get a 3x combo",               target:3,  reward:45, type:"combo" },
  { desc:"Serve 5 VIPs or Influencers",  target:5,  reward:65, type:"special" },
  { desc:"Keep all stalls clean for 30s",target:30, reward:55, type:"allclean" },
];
const EMPLOYEE_NAMES = ["Bob","Luna","Max","Cleo","Rex","Ivy","Finn","Nora"];

function seasonForDay(day){ const d=(day-1)%120; return d<30?0 : d<60?1 : d<90?2 : 3; }
const SEASON_NAMES = ["Spring","Summer","Autumn","Winter"];
const SEASON_SPAWN = [1.0, 1.3, 0.9, 0.7];
const SEASON_TINT  = ["rgba(217,255,217,0.08)","rgba(255,242,191,0.06)","rgba(255,204,128,0.10)","rgba(204,230,255,0.12)"];
function rushMul(p){
  if (p>0.10 && p<0.25) return 1.6;
  if (p>0.40 && p<0.55) return 1.8;
  if (p>0.70 && p<0.85) return 1.5;
  if (p>0.30 && p<0.38) return 0.6;
  if (p>0.60 && p<0.65) return 0.5;
  return 1.0;
}
function reputationTier(r){
  if (r>=4.8) return ["LEGENDARY","#ffd700"];
  if (r>=4.3) return ["PREMIUM","#bf73ff"];
  if (r>=3.5) return ["POPULAR","#4dd980"];
  if (r>=2.5) return ["AVERAGE","#80b3ff"];
  if (r>=1.5) return ["STRUGGLING","#ffa633"];
  return ["INFAMOUS","#e64040"];
}

// ---------------------------------------------------------------- audio
let AC = null;
function ac(){ if (!AC) { try { AC = new (window.AudioContext||window.webkitAudioContext)(); } catch(e){} } return AC; }
function beep(freq, dur, type, vol, delay){
  const a = ac(); if (!a) return;
  const t = a.currentTime + (delay||0);
  const o = a.createOscillator(), g = a.createGain();
  o.type = type||"sine"; o.frequency.value = freq;
  g.gain.setValueAtTime(vol||0.15, t);
  g.gain.exponentialRampToValueAtTime(0.001, t + dur);
  o.connect(g); g.connect(a.destination);
  o.start(t); o.stop(t + dur + 0.02);
}
function noise(dur, vol, delay){
  const a = ac(); if (!a) return;
  const t = a.currentTime + (delay||0);
  const n = a.sampleRate * dur, buf = a.createBuffer(1, n, a.sampleRate);
  const d = buf.getChannelData(0);
  for (let i=0;i<n;i++) d[i] = (Math.random()*2-1) * (1 - i/n);
  const s = a.createBufferSource(); s.buffer = buf;
  const g = a.createGain(); g.gain.value = vol||0.1;
  s.connect(g); g.connect(a.destination); s.start(t);
}
const SFX = {
  click(){ beep(660,0.05,"square",0.10); },
  confirm(){ beep(880,0.10,"sine",0.14); beep(1320,0.12,"sine",0.12,0.07); },
  coin(){ beep(1320,0.08,"sine",0.16); beep(1760,0.12,"sine",0.14,0.06); },
  error(){ beep(140,0.25,"sawtooth",0.14); },
  thud(){ beep(90,0.15,"triangle",0.2); },
  flush(){ noise(0.35,0.12); },
  scrub(){ noise(0.15,0.10); },
  step(){ beep(50,0.03,"triangle",0.05); },
  chime(){ beep(660,0.15,"sine",0.12); beep(880,0.15,"sine",0.12,0.12); beep(1320,0.2,"sine",0.12,0.24); },
};

// ---------------------------------------------------------------- helpers
const rand = Math.random;
function frange(a,b){ return a + rand()*(b-a); }
function irange(a,b){ return Math.floor(a + rand()*(b-a+1)); }
function clamp(v,a,b){ return Math.max(a, Math.min(b, v)); }
function dist2d(ax,ay,bx,by){ const dx=ax-bx, dy=ay-by; return Math.sqrt(dx*dx+dy*dy); }

// ---------------------------------------------------------------- save (UTTSave mirror)
const SAVE_KEY = "TTProgress";
function saveProgress(g){
  try {
    localStorage.setItem(SAVE_KEY, JSON.stringify({
      Cash:g.cash, Fee:g.fee, Reputation:g.reputation, Day:g.day, StallCount:g.stalls.length,
      Served:g.served, Lost:g.lost, Comfort:g.comfort, Employees:g.employees.length,
      TotalCleaned:g.totalCleaned, TotalServed:g.totalServed, TotalEarned:g.totalEarned,
      BestCombo:g.bestCombo, VIPsServed:g.vipsServed, PrestigeLevel:g.prestigeLevel,
      PrestigeBonus:g.prestigeBonus, MarketingLevel:g.marketingLevel,
      UnlockedAchievements:[...g.unlocked].join(";"),
    }));
  } catch(e){}
}
function loadSave(){
  try { const s = localStorage.getItem(SAVE_KEY); return s ? JSON.parse(s) : null; } catch(e){ return null; }
}
function clearSave(){ try { localStorage.removeItem(SAVE_KEY); } catch(e){} }

// ---------------------------------------------------------------- entities
let stallCounter = 0;
class Stall {
  constructor(x,y){
    this.x=x; this.y=y; this.index=stallCounter++;
    this.occupied=false; this.reserved=false; this.dirty=false; this.claimed=false;
    this.cleanliness=1; this.dirtLevel=0;
    this.particles = [0,1,2].map(i=>({ dx:frange(-80,80), dy:frange(-100,40), z:20+i*15 }));
  }
  get available(){ return !this.occupied && !this.reserved && !this.dirty; }
  doorPoint(){ return [this.x, this.y+170]; }
  insidePoint(){ return [this.x, this.y+20]; }
  reserve(){ this.reserved=true; }
  beginUse(){ this.reserved=false; this.occupied=true; }
  endUse(mess){
    this.occupied=false; this.reserved=false;
    this.cleanliness = clamp(this.cleanliness - frange(0.12,0.25), 0, 1);
    if (mess || this.cleanliness < 0.25) this.dirty = true;
    this.dirtLevel = 1 - this.cleanliness;
  }
  clean(){ this.dirty=false; this.cleanliness=1; this.dirtLevel=0; }
  color(){
    if (this.dirty){
      const dl = this.dirtLevel;
      return `rgb(${Math.round((0.55+dl*0.2)*255)},${Math.round(Math.max(0,(0.32-dl*0.1))*255)},${Math.round(0.12*255)})`;
    }
    if (this.occupied) return "#f59e04";
    if (this.reserved) return "#6699e6";
    return "#59d98c";
  }
}

let personId = 0;
class Person {
  constructor(x,y,color,age){
    this.id = personId++;
    this.x=x; this.y=y; this.color=color;
    this.age = age===undefined ? 2 : age;
    this.height = [92,122,150,138][clamp(this.age,0,3)];
    this.r = 8 + this.height/150*7;
    this.bobPhase = rand()*6.28;
    this.speed = 240 + rand()*90;
    this.moving = false;
    this.dead = false;
  }
  moveToward(tx,ty,dt,speedMul){
    const sp = this.speed * (speedMul||1) * dt;
    const dx = tx-this.x, dy = ty-this.y;
    const d = Math.sqrt(dx*dx+dy*dy);
    if (d <= sp){ this.x=tx; this.y=ty; this.moving=false; return true; }
    this.x += dx/d*sp; this.y += dy/d*sp;
    this.moving = true;
    return false;
  }
  bob(t){
    if (!this.moving) return 0;
    return Math.abs(Math.sin(t*14 + this.bobPhase)) * 3;
  }
}

class Customer extends Person {
  constructor(typeIndex, gm, look){
    super(EXIT[0], EXIT[1], CUSTOMER_TYPES[typeIndex].color, look.age);
    this.typeIndex = typeIndex; this.gm = gm;
    this.look = look;
    this.state = "queue";
    this.target = [0,0];
    this.waitTime = 0; this.satisfaction = 1;
    this.stall = null; this.stage = 0; this.useTimer = 0;
    const T = CUSTOMER_TYPES[typeIndex];
    if (typeIndex===6) this.speed *= 0.85;
    if (typeIndex===8) this.speed *= 0.9;
    if (this.age===3) this.speed = 170 + rand()*90;
    if (this.age===0) this.speed = 230 + rand()*90;
  }
  sendToStall(st){ this.stall=st; st.user=this; this.state="tostall"; this.stage=0; }
  giveUp(){ this.state="leaving"; this.satisfaction=0.2; }
  tick(dt, t){
    const T = CUSTOMER_TYPES[this.typeIndex];
    switch (this.state){
      case "queue":
        this.moveToward(this.target[0], this.target[1], dt);
        this.waitTime += dt;
        this.satisfaction = Math.max(0, 1 - this.waitTime / T.patience);
        if (this.waitTime > T.patience) this.gm.onCustomerGaveUp(this);
        break;
      case "tostall":
        if (!this.stall){ this.state="leaving"; break; }
        {
          const [tx,ty] = this.stage===0 ? this.stall.doorPoint() : this.stall.insidePoint();
          if (this.moveToward(tx,ty,dt)){
            if (this.stage===0) this.stage=1;
            else { this.state="using"; this.useTimer=3; this.stall.beginUse(); }
          }
        }
        break;
      case "using":
        this.useTimer -= dt;
        if (this.useTimer <= 0){
          const ev = this.gm.activeEvent;
          const messMul = ev ? ev.mess : 1;
          const mess = rand() < T.mess * messMul;
          this.stall.endUse(mess);
          this.gm.onCustomerServed(this, mess);
          this.stall = null;
          this.state = "leaving";
        }
        break;
      case "leaving":
        if (this.moveToward(EXIT[0], EXIT[1], dt)) this.dead = true;
        break;
    }
  }
}

class Employee extends Person {
  constructor(index, gm){
    super(900, -200, "#2f9e44", 2);
    this.index=index; this.gm=gm;
    this.name = EMPLOYEE_NAMES[index % EMPLOYEE_NAMES.length];
    this.x = 900; this.y = -300 + index*80;
    this.job = null; this.progress = 0;
    this.speed = 360;
    // deterministic look like TTEmployee::Init
    const look = { model:(index*3+1)%12, pal:(index*7+5)%24, age:2, acc:1 };
    this.look = look;
    this.hue = (look.pal*15) % 360;
  }
  tick(dt, t){
    const gm = this.gm;
    if (!this.job){
      this.job = gm.claimDirtyStall();
      this.progress = 0;
    }
    const homeY = -300 + this.index*80;
    const [dx,dy] = this.job ? this.job.doorPoint() : [900, homeY];
    const step = (360 + gm.comfort*30) * dt;
    const d = dist2d(this.x,this.y,dx,dy);
    if (d > step){
      this.x += (dx-this.x)/d*step; this.y += (dy-this.y)/d*step;
      this.moving = true;
    } else {
      this.x=dx; this.y=dy; this.moving=false;
    }
    if (this.job && !this.moving){
      if (!this.job.dirty){          // player cleaned it first: release stale job (fix)
        this.job.claimed=false; this.job=null; this.progress=0;
      } else {
        this.progress += dt / (2 - gm.comfort*0.15);
        if (this.progress >= 1){
          this.job.clean(); this.job.claimed=false; this.job=null; this.progress=0;
          gm.onEmployeeCleaned();
        }
      }
    }
  }
}

// ---------------------------------------------------------------- world geometry
const STALL_X0 = -750, STALL_Y = -520, STALL_DX = 300;
const QUEUE_X0 = 850, QUEUE_Y = 330, QUEUE_DX = 110;
const EXIT = [1450, 870];

// ---------------------------------------------------------------- game mode
function newGame(){
  const g = {
    started:false, over:false,
    cash:START_CASH, fee:1.5, reputation:3, day:1, dayTime:0,
    served:0, lost:0, turnedAway:0,
    comfort:0,
    stalls:[], queue:[], employees:[], customers:[],
    totalCleaned:0, totalServed:0, totalEarned:0, bestCombo:0, vipsServed:0,
    prestigeLevel:0, prestigeBonus:0,
    todayServed:0, todayCleaned:0, todayEarned:0, todayLost:0,
    supplies:1, marketingTimer:0, marketingLevel:0,
    comboCount:0, comboTimer:0,
    activeEvent:null, eventTimeLeft:0,
    activeChallenge:null, challengeProgress:0, challengeDone:false, earnRemainder:0,
    allCleanTimer:0, allCleanTriggered:false,
    unlocked:new Set(),
    notifications:[],
    message:"", messageTime:0, hintTimer:8,
    spawnTimer:2, reviewCount:0,
    statsVisible:false, prestigeArm:-1000, animTime:0,
  };
  return g;
}
let G = newGame();

function say(text){ G.message = text; G.messageTime = 4; }
function notify(text, color, dur){
  G.notifications.push({ text, color:color||"#ffffff", dur:dur||4, elapsed:0 });
  while (G.notifications.length > 5) G.notifications.shift();
}
function addReview(rating){
  rating = clamp(rating, 1, 5);
  G.reviewCount = Math.min(G.reviewCount+1, 20);
  G.reputation += (rating - G.reputation) / G.reviewCount;
  G.reputation = clamp(G.reputation, 1, 5);
}

function hireCost(){ return 120 + 60*G.employees.length; }
function upgradeCost(){ return 100*(G.comfort+1)*(G.comfort+1); }
function marketingCost(){ return MARKETING_BASE * (1+G.marketingLevel); }

function buyStall(free){
  if (G.stalls.length >= MAX_STALLS){ say("No room for more stalls."); SFX.error(); return; }
  if (!free && G.cash < STALL_PRICE){ say("Not enough cash for a new stall."); SFX.error(); return; }
  const s = new Stall(STALL_X0 + STALL_DX*G.stalls.length, STALL_Y);
  G.stalls.push(s);
  if (!free){
    G.cash -= STALL_PRICE;
    say("New stall built!"); SFX.confirm(); SFX.flush();
    notify("New stall constructed!", "#4dd980");
    saveProgress(G); checkAchievements();
  }
}
function hireEmployee(free){
  if (G.employees.length >= 4){ say("The team is full."); return; }
  if (!free && G.cash < hireCost()){ say("Not enough cash to hire a cleaner."); SFX.error(); return; }
  if (!free){
    G.cash -= hireCost();
    say("Cleaner hired! Wage is $4 per day."); SFX.confirm();
    notify("New cleaner on the team!", "#4d99ff");
  }
  const e = new Employee(G.employees.length, GM_API);
  G.employees.push(e);
  checkAchievements();
}
function upgradeComfort(){
  if (G.comfort >= 4){ say("Fully upgraded!"); return; }
  if (G.cash < upgradeCost()){ say("Not enough cash for the upgrade."); SFX.error(); return; }
  G.cash -= upgradeCost(); G.comfort++;
  say(`Comfort level ${G.comfort}: bigger tips and happier guests.`); SFX.confirm();
  notify(`Comfort upgraded to level ${G.comfort}!`, "#b366ff");
  saveProgress(G);
}
function buyMarketing(){
  if (G.marketingLevel >= MARKETING_MAX_LEVEL){ say("Marketing is fully upgraded."); SFX.error(); return; }
  const cost = marketingCost();
  if (G.cash < cost){ say("Not enough cash for marketing."); SFX.error(); return; }
  G.cash -= cost;
  G.marketingTimer = MARKETING_DURATION * (1 + 0.3*G.marketingLevel);
  G.marketingLevel++;
  say("Marketing campaign launched! Customers incoming!"); SFX.confirm();
  notify("Marketing active! More customers on the way!", "#ff6432");
  saveProgress(G);
}
function adjustFee(d){ G.fee = clamp(G.fee + d, 0.25, 20); }

function rollDailyEvent(){
  const total = EVENTS.reduce((s,e)=>s+e.weight,0);
  let pick = rand()*total, idx = 0;
  for (; idx < EVENTS.length-1; idx++){ pick -= EVENTS[idx].weight; if (pick <= 0) break; }
  const e = EVENTS[idx];
  G.activeEvent = e; G.eventTimeLeft = 25;
  G.cash += e.cash;
  G.reputation = clamp(G.reputation + e.rep, 1, 5);
  if (e.id==="supply") G.supplies = Math.max(0, G.supplies - 0.25);   // fix: shortage drains storage
  notify(`EVENT: ${e.title}`, "#ffcc33", 6);
  say(`${e.title} - ${e.desc}`);
  e.cash >= 0 ? SFX.confirm() : SFX.error();
}
function pickDailyChallenge(){
  G.activeChallenge = CHALLENGE_POOL[irange(0, CHALLENGE_POOL.length-1)];
  G.challengeProgress = 0; G.challengeDone = false; G.earnRemainder = 0;
  notify(`DAILY CHALLENGE: ${G.activeChallenge.desc}`, "#66ccff", 6);
}
function checkChallenge(type, amount){
  const ch = G.activeChallenge;
  if (!ch || G.challengeDone || ch.type !== type) return;
  if (type === "earn"){
    // fix: accumulate fractionally instead of truncating each fee
    G.earnRemainder += amount;
    const whole = Math.floor(G.earnRemainder);
    if (whole >= 1){ G.challengeProgress += whole; G.earnRemainder -= whole; }
  } else {
    G.challengeProgress += Math.round(amount);
  }
  if (G.challengeProgress >= ch.target){
    G.challengeDone = true;
    G.cash += ch.reward;
    notify(`CHALLENGE COMPLETE! +$${Math.round(ch.reward)}`, "#ffe633", 6);
    SFX.coin();
    say(`Daily challenge complete! Earned $${Math.round(ch.reward)} bonus!`);
  }
}
function registerCombo(){
  if (G.comboTimer > 0) G.comboCount++; else G.comboCount = 1;
  G.comboTimer = COMBO_WINDOW;
  if (G.comboCount > G.bestCombo) G.bestCombo = G.comboCount;
  if (G.comboCount >= 3) checkChallenge("combo", G.comboCount);   // fix: one combo suffices
  if (G.comboCount >= 2){
    const bonus = G.comboCount * 0.5;
    G.cash += bonus;
    notify(`COMBO x${G.comboCount}! +$${bonus.toFixed(1)} bonus!`, `rgb(255,${Math.round(153+G.comboCount*12)},51)`, 3);
    SFX.coin();
  }
  checkAchievements();
}
function claimDirtyStall(){
  for (const s of G.stalls) if (s.dirty && !s.claimed){ s.claimed=true; return s; }
  return null;
}
function onStallCleaned(){
  const bonus = 0.25 * (1 + G.prestigeBonus);
  G.cash += bonus; G.totalCleaned++; G.todayCleaned++;
  SFX.confirm();
  registerCombo();
  checkChallenge("clean", 1);
  checkAchievements();
}
function onEmployeeCleaned(){
  // fix: staff cleaning counts toward stats & challenges (no combo/cash)
  G.totalCleaned++; G.todayCleaned++;
  checkChallenge("clean", 1);
  checkAchievements();
}
function onCustomerGaveUp(c){
  const i = G.queue.indexOf(c);
  if (i >= 0) G.queue.splice(i,1);
  c.giveUp();
  G.lost++; G.todayLost++;
  SFX.thud();
  addReview(1);
  say("A customer gave up waiting.");
  notify("Customer lost! Queue too long.", "#ff4d4d", 3);
}
function onCustomerServed(c, mess){
  const T = CUSTOMER_TYPES[c.typeIndex];
  G.served++; G.totalServed++; G.todayServed++;
  SFX.flush();
  // tips (entry fee is NOT event-multiplied — fix)
  let tipMul = 1;
  if (G.activeEvent) tipMul *= G.activeEvent.tip;
  tipMul *= (1 + G.prestigeBonus);
  tipMul *= T.satBonus;
  if (G.supplies < 0.3) tipMul *= 0.5;
  if (rand() < T.tip){
    const tip = G.fee * frange(0.5,1.5) * (1 + 0.2*G.comfort) * tipMul;
    G.cash += tip; G.totalEarned += tip; G.todayEarned += tip;   // fix: tips count in daily earnings
    SFX.coin();
    say(`${T.name} left a $${tip.toFixed(2)} tip!`);
  }
  // rating
  let dirtyShare = 0;
  for (const s of G.stalls) if (s.dirty) dirtyShare += 1/G.stalls.length;
  let rating = 5 - (c.waitTime / T.patience)*2 - dirtyShare*2 - (mess?0.5:0) + 0.15*G.comfort;
  rating *= G.supplies > 0.5 ? 1 : 0.7 + 0.3*G.supplies/0.5;
  if (c.typeIndex === 8){
    addReview(rating * 1.5);
    notify("Influencer posted a review!", "#f266bf", 4);
  } else if (c.typeIndex === 7){
    if (dirtyShare > 0.2){
      G.reputation = Math.max(1, G.reputation - 0.5);
      notify("Health inspector found issues! Reputation lost!", "#ff3333", 5);
    } else {
      G.reputation = Math.min(5, G.reputation + 0.3);
      notify("Health inspector impressed! Bonus stars!", "#33ff4d", 5);
    }
  } else {
    addReview(rating);
  }
  if (c.typeIndex === 6) G.vipsServed++;
  checkChallenge("serve", 1);
  if (c.typeIndex === 6 || c.typeIndex === 8) checkChallenge("special", 1);
}
function checkAchievements(){
  for (const a of ACHIEVEMENTS){
    if (G.unlocked.has(a.id)) continue;
    if (a.special) continue; // "Perfect Day" is handled at day end
    let ok = false;
    if (a.id==="first_clean" || a.id==="ten_clean" || a.id==="fifty_clean") ok = G.totalCleaned >= a.req;
    else if (a.id==="hundred_served" || a.id==="fivehundred_served") ok = G.totalServed >= a.req;
    else if (a.stars) ok = G.reputation >= a.req;
    else if (a.stalls) ok = G.stalls.length >= a.req;
    else if (a.team) ok = G.employees.length >= a.req;
    else if (a.combo) ok = G.bestCombo >= a.req;
    else if (a.day) ok = G.day >= a.req;
    else if (a.vip) ok = G.vipsServed >= a.req;
    else if (a.cash) ok = G.totalEarned >= a.req;
    if (ok) unlockAchievement(a);
  }
}
function unlockAchievement(a){
  if (G.unlocked.has(a.id)) return;
  G.unlocked.add(a.id);
  notify(`ACHIEVEMENT: ${a.title} - ${a.desc}`, "#ffd700", 7);
  say(`Achievement unlocked: ${a.title}!`);
  SFX.confirm(); SFX.coin();
  saveProgress(G);
}
function startGame(){
  if (G.started) return;
  G.started = true;
  rollDailyEvent();       // fix: day 1 gets an event + challenge immediately
  pickDailyChallenge();
}
function doPrestige(){
  if (G.day < PRESTIGE_MIN_DAYS) return;
  G.prestigeLevel++;
  G.prestigeBonus = G.prestigeLevel * 0.15;
  notify(`PRESTIGE! Level ${G.prestigeLevel} - +${G.prestigeLevel*15}% income bonus!`, "#ffd700", 8);
  say(`Prestige ${G.prestigeLevel}! Permanent +${G.prestigeLevel*15}% income!`);
  SFX.confirm(); SFX.coin();
  const keepPrestige = G.prestigeLevel, keepBonus = G.prestigeBonus, keepAch = G.unlocked, keepMkt = G.marketingLevel;
  G.cash = START_CASH + 50*G.prestigeLevel;
  G.fee = 1.5; G.reputation = 3; G.day = 1; G.dayTime = 0;
  G.served = 0; G.lost = 0; G.turnedAway = 0; G.comfort = 0;
  G.totalCleaned = 0; G.totalServed = 0; G.totalEarned = 0; G.bestCombo = 0; G.vipsServed = 0;
  G.todayServed = 0; G.todayCleaned = 0; G.todayEarned = 0; G.todayLost = 0;
  G.supplies = 1; G.marketingTimer = 0;
  G.comboCount = 0; G.comboTimer = 0;
  G.allCleanTimer = 0; G.allCleanTriggered = false;
  G.earnRemainder = 0; G.activeChallenge = null; G.activeEvent = null; G.eventTimeLeft = 0;
  G.prestigeLevel = keepPrestige; G.prestigeBonus = keepBonus; G.unlocked = keepAch; G.marketingLevel = keepMkt;
  // fix: remove the actual cleaner actors (no unpaid ghost cleaners)
  G.stalls = []; G.employees = [];
  G.customers = []; G.queue = [];
  buyStall(true); buyStall(true);
  saveProgress(G);
}

// Facade handed to customers/employees — mirrors ATTGameMode's public API.
const GM_API = {
  get activeEvent(){ return G.activeEvent; },
  get comfort(){ return G.comfort; },
  onCustomerServed, onCustomerGaveUp, claimDirtyStall, onEmployeeCleaned,
};

function spawnCustomer(){
  const total = CUSTOMER_TYPES.reduce((s,t)=>s+t.weight,0);
  let pick = rand()*total, idx = 0;
  for (; idx < CUSTOMER_TYPES.length-1; idx++){ pick -= CUSTOMER_TYPES[idx].weight; if (pick <= 0) break; }
  const priceMul = 1 + 0.15*G.comfort + G.prestigeBonus;
  if (G.fee > CUSTOMER_TYPES[idx].maxPrice * priceMul){ G.turnedAway++; return; }
  if (G.queue.length >= MAX_QUEUE){ G.turnedAway++; return; }
  const ageRoll = rand();
  const age = ageRoll < 0.15 ? 0 : ageRoll < 0.35 ? 1 : ageRoll < 0.85 ? 2 : 3;
  const look = { model:irange(0,11), pal:irange(0,23), age, acc:0 };
  const c = new Customer(idx, GM_API, look);
  G.customers.push(c);
  G.queue.push(c);
}

function tick(dt){
  G.animTime += dt;
  G.messageTime -= dt;
  for (let i=G.notifications.length-1; i>=0; i--){
    G.notifications[i].elapsed += dt;
    if (G.notifications[i].elapsed >= G.notifications[i].dur) G.notifications.splice(i,1);
  }
  if (!G.started) return;

  if (G.comboTimer > 0){ G.comboTimer -= dt; if (G.comboTimer <= 0) G.comboCount = 0; }
  if (G.marketingTimer > 0) G.marketingTimer -= dt;
  if (G.activeEvent){
    G.eventTimeLeft -= dt;
    if (G.eventTimeLeft <= 0){ notify("Event ended.", "#b3b3b3", 3); G.activeEvent = null; }
  }

  // "keep all stalls clean" challenge (fix: actually tracked; needs some activity)
  if (G.stalls.length > 0){
    const allClean = G.stalls.every(s=>!s.dirty);
    if (allClean){
      G.allCleanTimer += dt;
      if (!G.allCleanTriggered && G.allCleanTimer >= 30 && G.todayServed >= 5){
        G.allCleanTriggered = true;
        checkChallenge("allclean", 30);
      }
    } else G.allCleanTimer = 0;
  }

  // day clock
  G.dayTime += dt;
  if (G.dayTime >= DAY_LENGTH){
    G.dayTime = 0; G.day++;
    const season = seasonForDay(G.day);
    const upkeep = 1.5*G.stalls.length + 4*G.employees.length + SUPPLY_COST_PER_DAY*G.stalls.length;
    G.cash -= upkeep;
    G.supplies = 1;   // fix: full morning restock, paid via upkeep
    if (G.todayLost === 0 && G.todayServed > 5 && !G.unlocked.has("no_loss_day"))
      unlockAchievement(ACHIEVEMENTS.find(a=>a.id==="no_loss_day"));
    if (G.todayLost === 0 && G.todayServed >= 5) checkChallenge("nolost", 1);   // fix: checked for real
    // fix: debt has consequences
    if (G.cash < 0){
      if (G.employees.length > 0){
        G.employees.pop();
        say("You can't pay wages - a cleaner quit!");
        notify("A cleaner quit over unpaid wages!", "#ff4d4d", 5);
      } else {
        G.reputation = Math.max(1, G.reputation - 0.2);
        say("In debt! Customers are losing trust.");
        notify("In debt! Reputation is suffering.", "#ff4d4d", 5);
      }
    }
    G.todayServed = 0; G.todayCleaned = 0; G.todayEarned = 0; G.todayLost = 0;
    G.allCleanTimer = 0; G.allCleanTriggered = false;
    say(`Day ${G.day} begins. ${SEASON_NAMES[season]}. Upkeep: $${upkeep.toFixed(2)}`);
    notify(`Day ${G.day} - ${SEASON_NAMES[season]}`, "#80ccff", 5);
    saveProgress(G);
    SFX.chime();
    rollDailyEvent();
    pickDailyChallenge();
    checkAchievements();
  }

  // hints
  G.hintTimer -= dt;
  if (G.hintTimer <= 0 && G.messageTime <= 0){
    for (const s of G.stalls){
      if (s.dirty){
        if (G.supplies < 0.2) say("Supplies running low! Restocking costs extra.");
        else if (G.employees.length > 0) say("Your cleaners are on it.");
        else say("A stall is dirty - walk up to it (WASD or click) to clean it.");
        G.hintTimer = 14;
        break;
      }
    }
  }

  // supply decay (fix: gentle)
  G.supplies = clamp(G.supplies - dt * SUPPLY_DECAY_PER_STALL * G.stalls.length, 0, 1);
  if (G.supplies < 0.1 && G.messageTime <= 0) say("Supplies almost empty! Customer satisfaction dropping!");

  // spawning (fix: 0.25s floor)
  G.spawnTimer -= dt;
  if (G.spawnTimer <= 0){
    spawnCustomer();
    let mul = SEASON_SPAWN[seasonForDay(G.day)] * rushMul(G.dayTime / DAY_LENGTH);
    if (G.activeEvent) mul *= G.activeEvent.spawn;
    if (G.marketingTimer > 0) mul *= 1.5;
    mul *= (1 + G.prestigeBonus*0.5);
    G.spawnTimer = Math.max(0.25, Math.max(1.2, 5 - G.reputation*0.7) / mul + rand()*0.5);
  }

  // assign stalls
  if (G.queue.length > 0){
    for (const s of G.stalls){
      if (s.available && G.queue.length > 0){
        const c = G.queue.shift();
        s.reserve();
        const earnedFee = G.fee * (1 + G.prestigeBonus);   // fix: no event TipMul on the fee
        G.cash += earnedFee; G.totalEarned += earnedFee; G.todayEarned += earnedFee;
        c.sendToStall(s);
        checkChallenge("earn", earnedFee);
      }
    }
  }
  G.queue.forEach((c,i)=>{ c.target = [QUEUE_X0 - QUEUE_DX*i, QUEUE_Y]; });

  // entities — every customer ticks exactly once from the master list
  for (const e of G.employees) e.tick(dt, G.animTime);
  for (const c of G.customers) c.tick(dt, G.animTime);
  for (let i=G.customers.length-1; i>=0; i--){
    const c = G.customers[i];
    if (c.dead){
      for (const s of G.stalls) if (s.user === c) s.user = null;
      G.customers.splice(i,1);
    }
  }

  playerTick(dt);
}

// ---------------------------------------------------------------- player
const player = new Person(60, 330, "#ffd700", 2);
player.speed = 520;
player.isPlayer = true;
let cleanTarget = null, cleanProgress = 0, stepTimer = 0, walkTarget = null;
const keys = {};

function playerTick(dt){
  // move speed follows comfort
  player.speed = 520 + G.comfort*40;
  let dx=0, dy=0;
  if (keys["w"]) dy -= 1;
  if (keys["s"]) dy += 1;
  if (keys["a"]) dx -= 1;
  if (keys["d"]) dx += 1;
  let moving = (dx||dy) ? true : false;
  if (!moving && walkTarget){
    const d = dist2d(player.x,player.y,walkTarget[0],walkTarget[1]);
    if (d > 40){
      const sp = player.speed*dt;
      player.x += (walkTarget[0]-player.x)/d*Math.min(sp,d);
      player.y += (walkTarget[1]-player.y)/d*Math.min(sp,d);
      moving = true;
    } else walkTarget = null;
  } else if (moving){
    walkTarget = null;
    const d = Math.sqrt(dx*dx+dy*dy);
    player.x += dx/d * player.speed * dt;
    player.y += dy/d * player.speed * dt;
  }
  player.moving = moving;
  player.x = clamp(player.x, -1080, 1480);
  player.y = clamp(player.y, -720, 1020);

  if (moving){
    stepTimer += dt;
    if (stepTimer > 0.4){ SFX.step(); stepTimer = 0; }
  } else stepTimer = 0.35;

  // nearest dirty stall within reach
  let best = null, bestDist = 650;
  for (const s of G.stalls){
    if (!s.dirty) continue;
    const d = dist2d(s.x, s.y, player.x, player.y);
    if (d < bestDist){ bestDist = d; best = s; }
  }
  const nearDirty = best !== null;
  const cleanTime = 1.5 - G.comfort*0.1;
  if (best && (keys["e"] || !moving)){
    if (cleanTarget !== best){ cleanTarget = best; cleanProgress = 0; SFX.scrub(); }
    cleanProgress += dt / cleanTime;
    if (cleanProgress >= 1){
      best.clean();
      onStallCleaned();
      cleanProgress = 0;
    }
  } else { cleanProgress = 0; cleanTarget = null; }
  window._nearDirty = nearDirty;
  window._cleanProgress = cleanProgress;
}

// ---------------------------------------------------------------- load / boot
function boot(){
  const s = loadSave();
  let stallCount = 2;
  if (s){
    G.cash = s.Cash; G.fee = s.Fee; G.reputation = s.Reputation; G.day = s.Day;
    G.served = s.Served; G.lost = s.Lost;
    G.comfort = clamp(s.Comfort||0, 0, 4);
    stallCount = clamp(s.StallCount||2, 2, MAX_STALLS);
    G.totalCleaned = s.TotalCleaned||0; G.totalServed = s.TotalServed||0; G.totalEarned = s.TotalEarned||0;
    G.bestCombo = s.BestCombo||0; G.vipsServed = s.VIPsServed||0;
    G.prestigeLevel = s.PrestigeLevel||0; G.prestigeBonus = s.PrestigeBonus||0;
    G.marketingLevel = s.MarketingLevel||0;
    if (s.UnlockedAchievements) (s.UnlockedAchievements.split(";")||[]).forEach(id=>{ if(id) G.unlocked.add(id); });
    say(`Welcome back! Day ${G.day} - ${SEASON_NAMES[seasonForDay(G.day)]}`);   // fix: season from saved day
    const n = clamp(s.Employees||0, 0, 4);
    for (let i=0;i<n;i++) hireEmployee(true);   // fix: hire after stats/achievements are restored
  } else {
    say("Welcome to Toilet Tycoon! Keep stalls clean and customers happy.");
  }
  for (let i=0;i<stallCount;i++) buyStall(true);
  checkAchievements();
  G.customers = [];
}
boot();

// ---------------------------------------------------------------- camera
const canvas = document.getElementById("game");
const ctx = canvas.getContext("2d");
const W = 1600, H = 900;
const MINX = -1250, MAXX = 1550, MINY = -900, MAXY = 1180;
const S = Math.min(W/(MAXX-MINX), H/(MAXY-MINY));
const OFFX = (W - (MAXX-MINX)*S)/2, OFFY = (H - (MAXY-MINY)*S)/2;
function wx(x){ return OFFX + (x-MINX)*S; }
function wy(y){ return OFFY + (y-MINY)*S; }
function sx2wx(px){ return (px-OFFX)/S + MINX; }
function sy2wy(py){ return (py-OFFY)/S + MINY; }

// ---------------------------------------------------------------- render: world
function drawWorld(t){
  // grass
  ctx.fillStyle = "#5ab83f";
  ctx.fillRect(wx(MINX), wy(MINY), (MAXX-MINX)*S, (MAXY-MINY)*S);
  // road
  ctx.fillStyle = "#454b54";
  ctx.fillRect(wx(-1500), wy(1340), (3000)*S, 440*S);
  ctx.fillStyle = "#f2f2e6";
  for (let d=-9; d<=9; d++) ctx.fillRect(wx(d*180-40), wy(1555), 80*S, 8*S);
  // cars
  const carColors = ["#d94f4f","#4f7dd9","#f2c94c","#7d4fd9","#888888"];
  for (let c=0;c<5;c++){
    const cx = -900 + c*450, cy = 1470;
    ctx.fillStyle = carColors[c];
    rr(wx(cx-190), wy(cy-90), 380*S, 180*S, 30*S); ctx.fill();
    ctx.fillStyle = "rgba(255,255,255,0.5)";
    rr(wx(cx-120), wy(cy-70), 130*S, 140*S, 12*S); ctx.fill();
  }
  // sidewalk
  ctx.fillStyle = "#d1d1cc";
  ctx.fillRect(wx(-1300), wy(1080), 2600*S, 120*S);
  // slab
  ctx.fillStyle = "#ede0bd";
  ctx.fillRect(wx(-1140), wy(-780), 2280*S, 1860*S);
  // checker tiles
  for (let ix=-5; ix<=5; ix++)
    for (let iy=0; iy<9; iy++){
      ctx.fillStyle = ((ix+iy)&1) ? "#91cec7" : "#f7f0d9";
      ctx.fillRect(wx(ix*200-100), wy(-660+iy*200-100), 200*S, 200*S);
    }
  // walls (teal with cream/gold trim)
  wallH(0, -780, 2280, 90);        // north wall
  wallH(0, -735, 2260, 12, "#f5ebd1");
  wallV(-1120, 140, 1860, 90);     // west wall
  // low cut-away walls south/east
  wallH(0, 1060, 2280, 34, "#2a9ea3");
  wallV(1120, -40, 1440, 34, "#2a9ea3");
  // decor
  doormat(); sinks(); plants();
  // stalls
  for (const s of G.stalls) drawStall(s, t);
}
function rr(x,y,w,h,r){ ctx.beginPath(); ctx.moveTo(x+r,y); ctx.arcTo(x+w,y,x+w,y+h,r); ctx.arcTo(x+w,y+h,x,y+h,r); ctx.arcTo(x,y+h,x,y,r); ctx.arcTo(x,y,x+w,y,r); ctx.closePath(); }
function wallH(cx,cy,w,h,color){
  ctx.fillStyle = color || "#2a9ea3";
  ctx.fillRect(wx(cx-w/2), wy(cy-h/2), w*S, Math.max(2,h*S*1.6));
  ctx.fillStyle = "rgba(0,0,0,0.15)";
  ctx.fillRect(wx(cx-w/2), wy(cy+h/2-2), w*S, 3);
}
function wallV(cx,cy,h,w,color){
  ctx.fillStyle = color || "#2a9ea3";
  ctx.fillRect(wx(cx-w/2), wy(cy-h/2), Math.max(2,w*S*1.6), h*S);
}
function doormat(){
  ctx.fillStyle = "#8a5a2b";
  rr(wx(950), wy(820), 180*S, 100*S, 8*S); ctx.fill();
}
function sinks(){
  for (let i=0;i<4;i++){
    const y = -380 + i*200;
    ctx.fillStyle = "#e8e8e8";
    rr(wx(-1115), wy(y-45), 60*S, 90*S, 8*S); ctx.fill();
    ctx.fillStyle = "#bfe3ea";
    ctx.beginPath(); ctx.ellipse(wx(-1085), wy(y), 18*S, 26*S, 0, 0, 6.29); ctx.fill();
    ctx.fillStyle = "#ffd95e";
    ctx.fillRect(wx(-1122), wy(y-60), 70*S, 4);
  }
}
function plants(){
  const pts = [[-1040,980],[-1040,-700],[1040,-700],[-1040,520],[-1040,680],[-1040,840],[1020,640]];
  for (const [x,y] of pts){
    ctx.fillStyle = "#a0522d";
    ctx.beginPath(); ctx.ellipse(wx(x), wy(y), 20*S, 20*S, 0, 0, 6.29); ctx.fill();
    ctx.fillStyle = "#3e8e41";
    ctx.beginPath(); ctx.ellipse(wx(x), wy(y-30), 34*S, 40*S, 0, 0, 6.29); ctx.fill();
  }
}
function drawStall(s, t){
  const x = wx(s.x-120), y = wy(s.y-130), w = 240*S, h = 260*S;
  // floor tinted by state
  ctx.fillStyle = s.color();
  ctx.fillRect(x, y, w, h);
  // walls (back + sides)
  ctx.fillStyle = "#ede0b3";
  ctx.fillRect(x, y, w, 10*S);
  ctx.fillRect(x, y, 8*S, h);
  ctx.fillRect(x+w-8*S, y, 8*S, h);
  // toilet
  const [ix,iy] = s.insidePoint();
  ctx.fillStyle = "#f5f5f5";
  ctx.beginPath(); ctx.ellipse(wx(ix), wy(iy+20), 22*S, 30*S, 0, 0, 6.29); ctx.fill();
  ctx.fillStyle = "#dddddd";
  ctx.beginPath(); ctx.ellipse(wx(ix), wy(iy+24), 14*S, 20*S, 0, 0, 6.29); ctx.fill();
  // dirt particles
  if (s.dirty){
    const n = Math.ceil(s.dirtLevel*3);
    ctx.fillStyle = "#7a4a1a";
    for (let i=0;i<n && i<s.particles.length;i++){
      const p = s.particles[i];
      ctx.beginPath(); ctx.arc(wx(s.x+p.dx), wy(s.y+p.dy), 7*S, 0, 6.29); ctx.fill();
    }
  }
  // index tag
  ctx.fillStyle = "rgba(0,0,0,0.35)";
  ctx.font = "12px sans-serif";
  ctx.textAlign = "left";
  ctx.fillText(String(s.index+1), x+4, y+16);
}
function drawPerson(p, t){
  const bob = p.bob(t);
  const px = wx(p.x), py = wy(p.y) - bob*S;
  const r = p.r*S;
  let body = p.color;
  if (p.hue !== undefined) body = `hsl(${p.hue},55%,55%)`;
  // shadow
  ctx.fillStyle = "rgba(0,0,0,0.18)";
  ctx.beginPath(); ctx.ellipse(wx(p.x), wy(p.y)+r*0.5, r*0.9, r*0.4, 0, 0, 6.29); ctx.fill();
  // body
  ctx.fillStyle = body;
  ctx.beginPath(); ctx.arc(px, py, r, 0, 6.29); ctx.fill();
  // head
  ctx.fillStyle = "#ecc39c";
  ctx.beginPath(); ctx.arc(px, py - r*1.15, r*0.72, 0, 6.29); ctx.fill();
  // hair / cap
  if (p.look && p.look.acc === 1){ // cap
    ctx.fillStyle = `hsl(${(p.look.pal*47)%360},70%,45%)`;
    ctx.beginPath(); ctx.arc(px, py - r*1.35, r*0.62, Math.PI, 0); ctx.fill();
  } else {
    ctx.fillStyle = `hsl(${p.look ? (p.look.pal*23)%360 : 30},60%,30%)`;
    ctx.beginPath(); ctx.arc(px, py - r*1.3, r*0.6, Math.PI, 0); ctx.fill();
  }
  // player ring
  if (p.isPlayer){
    ctx.strokeStyle = "#ffffff";
    ctx.lineWidth = 2;
    ctx.beginPath(); ctx.arc(px, py, r+3, 0, 6.29); ctx.stroke();
  }
  // employee name
  if (p.name){
    ctx.fillStyle = "rgba(255,255,255,0.85)";
    ctx.font = "11px sans-serif";
    ctx.textAlign = "center";
    ctx.fillText(p.name, px, py - r*2.2);
  }
  // cleaning sparkle
  if (p.isPlayer && cleanTarget){
    ctx.strokeStyle = "rgba(255,215,0,0.8)";
    ctx.lineWidth = 2;
    ctx.beginPath(); ctx.arc(wx(cleanTarget.x), wy(cleanTarget.y), (30+cleanProgress*40)*S/2*2, 0, 6.29); ctx.stroke();
  }
}

// ---------------------------------------------------------------- render: HUD
let hitboxes = [];
function btn(label, id, x, y, w, h, enabled, tint){
  hitboxes.push({ id, x, y, w, h, enabled });
  let base = "#f7941d";
  if (tint && tint.a > 0) base = tint.css;
  else {
    if (id==="Build") base = "#34a853";
    else if (id==="Hire") base = "#2979e2";
    else if (id==="Upgrade") base = "#8e54d6";
    else if (id==="Start") base = "#34a853";
    else if (id==="Market") base = "#ff6432";
    else if (id==="Prestige") base = G.animTime - G.prestigeArm < 6 ? "#dc3c28" : "#ffd700";
    else if (id==="Stats") base = "#508cc8";
    else if (id==="FeeUp"||id==="FeeDown") base = "#b48c3c";
  }
  if (!enabled) base = "#646a76";
  ctx.fillStyle = "rgba(0,0,0,0.3)"; rr(x+3, y+5, w, h, 6); ctx.fill();
  ctx.fillStyle = base; rr(x, y, w, h, 6); ctx.fill();
  ctx.fillStyle = "rgba(255,255,255,0.22)"; rr(x+2, y+2, w-4, (h-4)*0.4, 4); ctx.fill();
  ctx.fillStyle = enabled ? "#ffffff" : "#999999";
  ctx.font = "bold 15px sans-serif"; ctx.textAlign = "center"; ctx.textBaseline = "middle";
  ctx.fillText(label, x+w/2, y+h/2);
  ctx.textBaseline = "alphabetic";
}
function text(str, x, y, px, color, align, bold){
  ctx.fillStyle = color;
  ctx.font = `${bold?"bold ":""}${px}px sans-serif`;
  ctx.textAlign = align||"left";
  ctx.fillText(str, x, y);
}

function drawHUD(t){
  hitboxes = [];
  if (!G.started){ drawTitle(t); return; }

  // status bar
  ctx.fillStyle = "rgba(20,25,35,0.94)"; ctx.fillRect(0,0,W,72);
  ctx.fillStyle = "rgba(255,180,50,0.8)"; ctx.fillRect(0,70,W,3);
  const dayProg = G.dayTime / DAY_LENGTH;
  ctx.fillStyle = "rgba(0,0,0,0.3)"; ctx.fillRect(0,68,W,5);
  const rush = rushMul(dayProg);
  ctx.fillStyle = rush>1.3 ? "#ff8c32" : rush<0.8 ? "#648cb4" : "#ffdc64";
  ctx.fillRect(0,68,W*dayProg,5);

  text(`$${Math.floor(G.cash)}`, 20, 32, 28, G.cash < 0 ? "#ff6464" : "#66ff80", "left", true);
  if (G.prestigeLevel > 0) text(`P${G.prestigeLevel} +${G.prestigeLevel*15}%`, 20, 56, 13, "#ffd700", "left", true);
  text(`Day ${G.day}`, 170, 30, 18, "#ccdaf2", "left", true);
  text(SEASON_NAMES[seasonForDay(G.day)], 170, 52, 14, "#a8e6a8");
  const [tierName, tierColor] = reputationTier(G.reputation);
  const fullStars = Math.floor(G.reputation);
  const starStr = "*".repeat(fullStars) + ".".repeat(5-fullStars);
  text(starStr, 310, 32, 22, tierColor, "left", true);
  text(`${G.reputation.toFixed(1)} - ${tierName}`, 310, 52, 14, tierColor);
  text(`Fee $${G.fee.toFixed(2)}`, 560, 30, 15, "#dcc882", "left", true);
  const qc = G.queue.length >= MAX_QUEUE-1 ? "#ff6464" : "#b4c8dc";
  text(`Queue ${G.queue.length}/${MAX_QUEUE}`, 560, 52, 13, qc);
  text(`Stalls ${G.stalls.length}/${MAX_STALLS}`, 720, 30, 15, "#b4dcb4", "left", true);
  text(`Cleaners ${G.employees.length}`, 720, 52, 13, "#8cb4ff");
  text(`Served ${G.served} | Lost ${G.lost}`, 900, 30, 14, "#a0aab4");
  if (rush > 1.2) text("RUSH HOUR!", 900, 52, 14, `rgba(255,180,50,${0.8+Math.sin(t*5)*0.2})`, "left", true);
  if (G.marketingTimer > 0) text("MARKETING ACTIVE", 1100, 30, 13, `rgba(255,140,50,${0.7+Math.sin(t*4)*0.3})`, "left", true);
  if (G.comboCount >= 2) text(`COMBO x${G.comboCount}!`, 1100, 52, 17, `rgba(255,200,50,${0.8+Math.sin(t*8)*0.2})`, "left", true);
  // supplies bar
  const sbx = W-140-20;
  ctx.fillStyle = "#28323c"; ctx.fillRect(sbx, 12, 120, 12);
  ctx.fillStyle = G.supplies>0.5 ? "#64c878" : G.supplies>0.2 ? "#dcb432" : "#dc3c3c";
  ctx.fillRect(sbx, 12, 120*G.supplies, 12);
  text("Supplies", sbx, 38, 10, "#b4b4b4");
  text(`Comfort ${G.comfort}/4`, W-200, 52, 12, "#c8a0ff");

  // event banner
  if (G.activeEvent){
    const e = G.activeEvent;
    ctx.font = "bold 17px sans-serif";
    const tw = ctx.measureText(`EVENT: ${e.title}`).width;
    const bx = W/2 - (tw+40)/2;
    ctx.fillStyle = "rgba(153,76,0,0.75)"; rr(bx, 76, tw+40, 30, 6); ctx.fill();
    ctx.fillStyle = "rgba(255,204,51,0.35)"; rr(bx, 76, tw+40, 14, 6); ctx.fill();
    text(`EVENT: ${e.title}`, bx+20, 97, 17, "#ffe680", "left", true);
    ctx.font = "12px sans-serif";
    const dw = ctx.measureText(e.desc).width;
    text(e.desc, W/2 - dw/2, 120, 12, "#ffe6b3");
  }

  // notifications
  let ny = 140;
  for (const n of G.notifications){
    ctx.font = "13px sans-serif";
    const tw = ctx.measureText(n.text).width;
    const alpha = n.elapsed < 0.3 ? n.elapsed/0.3 : n.elapsed > n.dur*0.8 ? (n.dur-n.elapsed)/(n.dur*0.2) : 1;
    ctx.globalAlpha = clamp(alpha,0,1);
    ctx.fillStyle = "rgba(13,20,31,0.85)";
    rr(12, ny-4, tw+28, 26, 5); ctx.fill();
    ctx.fillStyle = n.color;
    ctx.fillRect(12, ny-4, 3, 26);
    text(n.text, 24, ny+13, 13, n.color);
    ctx.globalAlpha = 1;
    ny += 32;
  }

  // challenge panel
  if (G.activeChallenge){
    const ch = G.activeChallenge;
    let prog = G.challengeProgress;
    if (!G.challengeDone && ch.type==="allclean") prog = Math.min(Math.floor(G.allCleanTimer), ch.target);
    let progStr, barProg;
    if (ch.target <= 0){
      if (G.challengeDone){ progStr = "COMPLETE!"; barProg = 1; }
      else { progStr = `Lost so far: ${G.todayLost}`; barProg = G.todayLost===0 ? 1 : 0.15; }
    } else {
      progStr = G.challengeDone ? "COMPLETE!" : `${Math.min(prog,ch.target)} / ${ch.target}`;
      barProg = clamp(prog/ch.target, 0, 1);
    }
    const pw = Math.max(260, ctx.measureText(ch.desc).width + 60);
    const px2 = W - pw - 16, py2 = 130;
    ctx.fillStyle = "rgba(13,26,38,0.85)"; rr(px2, py2, pw, 80, 6); ctx.fill();
    const accent = G.challengeDone ? "#32c864" : "#50b4dc";
    ctx.fillStyle = accent; ctx.fillRect(px2, py2, pw, 2); ctx.fillRect(px2, py2, 2, 80);
    text("DAILY CHALLENGE", px2+10, py2+18, 11, "#66e6ff", "left", true);
    text(ch.desc, px2+10, py2+38, 13, "#ffffff", "left", true);
    text(progStr, px2+10, py2+58, 14, G.challengeDone ? "#64ff82" : "#ffdc64", "left", true);
    text(`Reward: $${Math.round(ch.reward)}`, px2+10, py2+74, 11, "#dcc864");
    ctx.fillStyle = "#1e2833"; ctx.fillRect(px2+10, py2+74, pw-20, 4);
    ctx.fillStyle = accent; ctx.fillRect(px2+10, py2+74, (pw-20)*barProg, 4);
  }

  // stall indicators
  const n = G.stalls.length;
  let six = W/2 - (n*50 - 6)/2;
  for (const s of G.stalls){
    ctx.fillStyle = "rgba(0,0,0,0.5)"; rr(six, H-230, 44, 44, 6); ctx.fill();
    ctx.fillStyle = s.dirty ? "#b4501e" : s.occupied ? "#dca01e" : s.reserved ? "#5078c8" : "#46b464";
    rr(six+2, H-228, 40, 40, 4); ctx.fill();
    six += 50;
  }

  // cleaning bar
  if (window._nearDirty && window._cleanProgress > 0){
    const bw = 280, bx = W/2-bw/2, by = H-180;
    ctx.fillStyle = "rgba(0,0,0,0.7)"; rr(bx-4, by-28, bw+8, 56, 8); ctx.fill();
    text("SCRUBBING...", bx, by-8, 15, `rgba(255,217,77,${0.7+Math.sin(t*6)*0.3})`, "left", true);
    ctx.fillStyle = "rgba(26,26,38,0.8)"; ctx.fillRect(bx, by, bw, 20);
    ctx.fillStyle = "#ffd94d"; ctx.fillRect(bx, by, bw*window._cleanProgress, 20);
    text(`${Math.floor(window._cleanProgress*100)}%`, W/2, by+15, 12, "#ffffff", "center", true);
  }

  // message bubble
  if (G.messageTime > 0){
    ctx.font = "15px sans-serif";
    const mw = ctx.measureText(G.message).width;
    const fade = G.messageTime < 1 ? G.messageTime : 1;
    ctx.globalAlpha = fade;
    ctx.fillStyle = "rgba(0,0,0,0.65)"; rr(12, H-270, mw+28, 34, 6); ctx.fill();
    ctx.fillStyle = "rgba(51,128,204,0.3)"; ctx.fillRect(12, H-270, mw+28, 2);
    text(G.message, 24, H-248, 15, "#ffffff");
    ctx.globalAlpha = 1;
  }

  drawActionBar();
  if (G.statsVisible) drawStatsPanel();
}

function drawActionBar(){
  const barH = 80, by = H - barH - 10;
  ctx.fillStyle = "rgba(5,8,15,0.9)"; ctx.fillRect(0, by-6, W, barH+16);
  ctx.fillStyle = "rgba(255,180,50,0.47)"; ctx.fillRect(0, by-6, W, 2);
  const gap = 8, num = 7, bw = Math.min(180, (W - (num+1)*gap)/num), bh = 58, bx0 = gap, byy = by+4;
  let x = bx0;
  btn(`Build $${STALL_PRICE}`, "Build", x, byy, bw, bh, G.cash >= STALL_PRICE && G.stalls.length < MAX_STALLS); x += bw+gap;
  btn(`Hire $${hireCost()}`, "Hire", x, byy, bw, bh, G.cash >= hireCost() && G.employees.length < 4); x += bw+gap;
  btn(G.comfort >= 4 ? "Max comfort" : `Upgrade $${upgradeCost()}`, "Upgrade", x, byy, bw, bh, G.comfort < 4 && G.cash >= upgradeCost()); x += bw+gap;
  btn("Fee -", "FeeDown", x, byy, bw, bh, true, {a:1, css:"#a07832"}); x += bw+gap;
  btn("Fee +", "FeeUp", x, byy, bw, bh, true, {a:1, css:"#a07832"}); x += bw+gap;
  const mc = marketingCost();
  const maxed = G.marketingLevel >= MARKETING_MAX_LEVEL;
  btn(maxed ? "Ad MAX" : `Ad $${Math.round(mc)}`, "Market", x, byy, bw, bh, !maxed && G.cash >= mc && G.marketingTimer <= 0); x += bw+gap;
  if (G.day >= PRESTIGE_MIN_DAYS){
    const armed = G.animTime - G.prestigeArm < 6;
    btn(armed ? "SURE?!" : `PRESTIGE ${G.prestigeLevel+1}`, "Prestige", x, byy, bw, bh, true);
  } else {
    btn("Stats [X]", "Stats", x, byy, bw, bh, true);
  }
}

function drawStatsPanel(){
  const pw = 320, ph = 480, px2 = W-pw-20, py2 = H-ph-100;
  ctx.fillStyle = "rgba(5,10,20,0.92)"; rr(px2, py2, pw, ph, 8); ctx.fill();
  ctx.fillStyle = "rgba(80,140,200,0.7)"; ctx.fillRect(px2, py2, pw, 2);
  let ty = py2 + 30;
  text("STATISTICS  [X to close]", px2+16, ty, 18, "#50b4ff", "left", true); ty += 24;
  ctx.fillStyle = "rgba(80,140,200,0.24)"; ctx.fillRect(px2+16, ty, pw-32, 1); ty += 16;
  const stat = (label, val, color) => {
    text(label, px2+16, ty, 13, "#a0aab4");
    ctx.font = "bold 14px sans-serif";
    const vw = ctx.measureText(val).width;
    text(val, px2+pw-16-vw, ty, 14, color, "left", true);
    ty += 24;
  };
  stat("Total Served", String(G.totalServed), "#64dc96");
  stat("Total Cleaned", String(G.totalCleaned), "#96c8ff");
  stat("Total Earned", `$${Math.round(G.totalEarned)}`, "#dcc850");
  stat("Best Combo", `x${G.bestCombo}`, "#ffb432");
  stat("VIPs Served", String(G.vipsServed), "#b482ff");
  stat("Turned Away", String(G.turnedAway), "#e68282");
  stat("Prestige Level", `${G.prestigeLevel} (+${G.prestigeLevel*15}%)`, "#ffd700");
  ty += 6;
  ctx.fillStyle = "rgba(80,140,200,0.24)"; ctx.fillRect(px2+16, ty, pw-32, 1); ty += 16;
  const unlockedCount = ACHIEVEMENTS.filter(a=>G.unlocked.has(a.id)).length;
  text("ACHIEVEMENTS", px2+16, ty, 15, "#ffd700", "left", true); ty += 8;
  stat("Unlocked", `${unlockedCount} / ${ACHIEVEMENTS.length}`, "#ffd700");
  ty += 4;
  ctx.fillStyle = "rgba(80,140,200,0.24)"; ctx.fillRect(px2+16, ty, pw-32, 1); ty += 16;
  text("TODAY", px2+16, ty, 15, "#78c896", "left", true); ty += 22;
  stat("Served Today", String(G.todayServed), "#64dc96");
  stat("Earned Today", `$${Math.round(G.todayEarned)}`, "#dcc850");
  stat("Cleaned Today", String(G.todayCleaned), "#96c8ff");
  stat("Lost Today", String(G.todayLost), G.todayLost > 0 ? "#ff6464" : "#64c864");
}

function drawTitle(t){
  ctx.fillStyle = "rgba(3,5,10,0.92)"; ctx.fillRect(0,0,W,H);
  ctx.fillStyle = "rgba(13,20,38,0.3)"; ctx.fillRect(0,0,W,H*0.4);
  const pulse = 0.5 + 0.5*Math.sin(t*1.5);
  // logo circle
  ctx.fillStyle = "#2a9ea3";
  ctx.beginPath(); ctx.arc(W/2, H*0.14+60, 60+pulse*6, 0, 6.29); ctx.fill();
  ctx.fillStyle = "#f5f5f5";
  ctx.beginPath(); ctx.ellipse(W/2, H*0.14+60, 22, 30, 0, 0, 6.29); ctx.fill();
  ctx.font = "bold 64px sans-serif"; ctx.textAlign = "center";
  text("TOILET TYCOON", W/2, H*0.32+40, 64, "#edc773", "center", true);
  text("RESTROOM EMPIRE — web preview", W/2, H*0.32+80, 20, "rgba(237,199,115,0.8)", "center");
  if (G.prestigeLevel > 0)
    text(`Prestige Level ${G.prestigeLevel} - +${G.prestigeLevel*15}% Income`, W/2, H*0.32+115, 15, "#ffd700", "center", true);
  btn(G.day > 1 ? "CONTINUE" : "START GAME", "Start", W/2-140, H*0.56, 280, 68, true);
  text("WASD / Click to move | Stand by a dirty stall to scrub | E to scrub manually", W/2, H*0.56+100, 15, "rgba(255,255,255,0.55)", "center");
  text("B Build - H Hire - U Upgrade - M Ad - Fee: arrows - X Stats", W/2, H*0.56+128, 15, "rgba(255,255,255,0.45)", "center");
  const feats = ["Random events every day","Daily challenges for bonus cash","Combo system - clean fast for bonuses","Marketing campaigns","Prestige system","Seasons & rush hour"];
  feats.forEach((f,i)=>text("> "+f, W/2-200, H*0.56+165+i*24, 14, "rgba(153,178,204,0.6)"));
  if (G.day > 1) text("(Shift+R resets the saved game)", W/2, H-24, 12, "rgba(255,255,255,0.3)", "center");
}

// ---------------------------------------------------------------- input
function click(px, py){
  ac();
  // HUD buttons first
  for (const hb of hitboxes){
    if (px>=hb.x && px<=hb.x+hb.w && py>=hb.y && py<=hb.y+hb.h){
      if (!hb.enabled) return;
      handleButton(hb.id);
      return;
    }
  }
  if (G.started) walkTarget = [sx2wx(px), sy2wy(py)];
}
function handleButton(id){
  SFX.click();
  if (id==="Start") startGame();
  else if (!G.started) return;
  else if (id==="Build") buyStall();
  else if (id==="Hire") hireEmployee();
  else if (id==="Upgrade") upgradeComfort();
  else if (id==="FeeUp") adjustFee(0.25);
  else if (id==="FeeDown") adjustFee(-0.25);
  else if (id==="Market") buyMarketing();
  else if (id==="Prestige"){
    if (G.animTime - G.prestigeArm < 6){ G.prestigeArm = -1000; doPrestige(); }
    else { G.prestigeArm = G.animTime; SFX.error(); }   // fix: two-click confirm
  }
  else if (id==="Stats") G.statsVisible = !G.statsVisible;
}
canvas.addEventListener("mousedown", ev=>{
  const r = canvas.getBoundingClientRect();
  click((ev.clientX-r.left) * W/r.width, (ev.clientY-r.top) * H/r.height);
});
window.addEventListener("keydown", ev=>{
  const k = ev.key.toLowerCase();
  keys[k] = true;
  ac();
  if (!G.started){
    if (k==="enter" || k===" "){ startGame(); ev.preventDefault(); }
    return;
  }
  if (k==="b") { buyStall(); }
  else if (k==="h") { hireEmployee(); }
  else if (k==="u") { upgradeComfort(); }
  else if (k==="m") { buyMarketing(); }
  else if (k==="x") { G.statsVisible = !G.statsVisible; }
  else if (k==="arrowup") { adjustFee(0.25); ev.preventDefault(); }
  else if (k==="arrowdown") { adjustFee(-0.25); ev.preventDefault(); }
  else if (k==="r" && ev.shiftKey){ clearSave(); location.reload(); }
});
window.addEventListener("keyup", ev=>{ keys[ev.key.toLowerCase()] = false; });

// ---------------------------------------------------------------- main loop
let last = performance.now();
function frame(now){
  const dt = Math.min(0.05, (now-last)/1000);
  last = now;
  tick(dt);
  // render
  ctx.clearRect(0,0,W,H);
  drawWorld(G.animTime);
  // season tint
  ctx.fillStyle = SEASON_TINT[seasonForDay(G.day)];
  ctx.fillRect(0,0,W,H);
  // entities (sorted by y for overlap)
  const drawables = [];
  for (const e of G.employees) drawables.push(e);
  for (const c of G.customers) drawables.push(c);
  drawables.push(player);
  drawables.sort((a,b)=>a.y-b.y);
  for (const d of drawables) drawPerson(d, G.animTime);
  drawHUD(G.animTime);
  requestAnimationFrame(frame);
}
requestAnimationFrame(frame);

// Test/automation hook (harmless in the browser, used by Tools/test_webmirror.js)
if (typeof window !== "undefined") {
  window.__TT = {
    get G(){ return G; },
    tick, startGame, doPrestige, buyStall, hireEmployee, upgradeComfort, buyMarketing,
    adjustFee, checkAchievements, handleButton, loadSave, clearSave,
    saveProgress: (g)=>saveProgress(g||G),
    player: () => player,
    setKey: (k,v)=>{ keys[k]=v; },
  };
}
