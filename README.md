# Toilet Tycoon: Restroom Empire

Bygg, städa och driv ett toalettimperium. Unreal Engine 5.8 (C++), Windows.

![Toilet Tycoon](Branding/icon_512.png)

## Spelet
- Kunder köar, går till lediga båsen, betalar entré och lämnar dricks.
- Smutsiga båsen (bruna) måste städas: gå fram med WASD eller klicka/tryck på golvet.
- Bygg fler båsen, hyr städare, uppgradera komfort och justera priset.
- Rykte (1-5 stjärnor) styr hur många kunder som kommer. Spelet sparar automatiskt.
- Varje besökare har ett eget utseende (12 figurer x 24 färgpaletter x 4 åldrar x tillbehör)
  och ingen upprepas under samma dag.

## Nya funktioner i denna version

### Händelsesystem
- **Slumpmässiga dagliga event** som påverkar spelet:
  - Solig dag, regn, gatufestival, hälsokontroll, viral video, sprucket rör, leveransproblem, kändisbesök, köldknäpp, lyckodag
  - Varje event ändrar kundflöde, dricks, smuts och rykte

### Prestationssystem
- **16 prestationer** att låsa upp:
  - Städrelaterade (Squeaky Clean, Scrub Master, Hygiene Hero)
  - Kundrelaterade (Century Club, Toilet Titan)
  - Ekonomi (Money Talks, Rolling in It)
  - Rykte (Five Star Fame)
  - Byggnation (Full House, Team Leader)
  - Combo (Combo King, Combo Legend)
  - Tid (Veteran, Tycoon)
  - Special (Perfect Day, VIP Treatment)

### Combo-system
- Städa flera båsen snabbt efter varandra för **kombobonusar**
- Varje combo ger extra pengar och multiplikatoren ökar!

### Rusningstid
- **Tre rusningstoppar** under dagen (morgon, lunch, kväll)
- Tysta perioder mellan topparna
- Visas i statusfältet med "RUSH HOUR!"-indikering

### Marknadssföring
- Köp reklamkampanjer för att locka fler kunder
- Varar i 30+ sekunder per köp
- Blir effektivare ju högre marknadsföringsnivå

### Förbrukningsvaror
- **Toapapper och tvål** förbrukas över tid
- Låga förnödenheter = lägre dricks och nöjdhet
- Fylls på automatiskt varje dag (kostar extra)

### Säsongsystem
- **4 säsonger** med 30 dagars cykler: Vår, Sommar, Höst, Vinter
- Varje säsong ger olika kundflöde och visuell tint
- Sommar = flest kunder, Vinter = minst

### Dagliga utmaningar
- En ny **challenge** varje dag med cash rewards
- Olika mål: serva X kunder, städa Y bås, tjäna Z kronor, förlora inga kunder, etc.
- Framstegsindikator i HUD

### Fler kundtyper
- **12 kundtyper** (var 7 tidigare):
  - Student, Kontorsarbetare, Turist, Städfanatiker, Festprisse, Otålig, VIP
  - **Hälsinspektör** - straffar smutsiga toaletter med ryktesförlust
  - **Influencer** - recensioner påverkar rycket extra mycket
  - **Äldre** - mer tålmodiga, mindre dricks
  - **Matkritiker** - höga krav men generösa dricks
  - **Stamkund** - lojala och tipsar bra

### Ryktestier
- Infamous → Struggling → Average → Popular → Premium → **Legendary**
- Färgkodad i HUD: röd → orange → blå → grön → lila → guld

### Prestige-system
- Efter dag 20 kan du **prestiga** och börja om med permanenta bonusar:
  - +15% inkomst per prestige-nivå
  - Startbonus i kontanter
  - Alla prestationer behålls

### Förbättrad HUD
- **Professionellt statusfält** med alla viktig data
- **Notifikationssystem** med animerade popupmeddelanden
- **Eventbanner** för aktiva händelser
- **Challenge-tracker** med framstegsbar
- **Båsindikatorer** som visar status för varje bås
- **Statistikpanel** med total statistik, prestationer och dagens data
- **Säsongstint** som subtilt färgar skärmen
- **Rusningstidsindikator**
- **Combo-display** med pulserande animation
- **Förnödenhetsindikator** med färgkodning

### Förbättrade karaktärer
- Namngivna städare (Bob, Luna, Max, Cleo, etc.)
- Unika utseenden per anställd
- Idle-animationer när de väntar
- Städare blir snabbare med högre komfort
- Alla karaktärer har vertikal "bob" vid gång

## Förbättringspass (kodgranskning)

### Buggfixar
- **Kunder & städare svävade iväg**: gång-bobbingen ackumulerade varje frame
  (`AddRelativeLocation` utan reset). Nu appliceras den absolut mot den
  inpassade utgångspositionen, och städarnas kroppar hamnar rätt på golvet.
- **Hattar/kepsar/promenadkäppar följer nu huvudet** när karaktärer svajar.
- **Förnödenheter fungerade inte**: tömdes på ~33 sekunder med 6 bås och
  återfylldes bara med 0.5/dag → permanent halverad dricks. Nu töms de
  långsamt (`0.0015/s` per bås) och återfylls helt varje morgon (betalt via
  det dagliga underhållet).
- **Entréavgiften multiplicerades med eventets dricksmultiplikator** — under
  hälsoinspection (×0.0) var toaletterna gratis. Avgifter påverkas inte längre
  av events; inspection ger halva dricks i stället.
- **Reklam-knappen visade fel kostnad** (använde prestigenivån). Kostnaden
  växer med reklamnivån, som nu är taktad på nivå 5.
- **Alla dagliga utmaningar går nu att klara**: "Förlora inga kunder" och
  "Håll alla bås rena 30 s" hade ingen kod som checkade dem. "Få en 3x-combo"
  kräver nu bara EN 3x-combo (inte tre). "Tjäna $X i avgifter" ackumulerar
  örhört i stället för att trunkera varje avgift till heltal.
- **Prestige kräver bekräftelse** (klicka två gången) — ett enkla klick
  raderade tidigare hela svaret. Prestige rensar nu också bort de gamla
  städarna (de blev "spöken" som städade gratis) och nollställer allt tillstånd.
- **Laddning**: säsongen sätts rätt utifrån sparad dag, prestationer laddas
  före de anställda (ingen falsk "Team Leader"-popup vid varje laddning).
- **Dag 1 har nu event + daglig utmaning** direkt vid start.
- **Personalstädning räknas** i statistik och städ-utmaningar (utan combo/cash).
- **X-tangenten** växlar statistikpanelen (knappen lovade nyckeln men den var
  inte bunden).
- **"Tjänade idag" inkluderar dricks**; "Turned Away" visas i statistiken.
- **Spawn-taken 0.25 s** — staplade multiplikatorer (viral + rusning + reklam)
  kan inte längre översvämma kön.
- **Skulder har konsekvenser**: går man i minus slutar betalningen — då slutar
  en städare, annars tappas rykte varje dag.

### Verktyg
- `Tools/sim_balance.py` — logiksimulering som verifierar balansen
  (förnödenheter, ekonomi, spawn) utan att starta Unreal Editor.

## Styrning
| Handling | Tangent / touch |
|---|---|
| Gå | WASD, eller klicka/tryck på golvet |
| Städa | Stå vid ett brunt bås (automatiskt) |
| Bygga | B-tangent eller knappen |
| Hyra | H-tangent eller knappen |
| Uppgradera | U-tangent eller knappen |
| Marknadsföra | M-tangent eller knappen |
| Pris +/- | Upp/Ned-piltangenter eller knappar |

## Bygga
Kräver Unreal Engine 5.8 och en C++-kompilator (Visual Studio Build Tools).
Se `PUBLISHING.md` för bygg-, paketerings- och publiceringssteg.

## Struktur
- `Source/ToiletTycoon/` spelkod (C++)
  - `TTTypes.h` - Datatyper, event, prestationer, säsonger
  - `TTGameMode.h/cpp` - Huvudspellogik med alla system
  - `TTCustomer.h/cpp` - Kundbeteende med 12 typer
  - `TTEmployee.h/cpp` - Anställda med namn och personlighet
  - `TTStall.h/cpp` - Bås med visuella dirt-indikatorer
  - `TTPlayer.h/cpp` - Spelarkaraktär med tangentbordsgenvägar
  - `TTHUD.h/cpp` - Komplett UI med notifikationer, statistik, event
  - `TTSave.h` - Sparning med alla nya datafält
- `Content/` importerade 3D-modeller, texturer och ljud
- `Tools/` skript för import av modeller/ljud, färgpaletter, musik och speltest
- `Branding/` logga och ikon

## Licens och tillgångar
Spelkoden och den egenproducerade musiken/ljudeffekterna tillhör nRn World, alla rättigheter förbehållna.
Tredjepartstillgångar (alla CC0) finns förtecknade i `CREDITS.md`.
