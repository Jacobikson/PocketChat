# PocketChat 2.6.0-beta.3

**Poprawka po recenzji w katalogu M5Stack.** Zgłoszenie 2.5.0 odrzucono z uzasadnieniem *„the firmware you uploaded failed to boot the device"* — i recenzent miał rację: wydanie zawierało obraz, którego M5Burner nie potrafi uruchomić, bo M5Burner i M5Launcher potrzebują różnych plików. To jest tu naprawione, a pakowanie pilnuje teraz CI.

## Co było nie tak

Wydanie zawierało jeden plik, `PocketChat-Cardputer-ADV.bin` — obraz **aplikacji**. Jest zbudowany tak, by trafić pod `0x10000`, na bootloader i tablicę partycji, które już są na urządzeniu. Tak instaluje firmware M5Launcher i tak to testowano.

M5Burner robi co innego: zapisuje **jeden plik pod `0x0`** (w kodzie burner-a dosłownie `addr = '0x000'`). Wgranie mu aplikacji nie zapisuje bootloadera, tablicy partycji ani selektora OTA. Procesor patrzy pod `0x0`, nie znajduje nic do uruchomienia i ekran zostaje czarny.

Sam firmware był w porządku. Złym rodzajem pliku był ten, który kazaliśmy M5Burnerowi wgrać.

## Co jest w tym wydaniu

| Instalator | Plik | Zapis pod adres |
| --- | --- | --- |
| **M5Burner** / katalog M5Stack | `PocketChat-Cardputer-ADV-merged.bin` | `0x0` |
| **M5Launcher** / `esptool` | `PocketChat-Cardputer-ADV.bin` | `0x10000` |

Obraz scalony zawiera bootloader pod `0x0`, tablicę partycji pod `0x8000`, selektor OTA pod `0xe000` i aplikację pod `0x10000`, a luki wypełnione `0xFF`, żeby urządzenie wstało jak fabryczne. Oba pliki są w tym wydaniu i oba są w `SHA256SUMS.txt`.

W samej aplikacji zmienił się tylko ciąg wersji, więc wszystko, co dodało beta.2 — znaki diakrytyczne, które się rysują i dają wpisać, oraz przerysowany interfejs — jest tutaj bez zmian.

## Żeby to się nie powtórzyło

- `scripts/merge-flash-image.sh` buduje obraz scalony i **odmawia** wydania takiego, który nie zaczyna się od prawdziwego bootloadera ESP32-S3, nie ma tablicy partycji pod `0x8000` albo którego bajty pod `0x10000` różnią się od aplikacji, która weszła.
- `build.yml` uruchamia ten skrypt przy każdym pull requeście, więc zepsute scalanie wywala PR, a nie recenzję w katalogu trzy tygodnie później.
- `attach-release-assets.yml` sprawdza obraz scalony przed wysłaniem i odmawia publikacji wydania bez obu plików.
- `docs/PUBLISHING.md` miał tę zasadę odwrotnie — twierdził, że oba instalatory biorą obraz aplikacji, i zakazywał scalonych. Teraz mówi, który instalator chce którego pliku, z adresami, a lista kontrolna wymaga wgrania obrazu scalonego na czyste urządzenie przed wysłaniem do katalogu.

Niczego z tego nie uruchomiłem na sprzęcie, więc obraz scalony jest sprawdzony strukturalnie: prawidłowy bootloader ESP32-S3 pod `0x0`, prawidłowa tablica partycji, dokładnie te same bajty aplikacji pod `0x10000`, prawidłowa suma kontrolna i obecny ciąg wersji. **To nie to samo, co uruchomienie go na urządzeniu**, i to jest pierwsza rzecz do sprawdzenia.

## Jeśli urządzenie już nie wstaje

Cardputer wgrany obrazem app-only pod `0x0` nie ma bootloadera. Wgraj obraz scalony pod `0x0` (albo dowolny działający firmware tą samą drogą) i wróci. Ustawienia w NVS się wyczyszczą; karta microSD zostaje nietknięta.

## Czego nadal nie sprawdzono

Wszystko, czego nie sprawdziły beta.1 i beta.2, bez zmian: LoRa nie przeniosła ramki między dwoma urządzeniami, siedem motywów i ekran O programie nie były flashowane, a klasyczny Cardputer nie był uruchamiany wcale. Lista jest w `STATUS.md`.

## Licencja

MIT, © 2026 Jacobikson.
