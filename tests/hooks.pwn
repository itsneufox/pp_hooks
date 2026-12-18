// Run by run.py. Tests pp_hooks with several hooks per callback.
#include <open.mp>
#include <pp_hooks>

new failures, trail[64];

main() {}

stock Check(bool:condition, const description[])
{
    if (condition) return;
    failures++;
    printf("FAIL: %s", description);
}

stock CheckTrail(const expected[], const description[])
{
    new bool:same = strlen(trail) == strlen(expected) && !strcmp(trail, expected);
    Check(same, description);
    if (!same) printf("    expected \"%s\", got \"%s\"", expected, trail);
    trail[0] = EOS;
}

stock Mark(const text[])
{
    strcat(trail, text);
    return 0;
}

#include <pp_hooks>
// Plain and ret hooks run in the order they are included, then the callback itself.
hook Mixed(value) { return Mark("a"); }
#include <pp_hooks>
hook ret Mixed(&ret, value) { return Mark("b"); }
#include <pp_hooks>
hook Mixed(value) { return Mark("c"); }
#include <pp_hooks>
hook ret Mixed(&ret, value) { return Mark("d"); }
forward Mixed(value);
public Mixed(value) { Mark("!"); return 5; }

// A non-zero result stops the chain.
#include <pp_hooks>
hook Stopped(value) { Mark("a"); return value; }
#include <pp_hooks>
hook Stopped(value) { return Mark("b"); }
forward Stopped(value);
public Stopped(value) { Mark("!"); return 5; }

// A ret hook can stop the chain with any result, including 0.
#include <pp_hooks>
hook ret StoppedRet(&ret, value) { Mark("a"); ret = value; return 1; }
forward StoppedRet(value);
public StoppedRet(value) { Mark("!"); return 5; }

// The named results.
#include <pp_hooks>
hook NamedPlain(value) { Mark("a"); return value ? HOOK_STOP : HOOK_CONTINUE; }
forward NamedPlain(value);
public NamedPlain(value) { Mark("!"); return 5; }
#include <pp_hooks>
hook ret NamedRet(&ret, value) { Mark("a"); ret = 0; return value ? HOOK_STOP : HOOK_CONTINUE; }
forward NamedRet(value);
public NamedRet(value) { Mark("!"); return 5; }

// Early, plain and late hooks, included out of order on purpose.
#include <pp_hooks>
hook late Levels(value) { return Mark("l"); }
#include <pp_hooks>
hook Levels(value) { return Mark("p"); }
#include <pp_hooks>
hook early Levels(value) { return Mark("e"); }
#include <pp_hooks>
hook late ret Levels(&ret, value) { Mark("L"); ret++; return HOOK_STOP; }
#include <pp_hooks>
hook late Levels(value) { return Mark("x"); }
#include <pp_hooks>
hook ret Levels(&ret, value) { return Mark("P"); }
#include <pp_hooks>
hook early ret Levels(&ret, value) { return Mark("E"); }
forward Levels(value);
public Levels(value) { Mark("!"); return 5; }

// Late hooks don't run when an earlier hook stopped the callback.
#include <pp_hooks>
hook early StopEarly(value) { Mark("e"); return value; }
#include <pp_hooks>
hook late StopEarly(value) { return Mark("l"); }
forward StopEarly(value);
public StopEarly(value) { Mark("!"); return 5; }

// A late hook can stop the later ones, and its return becomes the result.
#include <pp_hooks>
hook late StopLate(value) { Mark("a"); return value; }
#include <pp_hooks>
hook late ret StopLate(&ret, value) { Mark("b"); ret = 99; return HOOK_CONTINUE; }
forward StopLate(value);
public StopLate(value) { Mark("!"); return 5; }

// A late hook on a callback that only exists as hooks.
#include <pp_hooks>
hook late OnlyLate(value) { return Mark("l"); }

// Callbacks that only exist as hooks.
#include <pp_hooks>
hook OnPlayerText(playerid, text[]) { return Mark("t"); }
#include <pp_hooks>
hook OnPlayerUpdate(playerid) { return 0; }
#include <pp_hooks>
hook OnPlayerCommandText(playerid, cmdtext[]) { return 0; }
#include <pp_hooks>
hook OnDialogResponse(playerid, dialogid, response, listitem, inputtext[]) { return 0; }
#include <pp_hooks>
hook OnPlayerClickTD(playerid, Text:clickedid) { return 0; }
#include <pp_hooks>
hook ret OnRconCommand(&ret, cmd[]) { return 0; }
#include <pp_hooks>
hook OnIncomingConnection(playerid) { return 0; }
#include <pp_hooks>
hook OnPlayerClickMap(playerid) { return 0; }
#include <pp_hooks>
hook OnPlayerClickPlayer(playerid) { return 0; }
#include <pp_hooks>
hook OnPlayerEditAttachedObject(playerid) { return 0; }
#include <pp_hooks>
hook OnPlayerEditObject(playerid) { return 0; }
#include <pp_hooks>
hook OnPlayerGiveDamage(playerid) { return 0; }
#include <pp_hooks>
hook OnPlayerGiveDamageActor(playerid) { return 0; }
#include <pp_hooks>
hook OnPlayerSelectObject(playerid) { return 0; }
#include <pp_hooks>
hook OnPlayerTakeDamage(playerid) { return 0; }
#include <pp_hooks>
hook OnVehicleDamageStatusUpdate(playerid) { return 0; }
#include <pp_hooks>
hook CustomPlain(value) { return 0; }
DEFINE_HOOK_RETURN(CustomZero, 0)
DEFINE_HOOK_RETURN(CustomValue, 42)
#include <pp_hooks>
hook CustomZero(value) { return 0; }
#include <pp_hooks>
hook CustomValue(value) { return 0; }

// Custom abbreviation.
DEFINE_HOOK_REPLACEMENT(Something, Smt)
#include <pp_hooks>
hook OnSmtHappen(value) { return Mark("s"); }
forward OnSomethingHappen(value);
public OnSomethingHappen(value) { return Mark("!"); }

// Built-in short names.
#include <pp_hooks>
hook OnPlayerEnterDynArea(playerid, areaid) { return Mark("a"); }
#include <pp_hooks>
hook OnPlayerEnterDynCP(playerid, checkpointid) { return Mark("d"); }
#include <pp_hooks>
hook OnPlayerEnterCP(playerid) { return Mark("c"); }

// The streamer plugin's own CP names.
#include <pp_hooks>
hook OnPlayerEnterDynamicRaceCP(playerid, checkpointid) { return Mark("r"); }

// A native that doesn't exist must not disable the hooks after it.
native DoesNotExist(value);
#include <pp_hooks>
hook native DoesNotExist(value) { return 1; }

// Native hooks call the next hook, and finally the native.
#include <pp_hooks>
hook late native SetGravity(Float:gravity) { Mark("L"); return SetGravity(gravity); }
#include <pp_hooks>
hook early native SetGravity(Float:gravity) { Mark("E"); return SetGravity(gravity); }
#include <pp_hooks>
hook native SetGravity(Float:gravity) { Mark("1"); return SetGravity(gravity * 2.0); }
#include <pp_hooks>
hook native SetGravity(Float:gravity) { Mark("2"); return SetGravity(gravity + 1.0); }

// Filters on the way in, and `out` filters on the way back.
#include <pp_hooks>
hook late filter out SetWorldTime(&result, &hour) { return Mark("L"); }
#include <pp_hooks>
hook filter out SetWorldTime(&result, &hour) { Mark("o"); result = 100 + hour; return 0; }
#include <pp_hooks>
hook filter SetWorldTime(&result, &hour) { Mark("f"); hour *= 2; return 0; }
#include <pp_hooks>
hook early filter SetWorldTime(&result, &hour) { Mark("e"); hour++; return 0; }

// Stopping skips what is further inside, but not the `out` filters around it.
#include <pp_hooks>
hook filter out SetWeather(&result, &weather) { return Mark("i"); }
#include <pp_hooks>
hook filter SetWeather(&result, &weather) { Mark("s"); result = 42; return HOOK_STOP; }
#include <pp_hooks>
hook filter out SetWeather(&result, &weather) { return Mark("o"); }
#include <pp_hooks>
hook filter SetGameModeText(&result, const text[]) { return Mark(text); }
#include <pp_hooks>
hook filter out gettime(&result, hour[1], minute[1], second[1]) { hour[0] = 77; return 0; }
#include <pp_hooks>
hook filter out GetServerTickRate(&result) { result = 1234; return 0; }
// Ignored: the argument has no &.
#include <pp_hooks>
hook filter SetNameTagDrawDistance(&result, distance) { return Mark("x"); }

public OnGameModeInit()
{
    Check(pawn_call_public("Mixed", "i", 1) == 5, "result of the callback");
    CheckTrail("abcd!", "plain and ret hooks run in include order");
    Check(pawn_call_public("Stopped", "i", 7) == 7, "result of a stopping hook");
    CheckTrail("a", "non-zero result stops the chain");
    Check(pawn_call_public("Stopped", "i", 0) == 5, "zero continues the chain");
    CheckTrail("ab!", "zero continues the chain in order");
    Check(pawn_call_public("StoppedRet", "i", 0) == 0, "ret hook can stop with 0");
    CheckTrail("a", "ret hook stops the chain");

    Check(pawn_call_public("NamedPlain", "i", 0) == 5, "HOOK_CONTINUE uses the result of the callback");
    CheckTrail("a!", "HOOK_CONTINUE continues");
    Check(pawn_call_public("NamedPlain", "i", 1) == 1, "HOOK_STOP returns 1");
    CheckTrail("a", "HOOK_STOP stops");
    Check(pawn_call_public("NamedRet", "i", 0) == 5, "ret is not used with HOOK_CONTINUE");
    CheckTrail("a!", "HOOK_CONTINUE continues in a ret hook");
    Check(pawn_call_public("NamedRet", "i", 1) == 0, "HOOK_STOP uses ret");
    CheckTrail("a", "HOOK_STOP stops in a ret hook");

    if (PPHooks_LateSupported())
    {
        Check(pawn_call_public("Levels", "i", 0) == 6, "late ret hook changes the result");
        CheckTrail("eEpP!lL", "levels run in order, each in include order");
        Check(pawn_call_public("StopLate", "i", 7) == 7, "result of a stopping late hook");
        CheckTrail("!a", "a late hook stops the later ones");
        Check(pawn_call_public("StopLate", "i", 0) == 5, "HOOK_CONTINUE in a late ret hook keeps the result");
        CheckTrail("!ab", "late hooks continue on 0");
        Check(pawn_call_public("StopEarly", "i", 7) == 7, "result of a stopping early hook");
        CheckTrail("e", "late hooks don't run after a stop");
        Check(pawn_call_public("StopEarly", "i", 0) == 5, "late hook keeps the result");
        CheckTrail("e!l", "late hooks run after the callback");
        Check(pawn_call_public("OnlyLate", "i", 0) == 1, "late hook without a callback");
        CheckTrail("l", "late hook without a callback runs once");
    }
    else
    {
        print("PawnPlus has no handler_after_base: checking that late hooks are ignored");
        Check(pawn_call_public("Levels", "i", 0) == 5, "result without late hooks");
        CheckTrail("eEpP!", "late hooks are ignored");
    }

    Check(pawn_call_public("OnPlayerText", "is", 0, "hi") == 1, "OnPlayerText allows the message by default");
    CheckTrail("t", "hook without a callback is called once");
    Check(pawn_call_public("OnPlayerUpdate", "i", 0) == 1, "OnPlayerUpdate keeps the player synced by default");
    Check(pawn_call_public("OnPlayerCommandText", "is", 0, "/x") == 0, "OnPlayerCommandText is not handled by default");
    Check(pawn_call_public("OnDialogResponse", "iiiis", 0, 1, 1, 0, "") == 0, "OnDialogResponse is not handled by default");
    Check(pawn_call_public("OnPlayerClickTextDraw", "ii", 0, 1) == 0, "OnPlayerClickTextDraw is not handled by default");
    Check(pawn_call_public("OnRconCommand", "s", "x") == 0, "OnRconCommand is not handled by default");
    static const handled[][] = {
        "OnIncomingConnection",
        "OnPlayerClickMap",
        "OnPlayerClickPlayer",
        "OnPlayerEditAttachedObject",
        "OnPlayerEditObject",
        "OnPlayerGiveDamage",
        "OnPlayerGiveDamageActor",
        "OnPlayerSelectObject",
        "OnPlayerTakeDamage",
        "OnVehicleDamageStatusUpdate"
    };
    for (new i; i < sizeof handled; i++)
    {
        Check(pawn_call_public(handled[i], "iiiiiii", 0, 0, 0, 0, 0, 0, 0) == 0, handled[i]);
    }
    Check(pawn_call_public("CustomPlain", "i", 0) == 1, "custom callbacks return 1 by default");
    Check(pawn_call_public("CustomZero", "i", 0) == 0, "DEFINE_HOOK_RETURN 0");
    Check(pawn_call_public("CustomValue", "i", 0) == 42, "DEFINE_HOOK_RETURN 42");

    pawn_call_public("OnSomethingHappen", "i", 0);
    CheckTrail("s!", "custom abbreviation");

    pawn_call_public("OnPlayerEnterDynamicArea", "ii", 0, 0);
    pawn_call_public("OnPlayerEnterDynamicCP", "ii", 0, 0);
    pawn_call_public("OnPlayerEnterCheckpoint", "i", 0);
    CheckTrail("adc", "built-in short names");
    pawn_call_public("OnPlayerEnterDynamicRaceCP", "ii", 0, 0);
    CheckTrail("r", "streamer race checkpoint names");

    new Float:before = GetGravity();
    SetGravity(0.5);
    new Float:gravity = GetGravity();
    CheckTrail("E21L", "native hooks run once: early, then the last one included first, then late");
    Check(gravity == 3.0, "native hooks change the arguments");
    SetGravity(before);
    trail[0] = EOS;

    Check(_:SetWorldTime(3) == 108, "filter out changes the result");
    CheckTrail("efLo", "order of the filters");
    Check(_:SetWeather(3) == 42, "a filter can skip the native");
    CheckTrail("so", "out filters around a stopping filter still run");
    SetGameModeText("hello");
    CheckTrail("hello", "string argument in a filter");
    new hour, minute, second;
    gettime(hour, minute, second);
    Check(hour == 77 && 0 <= minute < 60, "reference arguments in a filter");
    Check(GetServerTickRate() == 1234, "filter without other parameters");
    SetNameTagDrawDistance(50.0);
    CheckTrail("", "filter with a wrong parameter is ignored");

    printf("PP_HOOKS_TEST_RESULT failures=%d", failures);
    SetTimer("Finish", 1, false);
    return 1;
}

forward Finish();
public Finish()
{
    SendRconCommand("exit");
}
