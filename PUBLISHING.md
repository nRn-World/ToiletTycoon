# Toilet Tycoon (Unreal 5.8) - status och publicering

## Status
Spelbar prototyp: kunder, kö, toaletter, städning, anställda, uppgraderingar, sparfunktion,
startskärm, klickbara knappar, tap-to-move. Allt är enkla former och saknar ljud.

Kod: `Source/ToiletTycoon/` (C++). Bygg: se nedan.

## Bygga och köra
Stäng alla Unreal-fönster först (Live Coding blockerar annars bygget).

    C:\UnrealEngine\UE_5.8\Engine\Build\BatchFiles\Build.bat ToiletTycoonEditor Win64 Development -Project="<sökväg>\ToiletTycoon.uproject"
    UnrealEditor.exe "<sökväg>\ToiletTycoon.uproject" -game -windowed

## Paketera Windows (Steam)
    RunUAT.bat BuildCookRun -project="<sökväg>\ToiletTycoon.uproject" -noP4 -platform=Win64 -clientconfig=Shipping -build -cook -stage -pak -archive -archivedirectory="<sökväg>\Packaged" -map=/Engine/Maps/Entry

## Steam
1. Skapa Steamworks-konto och betala app-avgiften (100 USD per spel).
2. Aktivera Online Subsystem Steam-pluginen och lägg in ditt App ID.
3. Ladda upp Packaged-mappen med SteamPipe.

## Google Play
1. Installera Android Studio, Android SDK/NDK (se Unreal-dokumentationen för 5.8) och sätt upp Android i Project Settings.
2. Utvecklarkonto (25 USD, engångsavgift). Signera med egen keystore, bygg AAB.
3. Spelet behöver riktig pekstyrning och mobilanpassad prestanda före release.

## App Store (iOS)
Kräver en Mac med Xcode och Apple Developer-konto (99 USD/år). Går inte att bygga från Windows.

## Före en betald release (inte gjort)
Riktig grafik (modeller, material, animation), ljud och musik, tutorial, fler mål och
progression, balansering, speltestning, integritetspolicy, butiksbilder och beskrivningar.
