# PocketChat dla M5Stack Cardputer

PocketChat to samodzielny czat peer-to-peer dla **M5Stack Cardputer** — zarówno klasycznego, jak i Cardputer-Adv. To repozytorium buduje i udostępnia **aplikację uczestnika**.

> **Beta.** Bieżące wydanie, `2.6.0-beta.2`, to pre-release. Dodaje LoRa, która nie przeniosła jeszcze żadnej ramki między dwoma urządzeniami, a funkcje z 2.5.0 też nie były flashowane. Jeśli chcesz ostatni build potwierdzony na sprzęcie, weź `2.4.0`. Jak działa beta, co jest niesprawdzone i co zrobić, żeby stała się stabilna: [docs/BETA.md](docs/BETA.md) (po angielsku).

[Instrukcja po polsku](docs/INSTRUKCJA-PL.md) · [English README](README.md) · [Program beta](docs/BETA.md) · [Instrukcja publikacji](docs/PUBLISHING.md) · [Historia zmian](CHANGELOG.md)

## Funkcje

- Czat ESP-NOW oraz Wi-Fi LAN przez UDP broadcast; bez internetu i centralnego serwera.
- **Czat LoRa** z opcjonalnym modułem [M5Stack Cap LoRa-1262](https://docs.m5stack.com/en/cap/Cap_LoRa-1262) (U214): duży zasięg, bez routera i bez punktu dostępu. Te same pokoje i ten sam format wiadomości. **Nieprzetestowane na sprzęcie** — szczegóły niżej.
- Trzy pokoje publiczne (`OGOLNY 1–3`) i pokoje prywatne z kodem zaproszenia oraz szyfrowaniem AES-GCM.
- Język interfejsu do wyboru: English (domyślny), Polski, Deutsch, Español, Français.
- Układ wejścia do wyboru: US QWERTY, PL Programisty, DE QWERTZ, ES QWERTY, FR AZERTY. Układ idzie za wybranym językiem, a **Fn + litera** wpisuje znak diakrytyczny tego układu (polskie `ą`, `ć`, `ę`, `ł`, `ń`, `ó`, `ś`, `ź`, `ż`, niemieckie umlauty i `ß`, akcenty hiszpańskie i francuskie). Znaki rysuje sam program, bo czcionka panelu kończy się na ASCII.
- Nick, siedem motywów, przewijanie historii, zapisane sieci Wi-Fi i asynchroniczne skanowanie. Wszystkie ekrany rysuje jedna warstwa (`src/ui.h`): nagłówek 22 px, wyrównane wiersze, jedna karta dialogu.
- Ekran **O programie** (Ustawienia → `0`): autor, repozytorium, wersja, licencja i informacja o wspieranym sprzęcie.
- Transfer Wi-Fi: przeglądanie katalogów microSD, wysyłanie pojedynczego pliku, PIN odbiorcy, zachowanie podkatalogów i kontrola SHA-256.
- Oszczędzanie baterii: po 60 sekundach podświetlenie gaśnie; dowolny klawisz wybudza ekran.

## Ekrany

![Czat po angielsku i po polsku, motyw Daylight, ustawienia, sieć i O programie](docs/img/screens-2.6.0-beta.2.png)

Czat (angielski, polski i motyw Daylight), ustawienia, sieć i O programie. To **rendery układu** — kompilują własne funkcje rysujące firmware'u na zaślepkach hosta i zapisują bufor ekranu do PNG. Te same współrzędne, czcionka i paleta co na urządzeniu, ale nie zdjęcie panelu. Pliki odtwarza `tools/render_firmware.sh`; prawdziwy panel ma 240×135.

### Który plik wgrać

Publikowane są dwa obrazy, bo instalatory są różne:

| Instalator | Plik | Adres |
| --- | --- | --- |
| **M5Burner** / katalog M5Stack | `PocketChat-Cardputer-ADV-merged.bin` | `0x0` |
| **M5Launcher** / `esptool` | `PocketChat-Cardputer-ADV.bin` | `0x10000` |

M5Burner zapisuje jeden plik pod `0x0`, więc potrzebuje obrazu scalonego — takiego, który zawiera bootloader. Wgranie obrazu app-only pod `0x0` zostawia urządzenie bez bootloadera i nie wstanie. Tak właśnie nie udała się publikacja 2.5.0 w katalogu; naprawione w `2.6.0-beta.3`.

## Sprzęt i transfer

- Opcjonalny moduł LoRa: Cap LoRa-1262 (SX1262). Wykorzystuje te same piny SPI co gniazdo microSD (SCK/MOSI/MISO 40/14/39), ale ma własny CS na G5; karta SD zachowuje G12, więc oba urządzenia dzielą jedną magistralę. **W trybie LoRa transfer plików jest zablokowany** — ten tryb nie przeniesie pliku, a jasna odmowa jest lepsza niż transfer, który nigdy się nie kończy.
- M5Stack Cardputer oraz Cardputer-Adv (ESP32-S3). Oba modele obsługuje ten sam build `cardputer-adv`: biblioteka `M5Cardputer` wybiera sterownik klawiatury w czasie działania na podstawie `M5.getBoard()` — macierz IO na klasycznym, TCA8418 na Adv — więc osobny obraz nie jest potrzebny.
- **LoRa nie jest sprawdzona na sprzęcie.** Dostępny był jeden moduł i żadne drugie urządzenie LoRa, więc żadna ramka nie przyszła od drugiej strony. Sprawdzone: sterownik kompiluje się z przypiętym RadioLib 6.6.0, transport jest osiągalny w wersji uczestnika, a zbudowany obraz zawiera napisy pasm, kolejki i braku modułu. **Nie** sprawdzono: czy SX1262 wstaje na prawdziwym module, czy przełącznik anteny jest poprawnie załączany i czy dwa urządzenia wymienią wiadomość.
- LoRa to pasmo z limitem czasu nadawania. EU868 pozwala na **1%**, więc jedna wiadomość to około 130 ms czasu antenowego przy SF9, a radio wyśle kilka na minutę — to nie jest czat w czasie rzeczywistym. PocketChat liczy czas antenowy każdej ramki, rezerwuje go w ruchomym budżecie godzinnym i kolejkuje to, co się nie mieści; ekran czatu pokazuje głębokość kolejki i przewidywane oczekiwanie. Obecność jest spowolniona do jednej ramki na dziesięć minut z tego samego powodu.
- Pasmo to wybór prawny, nie preferencja: EU868 (domyślne, 868,1 MHz, 14 dBm) albo US915. Wybór jest zapisywany w pamięci, a aktywne pasmo widać na ekranie. **Używanie EU868 poza Europą lub US915 w Europie jest odpowiedzialnością operatora.** Moduł ma też GNSS, którego PocketChat nie używa.
- **Klasyczny Cardputer nie jest sprawdzony.** Sprzęt deweloperski to wyłącznie Cardputer-Adv. Ścieżka kodu istnieje i jest udokumentowana, ale nikt nie uruchomił jej na klasycznym modelu. Do czasu potwierdzenia traktuj go jako niewspierany; wykryta płytka jest wypisywana na porcie szeregowym przy starcie.
- Czat Wi-Fi i transfer wymagają tej samej sieci LAN/podsieci oraz komunikacji między klientami dozwolonej przez router.
- Transfer wymaga kart FAT32 w obu urządzeniach. `/files` pozwala przeglądać katalogi i wysyłać pojedyncze pliki do 4 GiB−1 bajt. TCP w LAN **nie jest szyfrowane end-to-end**; PIN odbiorcy nie zastępuje szyfrowania.
- Układy są mapowane programowo na fizyczne klawisze Cardputera. Sprawdź wszystkie mapowania na urządzeniu przed wydaniem.

## Stan repozytorium

Źródła, konfiguracja kompilacji, CI i artefakty wydania są w repozytorium. Świeży klon buduje się przez `pio run -e cardputer-adv`, a `release/PocketChat-Cardputer-ADV.bin` to obraz app-only (1 126 512 bajtów, SHA-256 `b78b03d5…4445`), który przechodzi walidację ESP32-S3 i zgłasza wersję na ekranie O programie. Po każdej zmianie w źródłach odśwież go workflow **Refresh release artifacts**. Na fizycznym urządzeniu sprawdzono obraz 2.4.0 (interfejs, czat, wpisywanie tekstu). Nowości 2.5.0 — ekran O programie i nowe motywy — oraz całe beta.2 **nie były jeszcze uruchamiane na sprzęcie**, a klasyczny Cardputer nie był uruchamiany wcale. Szczegóły w [STATUS.md](STATUS.md).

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
