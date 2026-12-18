# pp_hooks

Hooks for public callbacks and native functions, using [PawnPlus](https://github.com/IS4Code/PawnPlus).

This is a fork of [pawn-plus-hooks](https://github.com/AGraber/pawn-plus-hooks) by AGraber. See the [changelog](CHANGELOG.md) for what is different.

## Installation

1. Install [PawnPlus](https://github.com/IS4Code/PawnPlus) (include and plugin) and [pp_unique](https://github.com/itsneufox/pp_unique)
2. Copy `pp_hooks.inc` into your include folder
3. Include it: `#include <pp_hooks>`

It can't be used together with YSI's y_hooks.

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

| Hook | What it does |
|---|---|
| [`hook`](#callbacks) | Runs before a callback |
| [`hook ret`](#choosing-the-result) | The same, and can choose the result |
| [`hook early`, `hook late`](#early-and-late-hooks) | Runs before all other hooks, or after the callback |
| [`hook native`](#natives) | Replaces a native |
| [`hook filter`](#filters) | Runs before a native, and can change its arguments or skip it |
| [`hook filter out`](#filters) | Runs after a native, and can change its result |

All of them can be [combined with `early` and `late`](#order).

## Callbacks

Hooks run in the order they are included, followed by the callback itself. What a hook returns says how to go on:

| Return | What happens |
|---|---|
| `HOOK_CONTINUE` (0) | The next hook runs, and then the callback |
| `HOOK_STOP` (1) | Nothing else runs, and the callback returns 1 |
| Any other value | Nothing else runs, and the callback returns that value |

This is different from y_hooks, where `return 1` continues.

**Be careful when you move an existing callback into a hook:** `return 0` doesn't make the callback return 0, it only continues. For example, `return 0` in `OnPlayerUpdate` normally stops the player from being synced, but in a plain hook it does nothing. Use `hook ret` for that.

### Choosing the result

To stop with any result, including 0, use `hook ret`. Here `ret` is what the callback returns, and the hook's own `return` only says whether to stop:

```pawn
#include <pp_hooks>
hook ret OnPlayerUpdate(&ret, playerid)
{
    if (IsPlayerCheating(playerid))
    {
        ret = 0; // OnPlayerUpdate returns 0: the player is not synced
        return HOOK_STOP;
    }
    return HOOK_CONTINUE; // ret is not used
}
```

### Early and late hooks

> [!IMPORTANT]
> `hook late` on callbacks needs a PawnPlus version newer than v1.5.3. On v1.5.3 and older, late hooks on callbacks are ignored, with a message in the log. Everything else works.

`hook early` runs before the other hooks, even the ones included before it.

`hook late` runs after the callback. Use it when something inside the callback has to run first, such as an include that hooks it with ALS:

```pawn
#include <pp_hooks>
hook late OnPlayerConnect(playerid)
{
    // nex-ac has set up the player by now
    TogglePlayerSpectating(playerid, true);
    return HOOK_CONTINUE;
}
```

Late hooks:

* Run whatever the callback returned, but not if an earlier hook stopped it
* Can return `HOOK_STOP` or another value to stop the late hooks after them. That value becomes the result
* Run when the callback pauses for the first time, if it uses `await` or `wait_ticks`
* Also run if the callback stopped with a runtime error

To change the result of the callback, use `hook late ret`. `ret` starts with what the callback returned, and is only used if you return `HOOK_STOP`:

```pawn
#include <pp_hooks>
hook late ret OnPlayerText(&ret, playerid, text[])
{
    if (ret && IsPlayerMuted(playerid))
    {
        ret = 0;
        return HOOK_STOP;
    }
    return HOOK_CONTINUE;
}
```

### Callbacks that only exist as hooks

If the script doesn't have the callback itself and no hook stops the chain, the result is 1.
These return 0 instead, since 1 means that the script handled them and other scripts don't need them anymore:

* `OnPlayerCommandText`, `OnRconCommand`, `OnDialogResponse`, `OnIncomingConnection`
* `OnPlayerClickTextDraw`, `OnPlayerClickPlayerTextDraw`, `OnPlayerClickMap`, `OnPlayerClickPlayer`
* `OnPlayerTakeDamage`, `OnPlayerGiveDamage`, `OnPlayerGiveDamageActor`, `OnVehicleDamageStatusUpdate`
* `OnPlayerEditObject`, `OnPlayerEditAttachedObject`, `OnPlayerSelectObject`

For your own callbacks you can choose another value (without a semicolon, and with the full callback name):

```pawn
DEFINE_HOOK_RETURN(OnPlayerPressButton, 0)
```

## Natives

Native hooks and filters apply to calls from every script on the server. If the native doesn't exist they are ignored, with a message in the log.

A native hook replaces the native. Call the native inside it to continue with the next hook, or with the native itself after the last one:

```pawn
#include <pp_hooks>
hook native SetPlayerPos(playerid, Float:x, Float:y, Float:z)
{
    return SetPlayerPos(playerid, x, y, z + 1.0);
}
```

### Filters

A filter changes or checks a call without having to call the native. `hook filter` runs before the native:

```pawn
#include <pp_hooks>
hook filter SetPlayerHealth(&result, &playerid, &Float:health)
{
    if (health > 100.0) health = 100.0;
    return HOOK_CONTINUE;
}
```

With `HOOK_STOP` the native doesn't run, and the script that called it gets `result`:

```pawn
#include <pp_hooks>
hook filter SetPlayerSkin(&result, &playerid, &skinid)
{
    if (skinid != 74) return HOOK_CONTINUE;
    result = 0;
    return HOOK_STOP;
}
```

`hook filter out` runs after the native. `result` is what the native returned, and changing it is enough. What the filter itself returns doesn't matter:

```pawn
#include <pp_hooks>
hook filter out CreateVehicle(&result, &modelid)
{
    printf("Vehicle %d has model %d", result, modelid);
    return HOOK_CONTINUE;
}
```

#### Parameters

The first parameter is always `&result`. The others are the arguments of the native, written like this:

| In the native | In a filter |
|---|---|
| `playerid`, `Float:x` | `&playerid`, `&Float:x` |
| `const text[]`, `name[]` | The same |
| `&Float:x` | `Float:x[1]`, used as `x[0]` |

```pawn
#include <pp_hooks>
hook filter out GetPlayerPos(&result, &playerid, Float:x[1], Float:y[1], Float:z[1])
{
    z[0] += 1.0;
    return HOOK_CONTINUE;
}
```

* You can leave out arguments at the end, like in `CreateVehicle` above
* A filter with a parameter that isn't written like this is ignored, with a message in the log
* Arrays that aren't strings only work if the native is called from the script that has the filter

## Order

**Callbacks** run in this order. Hooks of the same kind run in the order they are included:

1. `hook early`
2. `hook`
3. The callback, with any ALS hooks inside it
4. `hook late`

`ret` goes last: `hook early ret`, `hook late ret`.

**Native hooks and filters** are layers around the native: the last one included is on the outside. A call goes through them from the outside to the inside:

1. `hook early native`, `hook early filter`
2. `hook native`, `hook filter`
3. `hook late native`, `hook late filter`
4. The native

`hook filter out` runs on the way back, so in the opposite order: `hook late filter out`, `hook filter out`, and then `hook early filter out`.

If a filter or native hook doesn't continue, nothing further inside runs, including the `out` filters there. The `out` filters further outside still run.

## Short names

Long callback names can be shortened, for example `OnPlayerEnterDynArea` for `OnPlayerEnterDynamicArea`:

| Short | Long | Short | Long |
|---|---|---|---|
| `CP` | `Checkpoint` | `TD` | `TextDraw` |
| `Cnt` | `Container` | `Upd` | `Update` |
| `Inv` | `Inventory` | `Obj` | `Object` |
| `Dyn` | `Dynamic` | `Cmd` | `Command` |

Only one short name per callback is replaced. Add your own with `DEFINE_HOOK_REPLACEMENT(Something, Smt)`, also without a semicolon.

## Options

Define these before the first include:

* `PP_DEFAULT_PUBLIC_HOOK_METHOD`: the PawnPlus handler type used by `hook` (default: `handler_default`)
* `PPHOOKS_WAIT_TICK`: wait one tick before setting up the hooks

## Tests

`setup.py` builds a test server from public downloads, on Linux or Windows:

```bash
python3 tests/setup.py test-server
python3 tests/run.py --server-root test-server --include-dir test-server/deps
```

On 64-bit Linux this needs the 32-bit versions of libc, libstdc++ and libatomic.

## Thanks

* AGraber: the original pawn-plus-hooks
* Y_Less: YSI macros used for reference
* IllidanS4: PawnPlus

## License

[MIT](LICENSE)
