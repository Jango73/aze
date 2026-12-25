# Aze

[![Build](https://github.com/Jango73/aze/actions/workflows/build.yml/badge.svg?branch=main)](https://github.com/Jango73/aze/actions/workflows/build.yml)

A versioning system

## Dependencies

* Qt 6 (modules `core`, `xml`, `network`, `testlib`), `cmake`, `ninja`, C++ compiler, `git`
  * Debian/Ubuntu: `build-essential cmake git ninja-build qt6-base-dev qt6-base-dev-tools`
  * Fedora: `cmake gcc-c++ git ninja-build qt6-qtbase-devel`
  * Arch: `base-devel cmake git ninja qt6-base`
  * Reference list per package manager: `scripts/linux/deps.sh`
* Submodules (fetched by `scripts/linux/deps.sh` via `git submodule update --init --recursive`)
  * qt-plus (`master`)
    * https://github.com/Jango73/qt-plus
  * dtl fork (`dev/conflict-v121`)
    * https://github.com/Jango73/dtl

## Building

* Install dependencies and submodules
```
    ./scripts/linux/deps.sh
```
* Build (shadow build with `cmake` + `ninja`)
```
    ./scripts/linux/build.sh [--debug|--release]
```

## Running tests

Run the CI (same steps as the GitHub workflow):
```
    ./scripts/linux/ci.sh
```

## Running the server

Launch the server with HTTPS enabled by default (self-signed dev
certificate is generated in `tmp/certs` when missing):
```
    ./scripts/linux/serve.sh
```
Pass `--http-only` for plain HTTP without TLS.

## Concepts

[Here is information about architecture](AzeLib/concept/Aze.md)

## Client commands

Usage:
```
    aze <command> [options] [arguments]
    aze help
```

Global options:
* `--silent` : silent mode (no messages).
* `--debug` : debug mode (tons of messages).
* `--version` : show version number.
* `AZE_CONFIG_FILE` : environment variable overriding the global configuration file path.

### `config`
Manages the global user configuration stored outside any repository (in the user configuration folder as `Aze/Aze.conf`, or at `AZE_CONFIG_FILE` when set). There is no per-repository configuration.
```
    aze config
    aze config <key>
    aze config <key> <value>
    aze config --unset <key>
```
* without arguments : lists all stored `key=value` lines.
* `<key>` : prints the stored value.
* `<key> <value>` : stores the value (remaining arguments are joined with spaces).
* `--unset <key>` : removes the key.

Supported keys:
* `user.author` : default commit author used by `commit`, `amend` and `merge --continue` when `--author` is omitted. Without a configured value, `amend` keeps the tip author.
* `init.defaultBranch` : branch created and checked out by `init`, and fallback branch for `convert-git` (defaults to `trunk`).
* `alias.<name>` : command line expanded when `<name>` is used as the command. Alias names cannot collide with built-in commands; chained aliases and recursion detection are supported.

### `init`
Makes the current folder an Aze repository, using `init.defaultBranch` from the global configuration when set.
```
    aze init
```

### `convert-git`
Converts a Git repository to an Aze repository.
```
    aze convert-git [--from <path>] [--to <path>]
```
* `--from <path>` : source Git repository path (defaults to the current folder).
* `--to <path>` : target Aze repository path (defaults to `--from`).
- Creates the `.aze` structure in the target and imports reachable Git commits, branches and tags.
- Flattens `/` in Git ref names to `-` and stops on a name collision.
- Archives `.git` to `<target>/.aze/git-backup.zip` and removes `.git` only after a successful conversion when no distinct target path is given; when `--to` is given and differs from the source path, no backup is written and `.git` is kept.
- Stops if the source folder is not a Git repository.

### `status`
Shows status of files. Ignored files carry the `!` symbol and appear only with `--ignored` or `--all`.
```
    aze status [files] [--all] [--loose] [--clean] [--modified] [--added] [--deleted] [--missing] [--ignored]
```
* `--all` : include all files.
* `--loose` : include loose files.
* `--clean` : include clean files.
* `--modified` : include modified files.
* `--added` : include added files.
* `--deleted` : include deleted files.
* `--missing` : include missing files.
* `--ignored` : include ignored files.

#### Ignore rules (`.aze-ignore`)
A `.aze-ignore` file in the working folder root assigns the `eIgnored` status to matching untracked files:
* One pattern per line; empty lines and lines starting with `#` are skipped.
* `*` matches any characters except `/`, `?` matches one character except `/`, and `**` matches across `/`.
* A trailing `/` limits the pattern to folder contents.
* A leading `/`, or a pattern containing `/`, anchors to the working folder root; other patterns match a file or folder name at any depth.
* A leading `!` negates the pattern; the last matching pattern wins.
* The `.aze` folder is always excluded, and `.aze-ignore` is not ignored unless listed explicitly.
* Ignored untracked files stay out of diffs, stashes and clean-up deletion; staging an ignored file by name tracks it.

### `stage`
Adds some files to the stage.
```
    aze stage <files>
```

### `unstage`
Removes some files from the stage.
```
    aze unstage <files>
```

### `revert`
Reverts some files using tip commit.
```
    aze revert <files> [-d]
```
* `-d`, `--allow-delete` : allow Aze to delete files.

### `move`
Moves some files.
```
    aze move
```

### `remove`
Removes some files from tracking.
```
    aze remove <files>
```

### `commit`
Creates a commit from the stage.
```
    aze commit [-a <author>] [-m <message>]
```
* `-a`, `--author <author>` : set commit author (defaults to `user.author` when configured).
* `-m`, `--message <message>` : set commit message.

### `amend`
Rewrites the tip commit with the staged files.
```
    aze amend [-a <author>] [-m <message>]
```
* `-a`, `--author <author>` : set commit author (defaults to `user.author`, then to the tip author).
* `-m`, `--message <message>` : set commit message.

### `clean-up`
Clears the stage and reverts all files. Warning: loose files are deleted.
```
    aze clean-up
```

### `log`
Shows a log of a branch.
```
    aze log [branch] [-g] [-s <start>] [-c <count>]
```
* `-g`, `--graph` : show log as a graph.
* `-s`, `--start <start>` : begin listing after `<start>` items.
* `-c`, `--count <count>` : list `<count>` items.

### `diff`
Shows a diff between two revisions or for one file.
```
    aze diff [<revision-1>] [<revision-2>]
```
A revision is `tip`, `root`, a commit identifier, a first-parent ancestor delta such as `tip~1`, or one of three working tree revisions:
* `staged` : content with the staged paths applied to the tip.
* `unstaged` : content with the non-staged paths applied to the tip.
* `worktree` : the full working tree, that is the union of `staged` and `unstaged`.

* without argument : shows a diff between the tip commit and the worktree.
* with one revision : shows a diff between that revision and the worktree.
* with two revisions : shows a diff between those two revisions (`aze diff tip staged` for staged changes only, `aze diff tip unstaged` for non-staged changes only, `aze diff tip worktree` for both).
* with a file name : shows a diff between the tip commit version and the working folder version of that file.

### `create-branch`
Creates a branch.
```
    aze create-branch <branch-name>
```

### `delete-branch`
Deletes a branch.
```
    aze delete-branch <branch-name> [-f]
```
* `-f`, `--force` : delete the branch even when it is not merged into the current branch.

### `list-branches`
Lists the branches, marking the current branch with an asterisk.
```
    aze list-branches
```

### `rename-branch`
Renames a branch, moving the current branch pointer when needed.
```
    aze rename-branch <old-name> <new-name>
```

### `create-tag`
Creates a tag from the current branch tip.
```
    aze create-tag <tag-name>
```

### `delete-tag`
Deletes a tag.
```
    aze delete-tag <tag-name> [-f]
```
* `-f`, `--force` : delete the tag even when it is not merged into the current branch.

### `list-tags`
Lists the tags.
```
    aze list-tags
```

### `set-branch`
Switches to a branch.
```
    aze set-branch <branch-name> [-d]
```
* `-d`, `--allow-delete` : allow Aze to delete files.

### `merge`
Merges a branch onto the current one.
```
    aze merge <branch-name>
    aze merge --abort
    aze merge --continue [--message <message>] [--author <author>]
```
* `--abort` : discards a pending conflicted merge and restores the working folder and stage to the pre-merge tip.
* `--continue` : stages resolved files and commits a pending conflicted merge, keeping both merge parents. Unresolved conflict markers are refused.

### `save-stash`
Saves changed files and cleans up the working folder.
```
    aze save-stash [stash-name]
```

### `pop-stash`
Restores the contents of a stash.
```
    aze pop-stash [stash-id]
```

### `patch`
Applies a patch (diff) to the repository.
```
    aze patch <patch-files>
```

### `set-remote-host`
Sets the remote host name for this repository (e.g. http://myhost.com:8080).
```
    aze set-remote-host <host-name>
```

### `show`
Dumps the content of a database object.
```
    aze show <ids>
```

### `pull`
Gets remote changes from a server.
```
    aze pull
```

### `push`
Sends local changes to a server.
```
    aze push
```

### `push-tag`
Sends a tag to a server.
```
    aze push-tag <tag-name>
```

### `pull-tag`
Gets a tag from a server.
```
    aze pull-tag <tag-name>
```

### `help`
Shows the help text.
```
    aze help
```
