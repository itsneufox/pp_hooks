# pp_hooks

Hooks for public callbacks, native functions and functions of the script, using [PawnPlus](https://github.com/IS4Code/PawnPlus).

This is a fork of [pawn-plus-hooks](https://github.com/AGraber/pawn-plus-hooks) by AGraber. See the [changelog](CHANGELOG.md) for what is different.

## Installation

1. Install [PawnPlus](https://github.com/IS4Code/PawnPlus) (include and plugin) and [pp_unique](https://github.com/itsneufox/pp_unique)
2. Copy `pp_hooks.inc` into your include folder
3. Include it: `#include <pp_hooks>`

It can't be used together with YSI's y_hooks. See [Moving from y_hooks](https://github.com/itsneufox/pp_hooks/wiki/Moving-from-y_hooks).

## Usage

```pawn
#include <pp_hooks>
hook OnPlayerConnect(playerid)
{
    SendClientMessage(playerid, -1, "Welcome!");
    return HOOK_CONTINUE;
}
```

Write `#include <pp_hooks>` before every hook. This is what gives each one its own name, so the same callback can be hooked as often as you want.

What a hook returns says how to go on:

* `HOOK_CONTINUE` (0): the next hook runs, and then the callback
* `HOOK_STOP` (1): nothing else runs, and the callback returns 1

This is different from y_hooks, where `return 1` continues.

| Hook | What it does |
|---|---|
| [`hook`](https://github.com/itsneufox/pp_hooks/wiki/Callbacks) | Runs before a callback |
| [`hook ret`](https://github.com/itsneufox/pp_hooks/wiki/Callbacks#choosing-the-result) | The same, and can choose the result |
| [`hook early`, `hook late`](https://github.com/itsneufox/pp_hooks/wiki/Early-and-late-hooks) | Runs before all other hooks, or after the callback |
| [`hook native`](https://github.com/itsneufox/pp_hooks/wiki/Native-hooks) | Replaces a native |
| [`hook filter`](https://github.com/itsneufox/pp_hooks/wiki/Filters) | Runs before a native, and can change its arguments or skip it |
| [`hook filter out`](https://github.com/itsneufox/pp_hooks/wiki/Filters#after-the-native) | Runs after a native, and can change its result |
| [`hook function`](https://github.com/itsneufox/pp_hooks/wiki/Function-hooks) | Runs before a function that the script calls itself |

> [!IMPORTANT]
> `hook late` on callbacks needs [PawnPlus v1.6](https://github.com/IS4Code/PawnPlus/releases/tag/v1.6) or newer. On older versions, late hooks on callbacks are ignored, with a message in the log. Everything else works.

## Documentation

Everything else is in the [wiki](https://github.com/itsneufox/pp_hooks/wiki), with [examples](https://github.com/itsneufox/pp_hooks/wiki/Examples) and [troubleshooting](https://github.com/itsneufox/pp_hooks/wiki/Troubleshooting).

## Tests

With [pp_kit_tests](https://github.com/itsneufox/pp_kit_tests), on Linux or Windows:

```bash
python3 pp_kit_tests/run.py pp_hooks
```

## Thanks

* AGraber: the original pawn-plus-hooks
* Y_Less: YSI macros used for reference
* Zeex: amx_assembly, used for reference
* IllidanS4: PawnPlus

## License

[MIT](LICENSE)
