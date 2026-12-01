# PocketChat 2.6.0-beta.4

**M5Stack zgłosił, że obraz 2.5.0 nie uruchamiał się na klasycznym Cardputerze.** Na Cardputerze-Adv działał. To wydanie wzmacnia jedyne miejsce w kodzie, z którego realnie może to wynikać — i mówi wprost, czego nadal nie wiadomo.

## Dlaczego beta.4, a nie beta.3

`2.6.0-beta.3` zostało opublikowane z notatkami opisującymi poniższe zabezpieczenie klawiatury, ale jego obrazy zbudowano **przed** powstaniem tego kodu — ślad jest w linii `[PocketChat] keyboard=`, której w binarce beta.3 nie ma. beta.4 to to samo wydanie z poprawką faktycznie w środku. Jeśli zainstalowałeś beta.3, przejdź na beta.4. Workflow publikacji odrzuca teraz obraz bez tej linii startowej, więc nie powtórzy się to po cichu.

## Sprostowanie poprzednich notatek

Wcześniejsza wersja tych notatek zwalała zgłoszenie na pakowanie i przedstawiała obraz scalony jako naprawę. To była hipoteza podana jako fakt. Wycofuję ją: obraz scalony jest realnym ulepszeniem, ale nie jest dowodem w tej sprawie.

## Co jest prawdopodobne, sądząc po kodzie

`M5Cardputer` 1.1.1 wybiera sterownik klawiatury na podstawie `M5.getBoard()` — macierz IO dla klasycznego Cardputera, TCA8418 dla Adv. Płytka jest rozpoznawana przez próbkowanie pinów w `M5.begin()`. Jeśli to próbkowanie na klasycznym urządzeniu uzna „ADV", biblioteka podłącza sterownik TCA8418 do układu, którego na płytce nie ma — a efekt wygląda dokładnie jak „działa tylko na Adv": **ekran jest w porządku, a żaden klawisz nie reaguje.**

PocketChat nie przyjmuje już tego wniosku na wiarę:

- klawiaturę uruchamia sam, po `M5Cardputer.begin(cfg, false)`
- jeśli tablica płytek mówi ADV, ale TCA8418 nie odpowiada pod `0x34` na wewnętrznej magistrali I²C, instaluje czytnik macierzy IO zamiast sterownika nieistniejącego układu
- log startowy mówi, który sterownik działa:

```
[PocketChat] board=1 adv=0
[PocketChat] keyboard=io-matrix
```

`tca8418`, `io-matrix` albo `io-matrix (forced)`, gdy tablica i próbkowanie się nie zgodziły.

## Czego nadal nie wiadomo

Nikt nie uruchomił tego wydania na klasycznym Cardputerze i nie będę twierdził inaczej. Zgłoszenie pasuje do trzech przyczyn, a rozstrzyga je samo urządzenie:

| Przyczyna | Co widać | Co rozstrzyga |
| --- | --- | --- |
| Zły sterownik klawiatury po błędnym wykryciu płytki | interfejs jest, klawisze nie działają | linia `keyboard=` w logu; to naprawia to wydanie |
| Padnięcie przed narysowaniem UI | czarny ekran albo pętla restartów | log szeregowy |
| Obraz wgrany pod zły adres | czarny ekran | sposób wgrania |

Rozstrzyga to tylko log szeregowy przy 115200:

```
pio device monitor -b 115200
```

Jeśli urządzenie nie wypisuje nic, firmware nie dotarł do `setup()` — wtedy to nie klawiatura, a pierwsza rzecz do spróbowania to pełne wymazanie i obraz scalony pod `0x0`.

## Który plik wgrać

| Instalator | Plik | Adres |
| --- | --- | --- |
| M5Burner / katalog M5Stack | `PocketChat-Cardputer-ADV-merged.bin` | `0x0` |
| M5Launcher / esptool | `PocketChat-Cardputer-ADV.bin` | `0x10000` |

To poprawka pakowania sensowna sama z siebie: obraz app-only nie wystartuje zapisany pod `0x0`, na żadnym Cardputerze.

## Weryfikacja

- `tools/test_keyboard_choice.cpp` utrwala regułę wyboru sterownika — klasyczny → macierz IO; ADV bez TCA8418 → macierz IO; ADV z układem → TCA8418 — i chodzi w CI razem z testami warstwy tekstu.
- Firmware kompiluje się czysto na zaślepkach hosta; kontrola granicy builda uczestnika przechodzi.
- **Nic z tego nie było flashowane.** Klasycznego Cardputera nie było pod ręką.

## Licencja

MIT, © 2026 Jacobikson.
