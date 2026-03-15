/*
 * ============================================================================
 *  Title:    Platform-specific Initialization Functions for SDL1 and SDL2.
 *  Author:   J. Zbiciak
 * ============================================================================
 *  Platform-specific initialization for SDL.
 * ============================================================================
 *  PLAT_INIT -- Platform-specific initialization. Returns non-zero on fail.
 * ============================================================================
 */

#include "config.h"
#include "sdl_jzintv.h"
#include "plat/plat.h"
#include "plat/plat_lib_config.h"


#ifdef DIRECT_INTV2PC
# include <unistd.h>
# if !PLAT_WIN32
#  include <sys/io.h>
# endif
# include "periph/periph.h"
# include "pads/pads_intv2pc.h"
#endif

static void plat_quit(void);

static int plat_env_flag_enabled(const char *name, int default_value)
{
    const char *value;

    if (!name || !*name)
        return default_value;

    value = getenv(name);
    if (!value || !*value)
        return default_value;

    if (strcmp(value, "0") == 0 ||
        strcmp(value, "false") == 0 ||
        strcmp(value, "FALSE") == 0 ||
        strcmp(value, "no") == 0 ||
        strcmp(value, "NO") == 0 ||
        strcmp(value, "off") == 0 ||
        strcmp(value, "OFF") == 0)
    {
        return 0;
    }

    return 1;
}

bool plat_is_batch_mode(void) { return false; }

#if GET_TIME_STRATEGY == GTS_WIN_PERF_COUNTERS
double win32_get_time_fallback(void)
{
    return SDL_GetTicks() / 1000.0;
}
#endif

#if GET_TIME_STRATEGY == GTS_SDL_GETTICKS
double get_time(void)
{
    return SDL_GetTicks() / 1000.0;
}
#endif

#if PLAT_DELAY_STRATEGY == PDS_SDL_DELAY
void plat_delay(unsigned delay)
{
    SDL_Delay(delay);
}
#endif


int plat_init(void)
{
    int sdl_init_rc;
    int sdl_init_flags;
    int headless_no_audio;
    int skip_sdl_init;
    int diag_audio_drivers = 0;

#if PLAT_LINUX == PLAT_LINUX_GP2X
    setenv("SDL_NOMOUSE", "1", 1);
#endif

    /* -------------------------------------------------------------------- */
    /*  Do a quick endian-check to ensure we were compiled correctly.       */
    /* -------------------------------------------------------------------- */
    if (!PLAT_EMSCRIPTEN)
    {
        union { uint8_t byte[4]; uint32_t word; } endian;

        endian.word = 0x2A3A4A5A;

#ifdef BYTE_BE
        if (endian.byte[0] != 0x2A || endian.byte[1] != 0x3A ||
            endian.byte[2] != 0x4A || endian.byte[3] != 0x5A)
        {
            fprintf(stderr,
              "jzIntv built for Big Endian, but target gave following "
              "byte order:\n    %.2X %.2X %.2X %.2X\n",
              endian.byte[0], endian.byte[1], endian.byte[2], endian.byte[3]);
            if (jzintv_get_library_mode())
                return -1;
            exit(1);
        }
#endif
#ifdef BYTE_LE
        if (endian.byte[3] != 0x2A || endian.byte[2] != 0x3A ||
            endian.byte[1] != 0x4A || endian.byte[0] != 0x5A)
        {
            fprintf(stderr,
              "jzIntv built for Little Endian, but target gave following "
              "byte order:\n    %.2X %.2X %.2X %.2X\n",
              endian.byte[0], endian.byte[1], endian.byte[2], endian.byte[3]);
            if (jzintv_get_library_mode())
                return -1;
            exit(1);
        }
#endif
    }

    /* -------------------------------------------------------------------- */
    /*  Call SDL_Init and ask for Audio and Video.   This call is made      */
    /*  before we drop elevated privs (if we have any), so this should      */
    /*  allow us to get DGA access if we are suid-root.                     */
    /* -------------------------------------------------------------------- */
    if (jzintv_get_library_mode() && jzintv_get_library_headless_mode())
    {
        headless_no_audio = plat_env_flag_enabled("JZINTV_LIB_HEADLESS_NO_AUDIO", 0);
        if (headless_no_audio)
        {
            jzintv_library_diag_emit("core: plat_init headless no-audio forced by env JZINTV_LIB_HEADLESS_NO_AUDIO");
        }
        else
        {
            jzintv_library_diag_emit("core: plat_init library headless mode: audio enabled (SDL_AUDIODRIVER not forced)");
        }
    }
    else
    {
        headless_no_audio = 0;
    }

    diag_audio_drivers = jzintv_get_library_mode()
                         ? plat_env_flag_enabled("JZINTV_LIB_SDL_AUDIO_DRIVERS_DIAG", 0)
                         : 0;

#if USE_SDL == 2
    if (diag_audio_drivers)
    {
        int n = SDL_GetNumAudioDrivers();
        char diag[512];
        int i;

        snprintf(diag, sizeof(diag), "core: plat_init SDL audio drivers available count=%d", n);
        diag[sizeof(diag) - 1u] = 0;
        jzintv_library_diag_emit(diag);

        for (i = 0; i < n && i < 32; i++)
        {
            const char *d = SDL_GetAudioDriver(i);
            if (!d) d = "<null>";
            snprintf(diag, sizeof(diag), "core: plat_init SDL audio driver[%d]=%s", i, d);
            diag[sizeof(diag) - 1u] = 0;
            jzintv_library_diag_emit(diag);
        }
    }
#endif

#if USE_SDL == 2
    if (jzintv_get_library_mode())
    {
        SDL_version v;
        const char *rev;
        char diag[256];

        SDL_GetVersion(&v);
        rev = SDL_GetRevision();
        if (!rev) rev = "<null>";

        snprintf(diag,
                 sizeof(diag),
                 "core: plat_init SDL linked_version=%u.%u.%u revision=%s",
                 (unsigned)v.major,
                 (unsigned)v.minor,
                 (unsigned)v.patch,
                 rev);
        diag[sizeof(diag) - 1u] = 0;
        jzintv_library_diag_emit(diag);

        {
            const char *vd = SDL_GetCurrentVideoDriver();
            if (!vd) vd = "<null>";
            snprintf(diag,
                     sizeof(diag),
                     "core: plat_init SDL video_driver=%s",
                     vd);
            diag[sizeof(diag) - 1u] = 0;
            jzintv_library_diag_emit(diag);
        }
    }
#endif

    skip_sdl_init = (jzintv_get_library_mode() && jzintv_get_library_headless_mode())
                    ? plat_env_flag_enabled("JZINTV_LIB_HEADLESS_SKIP_SDL_INIT", 0)
                    : 0;

    sdl_init_flags = SDL_INIT_NOPARACHUTE;
    if (jzintv_get_library_mode() && jzintv_get_library_headless_mode())
    {
        if (!headless_no_audio)
        {
            sdl_init_flags |= SDL_INIT_AUDIO | SDL_INIT_TIMER | SDL_INIT_JOYSTICK;
            jzintv_library_diag_emit("core: plat_init using minimal SDL init for library headless mode (audio+timer+joystick)");
        }
        else
        {
            sdl_init_flags |= SDL_INIT_TIMER | SDL_INIT_JOYSTICK;
            jzintv_library_diag_emit("core: plat_init using minimal SDL init for library headless mode (timer+joystick)");
        }
    }
    else
    {
        sdl_init_flags |= SDL_INIT_AUDIO | SDL_INIT_VIDEO | SDL_INIT_JOYSTICK;
    }

    if (skip_sdl_init)
    {
        jzintv_library_diag_emit("core: plat_init skipping SDL_Init by env JZINTV_LIB_HEADLESS_SKIP_SDL_INIT");
        sdl_init_rc = 0;
        sdl_init_flags = 0;
    }
    else
    {
        char diag[256];
        snprintf(diag,
                 sizeof(diag),
                 "core: plat_init calling SDL_Init flags=0x%X",
                 (unsigned)sdl_init_flags);
        diag[sizeof(diag) - 1u] = 0;
        jzintv_library_diag_emit(diag);
        sdl_init_rc = SDL_Init(sdl_init_flags);
    }
    if (sdl_init_rc != 0)
    {
        char diag[512];
        snprintf(diag,
                 sizeof(diag),
                 "core: plat_init SDL_Init failed flags=0x%X err=%s",
                 (unsigned)sdl_init_flags,
                 SDL_GetError());
        diag[sizeof(diag) - 1u] = 0;
        jzintv_library_diag_emit(diag);

        if (jzintv_get_library_mode() && (sdl_init_flags & SDL_INIT_AUDIO))
        {
            const char *existing_driver = getenv("SDL_AUDIODRIVER");
            if (existing_driver && *existing_driver)
            {
                snprintf(diag,
                         sizeof(diag),
                         "core: plat_init SDL_AUDIODRIVER already set to '%s'; not overriding",
                         existing_driver);
                diag[sizeof(diag) - 1u] = 0;
                jzintv_library_diag_emit(diag);
            }
            else
            {
                const char *drivers_to_try[] = { "alsa", "pulseaudio", "dummy" };
                size_t i;

                for (i = 0; i < (sizeof(drivers_to_try) / sizeof(drivers_to_try[0])); i++)
                {
                    const char *driver = drivers_to_try[i];
                    SDL_setenv("SDL_AUDIODRIVER", driver, 1);
                    sdl_init_rc = SDL_Init(sdl_init_flags);
                    if (sdl_init_rc == 0)
                    {
                        snprintf(diag,
                                 sizeof(diag),
                                 "core: plat_init SDL_Init retry ok with SDL_AUDIODRIVER=%s flags=0x%X",
                                 driver,
                                 (unsigned)sdl_init_flags);
                        diag[sizeof(diag) - 1u] = 0;
                        jzintv_library_diag_emit(diag);
                        break;
                    }

                    snprintf(diag,
                             sizeof(diag),
                             "core: plat_init SDL_Init retry failed (SDL_AUDIODRIVER=%s) flags=0x%X err=%s",
                             driver,
                             (unsigned)sdl_init_flags,
                             SDL_GetError());
                    diag[sizeof(diag) - 1u] = 0;
                    jzintv_library_diag_emit(diag);
                }
            }
        }

        if (sdl_init_rc != 0 && jzintv_get_library_mode() && (sdl_init_flags & SDL_INIT_AUDIO))
        {
            const int no_audio_flags = sdl_init_flags & ~SDL_INIT_AUDIO;
            sdl_init_rc = SDL_Init(no_audio_flags);
            if (sdl_init_rc == 0)
            {
                sdl_init_flags = no_audio_flags;
                snprintf(diag,
                         sizeof(diag),
                         "core: plat_init SDL_Init retry ok without audio flags=0x%X",
                         (unsigned)sdl_init_flags);
                diag[sizeof(diag) - 1u] = 0;
                jzintv_library_diag_emit(diag);
            }
            else
            {
                snprintf(diag,
                         sizeof(diag),
                         "core: plat_init SDL_Init retry failed (no audio) flags=0x%X err=%s",
                         (unsigned)no_audio_flags,
                         SDL_GetError());
                diag[sizeof(diag) - 1u] = 0;
                jzintv_library_diag_emit(diag);
            }
        }

        if (sdl_init_rc != 0)
        {
            fprintf(stderr, "plat_init:  SDL_Init failed!  Reason: '%s'\n",
                    SDL_GetError());
            return -1;
        }
    }

    {
        char diag[256];
        snprintf(diag,
                 sizeof(diag),
                 "core: plat_init SDL_Init ok flags=0x%X",
                 (unsigned)sdl_init_flags);
        diag[sizeof(diag) - 1u] = 0;
        jzintv_library_diag_emit(diag);
    }

    atexit(plat_quit);

    /* -------------------------------------------------------------------- */
    /*  Allow targets to define an external init function in plat.h.        */
    /* -------------------------------------------------------------------- */
    plat_extern_init();

#if defined(DIRECT_INTV2PC) && !PLAT_WIN32
    /* -------------------------------------------------------------------- */
    /*  If direct hand-controller interface support is compiled in, try     */
    /*  to give ourself permission to the printer-port I/O address ranges.  */
    /*  Do this only if our EUID == 0.  We have to do this blindly,         */
    /*  because we do the platform init before we do argument and config    */
    /*  parsing since we need to drop privs as quickly as possible.         */
    /* -------------------------------------------------------------------- */
    if (!geteuid())
    {
        pads_intv2pc_ports_ok = 0;
        if (ioperm(0x378, 3, 1) == 0) pads_intv2pc_ports_ok |= 1;
        if (ioperm(0x278, 3, 1) == 0) pads_intv2pc_ports_ok |= 2;
        if (ioperm(0x3BC, 3, 1) == 0) pads_intv2pc_ports_ok |= 4;
    }
#endif

#if defined(DIRECT_INTV2PC) && PLAT_WIN32
    pads_intv2pc_ports_ok = 7;
#endif

#ifndef NO_SETUID
    /* -------------------------------------------------------------------- */
    /*  If we have elevated privileges, drop them here, now, immediately.   */
    /*  Warn if it fails, but otherwise don't worry too much.  I have       */
    /*  seriously put very little thought into securing jzIntv, and it      */
    /*  should never be used SUID/SGID anyway.                              */
    /* -------------------------------------------------------------------- */
    if (getegid() != getgid())
    {
        if (setegid(getgid()) != 0)
            fprintf(stderr, "WARNING: Could not set EGID == GID.\n");
    }
    if (geteuid() != getuid()) 
    {
        if (seteuid(getuid()) != 0)
            fprintf(stderr, "WARNING: Could not set EUID == UID.\n");
    }
#endif
    return 0;
}

static void plat_quit(void)
{
    SDL_Quit();
}

/* ======================================================================== */
/*  This program is free software; you can redistribute it and/or modify    */
/*  it under the terms of the GNU General Public License as published by    */
/*  the Free Software Foundation; either version 2 of the License, or       */
/*  (at your option) any later version.                                     */
/*                                                                          */
/*  This program is distributed in the hope that it will be useful,         */
/*  but WITHOUT ANY WARRANTY; without even the implied warranty of          */
/*  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU       */
/*  General Public License for more details.                                */
/*                                                                          */
/*  You should have received a copy of the GNU General Public License along */
/*  with this program; if not, write to the Free Software Foundation, Inc., */
/*  51 Franklin Street, Fifth Floor, Boston, MA 02110-1301 USA.             */
/* ======================================================================== */
/*                 Copyright (c) 1998-2020, Joseph Zbiciak                  */
/* ======================================================================== */
