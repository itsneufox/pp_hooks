# Changelog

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
