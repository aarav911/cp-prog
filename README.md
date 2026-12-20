# cprog

`cprog` is a Windows command-line workspace for competitive programming practice.
It organizes problem sets, source files, solved problems, and unsolved problems.

## Build

```powershell
g++ -std=c++17 src/main.cpp src/commands.cpp -o cprog.exe
```

## Usage

```text
cprog help
cprog list
cprog new-set contests
cprog start-set contests
cprog list-problems contests
cprog edit-template
cprog archive-dir
cprog delete-set contests
```

Inside `cprog start-set <name>`:

```text
new <problem-name>
resume <problem-name>
solved
save
discard
current
help
quit
```

## Workspace commands

- `new-set <name>` creates a problem set.
- `start-set <name>` opens an interactive workspace.
- `list-problems <name>` lists solved and unsolved problems.
- `edit-template` opens the template folder in VS Code.
- `archive-dir` opens the archive folder in Explorer.
- `delete-set <name>` deletes a problem set and its saved solutions.
