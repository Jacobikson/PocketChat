// The rule that decides which keyboard driver runs, as a test.
//
// M5Cardputer 1.1.1 chooses its reader from M5.getBoard(). On a classic
// Cardputer a mis-detected ADV means the TCA8418 driver is attached to a chip
// that is not there, and the keyboard is dead while the screen looks fine.
// PocketChat therefore probes 0x34 itself and falls back to the IO matrix.
//
// This test exercises that decision without hardware.
#include <cstdint>
#include <cstdio>

// --- the decision, mirroring src/main.cpp beginKeyboard() -------------------
enum class Board { Cardputer, CardputerADV };
enum class Reader { IoMatrix, Tca8418 };

static Reader chooseReader(Board board, bool tca8418Acked) {
  if (board == Board::CardputerADV && !tca8418Acked) return Reader::IoMatrix;
  return board == Board::CardputerADV ? Reader::Tca8418 : Reader::IoMatrix;
}

static int failures = 0;
static void check(bool ok, const char *what) {
  std::printf("%s  %s\n", ok ? "ok  " : "FAIL", what);
  if (!ok) failures++;
}

int main() {
  check(chooseReader(Board::Cardputer, false) == Reader::IoMatrix,
        "classic + nothing at 0x34 -> IO matrix");
  check(chooseReader(Board::Cardputer, true) == Reader::IoMatrix,
        "classic -> IO matrix even if 0x34 answers (it never does)");
  check(chooseReader(Board::CardputerADV, true) == Reader::Tca8418,
        "ADV + TCA8418 present -> TCA8418");
  check(chooseReader(Board::CardputerADV, false) == Reader::IoMatrix,
        "ADV without a TCA8418 -> IO matrix, not a driver for a missing chip");

  if (failures) { std::printf("\n%d check(s) failed\n", failures); return 1; }
  std::puts("\nall checks passed");
  return 0;
}
