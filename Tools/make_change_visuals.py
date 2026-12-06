# Visual summary of the 2026-12 improvement pass.
# Run:  python3 Tools/make_change_visuals.py
# Output: Docs/changes_charts.png + Docs/fixes_overview.png
import math, random
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.patches import FancyBboxPatch
import os

OUT = os.path.join(os.path.dirname(__file__), "..", "Docs")
os.makedirs(OUT, exist_ok=True)

RED = "#d9534f"; GREEN = "#5cb85c"; BLUE = "#4a90d9"; DARK = "#1d2330"; GOLD = "#f0ad4e"

# ---------------------------------------------------------------- simulation
DAY = 90.0; MAX_QUEUE = 8; STALL_PRICE = 80.0; START_CASH = 75.0
TYPES = [  # maxprice, patience, tipchance, weight
    (2.0, 18, .05, 30), (3.5, 12, .20, 25), (4.5, 25, .35, 20), (5.0, 15, .50, 12),
    (6.0, 30, .25, 10), (3.0, 6, .10, 10), (15.0, 15, .90, 4), (8.0, 8, .00, 3),
    (7.0, 20, .60, 6), (2.5, 35, .15, 8), (10.0, 10, .70, 3), (3.0, 22, .30, 15),
]
TOTALW = sum(t[3] for t in TYPES)

def rush(p):
    if .10 < p < .25: return 1.6
    if .40 < p < .55: return 1.8
    if .70 < p < .85: return 1.5
    if .30 < p < .38: return 0.6
    if .60 < p < .65: return 0.5
    return 1.0

def season_mul(day):
    s = (day - 1) % 120
    return 1.3 if 30 <= s < 60 else 0.7 if s >= 90 else 0.9 if s >= 60 else 1.0

def simulate(days, old, seed):
    """old=True mirrors the pre-fix tuning, old=False the fixed tuning."""
    DECAY = 0.005 if old else 0.0015
    RESTOCK = 0.5 if old else 1.0
    FLOOR = 0.0 if old else 0.25
    random.seed(seed)
    cash = START_CASH; fee = 1.5; rep = 3.0; stalls = 2; emp = 0
    supplies = 1.0; day = 1; day_t = 0.0; spawn_t = 2.0
    clean = [1.0] * stalls; busy = [0.0] * stalls; queue = []
    review_n = 0
    hist_cash = []; hist_sup = []   # sampled at END of day = what the player experiences
    while day <= days:
        day_t += 0.1
        if day_t >= DAY:
            day_t = 0
            hist_cash.append(cash); hist_sup.append(supplies)
            day += 1
            cash -= 1.5 * stalls + 4.0 * emp + 5.0 * stalls
            supplies = min(1.0, supplies + RESTOCK)
            if cash >= STALL_PRICE + 60 and stalls < 6:
                cash -= STALL_PRICE; stalls += 1; clean.append(1.0); busy.append(0.0)
            if cash >= 120 + 60 * emp + 60 and emp < 4 and stalls >= 3:
                cash -= 120 + 60 * emp; emp += 1
        supplies = max(0.0, supplies - 0.1 * DECAY * stalls)
        spawn_t -= 0.1
        if spawn_t <= 0:
            r = random.random() * TOTALW; acc = 0; ti = len(TYPES) - 1
            for i, t in enumerate(TYPES):
                acc += t[3]
                if r <= acc: ti = i; break
            if fee > TYPES[ti][0] or len(queue) >= MAX_QUEUE:
                pass
            else:
                queue.append([TYPES[ti][1], 0.0, ti])
            mul = season_mul(day) * rush(day_t / DAY)
            spawn_t = max(FLOOR, max(1.2, 5 - rep * 0.7) / mul + random.random() * 0.5)
        for i in range(stalls):
            if busy[i] <= 0 and queue:
                t = queue.pop(0); busy[i] = 9.0; cash += fee
                # tips - halved when supplies run low (old tuning lived there)
                if random.random() < TYPES[t[2]][2] * (0.5 if supplies < 0.3 else 1.0):
                    cash += fee * random.uniform(.5, 1.5)
                clean[i] -= random.uniform(.12, .25)
                if clean[i] < 0.25: clean[i] = 999
                # review like the real formula: dirty stalls + low supplies drag it down
                dirty_share = sum(1 for c in clean if c == 999) / len(clean)
                rating = (5.0 - dirty_share * 2.0 - 0.5) * (1.0 if supplies > 0.5 else 0.7 + 0.3 * supplies / 0.5)
                rating = max(1.0, min(5.0, rating))
                review_n = min(20, review_n + 1)
                rep += (rating - rep) / review_n
                rep = max(1.0, min(5.0, rep))
        for i in range(stalls):
            busy[i] = max(0.0, busy[i] - 0.1)
        dirty = [i for i in range(stalls) if clean[i] == 999]
        for i in dirty[:max(1, emp)]:
            clean[i] = 1.0
        for q in queue[:]:
            q[1] += 0.1
            if q[1] > q[0]:
                queue.remove(q)
    return hist_cash, hist_sup

# ---------------------------------------------------------------- figure 1
fig, axes = plt.subplots(2, 2, figsize=(13.5, 8.5))
fig.suptitle("Toilet Tycoon – förbättringspass i siffror", fontsize=17, fontweight="bold", color=DARK)

# A: supplies at end of day (what the player experiences), old vs new
ax = axes[0][0]
_, sup_old = simulate(14, old=True, seed=7)
_, sup_new = simulate(14, old=False, seed=7)
days_axis = range(1, 15)
ax.plot(days_axis, sup_old, "-o", color=RED, label="FÖRE: +0.5/dag återfyllnad")
ax.plot(days_axis, sup_new, "-o", color=GREEN, label="EFTER: full påfyllning varje morgon")
ax.axhline(0.3, color=GOLD, ls="--", lw=1)
ax.text(14.1, 0.3, "gräns för halverad\ndricks & betyg ×0.7", va="center", fontsize=8, color=GOLD)
ax.set_title("Förnödenheter vid dagens slut (2 bås) – kärnbalansbuggen", fontsize=11)
ax.set_xlabel("Dag"); ax.set_ylabel("Nivå 0–1"); ax.set_ylim(-0.05, 1.1)
ax.legend(fontsize=8, loc="upper right"); ax.grid(alpha=0.25)

# B: floating customers (per-frame accumulation)
ax = axes[0][1]
t_end, fps = 2.5, 60
ts = [i / fps for i in range(int(t_end * fps))]
old_z, z = 0.0, []
old_zs = []
for t in ts:
    old_z += 3 * abs(math.sin(14 * t))          # old: AddRelativeLocation each frame
    old_zs.append(old_z)
    z.append(3 * abs(math.sin(14 * t)))          # new: absolute against fitted base
ax.plot(ts, old_zs, color=RED, lw=2, label="FÖRE: ackumulerar varje frame")
ax.plot(ts, z, color=GREEN, lw=2.5, label="EFTER: fast bas + 0–3 units bob")
ax.axhline(150, color=BLUE, ls="--", lw=1)
ax.text(0.05, 160, "karaktärshöjd ≈ 150 units", fontsize=8, color=BLUE)
ax.set_title("Varför kunderna 'svävade upp i rymden'", fontsize=11)
ax.set_xlabel("Sekunder"); ax.set_ylabel("Visuell höjd över golvet (units)")
ax.legend(fontsize=8, loc="center right"); ax.grid(alpha=0.25)

# C: 30-day cash
ax = axes[1][0]
cash_old, _ = simulate(30, old=True, seed=7)
cash_new, _ = simulate(30, old=False, seed=7)
d = range(2, 32)
ax.plot(d, cash_old, "-o", color=RED, ms=3, label=f"FÖRE (dag 30: ${cash_old[-1]:.0f}, rep-driven nedåt)")
ax.plot(d, cash_new, "-o", color=GREEN, ms=3, label=f"EFTER (dag 30: ${cash_new[-1]:.0f})")
ax.axhline(0, color="k", lw=0.8)
ax.set_title("Kassan under 30 dagar (samma frö, samma tillväxtstrategi)", fontsize=11)
ax.set_xlabel("Dag"); ax.set_ylabel("Kontanter ($)")
ax.legend(fontsize=8, loc="upper left"); ax.grid(alpha=0.25)

# D: spawn flood
ax = axes[1][1]
labels = ["Rusning + viral +\nreklam + sommar", "Enbart rusning", "Inga multiplikatorer"]
muls = [1.3 * 1.8 * 2.2 * 1.5, 1.8, 1.0]
base = 1.2
old_iv = [base / m for m in muls]
new_iv = [max(0.25, base / m) for m in muls]
x = range(len(muls)); w = 0.36
b1 = ax.bar([i - w / 2 for i in x], old_iv, w, color=RED, label="FÖRE: ingen gräns")
b2 = ax.bar([i + w / 2 for i in x], new_iv, w, color=GREEN, label="EFTER: minst 0.25 s")
for i, (o, n) in enumerate(zip(old_iv, new_iv)):
    ax.text(i - w / 2, o + 0.02, f"{o:.2f}s", ha="center", fontsize=8, color=RED)
    ax.text(i + w / 2, n + 0.02, f"{n:.2f}s", ha="center", fontsize=8, color=GREEN)
ax.set_xticks(list(x)); ax.set_xticklabels(labels, fontsize=8)
ax.set_title("Spawn-intervall – staplade multiplikatorer översvämmade kön", fontsize=11)
ax.set_ylabel("Sekunder mellan kunder"); ax.set_ylim(0, 1.45)
ax.legend(fontsize=8); ax.grid(alpha=0.25, axis="y")

fig.tight_layout(rect=[0, 0, 1, 0.95])
p1 = os.path.join(OUT, "changes_charts.png")
fig.savefig(p1, dpi=110, facecolor="white")
plt.close(fig)
print("skrev", p1)

# ---------------------------------------------------------------- figure 2
fig, ax = plt.subplots(figsize=(16, 9))
ax.set_xlim(0, 16); ax.set_ylim(0, 9); ax.axis("off")
fig.patch.set_facecolor("#12161f")

ax.add_patch(FancyBboxPatch((0.35, 8.05), 15.3, 0.75, boxstyle="round,pad=0.02",
                            fc="#1d2330", ec="#f0ad4e", lw=2))
ax.text(8, 8.55, "TOILET TYCOON – FÖRBÄTTRINGSPASS", ha="center", va="center",
        fontsize=22, fontweight="bold", color="#f0ad4e")
ax.text(8, 7.85, "16 buggar hittade vid full kodgenomgång  ·  12 filer  ·  +422 / −50 rader  ·  balans verifierad med Tools/sim_balance.py",
        ha="center", fontsize=11, color="#cfd6e0")

cols = [
    ("VISUELLA BUGGAR", "#e05c5c", [
        ("Kunder svävade upp i luften", "bob ackumulerade varje frame → nu mot bas-position"),
        ("Städare stod fel & saknade bob", "visual nollställdes varje tick → placement bevaras"),
        ("Hattar/käppar följde inte huvudet", "fästa vid rot → nu fästa vid kroppen som svajar"),
    ]),
    ("BALANS", "#f0ad4e", [
        ("Förnödenheter permanent trasiga", "torrt på 33 s → mjuk avtinning + full påfyllning/dag"),
        ("Gratis toaletter vid inspection", "avgift × TipMul(0) → nu påverkas avgiften aldrig"),
        ("Reklamknappen visade fel pris", "använde prestigenivå → riktig kostnad + nivåtak 5"),
        ("Spawn-flod vid staplade bonuser", "ner till 0.1 s → tak 0.25 s"),
    ]),
    ("GAMEPLAY & SYSTEM", "#5cb85c", [
        ("2 av 10 utmaningar omöjliga", "'förlora inga' & 'allt rent 30 s' checkas nu"),
        ("3x-combo krävde TRE combos", "nu räcker EN 3x-combo"),
        ("Prestige = ett klick = borta", "dubbelklicks-bekräftelse 'SURE?!'"),
        ("Spökestädare efter prestige", "aktörerna fanns kvar → nu förstörs de"),
        ("Laddning: fel säsong & spam", "säsong från dag; achievements laddas först"),
        ("Dag 1: inget event/utmaning", "rollas nu direkt vid START"),
        ("X-tangenten var inte bunden", "Stats-panelen växlas med X som lovat"),
        ("Personalstädning räknades inte", "statistik & städ-utmaningar inkluderar städare"),
        ("Skulder var gratis", "obetalda löner → städare slutar; annars ryktesförlust"),
    ]),
]

col_w, x0 = 4.93, 0.35
rendered = []  # (label, x0px, x1px) for overlap checking
for ci, (title, color, items) in enumerate(cols):
    x = x0 + ci * (col_w + 0.15)
    n = len(items)
    box_h = 0.52 + n * 0.72
    y_top = 7.45
    ax.add_patch(FancyBboxPatch((x, y_top - box_h), col_w, box_h, boxstyle="round,pad=0.02",
                                fc="#1a1f2b", ec=color, lw=1.6))
    ax.add_patch(FancyBboxPatch((x, y_top - 0.42), col_w, 0.42, boxstyle="round,pad=0.02",
                                fc=color, ec=color, lw=1.6))
    ax.text(x + col_w / 2, y_top - 0.21, f"{title}  ({n})", ha="center", va="center",
            fontsize=12.5, fontweight="bold", color="#12161f" if color != "#e05c5c" else "white")
    yy = y_top - 0.72
    for bug, fix in items:
        t1 = ax.text(x + 0.22, yy, "•", fontsize=10, color=color, va="top")
        t2 = ax.text(x + 0.45, yy, bug, fontsize=9.6, color="#ffffff", va="top")
        t3 = ax.text(x + 0.45, yy - 0.26, "→ " + fix, fontsize=8.6, color="#9fb0c4", va="top")
        rendered.append((bug, t2, x, x + col_w))
        rendered.append((fix, t3, x, x + col_w))
        yy -= 0.72

# Verify no text crosses its column border (matplotlib wrap goes to the figure
# edge, so we keep strings short and check the real rendered extents instead).
fig.canvas.draw()
inv = ax.transData.inverted()
bad = 0
for label, t, cx0, cx1 in rendered:
    bb = t.get_window_extent(fig.canvas.get_renderer())
    (lx0, _), (lx1, _) = inv.transform([[bb.x0, bb.y0], [bb.x1, bb.y1]])
    if lx1 > cx1 - 0.05 or lx0 < cx0 - 0.05:
        print(f"  VARNING: text korsar kolumngräns: {label!r} [{lx0:.2f}..{lx1:.2f}] kolumn [{cx0:.2f}..{cx1:.2f}]")
        bad += 1
print("  kolumnkoll:", "OK - inga överlapp" if bad == 0 else f"{bad} överlapp!")

ax.text(8, 0.28, "Före → efter per punkt  ·  buggfix-commit e807521 på grenen arena/22f41466-toilettycoon",
        ha="center", fontsize=9, color="#5f6b7d")

p2 = os.path.join(OUT, "fixes_overview.png")
fig.savefig(p2, dpi=110, facecolor="#12161f", bbox_inches="tight")
plt.close(fig)
print("skrev", p2)
