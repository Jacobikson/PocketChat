# PocketChat — instrukcja dla M5Stack Cardputer

PocketChat to samodzielny czat peer-to-peer dla **M5Stack Cardputer** (klasyczny i Cardputer-Adv). Działa bez internetu i bez serwera — urządzenia rozmawiają bezpośrednio ze sobą przez ESP-NOW albo przez lokalną sieć Wi-Fi.

> **Uwaga:** całość była rozwijana i sprawdzana wyłącznie na **Cardputerze-Adv**. Klasyczny Cardputer jest obsługiwany przez ten sam obraz, ale **nie został przetestowany** — nie było takiego urządzenia pod ręką.

Ten dokument opisuje **aplikację uczestnika**. [English README](../README.md) · [README po polsku](../README_PL.md) · [Publikacja](../docs/PUBLISHING.md) · [Historia zmian](../CHANGELOG.md)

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

- **Fn** + litera włącza warstwę znaków diakrytycznych wybranego języka (np. ą, ć, ę, ł, ń, ó, ś, ź, ż; ä, ö, ü, ß; ñ; á, é, í, ó, ú; à, è, ç).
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

## Rozwiązywanie problemów

| Objaw | Sprawdź |
| --- | --- |
| Nie widzę innych urządzeń w LAN | Ta sama podsieć, izolacja klientów wyłączona, zapora/router nie blokuje UDP broadcast |
| ESP-NOW nie łączy | Ten sam kanał, urządzenia w zasięgu, ten sam region/kanał w ustawieniach |
| Transfer zrywa się | Słaby zasięg, karta FAT32, plik nie jest otwarty/zajęty |
| SHA-256 się nie zgadza | Ponów transfer — plik uszkodzony lub przerwany |
| Nie mogę wpisać polskich liter | Warstwa **Fn**, właściwy układ wejścia w ustawieniach |
| Ekran nie wraca | Naciśnij dowolny klawisz; sprawdź naładowanie baterii |

## Zgłaszanie problemów

Otwórz issue w repozytorium, podając wersję firmware, język, układ klawiatury, tryb połączenia i kroki do powtórzenia. Nie publikuj haseł Wi-Fi, kodów zaproszeń ani danych osobowych — szczegóły w [SECURITY.md](../SECURITY.md).
