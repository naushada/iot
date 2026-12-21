---
name: cpp-style
description: C++ coding rules for this repo - Google C++ Style Guide, linter-clean, Doxygen header and method comments. Use when writing or changing C++ under esp32/, or adding new C++ files anywhere in the repo.
---

# C++ style

Applies to new C++ code. All of `esp32/` follows it. Existing code under `apps/`
and `modules/` keeps its own conventions: do not reformat or rename it as a side
effect.

## Google C++ Style Guide
https://google.github.io/styleguide/cppguide.html

- Files `.h` / `.cc`, `snake_case` names. Include guards
  `<PATH>_<FILE>_H_` from the repo root, not `#pragma once`.
- Types and functions `PascalCase`; variables and parameters `snake_case`;
  data members `snake_case_`; constants `kPascalCase`; namespaces lower case.
- Simple accessors may be `snake_case` (`state()`).
- 80 columns. No exceptions.
- Repo rule on top: time values use `std::chrono` types, never bare integers.
- Exception: a class that stands in for one in `apps/` keeps that class's
  names, with a `NOLINT` comment saying why.

## Doxygen
- Every header starts with `/// @file` and a `@brief` of one or two sentences
  saying what the file is for.
- Every class, struct and public or protected method has a `@brief`.
- Document each parameter with `@param` and each non-void result with
  `@return`. Skip both only for overrides and destructors, which inherit.

## Lint
`esp32/build.sh lint` runs clang-format, cpplint, clang-tidy and Doxygen in a
container. It must pass before the work is called done. Do not silence a finding
without a comment saying why.
