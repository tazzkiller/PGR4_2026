// The letters of the keyboard on screen (27/12/2026): PGR4Launcher's and the game's.
#pragma once

#include <windows.h>

#include <algorithm>
#include <string>
#include <utility>
#include <vector>

namespace pgr4::online {

// Windows' keys at the places of a keyboard's three rows of letters (scan codes, set 1): AZERTY,
// QWERTZ... A keyboard without the 26 there: QWERTY.
inline const std::vector<std::wstring>& LetterRows() {
  static const std::vector<std::wstring> rows = [] {
    std::vector<std::wstring> own;
    size_t count = 0;
    const HKL layout = GetKeyboardLayout(0);
    for (const auto& [from, to] : {std::pair{0x10, 0x19}, {0x1E, 0x28}, {0x2C, 0x35}}) {
      std::wstring row;
      for (int scan = from; scan <= to; ++scan) {
        const UINT key = MapVirtualKeyExW(UINT(scan), MAPVK_VSC_TO_VK, layout);
        if (key >= 'A' && key <= 'Z') row += wchar_t(key);
      }
      count += row.size();
      own.push_back(row);
    }
    std::wstring all = own[0] + own[1] + own[2];
    std::sort(all.begin(), all.end());
    const bool each = count == 26 && std::unique(all.begin(), all.end()) == all.end() &&
                      own[0].size() <= 10 && own[1].size() <= 10 && own[2].size() <= 10;
    return each ? own : std::vector<std::wstring>{L"QWERTYUIOP", L"ASDFGHJKL", L"ZXCVBNM"};
  }();
  return rows;
}

}  // namespace pgr4::online
