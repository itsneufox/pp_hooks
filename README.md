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
    return 0;
}

// Include it again before hooking the same callback another time
#include <pp_hooks>
hook OnPlayerConnect(playerid)
{
    printf("%d connected", playerid);
    return 0;
}
```

Hooks run in the order they are included, followed by the callback itself:

* `return 0` continues with the next hook
* Any other value stops there, and becomes the result of the callback

This is different from y_hooks, where `return 1` continues.

### Choosing the result

To stop with any result, including 0, use `hook ret`. Set `ret` and return a non-zero value:

```pawn
#include <pp_hooks>
hook ret OnPlayerUpdate(&ret, playerid)
{
    if (IsPlayerCheating(playerid))
    {
        ret = 0; // Desync the player
        return 1; // Stop here and use ret
    }
    return 0;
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

### Natives

```pawn
#include <pp_hooks>
hook native SetPlayerPos(playerid, Float:x, Float:y, Float:z)
{
    // Calls the next hook, or the native itself
    return SetPlayerPos(playerid, x, y, z + 1.0);
}
```

Native hooks run the other way around: the last one included is called first.
They apply to calls from every script on the server. Hooks on natives that don't exist are ignored, with a message in the log.

### Short names

Long callback names can be shortened, for example `OnPlayerEnterDynArea` for `OnPlayerEnterDynamicArea`:

| Short | Long | Short | Long |
|---|---|---|---|
| `CP` | `Checkpoint` | `TD` | `TextDraw` |
| `Cnt` | `Container` | `Upd` | `Update` |
| `Inv` | `Inventory` | `Obj` | `Object` |
| `Dyn` | `Dynamic` | `Cmd` | `Command` |

Only one short name per callback is replaced. Add your own with `DEFINE_HOOK_REPLACEMENT(Something, Smt)`, also without a semicolon.

### Options

Define these before the first include:

* `PP_DEFAULT_PUBLIC_HOOK_METHOD`: the PawnPlus handler type used by `hook` (default: `handler_default`)
* `PPHOOKS_WAIT_TICK`: wait one tick before setting up the hooks

## Tests

```bash
python3 tests/run.py --server-root /path/to/openmp-server --include-dir /path/to/includes
```

## Thanks

* AGraber: the original pawn-plus-hooks
* Y_Less: YSI macros used for reference
* IllidanS4: PawnPlus
