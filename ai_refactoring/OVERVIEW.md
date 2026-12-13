# Pithos Google C++ Style Migration - Overview

Brief record of the whole migration on branch `style-to-Google`. Detailed notes
live in `STYLE_MIGRATION_COMPLETE.md` (phases) and `MIGRATION_SUMMARY.md`
(commit-oriented summary).

## What was accomplished

- **Tooling** - added `.clang-format` (Google base, 2-space, 80 columns),
  `.clang-tidy` (`readability-identifier-naming`), and `.clangd`; removed
  `compile_flags.txt`; updated `.gitignore`.
- **Formatting** - ran `clang-format` across `src/`; wrapped the large magic
  number tables in `// clang-format off/on`.
- **Naming** - applied Google naming repository-wide:
  - namespaces `MoveGen` -> `move_gen`, `BoardEvaluation` -> `board_evaluation`;
  - enum values -> `kEnumName`;
  - accessors (`get*`/`set*`/`is*`) -> snake_case, including backend, engine and
    frontend APIs;
  - Qt virtual overrides keep their Qt names; Qt signals/slots use PascalCase.
- **Files and directories** - renamed source files and directories to
  snake_case (`Pieces/` -> `pieces/`, `movegen/` -> `move_gen/`) and rewrote all
  includes/CMake references.
- **Cleanup and portability** - removed `using namespace`, replaced `typedef`
  with `using`, moved static tables to `inline static constexpr std::array` with
  `std::span`, replaced compiler builtins with `<bit>` (`std::popcount`,
  `std::countr_zero`), fixed unsigned-char `ctype` casts, prefix `++`, a stray
  `Q_OBJECT` semicolon, a dead move-history accessor, and several typos.
- **Documentation** - updated the Obsidian notes after every public rename:
  note filenames, `source:` paths, headings, wikilinks, frontmatter, code
  snippets and prose identifiers. The `Herodotus/movegen/` note directory is now
  `Herodotus/move_gen/`; broken image paths were repaired.

## Verification

- Build clean (engine, backend and Qt frontend).
- `backend_tests`: 5 assertions pass.
- `herodotus_test`: 1624 assertions in 31 test cases pass.
- Perft depth 5 unchanged at **4,865,609** nodes.
- `clang-format --dry-run --Werror`: clean across `src/`.
- `clang-tidy readability-identifier-naming`: zero warnings across all 37
  project source TUs.
- Obsidian wikilinks, image links and documentation `source:` paths resolve.

## Deliberate scope limits

- Kept `.hpp` / `.cpp` extensions and `#pragma once` (project convention).
- Did not wrap code in a `pithos::` namespace or reorder declarations.
- Did not merge the two chess implementations, rename CMake targets, add CI, or
  move `src/engines/herodotus/notes/`.
- `.obsidian/workspace.json` is left untouched.
