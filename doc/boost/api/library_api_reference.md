# jzintv Library API Reference (Official Consumer Contract Tracker)

## Status
- Official contract tracker for library consumers.
- Phase 1 stable lifecycle API is complete and published.
- Phase 2.1, Phase 2.2, and Phase 2.3 entries are implemented and validated.
- Phase 3.1 framebuffer publication/read APIs are implemented and validated.
- Phase 4.0 pause-state observability API is implemented and validated.
- Phase 4.1 input injection APIs are implemented and validated.
- Phase 5.0 video-mode selection API is implemented (headless default, pre-start setter).
- Phase 5.1 host option/diagnostics setter API is implemented (pre-start; supports constrained targets that cannot set process env vars).
- Phase 7 emulator log-stream APIs are implemented (host-pollable in-memory stdout/stderr capture with retention across run exit).
- Phase 10 host command channel API is implemented (event-action injection by name, e.g. `PAUSE`, `RESET`, `QUIT`).
- Phase 10 memory access APIs are implemented (single-word read/write and bounded range read over 16-bit address space).
- This is a living document and is the source of truth for API status.

## Purpose
This document defines the outward-facing C API for launching and stopping jzintv through a shared library (`jzintv.dll` on Windows).

## Stability Intent
The lifecycle endpoints below are intended as the foundational public API contract. Future phases should extend this API additively.

## Official API Status Ledger
| Endpoint | Status | Introduced In | Notes |
|---|---|---|---|
| `jzintv_lib_create` | Stable | Phase 1 | Foundational lifecycle API. |
| `jzintv_lib_start` | Stable | Phase 1 | Blocking compatibility start API. |
| `jzintv_lib_destroy` | Stable | Phase 1 | Context teardown API. |
| `jzintv_lib_get_last_error` | Stable | Phase 1 | Bridge-owned context-scoped error text. |
| `jzintv_lib_get_api_version` | Stable | Phase 1 | API/ABI compatibility identity. |
| `jzintv_lib_get_build_id` | Stable | Phase 2.1 | Implemented and smoke-validated. Build traceability identity (`YYMMDDHHmm`). |
| `jzintv_lib_start_async` | Stable | Phase 2.2 | Implemented and validated. Non-blocking lifecycle start. |
| `jzintv_lib_stop` | Stable | Phase 2.2 | Implemented and validated. Additive stop control for async lifecycle. |
| `jzintv_lib_get_state` | Stable | Phase 2.2 | Implemented and validated. Runtime lifecycle state query. |
| `jzintv_lib_wait` | Stable | Phase 2.2 | Implemented and validated. Wait/join-style lifecycle synchronization. |
| `jzintv_lib_set_stdio_log_path` | Deprecated | Phase 2.3 | Legacy file-based stdout/stderr capture path. Supported for compatibility; new integrations should use Phase 7 in-memory log APIs. |
| `jzintv_lib_log_enable` | Stable | Phase 7 | Enables/disables in-memory emulator log capture queue. |
| `jzintv_lib_log_poll` | Stable | Phase 7 | Non-blocking dequeue of captured emulator log messages. |
| `jzintv_lib_log_get_stats` | Stable | Phase 7 | Queue telemetry (`next_seq`, depth, dropped). |
| `jzintv_lib_log_clear` | Stable | Phase 7 | Explicit host-controlled clear of retained captured logs. |
| `jzintv_lib_fb_enable` | Stable | Phase 3.1 | Implemented and validated. Framebuffer publication toggle for context. |
| `jzintv_lib_fb_get_info` | Stable | Phase 3.1 | Implemented and validated. Framebuffer metadata query (size/stride/format/sequence). |
| `jzintv_lib_fb_read_argb32` | Stable | Phase 3.1 | Implemented and validated. Latest-frame copy-out API in ARGB32 format. |
| `jzintv_lib_get_pause_state` | Stable | Phase 4.0 | Implemented and validated. Host pause-state observability for input/menu ownership coordination. |
| `jzintv_lib_input_send_named` | Stable | Phase 4.1 | Implemented and validated. Host input submission by event-name symbol. |
| `jzintv_lib_input_send_num` | Stable | Phase 4.1 | Implemented and validated. Host input submission by numeric event ID. |
| `jzintv_lib_input_release_all` | Stable | Phase 4.1 | Implemented and validated. Host-requested release of active input state (focus/menu transitions). |
| `jzintv_lib_input_send_sdl_key` | Stable | Phase 9.4 | Implemented. Translate SDL-style key primitives through core key tables and inject result. |
| `jzintv_lib_input_send_sdl_joy_button` | Stable | Phase 9.4 | Implemented. Translate SDL-style joystick button primitives through core joystick decode and inject result. |
| `jzintv_lib_input_send_sdl_joy_hat` | Stable | Phase 9.4 | Implemented. Translate SDL-style joystick hat primitives through core joystick decode and inject result. |
| `jzintv_lib_input_send_sdl_joy_axis` | Stable | Phase 9.4 | Implemented. Translate SDL-style joystick axis primitives through core joystick decode and inject result. |
| `jzintv_lib_cmd_send_action` | Stable | Phase 10 | Implemented. Submit a host command as an Event Action string (same identifiers as `kbdhackfile` actions). |
| `jzintv_lib_mem_read_u16` | Stable | Phase 10.3 | Implemented. Read one 16-bit word from emulator memory using read-safe access modes (`PEEK`, `CPU`). |
| `jzintv_lib_mem_write_u16` | Stable | Phase 10.3 | Implemented. Write one 16-bit word to emulator memory using write-safe access modes (`CPU`, `POKE`). |
| `jzintv_lib_mem_read_range_u16` | Stable | Phase 10.4 | Implemented. Read bounded contiguous memory ranges (up to 4096 words per call). |
| `jzintv_lib_set_video_mode` | Stable | Phase 5.0 | Implemented. Pre-start video mode selection; default mode is headless for library contexts. |
| `jzintv_lib_set_option` | Stable | Phase 5.1 | Implemented. Pre-start host-controlled options/diagnostics hook (no OS env var mechanism required). |

Status definitions:
- Stable: Implemented and committed contract for consumers.
- Planned: Approved direction, signature/behavior not yet finalized.
- Deprecated: Supported for compatibility, discouraged for new integrations.

## Naming Convention
- All exported symbols use the prefix `jzintv_lib_`.
- Function names use lowercase snake_case.
- Lifecycle verbs are consistent:
  - create → start → destroy

## Phase 1 Official Endpoints
- `jzintv_lib_create`
- `jzintv_lib_start`
- `jzintv_lib_destroy`
- `jzintv_lib_get_last_error`
- `jzintv_lib_get_api_version`

`jzintv_lib_stop` is intentionally deferred for blocking-start Phase 1 and will be evaluated in a later phase (likely alongside async/threaded start behavior).

## Notes
- Draft signatures now exist in `include/jzintv_lib.h` and remain subject to Phase 1.1 implementation review.
- Initial launch behavior uses pass-through configuration approach aligned with existing jzintv startup flow.
- `jzintv_lib_start` is defined as a handoff call: the library passes CLI-style arguments to the emulator entrypoint.
- The library does not own game-loop behavior; the emulator core decides what to initialize and whether a loop starts.
- Harness execution contract for Phase 1 smoke is maintained at `test/harness/api_smoke/README.md`.

## Phase 2 Roadmap (Planned)
Planned sequencing:
- Phase 2.1: Add `jzintv_lib_get_build_id` (implemented).
- Phase 2.2: Add async lifecycle APIs (`start_async`, `stop`, `get_state`, `wait`) while preserving blocking `start` compatibility (implemented).
- Phase 2.3: Build interactive Rust GUI harness for ongoing validation (implemented and validated under `test/harness/gui/rust/`).
- Phase 3.1: Add framebuffer publication/read APIs for display sharing in mirror mode (implemented and validated).
- Phase 4.0: Add host-readable pause-state observability API (implemented and validated).
- Phase 4.1: Add host input submission APIs for alternate frontends (implemented and validated).
- Phase 5.0: Add pre-start video-mode selection API (`jzintv_lib_set_video_mode`) with headless default (implemented).
- Phase 5.1: Add pre-start host option/diagnostics setter API (`jzintv_lib_set_option`) for constrained targets (implemented).
- Phase 7: Add host-pollable in-memory emulator stdout/stderr log stream APIs (implemented).
- Phase 10: Add host command channel API and memory access APIs (`cmd_send_action`, `mem_read_u16`, `mem_write_u16`, `mem_read_range_u16`) (implemented).

Phase 2 planning details are tracked in `_spec/phase_2_library_evolution_plan.md`.

Phase 3 planning details are tracked in `_spec/phase_3_framebuffer_design_plan.md`.

Phase 4 planning details are tracked in `_spec/phase_4_input_injection_plan.md`.

Phase 2.3 scaffold policy note:
- Default DLL target for harness validation is repository build output `bin/windows/jzintv.dll`.
- Optional override is supported via `JZINTV_DLL_PATH`.
- Harness flow avoids copying DLLs into app-local directories to preserve a single source of truth.
- Validation evidence: `doc/boost/build/logs/windows/phase2_3_gui_smoke_20260213_134500.log`.

## Phase 2.1 Detail: `jzintv_lib_get_build_id` (Implemented)

### Intent
`jzintv_lib_get_build_id` exposes build-traceability identity directly through API so host applications can record exactly which binary build is loaded.

### Signature
```c
const char *jzintv_lib_get_build_id(void);
```

### Return Value
- Returns pointer to a process-lifetime constant NUL-terminated build ID string.
- Build ID format target is `YYMMDDHHmm`.

### Behavior Notes
- Caller must not free or modify returned pointer.
- Value must be stable across repeated calls in-process.
- API should not require an active context (`create` is not required before calling).
- If a canonical numeric build ID is unavailable at runtime, implementation should still return a non-empty sentinel string (for example `unknown`) instead of `NULL`.

### Versioning Distinction
- Use `jzintv_lib_get_api_version` for API/ABI compatibility decisions.
- Use `jzintv_lib_get_build_id` for binary traceability and test evidence correlation.

### Acceptance (Phase 2.1)
- Returns non-NULL and non-empty string.
- Returns stable value across repeated calls in same process.
- Existing Phase 1 endpoints remain behaviorally unchanged.
- Windows smoke evidence: `doc/boost/build/logs/windows/phase2_1_smoketest_20260213_095651.log`.

## Phase 2.2 Detail: Async Lifecycle Contract (Implemented)

### Intent
Provide additive non-blocking lifecycle control while preserving blocking `jzintv_lib_start` compatibility.

### Terminology (Stop vs Wait vs Pause)
- `stop` requests runtime shutdown and maps to runtime control flow.
- `wait` is host-thread join/synchronization on lifecycle completion and is not a runtime command.
- `pause`/`reset` are runtime action commands on a separate action-injection path.

Design foundation reference:
- `_spec/phase_2_queue_substrate_design.md` defines the queue substrate used by these APIs.

### Types
```c
typedef enum jzintv_lib_state_e {
    JZINTV_LIB_STATE_CREATED = 1,
    JZINTV_LIB_STATE_STARTING = 2,
    JZINTV_LIB_STATE_RUNNING = 3,
    JZINTV_LIB_STATE_STOPPING = 4,
    JZINTV_LIB_STATE_STOPPED = 5,
    JZINTV_LIB_STATE_DESTROYED = 6
} jzintv_lib_state_t;
```

### Signatures
```c
jzintv_lib_result_t jzintv_lib_start_async(jzintv_lib_ctx_t *ctx, int argc, char *argv[]);
jzintv_lib_result_t jzintv_lib_stop(jzintv_lib_ctx_t *ctx);
jzintv_lib_result_t jzintv_lib_get_state(const jzintv_lib_ctx_t *ctx, jzintv_lib_state_t *out_state);
jzintv_lib_result_t jzintv_lib_wait(jzintv_lib_ctx_t *ctx, int *out_exit_code);
```

### State Model (Phase 2.2)
| State | Entered By | Exited By | Notes |
|---|---|---|---|
| `Created` | `create`, successful blocking `start`, or successful `wait` from async run | `start` / `start_async` / `destroy` | Startable idle state. |
| `Starting` | `start_async` accepted | `Running` or `Stopped` | Transitional startup state. |
| `Running` | Runtime reaches active emulation | `stop` request or natural session end | Active emulation. |
| `Stopping` | `stop` accepted while Starting/Running | `Stopped` | Transitional shutdown state. |
| `Stopped` | Runtime exits session (natural or stop-requested) | `wait` (to return to `Created`) or `destroy` | Terminal run state before host synchronization. |
| `Destroyed` | `destroy` | N/A | Handle invalid. |

### Ordering Rules (Finalized)
- `create` must succeed before any start API.
- `start_async` is valid only in `Created`; calling in other states returns `JZINTV_LIB_E_BAD_STATE`.
- `stop` is valid in `Starting`/`Running`/`Stopping`:
  - `Starting`/`Running`: request stop and return `JZINTV_LIB_OK`.
  - `Stopping`: return `JZINTV_LIB_OK` (idempotent).
  - all other states: `JZINTV_LIB_E_BAD_STATE`.
- `wait` is valid after an async start and blocks until session reaches `Stopped`:
  - on success, returns `JZINTV_LIB_OK`, writes exit code to `out_exit_code` when non-NULL, and transitions state to `Created`.
  - when called outside async run lifecycle, returns `JZINTV_LIB_E_BAD_STATE`.
- `wait` is a host-thread synchronization primitive (join-style) and does not enqueue or execute a runtime "wait" command.
- `destroy` is invalid while `Starting`/`Running`/`Stopping` and returns `JZINTV_LIB_E_BAD_STATE`.

### Blocking Compatibility Rule
- Existing `jzintv_lib_start` remains public and compatible.
- Implementation model: `jzintv_lib_start` uses the same async engine internally (`start_async` + internal wait path).
- There is one lifecycle engine; blocking and async APIs are two entry surfaces over the same state machine.
- Queue substrate focus: runtime command/telemetry flow after startup acceptance; `start_async` itself is lifecycle bootstrap, not a required queue command.
- Runtime action injection (for example `PAUSE`/`RESET`) is a separate command path and is not represented by `jzintv_lib_wait`.

### Validation Evidence (Phase 2.2)
- `start_async` returns immediately and enters lifecycle startup path.
- `stop`/`wait` behavior is deterministic and follows the ordering rules above.
- Blocking `start` remains compatible for existing hosts.
- Library mode avoids process-level termination for async lifecycle paths.
- Windows evidence:
  - `doc/boost/build/logs/windows/phase2_2_smoketest_20260213_113050.log`
  - `doc/boost/build/logs/windows/phase2_2_async_smoketest_20260213_113224.log`
  - `doc/boost/build/logs/windows/phase2_2_build_20260213_113327.log`

## Phase 2.3 Detail: `jzintv_lib_set_stdio_log_path` (Deprecated for New Integrations)

### Intent
`jzintv_lib_set_stdio_log_path` provides host-controlled runtime logging for the DLL-hosted emulator path by capturing stdout/stderr to a caller-selected file.

Deprecation note:
- This API remains supported for compatibility.
- New host integrations should prefer Phase 7 in-memory log APIs (`log_enable` + `log_poll`) for deterministic retrieval on constrained targets.

This is intended to improve operational debugging in environments where a developer console is unavailable (for example Sprint Boot deployments on target consoles), so failure details can still be recovered from log files.

### Signature
```c
jzintv_lib_result_t jzintv_lib_set_stdio_log_path(jzintv_lib_ctx_t *ctx, const char *path);
```

### Behavior
- `path` is non-NULL and non-empty:
  - enables stdout/stderr capture for subsequent library-hosted runs on this context.
  - runtime output is appended to the specified file during each run.
- `path` is `NULL` or empty string:
  - disables stdio capture for subsequent runs.

### Ordering and State Rules
- Valid in `Created` state.
- Returns `JZINTV_LIB_E_BAD_STATE` if runtime is active (`Starting`/`Running`/`Stopping`).
- Invalid `ctx` returns `JZINTV_LIB_E_INVALID_ARG`.

### Host Integration Guidance
- Configure capture path after `create` and before `start`/`start_async`.
- Use this endpoint as deployment-time diagnostics support for host apps (including Sprint Boot) where stdout/stderr is otherwise not directly visible.
- Continue to use `jzintv_lib_get_last_error` for API-layer error strings; stdio capture complements, not replaces, API error reporting.

### Sprint Boost Logging Contract
Recommended host flow for deterministic launch diagnostics:
1. `jzintv_lib_create`
2. `jzintv_lib_set_stdio_log_path(ctx, <session_log_path>)`
3. `jzintv_lib_start_async` (or blocking `jzintv_lib_start`)
4. on stop/exit: `jzintv_lib_wait`
5. inspect `<session_log_path>` for emulator stdout/stderr diagnostics

Operational notes:
- Treat stdio capture as runtime diagnostics channel (emulator-generated text).
- Treat `jzintv_lib_get_last_error` as API-bridge diagnostics channel.
- For repeatable behavior, rotate or clear the session log file between runs.
- Keep per-session unique log paths when concurrent host sessions are possible.

Failure-handling guidance:
- If start fails or exit code is non-zero, read session stdio log first for root-cause clues (for example invalid resource paths, palette/ROM lookup failures).
- Then query `jzintv_lib_get_last_error` for API-layer context/state diagnostics.

Migration guidance:
- Existing hosts can continue using this endpoint unchanged.
- New or updated hosts should migrate to Phase 7 log polling APIs and treat file capture as optional archival mirror.

### Validation Evidence (Phase 2.3)
- Interactive GUI harness validated stdio capture and lifecycle flow:
  - `doc/boost/build/logs/windows/phase2_3_gui_smoke_20260213_134500.log`

## Phase 7 Detail: In-Memory Emulator Log Stream APIs (Implemented)

## Phase 5.1 Detail: Host Options / Diagnostics (`jzintv_lib_set_option`) (Implemented)

### Intent
Provide a forward-compatible, host-controlled settings hook that can be driven by config (for example Sprint Boost TOML) without requiring an OS-level environment-variable mechanism.

This endpoint is intentionally generic so future settings can be added without changing `start_async` signatures.

### Signature
```c
jzintv_lib_result_t jzintv_lib_set_option(jzintv_lib_ctx_t *ctx, const char *key, const char *value);
```

### Ordering and State Rules
- Valid only in `Created` state.
- Returns `JZINTV_LIB_E_BAD_STATE` if runtime is active (`Starting`/`Running`/`Stopping`).
- Invalid `ctx` or empty `key` returns `JZINTV_LIB_E_INVALID_ARG`.

### Option Key Namespace
Current key support is intentionally small. Keys are case-sensitive.

#### 1) `env.<NAME>`
Sets environment variable `<NAME>` to `<value>` for the current process.

Notes:
- `<NAME>` must match `[A-Za-z0-9_]+`.
- This is primarily intended to drive existing diagnostics toggles on constrained targets.

Example:
```text
key="env.SDL_AUDIODRIVER" value="alsa"
```

#### 2) Convenience Aliases
These map to `env.*` keys and exist to provide stable semantic names for Boost config.

- `diag.heartbeat_sec` -> `env.JZINTV_LIB_HEARTBEAT_SEC`
- `diag.snd` -> `env.JZINTV_LIB_SND_DIAG`
- `diag.sdl_audio_drivers` -> `env.JZINTV_LIB_SDL_AUDIO_DRIVERS_DIAG`
- `diag.fb` -> `env.JZINTV_LIB_FB_DIAG`
- `diag.fb_read` -> `env.JZINTV_LIB_FB_READ_DIAG`
- `diag.fb_read_every_n` -> `env.JZINTV_LIB_FB_READ_DIAG_EVERY_N`
- `diag.fb_every_n` -> `env.JZINTV_LIB_FB_DIAG_EVERY_N`
- `diag.fb_every` -> `env.JZINTV_LIB_FB_DIAG_EVERY_N` (alias; prefer `diag.fb_every_n`)
- `input.external_only` -> `env.JZINTV_LIB_INPUT_EXTERNAL_ONLY`
- `input.allow_core_sdl_event_poll` -> `env.JZINTV_LIB_ALLOW_CORE_SDL_EVENT_POLL`

Library-mode SDL input behavior:
- In library mode, the emulator core does not call `SDL_PumpEvents` / `SDL_PollEvent` from its internal SDL event backend by default.
- This prevents the emulator thread from consuming SDL's global event queue (which can cause hosts to miss joystick/key transitions).
- Input-only: does not change SDL audio behavior.

`input.external_only` behavior:
- Back-compat control of the above behavior.
- Default in library mode is effectively enabled.
- Setting `input.external_only` to `"0"` re-enables core SDL event polling (not recommended when the host also polls SDL events).

`input.allow_core_sdl_event_poll` behavior:
- Explicit opt-in escape hatch to allow core SDL event polling in library mode.
- If set to `"1"`, core SDL event polling is enabled regardless of `input.external_only`.

Windowed interactive raw-window recipe:
- If you want the emulator's raw SDL window to process keyboard/joystick input directly, configure all of the following before start:
  1. `jzintv_lib_set_video_mode(ctx, JZINTV_LIB_VIDEO_WINDOWED)`
  2. `jzintv_lib_set_option(ctx, "input.allow_core_sdl_event_poll", "1")`
  3. `jzintv_lib_set_option(ctx, "input.external_only", "0")`
- Then call `jzintv_lib_start_async(...)` (or blocking `jzintv_lib_start(...)`).
- This mode is intended for headed/manual interaction with the emulator window.
- If the host also polls SDL input, keep default library-mode input ownership (`input.external_only="1"`, `input.allow_core_sdl_event_poll="0"`) to avoid event queue contention.

### Recommended Host Call Sequence (Sprint Boost)
1. `jzintv_lib_create`
2. `jzintv_lib_set_video_mode(ctx, JZINTV_LIB_VIDEO_HEADLESS)` (or windowed as appropriate)
3. For each configured option:
  - `jzintv_lib_set_option(ctx, key, value)`
4. `jzintv_lib_log_enable(ctx, 1)` (optional, recommended)
5. `jzintv_lib_start_async(ctx, argc, argv)`

### Example TOML
This example is a suggested shape for Sprint Boost configuration. Sprint Boost should read `diagnostics` and call `jzintv_lib_set_option` for each entry.

```toml
# Example (Sprint Boost): pass through to jzintv_lib_set_option

[[jzintv.diagnostics]]
key = "diag.heartbeat_sec"
value = "2"

[[jzintv.diagnostics]]
key = "diag.snd"
value = "1"

[[jzintv.diagnostics]]
key = "diag.sdl_audio_drivers"
value = "1"

[[jzintv.diagnostics]]
key = "env.SDL_AUDIODRIVER"
value = "alsa"

[[jzintv.diagnostics]]
key = "diag.fb"
value = "1"

[[jzintv.diagnostics]]
key = "diag.fb_every_n"
value = "120"

[[jzintv.diagnostics]]
key = "diag.fb_read"
value = "1"

[[jzintv.diagnostics]]
key = "diag.fb_read_every_n"
value = "120"
```

### Valid Values (Current)
- `diag.heartbeat_sec`: integer seconds as a string (for example `"2"`).
- `diag.snd`: `"0"`/`"1"`.
- `diag.sdl_audio_drivers`: `"0"`/`"1"`.
- `diag.fb`: `"0"`/`"1"`.
- `diag.fb_read`: `"0"`/`"1"`.
- `diag.fb_read_every_n`: integer as a string (for example `"120"`).
- `diag.fb_every_n`: integer as a string (for example `"120"`).
- `env.SDL_AUDIODRIVER`: SDL driver string (for example `"alsa"`, `"pulseaudio"`, `"dummy"`).
- `input.external_only`: `"0"`/`"1"`.
- `input.allow_core_sdl_event_poll`: `"0"`/`"1"`.

### Versioning
- `jzintv_lib_get_api_version` returns `"1.1"` starting with Phase 5.1.
- This is an additive endpoint; existing Phase 1–Phase 7 endpoints remain compatible.

### Intent
Provide host-readable emulator stdout/stderr diagnostics without requiring filesystem writes, improving reliability on targets where file capture may be empty.

### Types
```c
typedef enum jzintv_lib_log_source_e {
  JZINTV_LIB_LOG_SRC_MERGED = 0,
  JZINTV_LIB_LOG_SRC_STDOUT = 1,
  JZINTV_LIB_LOG_SRC_STDERR = 2
} jzintv_lib_log_source_t;

typedef struct jzintv_lib_log_msg_s {
  uint64_t seq;
  uint64_t timestamp_us;
  int source;
  int dropped;
  char text[512];
} jzintv_lib_log_msg_t;
```

### Signatures
```c
jzintv_lib_result_t jzintv_lib_log_enable(jzintv_lib_ctx_t *ctx, int enable);

jzintv_lib_result_t jzintv_lib_log_poll(jzintv_lib_ctx_t *ctx,
                    jzintv_lib_log_msg_t *out_msg,
                    int *out_has_msg);

jzintv_lib_result_t jzintv_lib_log_get_stats(const jzintv_lib_ctx_t *ctx,
                       uint64_t *out_next_seq,
                       int *out_queue_depth,
                       int *out_dropped_total);

jzintv_lib_result_t jzintv_lib_log_clear(jzintv_lib_ctx_t *ctx);
```

### Ordering and State Rules
- `log_enable` is valid only in `Created` state.
- `log_poll`, `log_get_stats`, and `log_clear` are valid in `Created` and active run states.
- `Destroyed` state returns `JZINTV_LIB_E_BAD_STATE`.

### Retention and Lifecycle Contract
- Captured log messages remain available after emulator exit.
- `jzintv_lib_wait` does not clear retained log messages.
- `jzintv_lib_log_clear` explicitly clears retained messages and drop counters.
- `jzintv_lib_destroy` tears down context and clears retained messages.

### Host Integration Guidance
Recommended startup/diagnostic flow:
1. `jzintv_lib_create`
2. `jzintv_lib_log_enable(ctx, 1)`
3. optional: `jzintv_lib_set_stdio_log_path(ctx, <path>)` (legacy file mirror)
4. `jzintv_lib_start_async`
5. host loop: repeatedly call `jzintv_lib_log_poll` and write messages into host logger
6. `jzintv_lib_wait`
7. drain remaining retained messages with `jzintv_lib_log_poll`
8. optional `jzintv_lib_log_clear` when host has persisted diagnostics

Operational notes:
- `log_poll` is non-blocking.
- Empty queue is not an error (`JZINTV_LIB_OK`, `out_has_msg=0`).
- Use `log_get_stats` to track queue pressure and dropped lines.

## Phase 3.1 Detail: Framebuffer Publication/Read APIs (Implemented)

### Intent
Provide host-consumable framebuffer sharing in mirror mode while preserving existing emulator display behavior.

### Types
```c
typedef enum jzintv_lib_pixel_format_e {
    JZINTV_LIB_PIXFMT_ARGB32 = 1
} jzintv_lib_pixel_format_t;

typedef struct jzintv_lib_frame_info_s {
    int width;
    int height;
    int stride_bytes;
    int bytes_per_pixel;
    int pixel_format;
    unsigned long long frame_seq;
    unsigned long long timestamp_us;
} jzintv_lib_frame_info_t;
```

### Signatures
```c
jzintv_lib_result_t jzintv_lib_fb_enable(jzintv_lib_ctx_t *ctx, int enable);
jzintv_lib_result_t jzintv_lib_fb_get_info(const jzintv_lib_ctx_t *ctx, jzintv_lib_frame_info_t *out_info);
jzintv_lib_result_t jzintv_lib_fb_read_argb32(jzintv_lib_ctx_t *ctx,
                                              unsigned char *dst,
                                              int dst_size,
                                              unsigned long long *out_frame_seq);
```

### Host Semantics
- `fb_enable` is valid in `Created` and active run states (`Starting`/`Running`/`Stopping`).
- `fb_get_info` returns current publication metadata for the latest complete snapshot.
- `fb_read_argb32` is non-blocking and returns the latest published ARGB32 snapshot immediately.
- `fb_get_info` / `fb_read_argb32` return `JZINTV_LIB_E_BAD_STATE` when no frame is yet available.
- `fb_read_argb32` returns `JZINTV_LIB_E_INVALID_ARG` for null/undersized destination buffers.

### MVP Pixel Contract
- Width: `320`
- Height: `200`
- Format: `ARGB32`
- Bytes/pixel: `4`
- Frame bytes: `256000`

### Host Integration Pattern
1. `jzintv_lib_create`
2. `jzintv_lib_fb_enable(ctx, 1)`
3. `jzintv_lib_start_async`
4. render/poll loop:
   - `jzintv_lib_fb_get_info`
   - `jzintv_lib_fb_read_argb32`
5. `jzintv_lib_stop` (or natural runtime exit)
6. `jzintv_lib_wait`
7. `jzintv_lib_destroy`

### Validation Evidence (Phase 3.1)
- Export verification (`jzintv.dll`) confirms all framebuffer symbols are exported.
- API smoke harness validates framebuffer endpoint discovery and contract behavior:
  - `test/harness/api_smoke/windows/jzintv_lib_api_smoke_loader.exe`

## Phase 4.0 Detail: Pause State Observability API (Implemented)

### Intent
Expose host-readable runtime pause state so host UX can coordinate menu/input ownership without changing emulator pause semantics.

### Types
```c
typedef enum jzintv_lib_pause_state_e {
    JZINTV_LIB_PAUSE_UNPAUSED = 0,
    JZINTV_LIB_PAUSE_PAUSED = 1
} jzintv_lib_pause_state_t;
```

### Signature
```c
jzintv_lib_result_t jzintv_lib_get_pause_state(const jzintv_lib_ctx_t *ctx,
                                               int *out_pause_state);
```

### State and Argument Rules
- Valid in active runtime states: `Starting`, `Running`, `Stopping`.
- Returns `JZINTV_LIB_E_BAD_STATE` in inactive states (for example `Created`, `Destroyed`).
- Invalid `ctx` or `out_pause_state` returns `JZINTV_LIB_E_INVALID_ARG`.

### Behavior
- Returns current runtime pause snapshot (`UNPAUSED` or `PAUSED`) through `out_pause_state`.
- API is observability-only; pause control remains event-driven (`PAUSE`/`PAUSE_ON`/`PAUSE_OFF`).

### Validation Evidence (Phase 4.0)
- Export and contract validation is covered by Windows smoke loader checks:
  - `test/harness/api_smoke/windows/jzintv_lib_api_smoke_loader.exe`
- Rust GUI harness integrates live pause-state visibility and explicit inspect action.

## Phase 4.1 Detail: Input Submission APIs (Implemented)

### Intent
Allow alternate frontends to submit input directly into emulator runtime while preserving event subsystem combo/keymap/`kbdhackfile` semantics.

### Types
```c
typedef enum jzintv_lib_input_updn_e {
    JZINTV_LIB_INPUT_UP = 0,
    JZINTV_LIB_INPUT_DOWN = 1
} jzintv_lib_input_updn_t;
```

### Signatures
```c
jzintv_lib_result_t jzintv_lib_input_send_named(jzintv_lib_ctx_t *ctx,
                                                const char *event_name,
                                                int updn);

jzintv_lib_result_t jzintv_lib_input_send_num(jzintv_lib_ctx_t *ctx,
                                              int event_num,
                                              int updn);

jzintv_lib_result_t jzintv_lib_input_release_all(jzintv_lib_ctx_t *ctx);
```

### State and Argument Rules
- `input_send_named`, `input_send_num`, and `input_release_all` are valid in active runtime states: `Starting`, `Running`, `Stopping`.
- Calls in inactive states return `JZINTV_LIB_E_BAD_STATE`.
- Invalid args return `JZINTV_LIB_E_INVALID_ARG`:
  - `NULL`/empty event name,
  - unknown event name,
  - out-of-range event number,
  - invalid up/down token.

### Runtime Integration and Queue Behavior
- Host submissions enqueue into a library-owned input queue.
- Emulator thread drains queued entries through event subsystem path (combo/keymap preserved).
- Queue policy is deterministic and bounded; saturation rejects newest input and returns error (`JZINTV_LIB_E_INTERNAL`).
- `input_release_all` enqueues key-up events for currently asserted injected inputs and is intended for focus/menu transitions.

### Host Guidance
- Prefer `input_send_named` for readability and multi-host normalization portability.
- Use `input_release_all` on focus loss or when host menu/input-overlay takes ownership.

## Phase 9.4 Detail: SDL Primitive Forwarding APIs (Implemented)

### Intent
Allow SDL2 hosts (such as Sprint Boost) to forward *primitive* SDL keyboard/joystick input values to boolib without mapping to event names.

Boolib translates these primitives through the emulator's existing SDL translation paths:
- keyboard: `event_sdl_translate_key`
- joystick: `joy_decode_event`

This produces the same internal `event_num` values standalone would generate, and then injects them via the existing external-input queue.

### Signatures
```c
jzintv_lib_result_t jzintv_lib_input_send_sdl_key(jzintv_lib_ctx_t *ctx,
                                                  int updn,
                                                  int keycode,
                                                  int scancode,
                                                  int mod);

jzintv_lib_result_t jzintv_lib_input_send_sdl_joy_button(jzintv_lib_ctx_t *ctx,
                                                         int updn,
                                                         int joy_index,
                                                         int button);

jzintv_lib_result_t jzintv_lib_input_send_sdl_joy_hat(jzintv_lib_ctx_t *ctx,
                                                      int joy_index,
                                                      int hat,
                                                      int value);

jzintv_lib_result_t jzintv_lib_input_send_sdl_joy_axis(jzintv_lib_ctx_t *ctx,
                                                       int joy_index,
                                                       int axis,
                                                       int value);
```

### State and Argument Rules
- Valid in active runtime states: `Starting`, `Running`, `Stopping`.
- Calls in inactive states return `JZINTV_LIB_E_BAD_STATE`.
- Invalid args return `JZINTV_LIB_E_INVALID_ARG`.

### Joystick Identity Contract
- `joy_index` is treated as a joystick index (not an SDL2 instance id).
- This matches the emulator's current SDL joystick decode expectations.

### Notes
- These APIs only affect input submission and do not change SDL audio.
- If a primitive input does not translate to a known jzIntv event, the call returns `JZINTV_LIB_E_INVALID_ARG` and sets a context error string.

### Validation Evidence (Phase 4.1)
- Export and contract behavior validated in Windows API smoke loader.
- Rust GUI harness validates preview-tab forwarding path and focus-loss release behavior.

## Phase 10 Detail: Host Command Channel API (Implemented)

### Intent
Allow a host/frontend to request emulator *commands* (menu/system actions) without faking keyboard input.

This API is intentionally aligned with the "Event Actions" identifiers in `kbdhackfile` syntax (see `doc/jzintv/kbdhackfile.txt`).

### Signature
```c
jzintv_lib_result_t jzintv_lib_cmd_send_action(jzintv_lib_ctx_t *ctx,
                                               const char *action_name,
                                               int updn);
```

### Common `action_name` Values
- `PAUSE` (toggle)
- `RESET`
- `QUIT`

Other valid values include (non-exhaustive): `PAUSE_ON`, `PAUSE_OFF`, `PAUSE_HOLD`, `BREAK`, `WTOG`, `WINDOW`, `FULLSC`, `KBD0`..`KBD3`, `NEXTMAP`, `PREVMAP`, etc.

### State and Argument Rules
- Valid in active runtime states: `Starting`, `Running`, `Stopping`.
- Calls in inactive states return `JZINTV_LIB_E_BAD_STATE`.
- Invalid args return `JZINTV_LIB_E_INVALID_ARG`:
  - `NULL`/empty `action_name`,
  - unknown action name,
  - invalid up/down token.

### Queue Behavior
- Commands enqueue into a bounded internal command queue.
- If the command queue is full, the newest command is rejected and the call returns `JZINTV_LIB_E_QUEUE_FULL`.

### Usage Examples

Toggle pause:
```c
/* Toggle pause is press-only; release is typically not needed. */
(void)jzintv_lib_cmd_send_action(ctx, "PAUSE", JZINTV_LIB_INPUT_DOWN);
```

Reset:
```c
(void)jzintv_lib_cmd_send_action(ctx, "RESET", JZINTV_LIB_INPUT_DOWN);
```

Quit:
```c
(void)jzintv_lib_cmd_send_action(ctx, "QUIT", JZINTV_LIB_INPUT_DOWN);
```

Hold-style action (pause while held):
```c
(void)jzintv_lib_cmd_send_action(ctx, "PAUSE_HOLD", JZINTV_LIB_INPUT_DOWN);
/* ...later... */
(void)jzintv_lib_cmd_send_action(ctx, "PAUSE_HOLD", JZINTV_LIB_INPUT_UP);
```

## Phase 10 Detail: Memory Access APIs (Implemented)

### Intent
Allow host/frontends to read and write emulator memory directly through explicit APIs (request/response style), without simulating key/menu interactions.

These APIs expose raw memory values only; interpretation as conceptual game fields (score, timer, lives, flags, packed bits, etc.) is host-defined.

### Signatures
```c
jzintv_lib_result_t jzintv_lib_mem_read_u16(jzintv_lib_ctx_t *ctx,
                                            uint32_t addr,
                                            int mode,
                                            uint16_t *out_value);

jzintv_lib_result_t jzintv_lib_mem_write_u16(jzintv_lib_ctx_t *ctx,
                                             uint32_t addr,
                                             uint16_t value,
                                             int mode);

jzintv_lib_result_t jzintv_lib_mem_read_range_u16(jzintv_lib_ctx_t *ctx,
                                                  uint32_t addr,
                                                  uint32_t count,
                                                  int mode,
                                                  uint16_t *out_values,
                                                  uint32_t out_values_count);
```

### Access Modes
Memory mode enum values:
- `JZINTV_LIB_MEM_ACCESS_PEEK`
  - Read-only mode for direct peripheral peek behavior.
  - Valid for read APIs.
- `JZINTV_LIB_MEM_ACCESS_CPU`
  - CPU-path memory access semantics.
  - Valid for reads and writes.
- `JZINTV_LIB_MEM_ACCESS_POKE`
  - Direct write/poke behavior.
  - Valid for write APIs.

Read mode validity:
- `jzintv_lib_mem_read_u16`: `PEEK`, `CPU`
- `jzintv_lib_mem_read_range_u16`: `PEEK`, `CPU`

Write mode validity:
- `jzintv_lib_mem_write_u16`: `CPU`, `POKE`

### State and Bounds Rules
- Valid in active runtime states: `Starting`, `Running`, `Stopping`.
- Calls in inactive states return `JZINTV_LIB_E_BAD_STATE`.
- Address space is bounded to 16-bit (`0x0000..0xFFFF`):
  - Out-of-range address or range returns `JZINTV_LIB_E_INVALID_ARG`.
- `jzintv_lib_mem_read_range_u16` rules:
  - `count` must be non-zero.
  - `out_values_count` must be `>= count`.
  - Maximum words per call is 4096.
  - Violations return `JZINTV_LIB_E_INVALID_ARG`.

### Usage Guidance
- Prefer range reads when sampling multiple nearby addresses; this reduces host call overhead and command traffic.
- Poll from the host at a cadence appropriate for your UI/logic; the library does not push periodic memory snapshots.

### Usage Examples

Single-word read:
```c
uint16_t value = 0;
jzintv_lib_result_t rc = jzintv_lib_mem_read_u16(ctx,
                                                 0x01A2u,
                                                 JZINTV_LIB_MEM_ACCESS_CPU,
                                                 &value);
if (rc != JZINTV_LIB_OK) {
    /* Optional: inspect jzintv_lib_get_last_error(ctx) */
}
```

Single-word write:
```c
jzintv_lib_result_t rc = jzintv_lib_mem_write_u16(ctx,
                                                  0x01A2u,
                                                  0x0042u,
                                                  JZINTV_LIB_MEM_ACCESS_CPU);
if (rc != JZINTV_LIB_OK) {
    /* Optional: inspect jzintv_lib_get_last_error(ctx) */
}
```

Bounded range read (snapshot window):
```c
uint16_t words[64];
jzintv_lib_result_t rc = jzintv_lib_mem_read_range_u16(ctx,
                                                       0x0200u,
                                                       64u,
                                                       JZINTV_LIB_MEM_ACCESS_PEEK,
                                                       words,
                                                       64u);
if (rc == JZINTV_LIB_OK) {
    /* Host interprets words[] as needed (bitfields/packed values/etc). */
}
```

## Lifecycle State Model (Phase 1)
| State | Entered By | Exited By | Notes |
|---|---|---|---|
| `Uninitialized` | Process start (no context yet) | `jzintv_lib_create` success | No valid context handle exists. |
| `Created` | `jzintv_lib_create` success | `jzintv_lib_start` or `jzintv_lib_destroy` | Startable and destroyable state. |
| `Running` | `jzintv_lib_start` after validation | Return from blocking start path | Internal runtime state during active emulation. |
| `Destroyed` | `jzintv_lib_destroy` success | N/A | Handle is invalid after destroy. |

Phase 1 is single-instance and blocking-start oriented; async/threaded transitions are deferred to later phases.

## Phase 1.1 Detail: `jzintv_lib_create`

### Intent
`jzintv_lib_create` creates a new library context and establishes host-side control state.

This function does **not** launch emulation, load ROMs, or enter the game loop.

### Proposed C Types (for Phase 1)
```c
typedef struct jzintv_lib_ctx_s jzintv_lib_ctx_t;

typedef enum jzintv_lib_result_e {
    JZINTV_LIB_OK = 0,
    JZINTV_LIB_E_INVALID_ARG = 1,
    JZINTV_LIB_E_OUT_OF_MEMORY = 2,
    JZINTV_LIB_E_INTERNAL = 3,
    JZINTV_LIB_E_BAD_STATE = 4,
  JZINTV_LIB_E_START_FAILED = 5,
  JZINTV_LIB_E_QUEUE_FULL = 6
} jzintv_lib_result_t;
```

### Signature
```c
jzintv_lib_result_t jzintv_lib_create(jzintv_lib_ctx_t **out_ctx);
```

### Parameters
- `out_ctx`
  - Output pointer that receives a valid context handle on success.
  - Must not be `NULL`.

### Return Values
- `JZINTV_LIB_OK`
  - Context created successfully.
  - `*out_ctx` is valid and in **Created** state.
- `JZINTV_LIB_E_INVALID_ARG`
  - `out_ctx` is `NULL`.
- `JZINTV_LIB_E_OUT_OF_MEMORY`
  - Allocation failed.
- `JZINTV_LIB_E_INTERNAL`
  - Unexpected initialization failure.

`JZINTV_LIB_E_BAD_STATE` and `JZINTV_LIB_E_START_FAILED` are defined for lifecycle consistency, but are not expected return values from `jzintv_lib_create` in normal Phase 1 behavior.

### State Behavior
- On success:
  - State transitions to `Created`.
  - No emulation thread is running.
  - No ROMs are loaded.
- On failure:
  - No context is created.
  - `*out_ctx` remains `NULL` (or is set to `NULL` by implementation policy).

### Expected Internal Setup
Create is expected to initialize only host-owned control structures, including:
- context memory and lifecycle state,
- stop/quit request flags,
- last-error storage,
- synchronization primitives required for later `start/stop` operations.

### Non-Goals for `create`
- Do not call into the emulation main loop.
- Do not initialize heavy runtime subsystems unless required for safe deferred startup.
- Do not perform game/ROM validation.

### Ownership and Lifetime
- Caller owns the returned context handle.
- Caller must eventually release it via `jzintv_lib_destroy`.
- Calling `create` multiple times is allowed; each successful call returns an independent handle.

### Minimal Usage (Create Only)
```c
jzintv_lib_ctx_t *ctx = NULL;
jzintv_lib_result_t rc = jzintv_lib_create(&ctx);
if (rc != JZINTV_LIB_OK) {
    /* Handle error (e.g. query jzintv_lib_get_last_error in later step) */
    return rc;
}

/* start and destroy usage is defined in the sections below */
```

### Phase 1 Acceptance for `create`
- Returns success with non-null handle under normal conditions.
- Does not start emulation.
- Produces deterministic failures for invalid arg and OOM paths.

## Start Semantics (Design Clarification for Next Review)
When we define `jzintv_lib_start`, the intended meaning is:
- Accept caller-provided CLI-style arguments.
- Inject those arguments into the emulator entrypoint.

And explicitly **not**:
- Parsing game concepts at the library boundary (exec/grom/game awareness is not required at API surface).
- Managing or directly owning the emulator game loop.

Outcome model:
- The core emulator "does its thing" based on the entrypoint invocation.
- The library API remains a thin control boundary and argument handoff layer.

## Phase 1.1 Detail: `jzintv_lib_start`

### Intent
`jzintv_lib_start` launches jzintv by handing caller-provided CLI-style arguments to the existing emulator entrypoint.

Phase 1 behavior is blocking: the call returns when the emulator session exits.

### Signature
```c
jzintv_lib_result_t jzintv_lib_start(jzintv_lib_ctx_t *ctx, int argc, char *argv[]);
```

### Parameters
- `ctx`
  - Context returned by `jzintv_lib_create`.
  - Must not be `NULL`.
- `argc`
  - Count of argument strings.
  - Must be consistent with `argv`.
- `argv`
  - CLI-style argument vector passed through to emulator startup.
  - Must not be `NULL` when `argc > 0`.

### Return Values
- `JZINTV_LIB_OK`
  - Emulator session launched and returned cleanly to caller.
- `JZINTV_LIB_E_INVALID_ARG`
  - Invalid `ctx`/`argc`/`argv` combination.
  - Includes unsupported help-style flags in library mode (`--help`, `-h`, `-?`).
- `JZINTV_LIB_E_BAD_STATE`
  - Context is not in a startable state.
- `JZINTV_LIB_E_START_FAILED`
  - Startup path failed or emulator returned failure status.
- `JZINTV_LIB_E_INTERNAL`
  - Unexpected internal bridge error.

### State Behavior
- On success:
  - Context transitions from `Created` to `Running` during execution and back to `Created` (or equivalent ready state) on return.
- On failure:
  - Context remains valid for `get_last_error` and `destroy`.

### Non-Goals for `start` (Phase 1)
- No async/threaded start behavior.
- No `stop` endpoint coordination.
- No API-layer parsing of game concepts beyond argv pass-through.
- No CLI help/usage execution in library mode.

### Phase 1 Acceptance for `start`
- Accepts known-good ROM launch argv set and reaches emulator startup path.
- Returns control to host process without forced process termination.
- Preserves Build ID startup visibility.

## Phase 1.1 Detail: `jzintv_lib_destroy`

### Intent
`jzintv_lib_destroy` releases context resources allocated by `jzintv_lib_create`.

### Signature
```c
jzintv_lib_result_t jzintv_lib_destroy(jzintv_lib_ctx_t *ctx);
```

### Parameters
- `ctx`
  - Context returned by `jzintv_lib_create`.
  - `NULL` handling is implementation-defined; Phase 1 should treat `NULL` as invalid argument.

### Return Values
- `JZINTV_LIB_OK`
  - Context resources released successfully.
- `JZINTV_LIB_E_INVALID_ARG`
  - `ctx` is `NULL` or invalid.
- `JZINTV_LIB_E_BAD_STATE`
  - Context is in a state that cannot be destroyed safely.
- `JZINTV_LIB_E_INTERNAL`
  - Unexpected teardown failure.

### State Behavior
- On success:
  - Context becomes invalid for future calls.
- On failure:
  - Caller may attempt `get_last_error`; recovery beyond that is implementation-defined in Phase 1.

### Phase 1 Acceptance for `destroy`
- Frees resources for a context that has never started.
- Frees resources after a completed blocking `start` call.

## Phase 1.1 Detail: `jzintv_lib_get_last_error`

### Intent
`jzintv_lib_get_last_error` returns a human-readable description of the most recent context-scoped failure.

### Signature
```c
const char *jzintv_lib_get_last_error(const jzintv_lib_ctx_t *ctx);
```

### Parameters
- `ctx`
  - Context associated with prior API calls.

### Return Value
- Returns pointer to a NUL-terminated string describing the last error for that context.
- Returns `NULL` if no error text is available.

### Behavior Notes
- Returned pointer ownership remains with library; caller must not free it.
- Content may be overwritten by subsequent API calls on the same context.

### Error Source Model (Phase 1)
- Error text is owned/populated by the library bridge layer.
- Core emulator internals do not directly populate this context error buffer in Phase 1.
- For `start`, bridge code maps core outcomes to stable API-facing messages (for example invalid argument, bad state, startup failure).
- Rich core-native diagnostics may be integrated in a later phase via explicit hooks; this is intentionally deferred to keep Phase 1 core-light.

### Phase 1 Acceptance for `get_last_error`
- Returns stable, non-empty message after a deterministic failure (for example invalid args).
- Safe to call after failed `create`/`start`/`destroy` paths where context exists.

## Phase 1.1 Detail: `jzintv_lib_get_api_version`

### Intent
`jzintv_lib_get_api_version` provides a constant API version string for runtime compatibility checks.

### Signature
```c
const char *jzintv_lib_get_api_version(void);
```

### Return Value
- Returns pointer to a process-lifetime constant NUL-terminated version string.

### Behavior Notes
- String format is implementation-defined in Phase 1 (recommended semantic form such as `1.0`).
- Caller must not free or modify returned string.
- `jzintv_lib_get_api_version` identifies API/ABI compatibility, not per-build identity.
- Build ID (`YYMMDDHHmm`) remains a build-traceability value emitted by startup/runtime behavior and is intentionally separate from API versioning.

### Versioning Distinction
- Use `jzintv_lib_get_api_version` to answer: "Can this host safely call this DLL API contract?"
- Use Build ID to answer: "Which exact binary build am I running?"
- A dedicated API-level build identity accessor (for example `jzintv_lib_get_build_id`) is a candidate for a later phase if host-side traceability is required without parsing startup output.

### Phase 1 Acceptance for `get_api_version`
- Always returns non-NULL and non-empty string.
- Value is stable across repeated calls in same process.

## Planned Additions (Later Phases)
- Event/telemetry polling APIs
- Multi-instance and threading behavior guidance

### Multi-Host Normalization Policy
- Applicable hosts include Sprint Boost, GUI harness, and future DLL consumers.
- Host applications normalize platform/framework key events into canonical jzIntv event names before calling input APIs.
- Library input APIs validate and enqueue events; they do not own platform-specific keycode normalization.
- Emulator event subsystem remains the semantic authority for combos, keymaps, and `kbdhackfile` behavior.
- Cross-OS support should use one shared canonical mapping artifact/module with thin OS adapters so Windows/macOS/Linux hosts produce consistent event-name output.
