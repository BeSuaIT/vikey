# Tests

Small, dependency-free regression tests for the OpenKey engine and the Windows
startup registration code. They only need the MSVC Build Tools (or Visual
Studio) installed; no GUI, no macOS required.

## `engine_sim` — headless engine simulator

Compiles the portable engine (`Sources/OpenKey/engine/*.cpp`) directly and
replays keystrokes the same way the Windows/macOS hosts do. Each test types a
key sequence and compares the resulting text.

```bat
tests\engine_sim\run.bat
```

- Filter by test name: `tests\engine_sim\build\engine_sim.exe "1b restore"`
- Ad-hoc probe: `tests\engine_sim\build\engine_sim.exe - "dduowcj_" [telex|vni] [spelling:0|1]`
- `SIM_DEBUG=1` prints the engine hook state after every key.

Input DSL for `type()` in `engine_sim.cpp`:
- `a-z`, `0-9` — normal keys, `A-Z` — Shift + letter, `_` — Space, `<` — Backspace
- `{quote}`, `{dquote}`, `{backslash}`, `{pipe}`, `{backtick}`, `{tilde}`,
  `{comma}`, `{dot}`, `{slash}`, `{semi}`, `{lbracket}`, `{rbracket}`,
  `{rparen}` (Shift+0), `{bang}` (Shift+1), `{enter}`, `{esc}`, `{tab}`, `{left}`

The simulator mirrors the host behaviour: `vDoNothing` lets the key through,
`vWillProcess`/`vRestore` delete `backspaceCount` characters and emit
`newCharCount` characters, `vRestore` re-sends the triggering key and
`vRestoreAndStartNewSession` calls `startNewSession()` afterwards.

Tests tagged `#344` cover the engine bugs reported in
https://github.com/tuyenvm/OpenKey/issues/344 (plus VK mapping for bug 4).
Tests tagged `reg` are general Telex/VNI/backspace/restore regressions.

## `startup_cmd_test` — startup registration strings

Checks that paths containing spaces stay quoted in the `HKCU\...\Run` value and
in the `schtasks /tr` argument (issue #344, bug 9).

```bat
tests\startup_cmd_test\run.bat
```

## `key_rules_test` — Windows key rules

Unit tests for `OpenKeyKeyRules.h` (Caps Lock/Shift status, uppercase detection,
non-text key classification) behind issue #344 bugs 5 & 6.

```bat
tests\key_rules_test\run.bat
```
