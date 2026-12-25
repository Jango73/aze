# Features and automated test coverage

This document lists the features of `aze` and the automated test that covers
each feature. Test suites run through `aze run-tests` (`CTestAze::runAllTests`)
in an isolated folder (`tmp/aze-tests`). A feature marked `No dedicated test`
has no isolated test case and is covered only indirectly, if at all.

Test file root: `Aze/sources/tests/`.

## Local repository workflow

| Feature (`aze` command) | Description | Covering test |
| --- | --- | --- |
| `init` | Creates an `.aze` repository in the current folder with the branch named by `init.defaultBranch` when configured | Covered implicitly by the `INIT()` macro used in every suite (`CTestMacros.h`), and by `CTestConfig::testDefaultBranch` for the configured branch name |
| `convert-git` | Converts a Git repository to an Aze repository; `--from` sets the source Git path (default current folder) and `--to` sets the target Aze path (default `--from`); imports reachable commits, branches and tags; flattens `/` in ref names to `-` and stops on collision; archives `.git` to `<target>/.aze/git-backup.zip` and removes `.git` only after success when no distinct target path is given; writes no backup and keeps `.git` when `--to` differs from the source; stops if the source is not a Git repository | `CTestConvertGit::testConvertBasicRepository`, `testConvertPackedRepository`, `testConvertFromToPaths`, `testConvertSameFromAndToDeletesGit`, `testConvertFromOnlyDeletesGit`, `testConvertToOnlyKeepsGit` (`CTestConvertGit.cpp`) |
| `status` | Shows working folder status against tip commit and stage; assigns `eIgnored` from `.aze-ignore` patterns and excludes ignored untracked files from diffs, stashes and clean-up deletion | `CTestWorkflow::testCommit`, `testUnstage`, `testDelete`, `testCleanUp`, `testIgnoreRules`; `CTestMerge::testMerge`; `CTestDiffPatch::testPatch` (`CTestWorkflow.cpp`, `CTestMerge.cpp`, `CTestDiffPatch.cpp`). Filter flags (`--all`, `--loose`, `--clean`, `--modified`, `--added`, `--deleted`, `--missing`, `--ignored`) have no dedicated test |
| `stage` | Adds files to the stage | `CTestWorkflow::testCommit`, `testDelete` (`CTestWorkflow.cpp`) |
| `unstage` | Removes files from the stage without touching working folder files | `CTestWorkflow::testUnstage` (`CTestWorkflow.cpp`) |
| `revert` | Restores working folder files from the tip commit; `--allow-delete` deletes untracked files | `CTestWorkflow::testRevert` (`CTestWorkflow.cpp`) |
| `move` | Moves a file and preserves its object identifier through the stage into the next commit | `CTestWorkflow::testMove` (`CTestWorkflow.cpp`) |
| `remove` | Removes a file from tracking through the stage | `CTestWorkflow::testDelete` via `REMOVE()` (`CTestWorkflow.cpp`) |
| `commit` | Creates a commit from the stage with author and message, using `user.author` when `--author` is omitted | `CTestWorkflow::testCommit` (`CTestWorkflow.cpp`); `CTestConfig::testDefaultAuthor` for the configured author and explicit override |
| `amend` | Rewrites the tip commit with staged content, preserving parents; supports message-only rewrite and `user.author` fallback before keeping the tip author | `CTestWorkflow::testAmend` (`CTestWorkflow.cpp`); `CTestConfig::testDefaultAuthor`; rewrite path also exercised in `CTestRemote::testRemotePush`, `CTestServe::testServePush`, `CTestPrune::testPrune`, `CTestMassive::testMassive` |
| `config` | Manages global user configuration stored outside any repository (`user.author`, `init.defaultBranch`, `alias.<name>`); lists settings, gets, sets or unsets one key, validates keys and branch names, expands aliases with chain and recursion detection; `AZE_CONFIG_FILE` overrides the file path | `CTestConfig::testConfigValues`, `testDefaultAuthor`, `testDefaultBranch`, `testAliases`, `testGlobalScope` (`CTestConfig.cpp`) |
| `clean-up` | Clears the stage, restores tracked files, deletes loose files | `CTestWorkflow::testCleanUp` (`CTestWorkflow.cpp`) |
| `move-tip` | Moves the current branch tip to an existing commit and updates the working folder to that commit; refuses an empty or unknown commit identifier and a non-empty stage | `CTestWorkflow::testMoveTip` (`CTestWorkflow.cpp`) |

## Branches, history, diff, stash

| Feature (`aze` command) | Description | Covering test |
| --- | --- | --- |
| `create-branch`, `set-branch` | Creates a branch; switches the working folder to a branch tip | `CTestMerge::testMerge`, `testMergeErrorsAndResolution`; branch switching also exercised in `CTestMassive::testMassive`, `CTestPrune::testPrune`, `CTestRemote::testClone` |
| `delete-branch` | Deletes a branch file; refuses the current branch, unknown branches and unmerged branches with distinct codes; `--force` overrides the unmerged guard | `CTestMerge::testMergeErrorsAndResolution` (local engine, all guards plus `--force`); `CTestPrune::testPrune` (force deletion setup) |
| `list-branches` | Lists local branch names, excluding tags; marks the current branch with an asterisk | `CTestBranch::testListBranches` |
| `rename-branch` | Renames a branch file and moves the current branch pointer when the renamed branch is checked out; refuses unknown sources, tag sources and existing targets with distinct codes | `CTestBranch::testRenameBranch` |
| `create-tag`, `delete-tag`, `list-tags` | Creates a tag from the current branch tip; deletes a tag file with distinct codes; lists the tags; branch commands refuse tag names and tag commands refuse branch names; tags are never checked out | `CTestTag::testCreateTag`, `testTagGuards`, `testDeleteTag` |
| `merge` | Three-way merge of a branch onto the current branch; fast forward when the tip is an ancestor; `--no-fast-forward` forces a merge commit; conflicts use merge marker blocks; `--abort` restores the pre-merge tip and stage; `--continue` refuses unresolved markers, stages resolved files and commits the merge with its two parents and default or overridden message and author | `CTestMerge::testMerge` (multi-branch scenario with conflict at the end); `CTestMerge::testMergeErrorsAndResolution` (self merge, unknown branch, non-empty stage, dirty folder, clean merge, conflict, resolution with two parents, nothing to merge); `CTestMerge::testMergeAbortAndContinue` (no merge in progress, combined switches, plain commit and continue refusal on markers, continue with default message, abort and retry with custom message and author); `CTestMassive::testMassive` (`--no-fast-forward` merges plus one fast forward merge) |
| `log` | Lists branch history; `--graph` draws forks and merges | `CTestWorkflow::testAmend`; `CTestMerge::testMerge`, `testMergeErrorsAndResolution` (plain and `--graph`); `CTestPrune::testPrune`; `CTestCache::testCommitTreeListBinaryCache`, `testCommitTreeListTextCache`. Pagination (`--start`, `--count`) has no dedicated test |
| `diff` | Unified diff with revisions `tip`, `root`, `~N`, commit identifiers, `staged`, `unstaged`, `worktree`: no argument (tip against worktree), one revision (against worktree), two revisions, one file name; `staged` and `unstaged` partition the working folder changes relative to the tip, and `worktree` is their union | `CTestDiffPatch::testDiff` (no argument, `tip`, `tip~1`, single file; empty output on clean folder); `CTestDiffPatch::testWorkingRevisions` (staged only, non-staged only, union, cross-revision diffs, invalid revision codes); `CTestWorkflow::testCommit`, `testDelete`; `CTestMerge::testMerge` (two-commit form through `DIFF_LAST`) |
| `patch` | Applies a patch file to the working folder; fails on incompatible content | `CTestDiffPatch::testPatch` (`CTestDiffPatch.cpp`) |
| `save-stash`, `pop-stash` | Saves dirty files away and restores the working folder; restores stashed content back | `CTestMerge::testMerge` (unnamed stash save and pop). Named stashes have no dedicated test |
| `prune` | Mark-and-sweep of unreachable commits and objects; `--dry-run` lists without deleting; `--retention` sets the grace period in seconds | `CTestPrune::testPrune` (force-deleted branch, amended commit, dry run, real run, default retention grace period) (`CTestPrune.cpp`) |

## Remote collaboration (engine)

| Feature | Description | Covering test |
| --- | --- | --- |
| `push` (engine) | Announces branch and tip, answers the server tip, then builds a data request with missing commits and unshared objects only; applies it fast forward only; refuses rewritten tips and unknown tips; full requests stay accepted | `CTestRemote::testRemotePush` (full requests); `CTestRemote::testPushDelta` (announce, single-commit data, converged no-op, early rewritten-tip refusal); push path also in `CTestRemote::testPull`, `CTestCache::testCacheInvalidation` |
| `pull` (engine) | Pull request carries branch and local tip; response carries missing commits and unshared objects only, attributes only when converged, full history on unknown or divergent tip; response applies fast forward or three-way merge; divergent histories produce conflict markers | `CTestRemote::testPull` (convergence, second fast forward, up-to-date pull, divergent conflict, single-line conflict, unknown branch); `CTestRemote::testPullDelta` (full first pull, single-commit data, converged no-op, divergent full fallback with conflict) |
| `clone` (engine) | Creates `.aze` in the target folder and copies branches, commits and objects from the server response | `CTestRemote::testClone` (branch tips, file content, missing target folder argument, duplicate target refusal) |
| `push-tag`, `pull-tag` (engine) | Tags travel through the branch protocol with the object type as attribute; the receiver materializes the matching class; moving a tag tip is refused | `CTestTag::testPushPullTag` (push, converged re-push, pull into a fresh repository, move refusal) |
| `set-remote-host` | Stores the remote host name in repository information | No dedicated test |
| Network `push`, `pull`, `clone` through `CAzeClient` | Sends requests over `HTTP` and stores the server response | No dedicated test; engine and server layers are tested separately (see above and below) |
| `show` (`dump`) | Dumps the content of a database object by identifier: commit identifier dumps the stored commit document, file object identifier dumps the stored file content, several identifiers are concatenated, unknown identifier yields empty output | `CTestDiffPatch::testShow` (`CTestDiffPatch.cpp`) |
| `help`, `--version`, `--silent`, `--debug` | Help text and global output flags | No dedicated test |

## Server

| Feature | Description | Covering test |
| --- | --- | --- |
| `serve push` | Applies a push request through `CAzeServerProcessor::servePush`, including `JSON` round trip; answers announces through `servePushAnnounce` | `CTestServe::testServePush` (success, duplicate tip, non fast forward refusal, invalid tip refusal); `CTestServe::testServePushAnnounce` (empty tip, invalid announce, full then delta data, converged announce) |
| `serve delete-branch` | Applies a delete-branch request with branch name and force flag through the server layer | `CTestServe::testServeDeleteBranch` (success, unknown branch, missing name, current branch, unmerged branch, forced deletion) |
| Repository path confinement | Resolves the request path under the server base folder; refuses parent markers, empty segments, embedded separators, drive specifications | `CTestServe::testServePathIsolation` |
| `HTTP` and `HTTPS` connectivity | Listeners accept `GET` and `POST` and return the empty-request `JSON` result; covers `TCP`, `HTTP` framing, `TLS` and `JSON` layers | `CTestServe::testServeConnectivity` |
| `serve pull`, `serve clone` request dispatch | Routes pull and clone actions to the corresponding handlers; pull answers missing commits only through `CAzeServerProcessor::servePull` | `CTestServe::testServePullDelta` (full first pull, single-commit data, converged no-op, unknown branch); pull and clone logic is covered at engine level in `CTestRemote::testPull` and `CTestRemote::testClone` |
| Housekeeper automatic and periodic prune | Best-effort prune hook after `push` and `delete-branch` plus timer sweep over the repositories base path | No dedicated test; manual local `prune` is covered by `CTestPrune::testPrune` |

## Performance and scale

| Feature | Description | Covering test |
| --- | --- | --- |
| Working folder hash cache | File identifiers keyed by path, size and modification time; hit, miss, invalidation, clear, missing file handling | `CTestCache::testFileHashCache` |
| Cache invalidation | Tip and hash caches follow commit, amend, merge, received push and branch switch on the same repository instance | `CTestCache::testCacheInvalidation` |
| Commit parent cache, binary format | Persisted parent list through the destructor, reused by `log` and ancestor search | `CTestCache::testCommitTreeListBinaryCache` |
| Commit parent cache, text format | Same persistence with `--text-cache` (compressed `XML` instead of binary) | `CTestCache::testCommitTreeListTextCache` |
| Massive repository | Around 29 megabytes of deterministic files across commits, branches, merges with and without fast forward, amend, plus intermittent delta pushes of the current branch with final remote tip and content verification | `CTestMassive::testMassive` |

# Architecture

## XML files
The xml files should be compressed in production environment.
The extension of a compressed XML file is xmlc, which contains UTF8 text data compressed using Qt's built-in compression functions (qCompress and qUncompress).

## Identifiers
All identifiers are expressed using a SHA256 hex string.

## Repository structure

```
.aze
|- info.xml
|- branches
|  |- trunk.xml (.xmlc)
|  |- some-branch.xml (.xmlc)
|- stash
|- commits
|  |- 0123456789abcdef.xml (.xmlc)
|  |- fedbca9876543210.xml (.xmlc)
|  \- ...
\- objects
|  |- abcdef0123456789
|  |- 9876543210fedbca
|  \- ...
\- cache
   |- cache.bin (.xmlc with --text-cache)
   |- cache-<prefix>.bin (.xmlc with --text-cache)
   \- ...
```

## General information file structure (.aze/info.xml)

```
<info>
  <branches>
    current : String
  <stashList>
    <stash>
      id : Identifier
```

## Branch file structure
These files reside in .aze/branches.

```
<branch>
  <info>
    type   : String
    author : String
    date   : ISO 8601 Date String
    root   : Identifier (link to .aze/commits/<id>.xml (.xmlc))
    tip    : Identifier (link to .aze/commits/<id>.xml (.xmlc))
```

## Commit file structure
These files reside in .aze/commits.

```
<commit>
  <info>
    author  : String
    date    : ISO 8601 Date String
    parents : Comma separated Identifiers
  <message>
    String
  <user>
    <some key 1>
      some value 1
    <some key 2>
      some value 2
    ...
<files>
  some-folder-1/some-file-1.txt@Identifier\n
  some-folder-1/some-file-2.txt@Identifier\n
  some-folder-2/some-file-3.cpp@Identifier\n
  some-folder-2/some-file-4.h@Identifier
  ...
```

## Object files structure
These files reside in .aze/objects.

Each object file holds data for a single file in the repository.
A single object file may be referenced by many commits.

## Cache files structure
These files reside in .aze/cache.

Each shard file holds commit parent identifiers for a subset of commits.
A single shard file is rewritten when one of its entries changes.
The working folder hash cache holds no file; it lives in memory only.

```
<shard>
  prefix : String (hex routing prefix, empty for the root shard)
  <entry>
    key   : Identifier (commit identifier)
    <value>
      Identifier (parent identifier)
      ...
```

Binary shards (`*.bin`) hold the node tree in binary form.
Text shards (`*.xmlc` with `--text-cache`) hold compressed `XML` text.
Shard files are named `cache.bin` for the root shard and
`cache-<prefix>.bin` for the other shards, with `.xmlc`
instead of `.bin` in text mode. The routing table is rebuilt from the
folder listing. A missing cache resolves through commit files and warms
the shards again.

## Branching and merging

### Three-way merge

Apply (B-A) and (C-A) to [ A ] in order to create [ D ].

               [ A ]
                 |
                / \
      (B-A)    /   \    (C-A)
              /     \
             /       \
          [ B ]     [ C ]
            \         /
             \       /
              \     /
               \   /
                \ /
                 |
               [ D ]

In the following diagrams:
* Labels beginning with a C refer to a standard commit
* Labels beginning with a M refer to a merge commit

This sequence should be auto-tested.

### Step 1
Initial situation.

```
    Branch A root   Branch A tip
    v               v
  [CA1] - [CA2] - [CA3]
            |
            \---- [CB1] - [CB2] - [CB3]
            ^                       |^
            Branch B root           |Branch B tip
                                    |
                                    \---- [CC1] - [CC2]
                                    ^               ^
                                    Branch C root   Branch C tip
```

### Step 2
Merge B on A.
Common ancestor of CA3 and CB3 is CA2.

```
    Branch A root                           Branch A tip
    v                                       v
  [CA1] - [CA2] - [CA3] ----------------- [MA4]
            |                               |
            \---- [CB1] - [CB2] - [CB3] ----/
            ^                       |^
            Branch B root           |Branch B tip
                                    |
                                    \---- [CC1] - [CC2]
                                    ^               ^
                                    Branch C root   Branch C tip
```

### Step 3
Merge C on A.
Common ancestor of MA4 and CC2 is CB3.

```
    Branch A root                           Branch A tip
    v                                       v
  [CA1] - [CA2] - [CA3] ----------------- [MA4] --------- [MA5]
            |                               |               |
            \---- [CB1] - [CB2] - [CB3] ----/               |
            ^                       |^                      |
            Branch B root           |Branch B tip           |
                                    |                       |
                                    \---- [CC1] - [CC2] ----/
                                    ^               ^
                                    Branch C root   Branch C tip
```

### Step 4
Work on B and C.

```
    Branch A root                           Branch A tip
    v                                       v
  [CA1] - [CA2] - [CA3] ----------------- [MA4] --------- [MA5]
            |                               |               |
            \---- [CB1] - [CB2] - [CB3] ----/-------------- | --- [CB4] - [CB5]
            ^                       |                       |               ^
            Branch B root           |                       |               Branch B tip
                                    |                       |
                                    \---- [CC1] - [CC2] ----/ --- [CC3]
                                    ^                               ^
                                    Branch C root                   Branch C tip
```

### Step 5
Merge B on A.
Common ancestors of MA5 and CB5 is CB3.

```
    Branch A root                                                                   Branch A tip
    v                                                                               v
  [CA1] - [CA2] - [CA3] ----------------- [MA4] --------- [MA5] ----------------- [MA6]
            |                               |               |                       |
            \---- [CB1] - [CB2] - [CB3] ----/-------------- | --- [CB4] - [CB5] ----/
            ^                       |                       |               ^
            Branch B root           |                       |               Branch B tip
                                    |                       |
                                    \---- [CC1] - [CC2] ----/ --- [CC3]
                                    ^                               ^
                                    Branch B root                   Branch B tip
```

### Step 6
Merge A on C.
Common ancestors of CC3 and MA6 are multiple: CC2, CB3, CA2...

```
    Branch A root                                                                   Branch A tip
    v                                                                               v
  [CA1] - [CA2] - [CA3] ----------------- [MA4] --------- [MA5] ----------------- [MA6] ----\
            |                               |               |                       |       |
            \---- [CB1] - [CB2] - [CB3] ----/-------------- | --- [CB4] - [CB5] ----/       |
            ^                       |                       |               ^               |
            Branch B root           |                       |               Branch B tip    |
                                    |                       |                               |
                                    \---- [CC1] - [CC2] ----/ --- [CC3] ----------------- [MC4]
                                    ^                                                       ^
                                    Branch C root                                           Branch C tip
```

### Step 7
Work on B and C.

```
    Branch A root                                                                   Branch A tip
    v                                                                               v
  [CA1] - [CA2] - [CA3] ----------------- [MA4] --------- [MA5] ----------------- [MA6] ----\
            |                               |               |                       |       |
            \---- [CB1] - [CB2] - [CB3] ----/-------------- | --- [CB4] - [CB5] ----/------ | --- [CB6]
            ^                       |                       |               ^               |
            Branch B root           |                       |               Branch B tip    |
                                    |                       |                               |
                                    \---- [CC1] - [CC2] ----/ --- [CC3] ----------------- [MC4] - [CC5]
                                    ^                                                       ^
                                    Branch C root                                           Branch C tip
```

### Step 8
Merge B on A.
Common ancestor of CB6 and MA6 is CB5.

```
    Branch A root                                                                                           Branch A tip
    v                                                                                                       v
  [CA1] - [CA2] - [CA3] ----------------- [MA4] --------- [MA5] ----------------- [MA6] ----\-------------[MA7]
            |                               |               |                       |       |               |
            \---- [CB1] - [CB2] - [CB3] ----/-------------- | --- [CB4] - [CB5] ----/------ | --- [CB6] ----/
            ^                       |                       |                               |       ^
            Branch B root           |                       |                               |       Branch B tip
                                    |                       |                               |
                                    \---- [CC1] - [CC2] ----/ --- [CC3] ----------------- [MC4] - [CC5]
                                    ^                                                               ^
                                    Branch C root                                                   Branch C tip
```

### Step 9
Merge C on A.
Common ancestors of CC5 and MA7 are MA6, CB5...

```
    Branch A root                                                                                                   Branch A tip
    v                                                                                                               v
  [CA1] - [CA2] - [CA3] ----------------- [MA4] --------- [MA5] ----------------- [MA6] ----\-------------[MA7] - [MA8]
            |                               |               |                       |       |               |       |
            \---- [CB1] - [CB2] - [CB3] ----/-------------- | --- [CB4] - [CB5] ----/------ | --- [CB6] ----/       |
            ^                       |                       |                               |       ^               |
            Branch B root           |                       |                               |       Branch B tip    |
                                    |                       |                               |                       |
                                    \---- [CC1] - [CC2] ----/ --- [CC3] ----------------- [MC4] - [CC5] ------------/
                                    ^                                                               ^
                                    Branch C root                                                   Branch C tip
```

### Step 10
Merge A on B.

```
    Branch A root                                                                                                   Branch A tip
    v                                                                                                               v
  [CA1] - [CA2] - [CA3] ----------------- [MA4] --------- [MA5] ----------------- [MA6] ----\-------------[MA7] - [MA8] ---\
            |                               |               |                       |       |               |       |      |
            \---- [CB1] - [CB2] - [CB3] ----/-------------- | --- [CB4] - [CB5] ----/------ | --- [CB6] ----/------ | ---[MB7]
            ^                       |                       |                               |                       |      ^
            Branch B root           |                       |                               |                       |      Branch B tip
                                    |                       |                               |                       |
                                    \---- [CC1] - [CC2] ----/ --- [CC3] ----------------- [MC4] - [CC5] ------------/
                                    ^                                                               ^
                                    Branch C root                                                   Branch C tip
```

### Step 11
Work on B and C at same spot.

```
    Branch A root                                                                                                   Branch A tip
    v                                                                                                               v
  [CA1] - [CA2] - [CA3] ----------------- [MA4] --------- [MA5] ----------------- [MA6] ----\-------------[MA7] - [MA8] ---\
            |                               |               |                       |       |               |       |      |
            \---- [CB1] - [CB2] - [CB3] ----/-------------- | --- [CB4] - [CB5] ----/------ | --- [CB6] ----/------ | ---[MB7] - [CB8]
            ^                       |                       |                               |                       |              ^
            Branch B root           |                       |                               |                       |              Branch B tip
                                    |                       |                               |                       |
                                    \---- [CC1] - [CC2] ----/ --- [CC3] ----------------- [MC4] - [CC5] ------------/-- [CC6]
                                    ^                                                                                     ^
                                    Branch C root                                                                         Branch C tip
```

### Step 12
Merge C on B. Conflict.

```
    Branch A root                                                                                                   Branch A tip
    v                                                                                                               v
  [CA1] - [CA2] - [CA3] ----------------- [MA4] --------- [MA5] ----------------- [MA6] ----\-------------[MA7] - [MA8] ---\                        Branch B tip
            |                               |               |                       |       |               |       |      |                        v
            \---- [CB1] - [CB2] - [CB3] ----/-------------- | --- [CB4] - [CB5] ----/------ | --- [CB6] ----/------ | ---[MB7] - [CB8] ---------- [MB9]
            ^                       |                       |                               |                       |                               |
            Branch B root           |                       |                               |                       |                               |
                                    |                       |                               |                       |                               |
                                    \---- [CC1] - [CC2] ----/ --- [CC3] ----------------- [MC4] - [CC5] ------------/--- [CC6] ---------------------/
                                    ^                                                                                     ^
                                    Branch C root                                                                         Branch C tip
```

## Workflow samples

```
Working folder                Local database                   Remote database

```
