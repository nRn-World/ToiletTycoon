# Balance sanity-check for Toilet Tycoon (mirrors TTGameMode.cpp math).
# Run:  python3 Tools/sim_balance.py
#
# Verifies the 2026-12 fixes: supplies now restock fully each morning and drain
# gently (the old 0.005/s per stall drained a 6-stall shop dry in ~33 seconds
# and never recovered), and shows how the day plays out with the new tuning.
import random

DAY = 90.0
MAX_QUEUE = 8
STALL_PRICE = 80.0
START_CASH = 75.0
SUPPLY_COST_PER_DAY = 5.0
SUPPLY_DECAY_PER_STALL = 0.0015   # new tuning (was 0.005)

TYPES = [  # name, maxprice, patience, messchance, tipchance, weight
    ("Student", 2.0, 18, .15, .05, 30),
    ("Office", 3.5, 12, .08, .20, 25),
    ("Tourist", 4.5, 25, .12, .35, 20),
    ("CleanFreak", 5.0, 15, .01, .50, 12),
    ("Party", 6.0, 30, .60, .25, 10),
    ("Impatient", 3.0, 6, .10, .10, 10),
    ("VIP", 15.0, 15, .05, .90, 4),
    ("Inspector", 8.0, 8, .00, .00, 3),
    ("Influencer", 7.0, 20, .05, .60, 6),
    ("Elderly", 2.5, 35, .10, .15, 8),
    ("Critic", 10.0, 10, .02, .70, 3),
    ("Regular", 3.0, 22, .08, .30, 15),
]
TOTALW = sum(t[5] for t in TYPES)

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

def simulate(days=30, stalls_growth=True, verbose=False):
    cash = START_CASH; fee = 1.5; rep = 3.0; stalls = 2; employees = 0; comfort = 0
    supplies = 1.0; served = 0; lost = 0; turned = 0
    review_n = 0; day = 1; spawn_t = 2.0; day_t = 0.0
    stall_cleanliness = [1.0] * stalls
    stall_busy = [0.0] * stalls
    queue = []

    while day <= days:
        day_t += 0.1
        if day_t >= DAY:
            day_t = 0; day += 1
            cash -= 1.5 * stalls + 4.0 * employees + SUPPLY_COST_PER_DAY * stalls
            supplies = 1.0                       # new: full morning restock (paid via upkeep)
            if stalls_growth and cash >= STALL_PRICE and stalls < 6:
                cash -= STALL_PRICE; stalls += 1
                stall_cleanliness.append(1.0); stall_busy.append(0.0)
            if cash >= 120 + 60 * employees and employees < 4 and stalls >= 3:
                cash -= 120 + 60 * employees; employees += 1

        supplies = max(0.0, supplies - 0.1 * SUPPLY_DECAY_PER_STALL * stalls)

        spawn_t -= 0.1
        if spawn_t <= 0:
            r = random.random() * TOTALW; acc = 0; ti = len(TYPES) - 1
            for i, t in enumerate(TYPES):
                acc += t[5]
                if r <= acc: ti = i; break
            if fee > TYPES[ti][1]:
                turned += 1
            elif len(queue) >= MAX_QUEUE:
                turned += 1
            else:
                queue.append([TYPES[ti][2], 0.0, ti])
            mul = season_mul(day) * rush(day_t / DAY)
            base = max(1.2, 5 - rep * 0.7)
            spawn_t = max(0.25, base / mul + random.random() * 0.5)   # new: 0.25s floor

        for i in range(stalls):
            if stall_busy[i] <= 0 and queue:
                t = queue.pop(0)
                stall_busy[i] = 9.0
                served += 1
                cash += fee
                if random.random() < TYPES[t[2]][4] * (0.5 if supplies < 0.3 else 1.0):
                    cash += fee * random.uniform(.5, 1.5) * (1 + .2 * comfort)
                stall_cleanliness[i] -= random.uniform(.12, .25)
                if stall_cleanliness[i] < 0.25:
                    stall_cleanliness[i] = 999  # dirty until someone cleans it
        for i in range(stalls):
            stall_busy[i] = max(0.0, stall_busy[i] - 0.1)

        # one cleaner (or the player) scrubs dirty stalls ~ every 2s each
        cleaners = max(1, employees)
        dirty = [i for i in range(stalls) if stall_cleanliness[i] == 999]
        for i in dirty[:cleaners]:
            stall_cleanliness[i] = 1.0

        for q in queue[:]:
            q[1] += 0.1
            if q[1] > q[0]:
                queue.remove(q); lost += 1
                review_n = min(20, review_n + 1)
                rep += (1.0 - rep) / max(1, review_n)

        if verbose and day % 10 == 0 and day_t < 0.11:
            print(f"day {day:2d} cash {cash:7.1f} rep {rep:4.2f} stalls {stalls} emp {employees} supplies {supplies:.2f} served {served} lost {lost} turned {turned}")
    return cash, rep, served, lost, turned, supplies

print("=== SUPPLIES: old tuning (decay 0.005*stalls/s, +0.5 restock/day) ===")
for stalls in (2, 6):
    s = 1.0
    trace = []
    for d in range(1, 6):
        s = max(0.0, s - 0.005 * stalls * DAY)
        s = min(1.0, s + 0.5)
        trace.append(f"day{d}:{s:.2f}")
    print(f"  {stalls} stalls: " + " ".join(trace))
print("  -> hit 0 within days 1-3 and never recovered (tips halved, ratings x0.7 forever)")
print()
print("=== SUPPLIES: new tuning (decay 0.0015*stalls/s, full restock each morning) ===")
for stalls in (2, 6):
    s = 1.0
    lo = 1.0
    for d in range(1, 6):
        s = max(0.0, s - SUPPLY_DECAY_PER_STALL * stalls * DAY)
        lo = min(lo, s)
        s = 1.0
    print(f"  {stalls} stalls: lowest point each day = {lo:.2f} (refilled to 1.0 every morning)")
print()
print("=== 30-DAY PLAYTHROUGH (new tuning) ===")
random.seed(7)
simulate(30, verbose=True)
