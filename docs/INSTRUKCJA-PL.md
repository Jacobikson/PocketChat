# PocketChat — instrukcja dla M5Stack Cardputer

PocketChat to samodzielny czat peer-to-peer dla **M5Stack Cardputer** (klasyczny i Cardputer-Adv). Działa bez internetu i bez serwera — urządzenia rozmawiają bezpośrednio ze sobą przez ESP-NOW albo przez lokalną sieć Wi-Fi.

> **Uwaga:** całość była rozwijana i sprawdzana wyłącznie na **Cardputerze-Adv**. Klasyczny Cardputer jest obsługiwany przez ten sam obraz, ale **nie został przetestowany** — nie było takiego urządzenia pod ręką.

> **Beta:** bieżące wydanie to `2.6.0-beta.1` — pre-release z LoRa, która nie przeniosła jeszcze żadnej ramki między dwoma urządzeniami. Ostatni build potwierdzony na sprzęcie to `2.4.0`. Jak wygląda beta i co trzeba zrobić, żeby się skończyła: [BETA.md](BETA.md) (po angielsku).

Ten dokument opisuje **aplikację uczestnika**. [English README](../README.md) · [README po polsku](../README_PL.md) · [Program beta](BETA.md) · [Publikacja](PUBLISHING.md) · [Historia zmian](../CHANGELOG.md)

## Instalacja

1. Pobierz `PocketChat-Cardputer-ADV.bin` z zakładki Releases.
2. Sprawdź sumę kontrolną `SHA256SUMS.txt`.
3. Skopiuj plik na kartę microSD (FAT32) do katalogu aplikacji M5Launchera.
4. W M5Launcherze odśwież listę aplikacji i uruchom PocketChat.

Instaluj **tylko obraz aplikacji (app-only)**. Nie używaj obrazu merged/full-flash — nadpisuje bootloader i tablicę partycji.

## Pierwsze uruchomienie

1. Ustaw nick w ustawieniach.
2. Wybierz język interfejsu: English (domyślnie), Polski, Deutsch, Español, Français.
3. Wybierz układ wejścia: US QWERTY, PL Programisty, DE QWERTZ, ES QWERTY, FR AZERTY.
4. Wybierz motyw (klawisz `4` w ustawieniach): `MIDNIGHT`, `VIOLET`, `FOREST`, `EMBER`, `OCEAN`, `TERMINAL` oraz jasny `DAYLIGHT`.
5. Wybierz tryb połączenia: ESP-NOW albo Wi-Fi LAN.
6. Wejdź do pokoju publicznego `OGOLNY 1`, `OGOLNY 2` lub `OGOLNY 3`.

Klawisz `0` w ustawieniach otwiera ekran **O programie** — autor, repozytorium, wersja, licencja i informacja o obsługiwanym sprzęcie. Zamyka go **TAB** lub **ENTER**.

Aktualne skróty klawiszowe i podpowiedzi są widoczne na ekranie w danym widoku — interfejs pokazuje dostępne akcje pod listą wiadomości.

## Język i klawiatura

- **Fn** + litera wpisuje znak diakrytyczny wybranego układu (np. ą, ć, ę, ł, ń, ó, ś, ź, ż; ä, ö, ü, ß; ñ; á, é, í, ó, ú; à, è, ç).
- Układ wejścia idzie za językiem: wybranie języka polskiego ustawia `PL Programisty`. Jeśli wcześniej ustawiłeś inny układ i język był już polski, program poprawi to raz przy starcie — układ zmienisz potem ręcznie w ustawieniach (`9`).
- Znaki spoza podstawowego zestawu są rysowane własnymi glifami, więc polskie i zachodnioeuropejskie litery wyglądają poprawnie na ekranie.
- Układ DE QWERTZ i FR AZERTY zamieniają miejscami litery oraz niektóre znaki interpunkcyjne — sprawdź je na swoim urządzeniu przed wpisywaniem długich tekstów.
- Backspace usuwa cały znak UTF-8, także wielobajtowy.

## Pokoje

- **Publiczne** — `OGOLNY 1–3`, widoczne dla wszystkich uczestników w zasięgu.
- **Prywatne** — dołączasz kodem zaproszenia; wiadomości są szyfrowane AES-GCM. Kod przekazuj tylko osobom, które mają czytać rozmowę.

## Wi-Fi i ESP-NOW

- ESP-NOW nie wymaga routera; działa na krótkim dystansie i wymaga, aby urządzenia miały ten sam kanał.
- Wi-Fi LAN wymaga tej samej sieci i podsieci. Router musi dopuszczać ruch między klientami — izolacja klientów (AP/client isolation) blokuje wykrywanie i transfer.
- Zapisane sieci są pamiętane; skanowanie działa asynchronicznie, więc interfejs nie zamarza na czas skanowania.

## LoRa (Cap LoRa-1262)

Moduł LoRa pozwala rozmawiać bez routera i bez sieci Wi-Fi, na dużo większym dystansie — kosztem tempa.

**W becie 2.6.0-beta.1 ta sekcja opisuje funkcję, której nikt jeszcze nie uruchomił na dwóch urządzeniach.** Jeśli radio nie wystartuje, to jest właśnie miejsce, w którym warto zacząć — log z portu szeregowego i numer błędu z ostatniego akapitu tej sekcji mówią najwięcej.

**Montaż.** Moduł wciska się na złącze EXT 2.54-14P z tyłu Cardputera-Adv. **Najpierw przykręć antenę, potem włączaj urządzenie** — nadawanie bez anteny może trwale uszkodzić moduł. Gorące wkładanie modułu nie jest przewidziane.

**Włączenie.** Ustawienia → `7` (sieć) → `4` LoRa. Urządzenie się zrestartuje. Powrót: `1` (ESP-NOW) albo `2` (Wi-Fi LAN).

**Pasmo.** W trybie LoRa klawisz `0` przełącza pasmo i restartuje urządzenie. Domyślnie **EU868** (868,1 MHz, 14 dBm) — to właściwy wybór w Polsce. `US915` jest dla Stanów Zjednoczonych; używanie go w Europie jest niezgodne z prawem i jest Twoją odpowiedzialnością.

**Dlaczego wiadomości czekają.** Pasmo EU868 pozwala nadawać tylko przez **1% czasu**. Jedna wiadomość zajmuje około 130 ms, więc w minutę wyjdzie ich kilka, a nie kilkadziesiąt. Aplikacja liczy czas antenowy każdej ramki i kolejkuje to, co się nie mieści. Pod linią wpisywania zobaczysz np. `Queued 2/6 ~34s` — dwie wiadomości czekają, następna wyjdzie za około 34 sekundy. To nie zawieszenie, to limit prawny.

Gdy kolejka jest pełna, nowa wiadomość **nie zostanie przyjęta** — pojawi się komunikat `LoRa queue full; wait`. Nic nie ginie po cichu.

**Czego LoRa nie zrobi.** Transfer plików jest w tym trybie zablokowany — ekran `/files` powie `LoRa cannot carry files`. Przełącz na Wi-Fi LAN, żeby wysyłać pliki. Pokoje prywatne z kodami zaproszeń działają w trybie ESP-NOW i Wi-Fi; przez LoRa wysyłane są wiadomości pokojów publicznych.

**Gdy moduł nie jest wykryty.** Ekran sieci pokaże `NO CAP` / `LoRa radio absent`. Sprawdź, czy moduł jest dociśnięty, czy antena jest przykręcona, i zrestartuj urządzenie. Numer błędu inicjalizacji trafia na port szeregowy (`[LoRa] SX1262 init failed, code N`).

> **LoRa nie została sprawdzona na sprzęcie.** Dostępny był jeden moduł i żadne drugie urządzenie, więc nikt nie potwierdził, że dwie stacje faktycznie wymieniają wiadomości. Szczegóły w [STATUS.md](../STATUS.md).

## Wysyłanie plików

1. Otwórz `/files` i przejdź do katalogu na karcie microSD.
2. Wyślij **jeden plik** na raz — do 4 GiB−1 bajt.
3. Odbiorca zatwierdza transfer kodem PIN.
4. Po zakończeniu oba urządzenia porównują SHA-256 i pokazują wynik.

Uwagi:

- Karta musi być sformatowana jako FAT32 na obu urządzeniach.
- Transfer działa w sieci Wi-Fi LAN; ESP-NOW nie przenosi plików.
- Struktura podkatalogów jest zachowywana.
- **Transfer TCP w sieci LAN nie jest szyfrowany end-to-end.** PIN odbiorcy to potwierdzenie przyjęcia, nie szyfrowanie. Nie wysyłaj tą drogą danych wrażliwych w niezaufanej sieci.

## Ekran i bateria

- Po 60 sekundach bezczynności podświetlenie gaśnie.
- Dowolny klawisz wybudza ekran; nie kończy to sesji ani nie przerywa transferu.


## Który plik wgrać

| Instalator | Plik | Adres |
| --- | --- | --- |
| **M5Burner** / katalog M5Stack | `PocketChat-Cardputer-ADV-merged.bin` | `0x0` |
| **M5Launcher** (na urządzeniu) | `PocketChat-Cardputer-ADV.bin` | `0x10000` |

M5Burner zapisuje **jeden** plik pod `0x0`. Obraz app-only nie ma w sobie bootloadera ani tablicy partycji — wgrany pod `0x0` kończy się czarnym ekranem, bo procesor nie ma czego uruchomić. Dlatego do M5Burner i do katalogu M5Stack idzie plik `-merged.bin`, a `PocketChat-Cardputer-ADV.bin` zostaje dla M5Launchera i dla `esptool` pod `0x10000`.

Jeśli urządzenie już nie wstaje po wgraniu app-only pod `0x0`: wgraj obraz scalony pod `0x0` (albo dowolny działający firmware tą samą metodą) — to przywraca bootloader. Ustawienia w NVS zostaną wyczyszczone; dane na karcie SD nie.

## Rozwiązywanie problemów

| Objaw | Sprawdź |
| --- | --- |
| Nie widzę innych urządzeń w LAN | Ta sama podsieć, izolacja klientów wyłączona, zapora/router nie blokuje UDP broadcast |
| ESP-NOW nie łączy | Ten sam kanał, urządzenia w zasięgu, ten sam region/kanał w ustawieniach |
| Transfer zrywa się | Słaby zasięg, karta FAT32, plik nie jest otwarty/zajęty |
| SHA-256 się nie zgadza | Ponów transfer — plik uszkodzony lub przerwany |
| Nie mogę wpisać polskich liter | Język polski → układ `PL Programisty` (ustawienia `8`, potem `9`), potem **Fn** + litera |
| Ekran nie wraca | Naciśnij dowolny klawisz; sprawdź naładowanie baterii |

## Zgłaszanie problemów

**Wersja 2.6.0-beta.3 jest betą.** Zawiera LoRa, która nie przeniosła jeszcze żadnej ramki między dwoma urządzeniami — nikt nie widział, jak radio startuje na prawdziwej nakładce — oraz nowy interfejs i polskie znaki, których nie sprawdzono na panelu. Dlatego wydanie ma znaczek `BETA` na ekranie O programie i numer z przyrostkiem. Co jest sprawdzone, a co nie, i co zrobić, żeby beta stała się stabilna: [BETA.md](BETA.md) (po angielsku).

Zgłoszenia z bety idą do **Discussions** (zakładka w repozytorium, przypięty wątek o becie). Issue też jest w porządku, jeśli to wyraźny błąd. Do zgłoszenia dołącz: wersję firmware, język, układ klawiatury, tryb połączenia, kroki do powtórzenia, a w trybie LoRa **log z portu szeregowego** (`[PocketChat]` i `[LoRa]`, monitor 115200) — bez niego nie da się ustalić, czy radio w ogóle wystartowało. Nie publikuj haseł Wi-Fi, kodów zaproszeń ani danych osobowych — szczegóły w [SECURITY.md](../SECURITY.md).
