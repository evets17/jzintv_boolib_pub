#ifndef JZINTV_LIB_H_
#define JZINTV_LIB_H_

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#if defined(_WIN32) || defined(__CYGWIN__)
  #if defined(JZINTV_LIB_BUILD)
    #define JZINTV_LIB_API __declspec(dllexport)
  #else
    #define JZINTV_LIB_API __declspec(dllimport)
  #endif
  #define JZINTV_LIB_CALL __cdecl
#else
  #define JZINTV_LIB_API
  #define JZINTV_LIB_CALL
#endif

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

  typedef enum jzintv_lib_pause_state_e {
    JZINTV_LIB_PAUSE_UNPAUSED = 0,
    JZINTV_LIB_PAUSE_PAUSED = 1
  } jzintv_lib_pause_state_t;

  typedef enum jzintv_lib_input_updn_e {
    JZINTV_LIB_INPUT_UP = 0,
    JZINTV_LIB_INPUT_DOWN = 1
  } jzintv_lib_input_updn_t;

  typedef enum jzintv_lib_mem_access_mode_e {
    JZINTV_LIB_MEM_ACCESS_PEEK = 1,
    JZINTV_LIB_MEM_ACCESS_CPU = 2,
    JZINTV_LIB_MEM_ACCESS_POKE = 3
  } jzintv_lib_mem_access_mode_t;

  typedef enum jzintv_lib_state_e {
    JZINTV_LIB_STATE_CREATED = 1,
    JZINTV_LIB_STATE_STARTING = 2,
    JZINTV_LIB_STATE_RUNNING = 3,
    JZINTV_LIB_STATE_STOPPING = 4,
    JZINTV_LIB_STATE_STOPPED = 5,
    JZINTV_LIB_STATE_DESTROYED = 6
  } jzintv_lib_state_t;

  typedef enum jzintv_lib_pixel_format_e {
    JZINTV_LIB_PIXFMT_ARGB32 = 1
  } jzintv_lib_pixel_format_t;

  typedef enum jzintv_lib_video_mode_e {
    JZINTV_LIB_VIDEO_HEADLESS = 1,
    JZINTV_LIB_VIDEO_WINDOWED = 2
  } jzintv_lib_video_mode_t;

  typedef struct jzintv_lib_frame_info_s {
    int width;
    int height;
    int stride_bytes;
    int bytes_per_pixel;
    int pixel_format;
    uint64_t frame_seq;
    uint64_t timestamp_us;
  } jzintv_lib_frame_info_t;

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

JZINTV_LIB_API jzintv_lib_result_t JZINTV_LIB_CALL
jzintv_lib_create(jzintv_lib_ctx_t **out_ctx);

JZINTV_LIB_API jzintv_lib_result_t JZINTV_LIB_CALL
jzintv_lib_start(jzintv_lib_ctx_t *ctx, int argc, char *argv[]);

JZINTV_LIB_API jzintv_lib_result_t JZINTV_LIB_CALL
jzintv_lib_start_async(jzintv_lib_ctx_t *ctx, int argc, char *argv[]);

JZINTV_LIB_API jzintv_lib_result_t JZINTV_LIB_CALL
jzintv_lib_stop(jzintv_lib_ctx_t *ctx);

JZINTV_LIB_API jzintv_lib_result_t JZINTV_LIB_CALL
jzintv_lib_get_state(const jzintv_lib_ctx_t *ctx, jzintv_lib_state_t *out_state);

JZINTV_LIB_API jzintv_lib_result_t JZINTV_LIB_CALL
jzintv_lib_wait(jzintv_lib_ctx_t *ctx, int *out_exit_code);

/*
 * Returns current runtime pause state for active library-run contexts.
 *
 * Valid in STARTING/RUNNING/STOPPING states.
 */
JZINTV_LIB_API jzintv_lib_result_t JZINTV_LIB_CALL
jzintv_lib_get_pause_state(const jzintv_lib_ctx_t *ctx, int *out_pause_state);

/*
 * Submits a named input event (for example "A", "KP_1", "RSHIFT").
 *
 * Valid in STARTING/RUNNING/STOPPING states.
 */
JZINTV_LIB_API jzintv_lib_result_t JZINTV_LIB_CALL
jzintv_lib_input_send_named(jzintv_lib_ctx_t *ctx, const char *event_name, int updn);

/*
 * Submits an input event by numeric event ID.
 *
 * Valid in STARTING/RUNNING/STOPPING states.
 */
JZINTV_LIB_API jzintv_lib_result_t JZINTV_LIB_CALL
jzintv_lib_input_send_num(jzintv_lib_ctx_t *ctx, int event_num, int updn);

/*
 * Submits an SDL-style keyboard key event by primitive values.
 *
 * This is intended for SDL2 hosts (such as Sprint Boost) that already
 * receive SDL keyboard events and want jzIntv to translate them using the
 * same internal tables as standalone.
 *
 * Parameters are SDL-like integers (no SDL headers required at API surface):
 * - keycode: SDL_Keycode (for example SDLK_*).
 * - scancode: SDL_Scancode (for example SDL_SCANCODE_*).
 * - mod: SDL_Keymod bitmask (for example KMOD_*).
 *
 * Valid in STARTING/RUNNING/STOPPING states.
 */
JZINTV_LIB_API jzintv_lib_result_t JZINTV_LIB_CALL
jzintv_lib_input_send_sdl_key(jzintv_lib_ctx_t *ctx,
                              int updn,
                              int keycode,
                              int scancode,
                              int mod);

/*
 * Submits an event action by name (for example "PAUSE", "RESET", "QUIT").
 *
 * Action names are the same identifiers used on the right-hand side of
 * bindings in kbdhackfiles (see doc/jzintv/kbdhackfile.txt).
 *
 * Semantics:
 * - updn=DOWN requests the action's "press" behavior.
 * - updn=UP requests the action's "release" behavior.
 *
 * Valid in STARTING/RUNNING/STOPPING states.
 */
JZINTV_LIB_API jzintv_lib_result_t JZINTV_LIB_CALL
jzintv_lib_cmd_send_action(jzintv_lib_ctx_t *ctx, const char *action_name, int updn);

/*
 * Memory access APIs (Phase 10).
 *
 * These APIs operate on the emulator's 16-bit address space (0x0000..0xFFFF)
 * and expose raw values. Interpretation of conceptual game fields
 * (score/lives/timer/etc) is host-defined.
 *
 * Valid in STARTING/RUNNING/STOPPING states.
 */
JZINTV_LIB_API jzintv_lib_result_t JZINTV_LIB_CALL
jzintv_lib_mem_read_u16(jzintv_lib_ctx_t *ctx,
                        uint32_t addr,
                        int mode,
                        uint16_t *out_value);

JZINTV_LIB_API jzintv_lib_result_t JZINTV_LIB_CALL
jzintv_lib_mem_write_u16(jzintv_lib_ctx_t *ctx,
                         uint32_t addr,
                         uint16_t value,
                         int mode);

JZINTV_LIB_API jzintv_lib_result_t JZINTV_LIB_CALL
jzintv_lib_mem_read_range_u16(jzintv_lib_ctx_t *ctx,
                              uint32_t addr,
                              uint32_t count,
                              int mode,
                              uint16_t *out_values,
                              uint32_t out_values_count);

/*
 * Submits an SDL-style joystick primitive event.
 *
 * Notes:
 * - joy_index is treated as a joystick index (not an SDL2 instance id),
 *   matching the emulator's existing SDL joystick decode expectations.
 * - These APIs translate through the emulator's existing joystick decode
 *   logic and then inject the resulting internal events.
 *
 * Valid in STARTING/RUNNING/STOPPING states.
 */
JZINTV_LIB_API jzintv_lib_result_t JZINTV_LIB_CALL
jzintv_lib_input_send_sdl_joy_button(jzintv_lib_ctx_t *ctx,
                                     int updn,
                                     int joy_index,
                                     int button);

JZINTV_LIB_API jzintv_lib_result_t JZINTV_LIB_CALL
jzintv_lib_input_send_sdl_joy_hat(jzintv_lib_ctx_t *ctx,
                                  int joy_index,
                                  int hat,
                                  int value);

JZINTV_LIB_API jzintv_lib_result_t JZINTV_LIB_CALL
jzintv_lib_input_send_sdl_joy_axis(jzintv_lib_ctx_t *ctx,
                                   int joy_index,
                                   int axis,
                                   int value);

/*
 * Releases all currently asserted injected inputs for this context.
 *
 * Valid in STARTING/RUNNING/STOPPING states.
 */
JZINTV_LIB_API jzintv_lib_result_t JZINTV_LIB_CALL
jzintv_lib_input_release_all(jzintv_lib_ctx_t *ctx);

/*
 * Enables/disables framebuffer publication for the context.
 *
 * Behavior:
 * - Valid in Created and active run states.
 * - Disabling clears pending published-frame availability.
 */
JZINTV_LIB_API jzintv_lib_result_t JZINTV_LIB_CALL
jzintv_lib_fb_enable(jzintv_lib_ctx_t *ctx, int enable);

/*
 * Returns metadata for the currently published framebuffer contract.
 *
 * Returns JZINTV_LIB_E_BAD_STATE when framebuffer publication is disabled
 * or no frame has been published yet.
 */
JZINTV_LIB_API jzintv_lib_result_t JZINTV_LIB_CALL
jzintv_lib_fb_get_info(const jzintv_lib_ctx_t *ctx, jzintv_lib_frame_info_t *out_info);

/*
 * Copies the latest published ARGB32 snapshot into caller buffer.
 *
 * Non-blocking: returns immediately with latest complete snapshot.
 * Returns JZINTV_LIB_E_BAD_STATE when framebuffer publication is disabled
 * or no frame has been published yet.
 */
JZINTV_LIB_API jzintv_lib_result_t JZINTV_LIB_CALL
jzintv_lib_fb_read_argb32(jzintv_lib_ctx_t *ctx,
                          unsigned char *dst,
                          int dst_size,
                          uint64_t *out_frame_seq);

/*
 * Sets optional stdout/stderr capture file path for library-hosted runs.
 *
 * Behavior:
 * - When set to non-empty path, async/blocking runs append runtime stdout/stderr
 *   to that file for the duration of each run.
 * - Passing NULL or empty string clears capture and leaves stdio untouched.
 *
 * Ordering:
 * - Valid in Created state.
 * - Returns JZINTV_LIB_E_BAD_STATE while runtime is active.
 */
JZINTV_LIB_API jzintv_lib_result_t JZINTV_LIB_CALL
jzintv_lib_set_stdio_log_path(jzintv_lib_ctx_t *ctx, const char *path);

/*
 * Enables/disables in-memory emulator stdout/stderr capture queue.
 *
 * Behavior:
 * - Valid only in Created state.
 * - Retained messages are preserved across run exit until explicit clear
 *   or context destroy.
 */
JZINTV_LIB_API jzintv_lib_result_t JZINTV_LIB_CALL
jzintv_lib_log_enable(jzintv_lib_ctx_t *ctx, int enable);

/*
 * Non-blocking dequeue of one retained emulator log message.
 *
 * Behavior:
 * - Returns JZINTV_LIB_OK with out_has_msg=0 when queue is empty.
 * - Valid in Created and active run states.
 */
JZINTV_LIB_API jzintv_lib_result_t JZINTV_LIB_CALL
jzintv_lib_log_poll(jzintv_lib_ctx_t *ctx,
                    jzintv_lib_log_msg_t *out_msg,
                    int *out_has_msg);

/*
 * Returns log queue telemetry for host diagnostics.
 */
JZINTV_LIB_API jzintv_lib_result_t JZINTV_LIB_CALL
jzintv_lib_log_get_stats(const jzintv_lib_ctx_t *ctx,
                         uint64_t *out_next_seq,
                         int *out_queue_depth,
                         int *out_dropped_total);

/*
 * Clears retained emulator log messages and drop counters.
 */
JZINTV_LIB_API jzintv_lib_result_t JZINTV_LIB_CALL
jzintv_lib_log_clear(jzintv_lib_ctx_t *ctx);

/*
 * Sets runtime video mode for subsequent starts on this context.
 *
 * Behavior:
 * - Valid only in Created state.
 * - Default mode is headless.
 */
JZINTV_LIB_API jzintv_lib_result_t JZINTV_LIB_CALL
jzintv_lib_set_video_mode(jzintv_lib_ctx_t *ctx, int mode);

/*
 * Sets a host-controlled option for subsequent starts on this context.
 *
 * Behavior:
 * - Valid only in Created state.
 * - Returns JZINTV_LIB_E_BAD_STATE while runtime is active.
 *
 * Keys:
 * - "env.<NAME>" sets a process environment variable <NAME> to <value>.
 *   This is intended for diagnostics/toggles on constrained platforms that
 *   cannot easily configure the process environment.
 * - Convenience aliases:
 *   - "diag.heartbeat_sec" -> env.JZINTV_LIB_HEARTBEAT_SEC
 *   - "diag.snd" -> env.JZINTV_LIB_SND_DIAG
 *   - "diag.sdl_audio_drivers" -> env.JZINTV_LIB_SDL_AUDIO_DRIVERS_DIAG
 *   - "diag.fb" -> env.JZINTV_LIB_FB_DIAG
 *   - "diag.fb_read" -> env.JZINTV_LIB_FB_READ_DIAG
 *   - "diag.fb_read_every_n" -> env.JZINTV_LIB_FB_READ_DIAG_EVERY_N
 *   - "diag.fb_every_n" -> env.JZINTV_LIB_FB_DIAG_EVERY_N
 *   - "diag.fb_every" -> env.JZINTV_LIB_FB_DIAG_EVERY_N
 *   - "input.external_only" -> env.JZINTV_LIB_INPUT_EXTERNAL_ONLY
 *   - "input.allow_core_sdl_event_poll" -> env.JZINTV_LIB_ALLOW_CORE_SDL_EVENT_POLL
 */
JZINTV_LIB_API jzintv_lib_result_t JZINTV_LIB_CALL
jzintv_lib_set_option(jzintv_lib_ctx_t *ctx, const char *key, const char *value);

JZINTV_LIB_API jzintv_lib_result_t JZINTV_LIB_CALL
jzintv_lib_destroy(jzintv_lib_ctx_t *ctx);

/*
 * Returns the latest context-scoped API error string.
 * Phase 1 source model: message is set by the library bridge layer.
 * Caller must not free or modify returned pointer.
 */
JZINTV_LIB_API const char * JZINTV_LIB_CALL
jzintv_lib_get_last_error(const jzintv_lib_ctx_t *ctx);

/*
 * Returns API/ABI compatibility version string (not per-build identity).
 * Build ID traceability is intentionally separate from API versioning.
 */
JZINTV_LIB_API const char * JZINTV_LIB_CALL
jzintv_lib_get_api_version(void);

/*
 * Returns build traceability identity string for the loaded binary.
 * Caller must not free or modify returned pointer.
 */
JZINTV_LIB_API const char * JZINTV_LIB_CALL
jzintv_lib_get_build_id(void);

#ifdef __cplusplus
}
#endif

#endif
