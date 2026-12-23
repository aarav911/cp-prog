# cprog v1 Specification

## 1. Purpose

`cprog` is a Windows command-line workspace for practicing competitive
programming. Version 1 organizes problems into named sets, creates a temporary
coding workspace from a shared template, archives C++ solutions as solved or
unsolved, optionally opens Obsidian notes, and supports reviewing problems in
one set or across all sets.

The archive is the source of truth for saved solution files and review
timestamps. Obsidian is an optional companion for notes; notes are not required
for every problem.

This document describes the intended v1 contract and the behavior currently
implemented in the project. Known limitations and features deferred to future
versions are called out explicitly.

## 2. Platform and dependencies

- **Platform:** Windows.
- **Language standard:** C++17.
- **Compiler:** a C++17-compatible compiler such as MinGW `g++`.
- **External commands/integrations:**
  - `code` to open workspaces and the template in Visual Studio Code.
  - Windows Explorer to open the archive.
  - Obsidian URI handling for optional notes.
  - Git, configured with a GitHub-associated author email and push access to
    `aarav911/Cp-solutions`, to publish solved solutions.
- **Obsidian vault:** the URI currently targets a vault named
  `Competitive Programming`.

The archive, template, active workspace, and notes directories are configured
as shared path constants in `src/commands.hpp`. They are currently absolute
Windows paths, not command-line options or environment-based settings. Update
those constants when installing the program on another machine.

Build all source files from the repository root:

```powershell
g++ -std=c++17 src/main.cpp src/commands.cpp src/obsidian.cpp `
  src/problem_reference.cpp src/review.cpp -o cprog.exe
```

## 3. Storage model

### 3.1 Solution archive

The archive root contains one directory per problem set:

```text
<archive-root>/
  <set-name>/
    solvedProblems.txt
    unsolvedProblems.txt
    <problem-name>.cpp
    <problem-name>.problem-reference.txt
```

The two index files contain one record per line:

```text
<problem-name> @ YYYY-MM-DD HH:MM:SS
```

- A saved-as-solved problem is appended to `solvedProblems.txt`.
- A saved-for-later problem is appended to `unsolvedProblems.txt`.
- The corresponding `.cpp` solution is stored in the same set directory.
- Each saved problem has a `.problem-reference.txt` file containing its
  required URL or other location text. New problems require a non-empty
  reference before the workspace is created. Resuming or reviewing an older
  problem without a reference prompts for one and saves it.
- A solved `.cpp` solution is also committed and pushed to the remote
  `aarav911/Cp-solutions` repository, under a directory named for its set.
  The local clone path is configured as `cpSolutionsRepoDir` in
  `src/commands.hpp`; it is cloned automatically the first time a problem is
  solved. Index files and unsolved solutions are not published.
- Review operations update the timestamp in the relevant index entry.
- `list-problems` displays both indexes.

The archive stores the `.cpp` source file. Other files copied into the active
workspace from the template are not archived by `save` or `solved`.

### 3.2 Active coding workspace

The active workspace is a shared directory used for the current problem. Starting
a new problem clears its contents and copies the template into it. The template's
`main.cpp` is renamed to `<problem-name>.cpp`; other template files retain their
names. The workspace is then opened in VS Code.

The workspace is shared across sets and review sessions. `discard`, saving,
solving, review completion, and review navigation may remove its contents.
Users should save work through the corresponding `save` or `solved` command
before switching problems.

### 3.3 Obsidian notes

The expected notes layout is:

```text
<notes-root>/
  problem-set-list.md
  problem-sets/
    <set-name>.md
  notes/
    <problem-name>.md
```

- Creating a set creates missing notes subdirectories, appends a link to
  `problem-set-list.md` if it is not already present, and ensures that set's
  note file exists under `problem-sets`.
- `new -n` and `new --notes` create a problem note when needed, add a link to
  that note in the set note if it is not already present, and open it in
  Obsidian.
- `open-note` opens or creates a note for the active problem.
- Problems started without the notes flag do not automatically create notes.

Notes are not archived with the C++ solution. Deleting a problem set does not
currently remove or reconcile its Obsidian notes.

## 4. Command-line interface

Commands are run as `cprog <command> [arguments]`.

| Command | v1 behavior |
|---|---|
| `cprog help [topic]` | Prints general help or limited command-specific help. `--help` and `-h` are aliases. |
| `cprog list` | Lists directories under the archive root as problem sets. |
| `cprog new-set <set-name>` | Creates a set directory and empty solved/unsolved indexes, then adds its Obsidian set entry. |
| `cprog delete-set <set-name>` | Prompts for confirmation, then permanently deletes the set directory and archived solutions. It does not remove Obsidian notes. |
| `cprog start-set <set-name>` | Enters the interactive workspace for an existing set. |
| `cprog list-problems <set-name>` | Prints the solved and unsolved indexes for a set. |
| `cprog archive-dir` | Opens the archive root in Windows Explorer. |
| `cprog edit-template` | Opens the configured template directory in VS Code. |
| `cprog review <set-name>` | Starts an interactive review session for one set. |
| `cprog review` | Starts an interactive review session across all sets. |

Set names are supplied as one command-line argument; quote names containing
spaces. Workspace problem names may contain spaces. Names are sanitized for
Windows filenames: invalid filename characters and whitespace are replaced
with underscores before they are used as archive filenames and index keys.

The alternate syntax sketched in source comments (for example
`cprog <set> start`) is not part of the v1 command-line interface.

## 5. Interactive problem-set workspace

Start a workspace with:

```text
cprog start-set <set-name>
```

The set must already exist. Commands are entered at the `>>` prompt.

| Workspace command | Behavior |
|---|---|
| `help` | Prints the workspace command list. |
| `new <problem-name>` | Clears the active workspace, copies the configured template, renames `main.cpp` to the problem name, and opens VS Code. Does not automatically open an Obsidian note. Refuses to overwrite a solution already archived under that name. |
| `new -n <problem-name>` | Performs `new` and also creates/opens the Obsidian note. |
| `new --notes <problem-name>` | Long-form equivalent of `new -n`. |
| `resume <problem-name>` | Loads an archived `.cpp` file from the current set, copies non-C++ template files into the workspace, and opens VS Code. The name may include a `.cpp` suffix. |
| `current` | Displays the active problem, if any. |
| `open-note` | Creates or opens an Obsidian note for the active problem. |
| `save` | Copies the active `.cpp` file into the set archive, appends an entry to `unsolvedProblems.txt`, and clears the active workspace. |
| `solved` | Copies the active `.cpp` file into the set archive, commits and pushes it to the matching set folder in `aarav911/Cp-solutions`, appends an entry to `solvedProblems.txt`, and clears the active workspace. If publishing fails, the active problem remains open for retry and is not indexed as solved. |
| `discard` | Clears the active workspace without archiving it. |
| `quit` / `exit` | If a problem is active, prompts to save it as unsolved, mark it solved, discard it, or cancel. Save and solved leave only when archiving succeeds. If input ends, clears the workspace and discards any active problem because confirmation is no longer possible. |

Only one problem may be active at a time. The user must save, solve, or discard
the active problem before starting another. `resume` loads a saved source file
without changing its solved/unsolved index classification.
Starting a new problem requires entering a non-empty URL or other text that
identifies where to find the problem. The reference is shown by `current`,
`resume`, and review when opening a problem, and is saved next to the solution
when the problem is archived. Older archived problems are prompted for a
reference the first time they are resumed or opened for review.

## 6. Review workflow

Review can be scoped to one set or include every set:

```text
cprog review <set-name>
cprog review
```

The selection strategy is to find the oldest timestamp across the selected
scope's solved and unsolved indexes. In global mode, the review system retains
the owning set for each selected problem so it can load the correct source file
and update the correct index.

The interactive commands in both modes are:

| Review command | Behavior |
|---|---|
| `open` | Loads the selected problem into the active workspace and opens VS Code. Opens the associated Obsidian note only if one already exists. |
| `next` | If a problem is active, updates its index timestamp to the current local time. Clears the workspace and reports the next oldest problem. Use `open` to open it. |
| `complete` | Updates the active problem's timestamp, clears the workspace, and leaves the session ready for `next` or `quit`. |
| `quit` / `exit` | If a problem is active, asks whether to mark it reviewed. A `y`/`Y` answer updates its timestamp; other answers leave it unchanged. The workspace is cleared before exit. |

The review timestamp is written to the matching record in either
`solvedProblems.txt` or `unsolvedProblems.txt`, preserving other records. A
problem without a matching index entry cannot have its review timestamp updated.
In global mode, only the index belonging to the selected problem's set is
updated. Problems without notes remain note-free when opened for review.

## 7. Expected v1 guarantees

V1 should provide a simple and predictable local workflow:

1. Keep problem sets and saved C++ solutions organized under the archive root.
2. Provide an isolated active workspace populated from the configured template.
3. Distinguish solved and unsolved problems through separate timestamped indexes.
4. Allow saved problems to be resumed.
5. Make notes optional and create/open them only when requested.
6. Select the oldest indexed problem either within one set or across all sets,
   and refresh its timestamp when the user confirms review completion.
7. Report missing sets or templates, report failures to launch supported
   external applications where those conditions are checked, and report
   failures to publish solved solutions without marking them solved.

The archive and notes remain local; v1 publishes solved source files only.

## 8. Out of scope and future versions

The following items are listed in the updated `TODO.txt` and are
future-version work, not requirements of the v1 contract:

1. **Archive/notes audit and internal-state graph.** Automatically comparing
   archive state with Obsidian state, identifying discrepancies, and repairing
   them is not implemented.
2. **Custom FSRS implementation.** V1 uses the simple oldest-timestamp review
   strategy, not a spaced-repetition algorithm.

Other ideas present in source comments but not implemented as v1 commands or
guarantees include statistics, closing VS Code or Obsidian when a problem is
archived, and a broader Obsidian synchronization system.

## 9. Known v1 limitations

- Paths are machine-specific absolute paths configured in `commands.hpp`.
- The program assumes a Windows environment and Windows shell command behavior.
- The Obsidian URI targets a fixed vault name; using a different vault requires
  changing the source.
- Problem note filenames are global under the notes directory rather than
  namespaced by set; same-named problems in different sets can share a note.
- Deleting a set does not delete associated notes or update the Obsidian index.
- `save` and `solved` archive the `.cpp` source but not supporting template files.
- The project has no automated test suite for file-system workflows; behavior
  depends on the configured local paths and installed applications.
