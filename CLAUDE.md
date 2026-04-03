# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project Overview

A 14-day modern C++ challenge series for an experienced C++ engineer. Each day implements a self-contained utility or system component, emphasizing: ownership/lifetime, interface design, error handling, readability, performance, and refactoring ability.

## Build

This is a Visual Studio solution targeting x64. Build via:

```
msbuild CodeChallange.sln /p:Configuration=Debug /p:Platform=x64
```

Or open `CodeChallange.sln` in Visual Studio 2022 and build from there. Output goes to `x64/Debug/`.

Each challenge is a separate VS project within the solution.

## Solution Structure

- `CodeChallange/` — Day 1: `scope_guard` variants (`ChiliScope_guard.h`, `CodeChallange.cpp`)
- `Day2UniqueHandle/` — Day 2: `unique_handle<Handle, InvalidValue, Deleter>` (`Chili_UniqueHandle.h`, `main.cpp`)
- `include/` — shared headers (currently empty)

## Challenge Plan (14 days)

| Day | Topic |
|-----|-------|
| 1 | `scope_guard` — RAII exit/success/fail variants |
| 2 | `unique_handle` — ownership wrapper for raw handles |
| 3 | `ring_buffer<T>` — fixed-capacity circular buffer |
| 4 | Logger — info/warn/error with timestamps |
| 5 | `string_split` — interface design focus |
| 6 | `DEFER` macro — macro + class combo |
| 7 | Refactor day — real project code |
| 8 | Thread-safe queue |
| 9 | `small_vector<T, N>` — stack/heap hybrid |
| 10 | State machine — device lifecycle |
| 11 | Task scheduler — immediate/delayed/periodic |
| 12 | `object_pool<T>` |
| 13 | `expected<T, E>` / result type |
| 14 | Frame buffer scheduler (integrates ring_buffer, logger, state) |

## Patterns in Use

**Day 1 — `ChiliScope_guard.h`:** Three template classes (`Scope_Exit`, `Scope_Exit_Success`, `Scope_Exit_Fail`) with factory functions `make_scope_exit/success/fail`. Uses `std::uncaught_exceptions()` to detect exception context. All are move-only; move sets source `active = false`.

**Day 2 — `Chili_UniqueHandle.h`:** `Chili::unique_handle<Handle, InvalidValue, Deleter>` — non-type template parameter for the invalid sentinel. Supports `get()`, `release()`, `reset()`, `valid()`, `operator bool`. Move-only.

## Each New Challenge

Add a new VS project to the solution (File → Add → New Project). Place implementation in a header under the project folder. Keep `main.cpp` as a manual test/demo. No external test framework is used.
