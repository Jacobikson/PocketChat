# PocketChat 2.6.0-beta.2

**To beta.** Poprawia litery, których nigdy nie było w czcionce panelu, i przerysowuje cały interfejs. Transport LoRa z beta.1 jest bez zmian — nadal nie przeniósł żadnej ramki między dwoma urządzeniami.

Dlaczego to beta, co dokładnie jest niesprawdzone i co zawiera dobry raport: [docs/BETA.md](https://github.com/Jacobikson/PocketChat/blob/main/docs/BETA.md) (po angielsku). Zgłoszenia idą do [Discussions](https://github.com/Jacobikson/PocketChat/discussions) albo do Issues z szablonem błędu.

Jeśli chcesz ostatni build potwierdzony na sprzęcie, weź **2.4.0**.

![Czat po angielsku i po polsku, motyw Daylight, ustawienia, sieć i O programie](https://github.com/Jacobikson/PocketChat/raw/main/docs/img/screens-2.6.0-beta.2.png)

To rendery własnych funkcji rysujących firmware'u, nie zdjęcia panelu.

## Polskie znaki — wreszcie

Czcionka panelu nie ma nic powyżej `U+007E`. Każde `ą`, `ł`, `ż`, `ä`, `ñ` trafiało na ekran jako kratka albo `?` — stąd „polskie znaki nie działają". Usunięcie ich z interfejsu nie było opcją, więc program rysuje je sam.

- **53 złożone glify**: `ĄąĆćĘęŁłŃńÓóŚśŹźŻż`, `ÄäÖöÜüß`, `ÁáÉéÍíÚúÑñ`, `ÀàÈèÙù`, `ÂâÊêÎîÔôÛû`, `Çç`.
- Każdy to litera z czcionki panelu plus jej znak — kreska, kropka, diereza, kółko, daszek, tylda, ogonek, cedilla — umieszczony w pięciokolumnowej komórce, więc sąsiednie litery się nie sklejają.
- Znak jest rysowany **w kolorze otaczającego tekstu**. Wcześniejsze podejście dawało literze własny kolor, przez co znikała na jasnym motywie — to była ta druga część problemu, „gdy działały, to źle wyglądały".
- **Wpisywanie też działa.** Układ klawiatury idzie teraz za wybranym językiem, więc wybór polskiego ustawia `PL Programisty`. Instalacja sprzed tej zmiany — język polski, układ nadal US — jest poprawiana raz przy starcie, zamiast zostawiać użytkownika bez dostępu do `ą`.

**Fn** + litera wpisuje jej wersję z ogonkiem: `Fn`+`a` → `ą`, `Fn`+`l` → `ł`, `Fn`+`z` → `ż`, analogicznie dla niemieckiego, hiszpańskiego i francuskiego.

## Cały interfejs przerysowany

Wszystkie ekrany korzystają teraz z jednej wspólnej warstwy (`src/ui.h`) zamiast trzydziestu osobnych zestawów współrzędnych:

- Nagłówek 22 px — tytuł po lewej, żywy status po prawej, zamknięty cienką linią.
- Wiersze co 12 px, wartość wyrównana do prawej w swoim kolorze, więc lista ustawień czyta się jak tabela.
- Jedna karta dialogu — ten sam margines, pasek tytułu i stopka — dla nicku, kodu zaproszenia, hasła Wi-Fi, PIN-u i wyboru z listy.
- Długi tekst jest **skracany z wielokropkiem na zmierzonej szerokości**, zamiast wychodzić za ekran; kilka etykiet, które wcześniej urywały się w połowie, teraz się mieści.
- Linia podpowiedzi mówi, co robią klawisze na tym ekranie, i wprost ostrzega, gdy klawisz jest niedostępny (`LoRa nie przenosi plików`).
- Kolor akcentu znaczy wszędzie to samo: twoje albo aktywne. Zielony/bursztynowy/czerwony to ok/ostrzeżenie/błąd, a każdy z siedmiu motywów ma własne odcienie — zieleń czytelna na Midnight jest niewidoczna na Daylight.

W ustawieniach zostaje siedem wierszy, a `8` język, `9` klawiatura i `0` o programie przenoszą się do linii podpowiedzi — nadal działają, ekran tylko mówi, gdzie ich szukać.

## Testy bez sprzętu

Razem ze źródłami idą dwa narzędzia hostowe, uruchamiane w CI, bo taki błąd jest niewidoczny dla kompilatora:

- `tools/test_glyphs.sh` — wszystkie 53 glify istnieją, mieszczą się w pięciu kolumnach, są rysowane w kolorze, który dostały, i przesuwają kursor o dokładnie 6 px.
- `tools/render_firmware.sh` — kompiluje prawdziwe `src/main.cpp` i `src/lora.cpp` na zaślepkach z `tools/stubs/` i zapisuje po jednym PNG na ekran, także polskie warianty, więc układ można obejrzeć bez urządzenia.
- `tools/gen_glyphs.py --check` — kończy się błędem, jeśli `src/glyphs.h` rozjedzie się z tabelą, z której jest generowany.

## Czego nie sprawdzono

Nowy interfejs i znaki diakrytyczne **nie były uruchamiane na sprzęcie**. Sprawdzają je powyższe testy, kompilacja prawdziwych źródeł na hoście i obejrzenie każdego wyrenderowanego ekranu; między renderem a urządzeniem zostają metryki czcionki panelu i obsługa koloru tekstu w M5GFX.

Reszta zachowuje status z beta.1: LoRa nie przeniosła ramki między dwoma urządzeniami, siedem motywów i ekran O programie nie były flashowane, a klasyczny Cardputer nie był uruchamiany wcale. Lista jest w `STATUS.md`.

## Obraz

| Pole | Wartość |
| --- | --- |
| Plik | `PocketChat-Cardputer-ADV.bin` (app-only) |
| Wersja | 2.6.0-beta.2 — na ekranie O programie `v2.6.0-beta.2 / BETA` |
| Rozmiar | 1 126 512 bajtów |
| SHA-256 | `b78b03d5ec6a06bb8f844f4bfb9e4354724df2260c3ea1782cc35a5810d44445` |

Zbudowany przez workflow **Refresh release artifacts** z tego samego commita; workflow odmawia publikacji obrazu, który nie zawiera ciągu wersji z `src/main.cpp`. O 1072 bajty więcej niż beta.1 (1 125 440 bajtów): tablica glifów, wspólna warstwa interfejsu i tłumaczenia nowych etykiet.

## Licencja

MIT, © 2026 Jacobikson.
