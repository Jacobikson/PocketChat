# PocketChat dla M5Stack Cardputer

PocketChat to samodzielny czat peer-to-peer dla **M5Stack Cardputer** — zarówno klasycznego, jak i Cardputer-Adv. To repozytorium buduje i udostępnia **aplikację uczestnika**.

[Instrukcja po polsku](docs/INSTRUKCJA-PL.md) · [English README](README.md) · [Instrukcja publikacji](docs/PUBLISHING.md) · [Historia zmian](CHANGELOG.md)

## Funkcje

- Czat ESP-NOW oraz Wi-Fi LAN przez UDP broadcast; bez internetu i centralnego serwera.
- Trzy pokoje publiczne (`OGOLNY 1–3`) i pokoje prywatne z kodem zaproszenia oraz szyfrowaniem AES-GCM.
- Język interfejsu do wyboru: English (domyślny), Polski, Deutsch, Español, Français.
- Układ wejścia do wyboru: US QWERTY, PL Programisty, DE QWERTZ, ES QWERTY, FR AZERTY. Przytrzymaj **Fn** i naciśnij literę, aby użyć warstwy znaków diakrytycznych opisanej w instrukcji.
- Nick, siedem motywów, przewijanie historii, zapisane sieci Wi-Fi i asynchroniczne skanowanie.
- Ekran **O programie** (Ustawienia → `0`): autor, repozytorium, wersja, licencja i informacja o wspieranym sprzęcie.
- Transfer Wi-Fi: przeglądanie katalogów microSD, wysyłanie pojedynczego pliku, PIN odbiorcy, zachowanie podkatalogów i kontrola SHA-256.
- Oszczędzanie baterii: po 60 sekundach podświetlenie gaśnie; dowolny klawisz wybudza ekran.

## Sprzęt i transfer

- M5Stack Cardputer oraz Cardputer-Adv (ESP32-S3). Oba modele obsługuje ten sam build `cardputer-adv`: biblioteka `M5Cardputer` wybiera sterownik klawiatury w czasie działania na podstawie `M5.getBoard()` — macierz IO na klasycznym, TCA8418 na Adv — więc osobny obraz nie jest potrzebny.
- **Klasyczny Cardputer nie jest sprawdzony.** Sprzęt deweloperski to wyłącznie Cardputer-Adv. Ścieżka kodu istnieje i jest udokumentowana, ale nikt nie uruchomił jej na klasycznym modelu. Do czasu potwierdzenia traktuj go jako niewspierany; wykryta płytka jest wypisywana na porcie szeregowym przy starcie.
- Czat Wi-Fi i transfer wymagają tej samej sieci LAN/podsieci oraz komunikacji między klientami dozwolonej przez router.
- Transfer wymaga kart FAT32 w obu urządzeniach. `/files` pozwala przeglądać katalogi i wysyłać pojedyncze pliki do 4 GiB−1 bajt. TCP w LAN **nie jest szyfrowane end-to-end**; PIN odbiorcy nie zastępuje szyfrowania.
- Układy są mapowane programowo na fizyczne klawisze Cardputera. Sprawdź wszystkie mapowania na urządzeniu przed wydaniem.

## Stan repozytorium

Źródła, konfiguracja kompilacji, CI i artefakty wydania są w repozytorium. Świeży klon buduje się przez `pio run -e cardputer-adv`, a `release/PocketChat-Cardputer-ADV.bin` to obraz app-only (1 098 752 bajtów, SHA-256 `3f815184…3608`), który przechodzi walidację ESP32-S3. Po każdej zmianie w źródłach odśwież go workflow **Refresh release artifacts**. Na fizycznym urządzeniu sprawdzono obraz 2.4.0 (interfejs, czat, wpisywanie tekstu). Nowości 2.5.0 — ekran O programie i nowe motywy — **nie były jeszcze uruchamiane na sprzęcie**, a klasyczny Cardputer nie był uruchamiany wcale. Szczegóły w [STATUS.md](STATUS.md).

Autorem PocketChat jest **Jacobikson**. Licencja MIT, © 2026.

## Kompilacja

Po zainstalowaniu PlatformIO Core:

```sh
pio run -e cardputer-adv
```

Binarium app-only dla M5Launchera powstaje w `.pio/build/cardputer-adv/firmware.bin`. `release/PocketChat-Cardputer-ADV.bin` jest obrazem aplikacji. **Nie używaj obrazu merged/full-flash jako aplikacji M5Launcher.**

## Instalacja

Skopiuj app-only `.bin` na kartę SD Cardputera, wybierz go w M5Launcher i uruchom. Na zwykłych urządzeniach używaj firmware'u uczestnika.

## Status kompilacji i testów

Firmware uczestnika kompiluje się w PlatformIO, a binarium w repo pochodzi z tego builda app-only i jest zweryfikowane jako obraz ESP32-S3. Obraz został wgrany na fizyczny Cardputer-Adv i sprawdzony w działaniu: interfejs, czat i wpisywanie tekstu, łącznie z poprawkami liter `w`/`s`/`j`/`k` oraz orientacji ekranu. Zakres testów opisuje [STATUS.md](STATUS.md). Izolacja klientów Wi-Fi w routerze może blokować wykrywanie i transfer.
