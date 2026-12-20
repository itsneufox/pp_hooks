# Changelog

## v2.3.0 - 2026/12/20

* Features
    * `hook function` and `hook function ret`: hook the calls that a script makes to its own functions, such as `OnPlayerDamage` in weapon-config. Needs version 3.10.10 or newer of the compiler
    * `hook early function` and `hook late function`, also with `ret`

## v2.2.0 - 2026/12/19

* Features
    * `hook early` and `hook late`, with `ret` variants. Late hooks run after the callback and its ALS hooks, and need PawnPlus v1.6 or newer
    * `hook early native` and `hook late native`
    * `hook filter` and `hook filter out`: change the arguments or the result of a native without calling it

* Misc
    * Add the MIT license

## v2.1.0 - 2026/12/13

* Features
    * `HOOK_CONTINUE` and `HOOK_STOP`, which can be returned instead of 0 and 1

* Misc
    * Explain in the README what `return 0` does in callbacks such as `OnPlayerUpdate`

## v2.0.0 - 2026/12/13

* Breaking
    * Renamed to pp_hooks. `pp-hooks.inc` is removed: use `#include <pp_hooks>`
    * Requires [pp_unique](https://github.com/itsneufox/pp_unique) instead of y_unique

* Fixes
    * Hooks in a filterscript could stop other scripts from getting a callback, such as `OnPlayerTakeDamage` and `OnPlayerEditObject`. This was introduced in v1.0.0
    * `OnPlayerEnterDynamicRaceCP` and other names with `DynamicRaceCP` were changed to `DynamicRaceCheckpoint`, so those hooks never ran
    * Hooking a native that doesn't exist disabled the hooks after it
    * A list was never freed when unloading a script

* Misc
    * More than 1000 hooks are possible, up to 10000

## v1.0.0 - 2026/12/13

First release of this fork, based on AGraber's pawn-plus-hooks.

* Features
    * `DEFINE_HOOK_RETURN()`: set what a callback returns if it only exists as hooks
    * `DEFINE_HOOK_REPLACEMENT()`: add your own short names

* Fixes
    * Hooking the same callback more than once failed to compile with `-Z+`
    * Plain and `ret` hooks now run in the order they are included. Plain hooks used to always run first
    * Callbacks that only exist as hooks now return 1 by default instead of 0. Hooking `OnPlayerText` without having the callback itself used to block the chat. Callbacks where 1 means "handled", such as `OnPlayerCommandText` and `OnDialogResponse`, still return 0

* Misc
    * The main file is now `pp_hooks.inc`. `pp-hooks.inc` still works as another name for it
    * Add tests
