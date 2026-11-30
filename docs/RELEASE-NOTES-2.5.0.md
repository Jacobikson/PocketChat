# PocketChat 2.5.0

Aktualizacja aplikacji uczestnika: ekran **O programie**, siedem motywów i obsługa klasycznego Cardputera.

## Co nowego

### 1. Klasyczny Cardputer

Ten sam obraz obsługuje teraz **M5Stack Cardputer** (klasyczny) i **Cardputer-Adv**. Biblioteka `M5Cardputer` sama rozpoznaje płytkę przy starcie i wybiera odpowiedni sterownik klawiatury — macierz IO na klasycznym modelu, układ TCA8418 na Adv. Dlatego nie ma osobnego pliku do pobrania: `PocketChat-Cardputer-ADV.bin` jest właściwym obrazem dla obu.

**To nie jest sprawdzone.** Cały rozwój i wszystkie testy odbywały się na Cardputerze-Adv; klasycznego modelu nie było pod ręką. Obsługa istnieje w kodzie i jest udokumentowana, ale nikt jej nie uruchomił na tym sprzęcie. Szczególnie nie wiadomo, czy:

- klasyczna klawiatura zwraca wszystkie znaki, których oczekują układy,
- skróty strzałek (`;` `.` `,` `/`) zachowują się tak samo,
- konfiguracja startowa jest właściwa dla tej płytki.

Przy starcie wykryta płytka trafia na port szeregowy (`[PocketChat] board=… adv=0/1`). Zgłoszenie z klasycznego urządzenia to jedyny sposób, żeby to potwierdzić.

### 2. Siedem motywów

Dotychczasowe `MIDNIGHT`, `VIOLET`, `FOREST` dołączają do `EMBER`, `OCEAN`, `TERMINAL` i jasnego `DAYLIGHT`. Motyw zmieniasz klawiszem `4` w ustawieniach; wybór jest zapamiętywany.

`DAYLIGHT` to pierwszy jasny motyw. Kolor tekstu stał się elementem palety, więc na jasnym tle interfejs rysuje ciemny atrament zamiast białych liter na prawie białym tle.

### 3. Ekran O programie

Ustawienia → `0`. Pokazuje autora (**Jacobikson**), adres repozytorium, wersję, licencję MIT i informację o obsługiwanym sprzęcie — w tym ostrzeżenie, że klasyczny Cardputer nie jest sprawdzony. Wszystkie napisy są przetłumaczone na pięć języków. Zamyka się klawiszem TAB lub ENTER.

## Obraz

| Pole | Wartość |
| --- | --- |
| Plik | `PocketChat-Cardputer-ADV.bin` (app-only) |
| Rozmiar | 1 098 608 bajtów |
| SHA-256 | `46d9aa5a84a68ebfb14e91ee7203c85126af24791037df4cf685b24a469d6a8b` |

Obraz zbudowany i zwalidowany przez CI (bramka aplikacji uczestnika, kontrola obrazu app-only ESP32-S3, suma i hash w `esptool image-info`). Sprawdzone w samych bajtach obrazu: zawiera napisy ekranu O programie (`Jacobikson`, `MIT License`, adres repozytorium, `2.5.0`).

**Nie był jeszcze uruchamiany na sprzęcie** — ekran O programie i nowe motywy wymagają flashowania i potwierdzenia.

> Wcześniejsze obrazy 2.5.0 miały ekran O programie nieosiągalny w wersji uczestnika (przypadek `MODE_ABOUT` wpadł do bloku administracyjnego) i ucinały część napisów. Ten obraz to naprawia; szczegóły w `CHANGELOG.md`.

## Bez zmian

Wpisywanie tekstu (w tym `w`/`s`/`j`/`k`), orientacja pozioma, przewijanie historii przez **Fn** + `;` / `.`, tryby ESP-NOW i Wi-Fi LAN, pokoje prywatne i transfer plików działają jak w 2.4.0.

## Licencja

MIT, © 2026 Jacobikson.
