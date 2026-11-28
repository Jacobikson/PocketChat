# Publikacja tego repozytorium na GitHubie

Repozytorium jest przygotowane jako katalog główny projektu `PocketChat`. Ten plik opisuje jednorazową konfigurację zdalnego repozytorium i zabezpieczeń. Sam proces wydania opisuje [docs/PUBLISHING.md](docs/PUBLISHING.md).

## 1. Repozytorium

Docelowe repozytorium: `Jacobikson/PocketChat` (publiczne, licencja MIT).

Ustawienia, które warto włączyć w **Settings**:

- **General → Features**: Issues włączone, Discussions opcjonalnie.
- **General → Pull Requests**: zezwól na squash merge; wyłącz merge commit, jeśli historia ma być liniowa.
- **Code security**: włącz **Private vulnerability reporting** — bez tego [SECURITY.md](SECURITY.md) nie ma prywatnej ścieżki zgłoszeń.
- **Branches**: reguła ochrony `main` — wymagaj przechodzenia statusu `cardputer-adv (app-only)` przed scaleniem.
- **Actions → General**: domyślne uprawnienia `Read repository contents`, aby workflow działał z minimalnymi prawami.

## 2. Pierwsze wypchnięcie

```sh
git remote add origin https://github.com/Jacobikson/PocketChat.git   # jeśli brak
git push -u origin main
git push origin <twoja-gałąź>
```

Opis repozytorium (About):

> Peer-to-peer chat for M5Stack Cardputer-Adv — ESP-NOW and Wi-Fi LAN rooms, encrypted private rooms, multilingual UI, SD file transfer.

Tematy (Topics): `m5stack`, `cardputer`, `esp32-s3`, `esp-now`, `platformio`, `esp-idf`, `pocketchat`, `p2p-chat`.

## 3. Weryfikacja Actions po pierwszym pushu

1. Otwórz zakładkę **Actions** i sprawdź workflow **Build participant firmware**.
2. Workflow uruchamia się przy zmianach w `src/`, `include/`, `lib/`, `platformio.ini` lub w samym pliku workflow. Zmiany wyłącznie w dokumentacji nie uruchamiają builda.
3. Dopóki katalog `src/` jest pusty, krok **Preflight — firmware sources present** kończy się czytelnym błędem. To zamierzone: brak źródeł oznacza, że nie ma czego budować.
4. Po dodaniu źródeł build powinien wygenerować artefakt `PocketChat-Cardputer-ADV-app-only` z plikiem `.bin` i `SHA256SUMS.txt`.

Jeśli workflow nie startuje mimo zmian w źródłach, sprawdź filtr `paths:` w `.github/workflows/build.yml`.

## 4. Wydanie

Tag i Release tworzy się dopiero po testach na fizycznym urządzeniu — pełna lista kroków w [docs/PUBLISHING.md](docs/PUBLISHING.md). Kolejność: build → `scripts/sync-release.sh` → commit artefaktów → tag → `gh release create` z plikiem `.bin`, `SHA256SUMS.txt` i grafiką okładki.

## 5. Zasady publikacji

- Publikujemy **tylko aplikację uczestnika**. Opisy w repozytorium i w wydaniach dotyczą wyłącznie jej.
- Wydajemy **wyłącznie obraz app-only**. Obraz merged/full-flash nie jest artefaktem wydania; `scripts/verify-release.sh` i CI odrzucają takie pliki.
- Nie dodajemy poświadczeń, kluczy, haseł Wi-Fi ani danych osobowych.
