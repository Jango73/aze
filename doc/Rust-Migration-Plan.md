# Rust Migration Plan

## 1. Goal and constraints

Convert `aze` from C++/Qt6/CMake to Rust while preserving its domain behavior, command semantics, CLI surface, server security model and test coverage.

First task before any code or manifest: adapt `AGENTS.md` to Rust (naming rules below, trait-based command architecture, `aze_lib`/`aze` crate dependency direction, `cargo` build/test/CI commands, isolated `<repository>/tmp/aze-tests`). All later phases follow that updated `AGENTS.md`.

Confirmed decisions:

| Area | Decision |
| --- | --- |
| Transition | Parallel Rust workspace beside the C++ tree; C++ stays runnable as a behavioral oracle until parity, then is removed |
| On-disk format | New Rust-native format (`serde` + `bincode` + `flate2`) with a one-way importer from legacy `.aze`; no byte compatibility with C++ peers |
| Git conversion | `gix` (gitoxide) for loose objects, packs, delta resolution and refs |
| Diff / three-way merge | `similar` for unified diff and patch application, `diffy` for three-way merge, with an adapter preserving Aze's hunk syntax and conflict markers |
| Network stack | `tokio` + `axum` + `rustls` (server), `reqwest` with `rustls-tls` (client) |
| Naming in `.rs` files | PascalCase for EVERY identifier declared in `.rs` files: types, traits, enum variants, functions, methods, variables, fields, constants, module declarations and macros. No snake_case or SCREAMING_SNAKE_CASE identifiers in `.rs` |
| Naming outside `.rs` files | Standard Rust convention applies: `snake_case` crate names in `Cargo.toml`, `snake_case` `.rs` file names and script names, `SCREAMING_SNAKE_CASE` constants in non-Rust files, PascalCase for documented Rust identifiers in Markdown |
| Toolchain compatibility | `#![allow(non_snake_case, non_upper_case_globals)]` in each crate root so `rustc`/`clippy` accept PascalCase functions, variables, constants and modules; `#[path = "<snake_case_file>.rs"]` maps PascalCase `mod` declarations onto the snake_case file names |
| Data literals | String literals for `.aze` paths, CLI flags, JSON protocol keys and file contents are data, not identifiers, and keep their existing spelling to preserve behavior |

Architecture rules to carry into the Rust `AGENTS.md`:

- Unidirectional dependency: the `aze` application crate depends on `aze_lib`; `aze_lib` never depends on the application.
- Every user-facing operation goes through a command struct implementing a `Command` interface, invoked through `Repository` or `RemoteRepository`. The CLI crate only parses arguments, orchestrates calls and formats output.
- Behavior shared by multiple places lives in `aze_lib`, never duplicated in the application crate.
- No global mutable state; context is passed explicitly.
- Tests run isolated in `<repository>/tmp/aze-tests`, located from the binary path, never in the source tree or the process working directory.
- English documentation and output; files under 1000 lines, split by responsibility; deterministic `BTreeMap`/`BTreeSet` where ordering affects generated identifiers or output.

## 2. Current inventory and reduction scope

| Area | Current state | Rust target |
| --- | --- | --- |
| `AzeLib` | 145 `.cpp`/`.h` files across core, `commands/`, `commits/`, `objects/`, `git/`, `zip/` | `aze_lib` crate, organized into the same module files with snake_case file names and PascalCase Rust identifiers |
| Commands | `CBaseCommand` + 33 concrete `C*Command` classes | `Command` trait + 33 command structs |
| qt-plus | 38 `.cpp` files compiled into `aze_lib` | Only 7 components are actually used; all others are dropped |
| dtl | Git submodule, 9 headers, used only in `CUtils.cpp` | Removed; replaced by `similar` + `diffy` + adapter |
| `Aze` app | 23 `.cpp` files: client (local/remote), server, tests | Single `aze` binary crate with `client`, `server`, `tests` modules |
| Tests | 11 suites, 48 test methods, ~5800 lines of `CTest*.cpp` | 11 Rust test modules, 48+ `#[test]` functions, plus `aze run-tests` entry point |

### Used subset of qt-plus (everything else is unused and dropped)

| qt-plus component | Used by | Rust replacement |
| --- | --- | --- |
| `CXMLNode` (XML, JSON, zlib XMLC, QDataStream BIN) | `AzeLib` objects/protocol/cache, client, server, tests | `serde` + `bincode` + `flate2`; `quick-xml` only in the legacy importer |
| `Macros.h` (`QDictionary`, `IS_NULL`, `OUT_ERROR`, property macros) | Nearly all headers | Plain Rust structs, getters/setters, `Result`/`?` |
| `CLazyPointer` | `CRepository` current branch, staging/root/tip commits | `OnceCell`/`Option` fields with explicit lazy load methods on `Repository` |
| `File/CFileUtilities::concernedFiles` | `CAzeClient::processWildCards` | `glob` + `walkdir` helper in `aze_lib::Utils` |
| `File/CDirectoryListing` | `CCommitFunctions::folderAsCommit` | `walkdir` in `aze_lib::Commits` |
| `File/CShardFileStore` | `CCommitTreeList` parent cache | Sharded `bincode` store in `aze_lib::Cache`, preserving 2000-entry splitting |
| `Web/CHTTPServer` + `CDynamicHTTPServer` + `CWebContext` + `WebControls` | `CAzeServerProcessor` inherits `CDynamicHTTPServer` and overrides `getContent` | `axum` + `rustls` HTTP layer; web controls, localization, sessions, flood monitor, blacklists and static folders are unused by Aze and are not ported |
| `CSecureContext`, `RSA`, `ROKE`, `CLogger`, `CTracableMutex`, `CSingletonPool`, `CXMLNodable`, `CTextGenerator`, `CTimeSampler` | Compiled into `aze_lib`, never included by Aze/AzeLib sources | Dropped entirely (no transitive C++ dependency) |

### Unused Qt modules removed

`Qt6::Xml`, `Qt6::Test`, `Qt6::Network`, `Qt6::Core` disappear. No Qt runtime remains; Debian dependencies and CI scripts are updated accordingly.

## 3. Target workspace layout

File names stay snake_case (Rust norm outside `.rs` content); module declarations inside `.rs` are PascalCase via `#[path]` attributes, and every identifier declared in those files is PascalCase.

```text
Cargo.toml                  # workspace: members = ["aze_lib", "aze"]
aze_lib/
  Cargo.toml                # lib name "aze_lib"
  src/
    lib.rs
    error.rs                # Error enum with 0x00..=0x4C codes, detail, exit code
    enums.rs                # BranchType, FileStatus, FileAttribute (bitflags)
    strings.rs              # protocol keys, folder names, markers, separators
    utils.rs                # SHA256 hex ids, base64 "B64:", paths, dates, wildcards
    document.rs             # serde-based tree document replacing CXMLNode
    storage/
      mod.rs                # Database: .aze layout, read/write info, files, objects
      native.rs             # bincode + flate2 encoding, header/version tag
      legacy.rs             # one-way legacy .aze importer
      hash_cache.rs         # FileHashCache equivalent
    cache/
      mod.rs                # CommitTreeList equivalent, sharded parent cache
    objects/
      mod.rs                # AzeObject trait, ObjectHeader
      commit.rs             # Commit, FileEntry map, authors, parents, message
      branch.rs             # Branch (branch or tag)
      stash.rs              # Stash
      working_folder.rs     # WorkingFolderWriter
    commits/
      mod.rs                # CommitFunctions, tree traversal, log graph, status
      diff.rs               # unified diff + patch adapter (similar)
      merge.rs              # three-way merge + conflict markers (diffy)
      prune.rs              # mark-and-sweep reachability
    commands/
      mod.rs                # Command trait, CommandContext, shared payload helpers
      <one module per command group>
    repository.rs           # Repository facade: instantiates and runs commands
    remote/
      mod.rs                # RemoteRepository request/response builders
      protocol.rs           # versioned serde JSON request/response types
      handler.rs            # server-side RequestHandler (pull/push/announce/clone/delete-branch)
    git/                    # gix-backed Git repository reader and conversion
    zip/                    # git-backup.zip writer via the `zip` crate
aze/
  Cargo.toml                # bin name "aze", depends on aze_lib
  src/
    main.rs                 # "run-tests", "serve", "import-legacy", client dispatch
    client/
      mod.rs                # CLI parsing (clap), command orchestration, output
      arguments.rs          # CConstants command/switch table and help text
      local.rs              # local command handlers
      remote.rs             # reqwest transport + remote command handlers
    server/
      mod.rs                # configuration validation, axum server bootstrap
      arguments.rs          # clap server options
      http.rs               # routes, body limits, path confinement, post-serve hook
      tls.rs                # rustls PEM cert/key, optional mTLS client CA
      housekeeper.rs        # threshold-gated and periodic prune (tokio::time::interval)
    tests/
      mod.rs                # CTestAze equivalent runner, test fixture, isolation
      workflow.rs, branch.rs, convert_git.rs, merge.rs, diff_patch.rs, remote.rs, serve.rs, tag.rs, cache.rs, prune.rs, massive.rs
```

`Aze/sources`, `AzeLib/sources`, `qt-plus`, `AzeLib/sources/dtl` and the CMake files remain untouched until Phase 9 so the C++ binary stays available as the oracle. The new root `Cargo.toml` is added without modifying CMake.

## 4. Rust crate dependencies

| Purpose | Crate | Notes |
| --- | --- | --- |
| Serialization / native format | `serde`, `serde_json`, `bincode`, `flate2` | `bincode` 2.x for compact deterministic files, `flate2` zlib framing; JSON for HTTP and human-readable exports |
| Hashing / encoding | `sha2`, `hex`, `base64` | SHA256 lowercase hex IDs, `B64:` prefixed object payloads |
| Diff / patch / merge | `similar`, `diffy` | Adapter normalizes hunk headers (`@@`) and conflict markers to Aze's existing tokens; `regex` for diff splitting |
| Git import | `gix` | Loose objects, pack/idx v2, OFS/REF delta resolution, refs and tags |
| ZIP backup | `zip`, `flate2` | Replaces `CZipArchiveWriter` and `CInflateStream` (hand-written DEFLATE decoder removed) |
| CLI | `clap` (derive) | Replaces `QCommandLineParser` and `CConstants::initCommandMap` |
| HTTP server / TLS | `tokio`, `axum`, `rustls`, `rustls-pemfile`, `tokio-rustls` | Bind address/port, HTTP + HTTPS, optional client-cert verification against `--ssl-ca` |
| HTTP client | `reqwest` (rustls-tls, blocking or async) | Replaces `QNetworkAccessManager` + `QEventLoop` |
| Filesystem / paths / time | `std::fs`, `walkdir`, `glob`, `chrono`, `same-file` | Path confinement with canonicalization and symlink checks |
| Legacy importer | `quick-xml`, `flate2` | Plus a small Qt `QDataStream` (`Qt_6_0`) big-endian reader for `.bin` cache shards |
| Bitflags | `bitflags` | `FileAttribute` |
| Tests | `cargo test`, `assert_cmd` (optional) | `aze run-tests` runs the same test functions sequentially |

No third-party crate beyond this list is added without approval.

## 5. OOP model without inheritance

The C++ `QObject` base, `Q_FAST_PROPERTY` macros, signals/slots and parent-owned raw pointers are replaced by composition, traits and owned values.

```rust
pub trait Command {
    fn Execute(&mut self, Context: &mut CommandContext) -> Result<(), AzeError>;
}

pub trait AzeObject {
    fn Id(&self) -> &str;
    fn Date(&self) -> &DateTime<Utc>;
    fn ToDocument(&self) -> Result<Document, AzeError>;
    fn FromDocument(Doc: &Document, Id: &str) -> Result<Self, AzeError>
    where
        Self: Sized;
}
```

- `Command` is object-safe (`Box<dyn Command>` / `&mut dyn Command`), matching the current polymorphic `CBaseCommand::execute()` interface without inheritance. Each command owns its parameters and its output; the `Repository` facade constructs the concrete struct and calls `Execute`, so no domain logic leaks into the CLI crate.
- `CommandContext` carries `&mut Repository` plus output sinks (stdout/stderr writers) and injectable collaborators (`HttpClient`, `Clock`), replacing `CRepository`'s scattered `tellError`/`tellInfo`/`silent`/`debug` flags.
- `AzeObject` replaces `CObject::toNode()` / `fromNode()` polymorphism. Shared `id` and `date` live in an `ObjectHeader` field embedded by `Commit`, `Branch`, `Tag` and `Stash`.
- `RequestHandler` trait in `aze_lib::Remote::Handler` replaces the static `servePull`/`servePush`/... function-pointer map in `CAzeServerProcessor`. The server implements HTTP framing and calls this handler; tests call the handler directly with an in-memory context, exactly as `CTestServe` does today, but now through the library layer.
- Error handling uses `Result<T, AzeError>` where `AzeError` holds the `#[repr(u8)]` error code (0x00..=0x4C) and an optional detail string. Exit codes remain identical to `CConstants` / `CError::toExitCode`.

## 6. Data and protocol format (new native format)

- Folder layout stays `.aze/` with `info`, `branches`, `commits`, `objects`, `stash`, `cache`, `git-backup.zip` so tools and mental models carry over.
- `info`, branch, commit and stash files use `bincode` with a versioned header (magic + format version), compressed with `flate2` zlib; extension `.abin` (or `.bin` to minimize confusion with cache shards).
- Object files remain raw bytes named by their SHA256 hex identifier; commit file maps keep the `relative/path@sha256` entry semantics so stage, status, merge and log algorithms translate directly.
- Commit identifiers continue to be SHA256 of the canonical serialized commit document; `shortId()` remains the first half of the hex string.
- Working-folder hash cache stays in memory, keyed by path with size + mtime validation; commit-parent cache uses sharded bincode files with 2000-entry splitting, matching `CShardFileStore`.
- HTTP payloads are versioned `serde_json` with typed fields (`request`, `branch`, `root`, `tip`, `commit`, `object`, `result`, `code`, `error`), removing `CXMLNode`'s string-coercion quirks. Object bytes travel as base64 strings.
- `--text-cache` has no counterpart in the native binary format: keep the CLI flag accepted as a no-op for script compatibility or drop it during Phase 9 (to be confirmed at implementation time).

### One-way legacy importer

`aze import-legacy <path>` (or `aze_lib::Storage::Legacy::ImportRepository`) reads an existing C++ `.aze` folder and writes the native format:

1. Parse `.aze/info.xml` and `.aze/info.xmlc` with `quick-xml` / `flate2` (zlib-compressed UTF-8 XML with Qt XML escaping rules).
2. Parse branch and commit files (`.xml` / `.xmlc`), stash files and cache shards (`.bin` via Qt `QDataStream::Qt_6_0` big-endian reader: `quint32` byte-order marker, UTF-16 `QString` with `0xFFFF` null sentinel, `QMap<QString, QString>` ordered keys, `QList<CXMLNode>` counts).
3. Copy raw `objects/<sha256>` files unchanged and re-serialize metadata into the native layout.
4. Report skipped or malformed cache shards as rebuildable (the parent cache can always be reconstructed from commit files).

Importer fixtures are generated by the C++ oracle before Phase 9.

## 7. Component-by-component mapping

Rust paths reference PascalCase module names declared via `#[path]` over the snake_case files in section 3.

| C++ component | Rust implementation |
| --- | --- |
| `CError`, `CEnums`, `CStrings`, `CUtils` (`idFrom*`, base64, paths, `sameIds`, keywords/deltas) | `error.rs`, `enums.rs`, `strings.rs`, `utils.rs`; diff helpers move to `commits/diff.rs` |
| `CXMLNode` | `document.rs` (typed `serde` structs for protocol/storage) + `quick-xml` legacy reader |
| `CDatabase` | `Storage::Database` owning `RootPath`, canonical path checks, read/write methods |
| `CObject`, `CCommit`, `CBranch`, `CTag`, `CStash`, `CFileEntry`, `CFile`, `CFileAttributes` | `Objects::*` structs + `AzeObject` trait; `FileAttributes` via `bitflags` |
| `CWorkingFolderWriter` | `Objects::WorkingFolder` with atomic write and permissions handling |
| `CCommitFunctions`, `CCommitDiffFunctions`, `CCommitMergeFunctions` | `Commits`, `Commits::Diff`, `Commits::Merge` |
| `CUtils::unifiedDiff`, `applyUnifiedDiff`, `applyThreeWayMerge`, `splitDiff` | `similar` unified diff/patch + `diffy` three-way merge behind `Commits::Diff` adapter |
| `CCommitTreeList` + `CShardFileStore` | `Cache::CommitTreeList` with sharded bincode files |
| `CFileHashCache` | `Storage::HashCache::FileHashCache` |
| `CRepository` (lazy `CLazyPointer` members, `Q_FAST_PROPERTY`) | `Repository` (crate-root re-export) with `OnceCell` lazy commit/branch loaders and `Invalidate*` methods |
| `CBaseCommand` + 33 `C*Command` | `Commands::*` implementing `Command`; shared `StorePayloadObjects` / `StorePayloadCommits` in `Commands` |
| `CRemoteRepository` (push announce, delta push, pull, clone, tags, delete branch) | `Remote::RemoteRepository` building `Remote::Protocol::*` values and applying responses via commands |
| `CGit*` (loose objects, pack idx, OFS/REF delta, refs, commit/tree/tag parsing) + `CConvertGitCommand` | `Git::*` backed by `gix`, feeding `CConvertGitCommand` equivalent; `.git` backup written via `zip` crate |
| `CZipArchive`, `CZipArchiveWriter`, `CInflateStream` | `zip` crate + `flate2`; hand-written DEFLATE bit reader removed |
| `CAzeClient`, `CAzeClient_Local`, `CAzeClient_Remote`, `CAzeClientArguments`, `CConstants` | `aze/src/client/*` using `clap` + `reqwest`; CLI remains a thin orchestrator |
| `CAzeServer`, `CAzeServerArguments`, `CAzeServerProcessor`, `CAzeHousekeeper` | `aze/src/server/*` using `axum` + `rustls` + `tokio`; `RequestHandler` lives in `aze_lib` |
| `CTestAze`, `CTestFixture`, `CTestMacros`, 11 `CTest*` suites | `aze/src/tests/*`; `aze run-tests` executes all suites sequentially in `<repo>/tmp/aze-tests` |

## 8. Execution phases

Each phase ends with both the C++ oracle (`./scripts/linux/ci-local.sh`) and the Rust checks (`./scripts/linux/ci-rust.sh`, `cargo test`, `cargo clippy`, `cargo fmt --check`) passing on equivalent scenarios.

1. **Phase 0 - Adapt `AGENTS.md` and scaffold.** First rewrite `AGENTS.md` for Rust: PascalCase for every identifier in `.rs`, standard Rust naming outside `.rs`, trait-based command architecture, `aze_lib`/`aze` dependency direction, `cargo` build/test/CI commands, isolated `<repository>/tmp/aze-tests`. Then add workspace `Cargo.toml`, `aze_lib`/`aze` crate manifests, `scripts/linux/ci-rust.sh`, and a parity runner that executes the same command sequence against both binaries from separate isolated folders, comparing exit codes, stdout/stderr and the resulting file tree (paths and SHA256 hashes, ignoring format-only files).
2. **Phase 1 - Foundations.** Port `error.rs`, `enums.rs`, `strings.rs`, `utils.rs`, `document.rs`, `storage/native.rs` and `storage/hash_cache.rs` with PascalCase identifiers. Verify ID generation, base64 payloads, compression and path helpers against C++ oracle outputs.
3. **Phase 2 - Domain objects and caches.** `Objects::*`, `Cache::CommitTreeList`, `WorkingFolder`, `Storage::Database`. Read/write round-trip parity on oracle-generated repositories.
4. **Phase 3 - Commit algorithms.** `Commits::*`, diff/patch/merge adapters. Port unified diff output shape, `tip~1`/keyword/delta resolution, status computation, log graph, three-way merge and conflict marker blocks.
5. **Phase 4 - Command layer.** Port `Command` trait, `CommandContext` and all 33 commands; expose the full local command surface through `Repository`. Verify every local workflow test against the C++ oracle.
6. **Phase 5 - Remote engine and server handler.** `Remote::Protocol`, `Remote::RemoteRepository`, `RequestHandler` with pull, push, push-announce, clone, delete-branch, push-tag and pull-tag; repository path confinement, payload size limits and error-code responses.
7. **Phase 6 - Application.** `clap` client CLI (all commands and switches), `axum`/`rustls` server with `--base-path`, `--bind-address`, HTTP/HTTPS, optional `--ssl-verify-peer` + `--ssl-ca`, housekeeper periodic and threshold-gated prune, `import-legacy` subcommand.
8. **Phase 7 - Legacy importer.** Implement `Storage::Legacy`, then validate by importing C++-generated repositories (including sharded binary caches, stashes, tags and compressed XMLC files) and running the full Rust test suite on the imported copies.
9. **Phase 8 - Test suite port.** Translate the 11 suites and 48 test methods, keeping `<repository>/tmp/aze-tests` isolation (locate workspace root from the executable path via `Cargo.toml`) and sequential execution for filesystem tests (pass a fixture lock or run `aze run-tests` with `--test-threads=1`; no global mutable state).
10. **Phase 9 - Cutover.** After full parity, remove `Aze/`, `AzeLib/`, `qt-plus/`, root `CMakeLists.txt`, CMake-based `scripts/linux/*`, `debian/` Qt dependencies and GitHub Qt workflow; switch `scripts/linux/{build,ci-local,serve,clean,package}.sh` to Cargo; update `README.md`, `doc/Aze.md` (native format section), `doc/Server-Security-Report.md` and keep `AGENTS.md` aligned with the final crate and script names. Keep a final tagged C++ snapshot for reference.

## 9. Server behavior to preserve

- Defaults: HTTP port 80, bind address `127.0.0.1`, explicit `--base-path` mandatory (refuse to serve the working folder by default).
- HTTPS only when `--https-port > 0`, requiring `--ssl-cert` and `--ssl-key` PEM files; optional `--ssl-verify-peer` (+ `--ssl-ca`) for mutual TLS.
- Path confinement: reject empty path segments, `.`, `..`, embedded `/`, `\`, `:` and any canonical resolution outside the base folder; reverify canonical path after opening a repository to defend against symlink swaps.
- Payload limits: POST body 32 MiB, 100000 commit nodes per push, 64 MiB decoded object size; reject before parsing or storing.
- Engine calls run synchronously inside `tokio::task::spawn_blocking` with a fresh `Repository` per request, mirroring the current per-request C++ instance and avoiding shared mutable repository state.
- Post-serve best-effort prune hook for `push` and `delete-branch` (threshold 500 files, 86400 s retention), plus a 1-hour periodic sweep.
- Authentication and authorization stay delegated to the frontal proxy as documented in the current client (`postNetworkRequest`); no auth layer is added.

## 10. Risks and details to confirm during implementation

- Exact unified hunk headers and conflict marker strings must be compared with C++ oracle output before finalizing the `similar`/`diffy` adapter.
- Qt `QDataStream` `.bin` shard decoding in the importer must handle UTF-16 `QString` surrogates and `0xFFFF` null strings; validate against real shards from `CTestCache`.
- `CXMLNode::parseJSON` coerces all scalars to strings; the new typed JSON protocol is intentionally stricter, so mixed C++/Rust server-client interoperability is not supported (consistent with the new-format decision).
- `--text-cache` becomes obsolete with the native binary format; decide at Phase 6 whether to keep a deprecated no-op flag or remove it from the CLI.
- `CZipArchiveWriter` wrote raw DEFLATE with Unix mode bits; the `zip` crate must be configured with matching Unix permissions and symlink entries for `git-backup.zip` (the archive is a backup artifact, not a cross-tool protocol).
