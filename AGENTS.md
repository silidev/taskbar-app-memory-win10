# taskbar-app-memory-win10 (`TAM`)

- **Project Code:** `TAM`
- **Platform:** Windows 10 64-bit (`explorer.exe` classic Win32 `CTaskListWnd`), compiled and loaded via **Windhawk**.

## Architecture & Key Paths
- `src/taskbar-app-memory-win10.wh.cpp`: Single-file Windhawk C++ mod (`#ifdef TAM_UNIT_TEST` excludes Win32/Windhawk hooks so pure ordering logic is directly unit-tested).
- `tests/order_logic_test.cpp`: Standalone unit tests for matching, insertion-index calculation, drag merging, and TSV persistence.
- `scripts/deploy.ps1`: Mirrors to a temporary/build directory, runs unit tests, compiles the Windhawk DLL with static MinGW runtime (`-static-libstdc++ -static-libgcc -Wl,-Bstatic -lwinpthread -Wl,-Bdynamic`), deploys to `%ProgramData%\Windhawk\`, registers `HKLM\SOFTWARE\Windhawk\Engine\Mods\local@taskbar-app-memory-win10`, and restarts the `Windhawk` service.
- **Mod Storage:** `%ProgramData%\Windhawk\Engine\ModsWritable\mod-storage\local@taskbar-app-memory-win10\order.tsv` (`bootId\thwnd\tisPinned\tappId\ttitle`).

## Rules
- `WHEN` editing `src/taskbar-app-memory-win10.wh.cpp` -> ALWAYS run unit tests (`tests/order_logic_test.cpp`) and verify in Windhawk.
- `NEVER` intercept or block *7+ Taskbar Tweaker* mouse drag handling; observe `_MoveTaskBtnGroup` and `DPA_InsertPtr` passively and update `order.tsv` after moves complete.
- `ALWAYS` preserve pinned items as landmarks (`CTaskBtnGroup::GetGroupType == 2`) and match multiple windows of the same `AppID` via `HWND` (same `bootId`) then `(AppID, title)` then `AppID`.
- `NEVER` cache raw `ITaskItem*` pointers across calls in a persistent map (dangling pointers caused an `explorer.exe` `0xc0000409` crash in `v0.1.1`); rely on live `thread_local g_createTBGroup_taskItem` and `CTaskBtnGroup_GetTaskItem(btnGroup, 0)`, and keep `g_inHook` + `try/catch (...)` guards around hooks.
