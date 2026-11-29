# PocketChat dla M5Stack Cardputer-Adv

Samodzielny czat peer-to-peer dla M5Stack Cardputer-Adv. Bez internetu, bez serwera — urządzenia rozmawiają bezpośrednio przez ESP-NOW albo w lokalnej sieci Wi-Fi. **Wersja uczestnika.**

## Instalacja

1. Pobierz plik `PocketChat-Cardputer-ADV.bin` z sekcji **Assets** poniżej.
2. Pobierz `SHA256SUMS.txt` i sprawdź sumę kontrolną (instrukcja niżej).

Pliki są też w repozytorium w katalogu [`release/`](https://github.com/Jacobikson/PocketChat/tree/main/release), gdyby załączniki wydania były niedostępne dla Twojej sieci. Zawartość jest identyczna — binarka w `release/` to dokładnie ten sam build, który trafia do wydania.
3. Skopiuj plik na kartę microSD (FAT32) do katalogu aplikacji M5Launchera (zwykle `/apps`; jeśli go nie ma, utwórz).
4. W M5Launcherze odśwież listę aplikacji i uruchom PocketChat.

To jest obraz **app-only**. Nie instaluj obrazu merged/full-flash — nadpisuje bootloader i tablicę partycji.

## Weryfikacja pobrania

```sh
sha256sum -c SHA256SUMS.txt
```

Windows PowerShell:

```powershell
(Get-FileHash PocketChat-Cardputer-ADV.bin -Algorithm SHA256).Hash
```

Porównaj wynik z `SHA256SUMS.txt`. Zgodność sumy oznacza, że plik pobrał się w całości — nie jest to dowód, że build jest odtwarzalny bajt w bajt (obrazy ESP32 zawierają czas kompilacji i metadane toolchainu).

## Co potrafi

- Czat ESP-NOW oraz Wi-Fi LAN (UDP broadcast), bez internetu i centralnego serwera.
- Trzy pokoje publiczne `OGOLNY 1–3` oraz pokoje prywatne z kodem zaproszenia i szyfrowaniem AES-GCM.
- Interfejs w pięciu językach: English (domyślnie), Polski, Deutsch, Español, Français.
- Pięć układów klawiatury: US QWERTY, PL Programista, DE QWERTZ, ES QWERTY, FR AZERTY, z warstwą znaków diakrytycznych pod **Fn** i własnym renderingiem glifów UTF-8.
- Nick, motywy, przewijanie historii, zapisane sieci Wi-Fi, asynchroniczne skanowanie.
- Transfer plików po Wi-Fi: przeglądanie katalogów microSD, jeden plik na raz, PIN odbiorcy, zachowanie podkatalogów, kontrola SHA-256.
- Wygaszanie podświetlenia po 60 sekundach; dowolny klawisz wybudza ekran.

## Czego to wydanie nie obejmuje

Moderacji, paneli uprzywilejowanych i przekazywania kluczy pokoi prywatnych — te ścieżki nie są kompilowane do obrazu uczestnika. Urządzenie weryfikuje jedynie podpisane komunikaty systemowe kluczem publicznym.

## Wymagania i ograniczenia

- Cardputer-Adv (ESP32-S3), karta microSD FAT32 dla transferu plików.
- Wi-Fi wymaga tej samej podsieci i włączonej komunikacji klient–klient; izolacja klientów (AP isolation) blokuje wykrywanie i transfer.
- Transfer TCP w LAN **nie jest szyfrowany end-to-end**; PIN odbiorcy to potwierdzenie przyjęcia, nie szyfrowanie.
- Pliki do 4 GiB−1 bajt, pojedynczo.

## Status testów

Obraz przechodzi walidację jako obraz aplikacji ESP32-S3 (poprawny checksum i hash walidacyjny) i jest zbudowany przez CI z tych samych źródeł, które są w repozytorium.

Sprawdzone na fizycznym Cardputerze-Adv (2026-11-29): orientacja ekranu i układ interfejsu, czat, wpisywanie tekstu ze wszystkimi literami (w tym `w s j k`), nawigacja po pokojach.

Nieprzetestowane: czat między dwoma urządzeniami (ESP-NOW i Wi-Fi LAN), pokoje prywatne, transfer plików z PIN-em i sumą SHA-256, wszystkie pięć języków i układów klawiatury, warstwa akcentów **Fn**, wygaszanie i wybudzanie ekranu. Jeśli coś z tego nie działa, opisz sprzęt, tryb połączenia oraz język i układ klawiatury w zgłoszeniu.

Pełna dokumentacja, instrukcja obsługi i rozwiązywanie problemów: [docs/INSTRUKCJA-PL.md](https://github.com/Jacobikson/PocketChat/blob/main/docs/INSTRUKCJA-PL.md). Zgłaszanie błędów: [Issues](https://github.com/Jacobikson/PocketChat/issues). Bezpieczeństwo: [SECURITY.md](https://github.com/Jacobikson/PocketChat/blob/main/SECURITY.md) — nie publikuj haseł Wi-Fi, kodów zaproszeń ani danych osobowych.

Licencja MIT. Kod źródłowy: [github.com/Jacobikson/PocketChat](https://github.com/Jacobikson/PocketChat).
