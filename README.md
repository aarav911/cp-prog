# cprog

`cprog` is a Windows command-line workspace for competitive programming. It
organizes solutions into problem sets, creates a coding workspace from a shared
template, tracks solved and unsolved problems, optionally opens Obsidian notes,
and helps review the oldest indexed problems.

See [V1_SPEC.md](./V1_SPEC.md) for the full v1 behavior, data layout, and
limitations.

## Requirements

- Windows
- A C++17 compiler such as MinGW `g++`
- Git in `PATH`, configured with a GitHub-associated author email and push
  access to `aarav911/Cp-solutions`
- Visual Studio Code's `code` command in `PATH`
- Obsidian, if using notes

The archive, template, workspace, notes, and solutions-repository paths are
configured in `src/commands.hpp`. Update these paths for your machine before
building.

## Build

From the repository root:

```powershell
g++ -std=c++17 src/main.cpp src/commands.cpp src/obsidian.cpp `
  src/problem_reference.cpp src/review.cpp -o cprog.exe
```

## Commands

```text
cprog help [command]
cprog list
cprog new-set <set-name>
cprog delete-set <set-name>
cprog start-set <set-name>
cprog list-problems <set-name>
cprog review [set-name]
cprog archive-dir
cprog edit-template
```

`cprog review` reviews across all sets; `cprog review <set-name>` limits review
to one set. Deleting a set is permanent and requires confirmation.

## Workspace commands

Run `cprog start-set <set-name>`, then use:

```text
new <problem-name>
new -n <problem-name>
new --notes <problem-name>
resume <problem-name>
current
open-note
save
solved
discard
help
quit
```

- `new` starts from the template without opening a note.
- `new -n` / `new --notes` also creates and opens the problem's Obsidian note.
- Every new problem requires a URL or other text describing where to find it.
  The reference is stored beside the archived solution and shown by `current`,
  `resume`, and review when a problem is opened. Older archived problems prompt
  for a reference the first time they are resumed or reviewed.
- `save` archives the source as unsolved; `solved` archives it as solved.
- `solved` also copies the `.cpp` file into the matching problem-set folder in
  `aarav911/Cp-solutions`, commits it, and pushes to GitHub. The repository is
  cloned into the configured solutions-repository path the first time. If
  publishing fails, the problem stays active so `solved` can be retried.
- `quit` with an active problem asks whether to save it, mark it solved,
  discard it, or cancel. End-of-input clears the workspace and discards any
  active problem because confirmation is no longer possible.
- `discard` removes the active workspace files without archiving them.

## Review commands

Within either review mode:

```text
open
next
complete
quit
```

`open` loads the oldest indexed problem. `next` or `complete` updates the active
problem's review timestamp; `next` reports the next candidate, while `complete`
clears the workspace and waits for another `next` or `quit`.
