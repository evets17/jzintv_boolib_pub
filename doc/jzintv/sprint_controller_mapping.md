# Sprint Controller Mapping (Probe + Boost Reference)

This table reflects the normalized keyboard mappings currently wired into the SDL host probe and intended for Sprint Boost parity.

| Sprint Control    | Controller 1 (SDL key -> event)         | Controller 2 (SDL key -> event) |
|-------------------|-------------------------------------------|-----------------------------------|
| Keypad 1          | Keypad 1 -> `KP_1`                        | `1` -> `1`                        |
| Keypad 2          | Keypad 2 -> `KP_2`                        | `2` -> `2`                        |
| Keypad 3          | Keypad 3 -> `KP_3`                        | `3` -> `3`                        |
| Keypad 4          | Keypad 4 -> `KP_4`                        | `4` -> `4`                        |
| Keypad 5          | Keypad 5 -> `KP_5`                        | `5` -> `5`                        |
| Keypad 6          | Keypad 6 -> `KP_6`                        | `6` -> `6`                        |
| Keypad 7          | Keypad 7 -> `KP_7`                        | `7` -> `7`                        |
| Keypad 8          | Keypad 8 -> `KP_8`                        | `8` -> `8`                        |
| Keypad 9          | Keypad 9 -> `KP_9`                        | `9` -> `9`                        |
| Keypad 0          | Keypad . -> `KP_PERIOD`                   | `0` -> `0`                        |
| Keypad Clear      | Keypad 0 -> `KP_0`                        | `-` -> `-`                        |
| Keypad Enter      | Keypad Enter -> `KP_ENTER`                | `=` -> `=`                        |
| Action Top        | Right Shift -> `RSHIFT`                   | Left Shift -> `LSHIFT`            |
| Action Bottom-Left| Right Alt -> `RALT`                       | Left Alt -> `LALT`                |
| Action Bottom-Right| Right Ctrl -> `RCTRL`                    | Left Ctrl -> `LCTRL`              |
| Disc N            | Up or `I` -> `UP` / `I`                   | `E` -> `E`                        |
| Disc NE           | `O` -> `O`                                | `R` -> `R`                        |
| Disc E            | Right or `J` -> `RIGHT` / `J`             | `D` -> `D`                        |
| Disc SE           | `,` -> `,`                                | `C` -> `C`                        |
| Disc S            | Down or `M` -> `DOWN` / `M`               | `X` -> `X`                        |
| Disc SW           | `N` -> `N`                                | `Z` -> `Z`                        |
| Disc W            | Left or `K` -> `LEFT` / `K`               | `S` -> `S`                        |
| Disc NW           | `U` -> `U`                                | `W` -> `W`                        |

## System Controls (Normalized)

| Sprint Control    | SDL key -> event |
|-------------------|------------------|
| Soft Reset / Debug Toggle | `F1` -> `F1` |
| Pause / Break     | `Pause` -> `PAUSE` |

## Notes
- SDL key observations for these mappings come from [test/harness/sdl_host/windows/probe_input.log](test/harness/sdl_host/windows/probe_input.log).
- `KP_1..KP_9` and `1..9` are now numeric-consistent in core defaults (no 1/7 inversion).
- `RETURN` is still accepted as a general event for menu/flow usage, but controller keypad enter is normalized to `KP_ENTER` for probe mapping.
