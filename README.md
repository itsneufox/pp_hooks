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

// Include it again before hooking the same callback another time
#include <pp_hooks>
hook OnPlayerConnect(playerid)
{
    printf("%d connected", playerid);
    return HOOK_CONTINUE;
}
```

Hooks run in the order they are included, followed by the callback itself:

* `return HOOK_CONTINUE` (0) continues with the next hook
* `return HOOK_STOP` (1) stops there, and the callback returns 1. Any other value than 0 does the same, with that value as the result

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

`hook early` runs before every other hook, and `hook late` runs after the callback, including any ALS hooks inside it:

```pawn
#include <pp_hooks>
hook late OnPlayerConnect(playerid)
{
    // runs after nex-ac and other includes that hook OnPlayerConnect themselves
    TogglePlayerSpectating(playerid, true);
    return 0;
}
```

* Hooks of the same level still run in include order
* They run whatever the callback returned
* Return values work like in other hooks: 0 continues, and anything else stops the remaining late hooks and becomes the result
* With `hook late ret`, `ret` holds the result of the callback. Change it and return `HOOK_STOP` to change the result
* Late hooks don't run when a hook stopped the callback
* `hook late` needs a PawnPlus version with `handler_after_base`. On older versions late hooks are ignored, with a message in the log

`ret` works with both: `hook early ret` and `hook late ret`.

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
`hook early native` is called before them, and `hook late native` after them, right before the native.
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
