# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project Overview

This is a C++ learning project with two main components:
- **CodeChallange**: Implements scope guard utilities (RAII pattern for cleanup callbacks)
- **Day2UniqueHandle**: Implements a custom `unique_ptr` smart pointer with customizable deletor

Both are Visual Studio 2022 projects (v143 toolset) targeting C++20 (stdcpplatest).

## Build & Run

**Build via Visual Studio:**
- Open `CodeChallange.sln` in Visual Studio 2022
- Build > Build Solution (or Ctrl+Shift+B)
- Supports Debug/Release and Win32/x64 configurations

**Run projects:**
- CodeChallange: Demonstrates scope_exit, scope_success, scope_fail guards
- Day2UniqueHandle: Tests unique_ptr with int allocation

## Key Architecture

### Scope Guard (CodeChallange)
Three RAII guard classes in `ChiliScope_guard.h`:
- `Scope_Exit<F>`: Executes callback on destruction (always)
- `Scope_Exit_Success<F>`: Executes only if no exception occurred
- `Scope_Exit_Fail<F>`: Executes only if exception occurred

Factory functions: `make_scope_exit()`, `make_scope_success()`, `make_scope_fail()`

Key implementation details:
- Tracks exception count via `std::uncaught_exceptions()` to detect success/fail state
- Supports both lvalue and rvalue callback references
- Move-only semantics (deleted copy, move constructor/assignment)
- `dismiss()` method to cancel execution

### Unique Pointer (Day2UniqueHandle)
Custom `unique_ptr<T, U>` in `Chili_UniqueHandle.h`:
- Template parameters: `T` (managed type), `U` (deletor, defaults to `Deletor`)
- Deletor: Functor that calls `delete` on pointer
- Move-only semantics with proper move constructor/assignment
- Operators: `->`, `*`, `bool` conversion
- Methods: `get()`, `release()`, `reset()`, `swap()`

Known issue in `release()`: Returns uninitialized `newPtr` instead of the actual pointer value.

## Include Paths

Projects configured with `$(SolutionDir)include` as additional include directory (currently empty).

## Compiler Settings

- Language Standard: C++20 (stdcpplatest)
- Warning Level: Level 3
- SDL Check: Enabled
- Conformance Mode: Enabled
