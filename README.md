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

## Styrning
| Handling | Tangent / touch |
|---|---|
| Gå | WASD, eller klicka/tryck på golvet |
| Städa | Stå vid ett brunt bås (automatiskt) |
| Bygga, anställa, uppgradera, pris | Knapparna längst ner |

## Bygga
Kräver Unreal Engine 5.8 och en C++-kompilator (Visual Studio Build Tools).
Se `PUBLISHING.md` för bygg-, paketerings- och publiceringssteg.

## Struktur
- `Source/ToiletTycoon/` spelkod (C++)
- `Content/` importerade 3D-modeller, texturer och ljud
- `Tools/` skript för import av modeller/ljud, färgpaletter, musik och speltest
- `Branding/` logga och ikon

## Licens och tillgångar
Spelkoden och den egenproducerade musiken/ljudeffekterna tillhör nRn World, alla rättigheter förbehållna.
Tredjepartstillgångar (alla CC0) finns förtecknade i `CREDITS.md`.
