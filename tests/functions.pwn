// `hook function`: calls that a script makes to its own functions
#include <open.mp>
#include <pp_hooks>
#if defined WITH_PP_VA
	#include <pp_va>
#endif

new failures, trail[64];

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

forward Damage(&player, &Float:amount);
public Damage(&player, &Float:amount) { Mark("!"); return 5; }
#include <pp_hooks>
hook function Damage(&player, &Float:amount) { Mark("a"); amount += 1.0; return HOOK_CONTINUE; }
#include <pp_hooks>
hook function ret Damage(&ret, &player, &Float:amount)
{
    Mark("b");
    Check(ret == 0, "ret starts at 0");
    amount *= 2.0;
    ret = player == 2 ? 0 : 77;
    return player ? HOOK_STOP : HOOK_CONTINUE;
}
#include <pp_hooks>
hook function Damage(&player, &Float:amount) { Mark("c"); return HOOK_CONTINUE; }
// only for calls from outside the script
#include <pp_hooks>
hook Damage(&player, &Float:amount) { Mark("H"); return HOOK_CONTINUE; }

stock Number() return 10;
#include <pp_hooks>
hook function Number() { Mark("n"); return HOOK_CONTINUE; }

stock Plain(value) return value;
#include <pp_hooks>
hook function Plain(value) { return value == 3 ? 33 : HOOK_CONTINUE; }

// the call in here must not run the hook again
stock Twice(value) return value * 2;
#include <pp_hooks>
hook function ret Twice(&ret, value) { Mark("t"); ret = Twice(value) + 1; return HOOK_STOP; }

stock Countdown(value) return value ? Countdown(value - 1) : 0;
#include <pp_hooks>
hook function Countdown(value) { Mark("."); return HOOK_CONTINUE; }

stock Text(const text[], output[], size = sizeof output) { output[0] = EOS; return strcat(output, text, size); }
#include <pp_hooks>
hook function Text(const text[], output[], size) { Mark(text); Check(size == 20, "default value"); return HOOK_CONTINUE; }

stock Name(id) { new name[16]; format(name, sizeof name, "name %d", id); return name; }
#include <pp_hooks>
hook function Name(id) { Mark("N"); return HOOK_CONTINUE; }

stock Sum(...) { new sum; for (new i = 0; i < numargs(); i++) sum += getarg(i); return sum; }
#include <pp_hooks>
hook function Sum(...) { Mark(numargs() == 3 ? "3" : "?"); return HOOK_CONTINUE; }

// included out of order on purpose
stock Levels(value, &out) { Mark("!"); out = 1; return value >= 0 ? 5 : 0; }
#include <pp_hooks>
hook late function Levels(value, &out) { Mark("l"); Check(out == 1, "late runs after the function"); return HOOK_CONTINUE; }
#include <pp_hooks>
hook function Levels(value, &out) { Mark("p"); return value == 1 ? 11 : HOOK_CONTINUE; }
#include <pp_hooks>
hook early function Levels(value, &out) { return Mark("e"); }
#include <pp_hooks>
hook late function ret Levels(&ret, value, &out)
{
    Mark("L");
    Check(ret == 5, "ret of a late hook starts as the result of the function");
    ret = value == 2 ? 0 : 99;
    return value ? HOOK_STOP : HOOK_CONTINUE;
}
#include <pp_hooks>
hook late function Levels(value, &out) { return Mark("x"); }
#include <pp_hooks>
hook early function ret Levels(&ret, value, &out) { Mark("E"); ret = 0; return value == 3 ? HOOK_STOP : HOOK_CONTINUE; }

stock Title(id) { new name[16]; format(name, sizeof name, "title %d", id); return name; }
#include <pp_hooks>
hook late function Title(id) { return Mark("T"); }

#if defined WITH_PP_VA
stock Spread(...) return Sum(___(0));
#endif

main()
{
    new player, Float:amount = 10.0;
    Check(Damage(player, amount) == 5, "result of the function");
    CheckTrail("abc!", "order of function hooks");
    Check(amount == 22.0, "hooks change references");

    player = 1;
    Check(Damage(player, amount) == 77, "ret is the result");
    CheckTrail("ab", "HOOK_STOP stops");
    player = 2;
    Check(Damage(player, amount) == 0, "ret can be 0");
    CheckTrail("ab", "HOOK_STOP with 0 stops");

    player = 0;
    Check(pawn_call_public("Damage", "**", player, amount) == 5, "result from outside");
    CheckTrail("H!", "only callback hooks run for calls from outside");

    Check(Number() + Number() == 20, "calls in an expression");
    CheckTrail("nn", "no parameters");
    Check(Plain(3) == 33 && Plain(4) == 4, "result of a plain hook");
    Check(Twice(5) == 11, "a hook can call its function");
    CheckTrail("t", "without calling itself");
    Check(Countdown(3) == 0, "recursion");
    CheckTrail("....", "recursive calls are hooked");

    new text[20];
    Check(Text("hello", text) == 5 && !strcmp(text, "hello"), "string and array arguments");
    CheckTrail("hello", "strings in a hook");
    Check(!strcmp(Name(42), "name 42"), "a function that returns an array");
    CheckTrail("N", "hook on a function that returns an array");
    Check(Sum(1, 2, 3) == 6, "variable arguments");
    CheckTrail("3", "variable arguments in a hook");
    new out;
    Check(Levels(0, out) == 5, "late hooks that continue keep the result");
    CheckTrail("eEp!lLx", "order of early, plain and late");
    Check(Levels(1, out) == 11, "a plain hook stops");
    CheckTrail("eEp", "late hooks don't run after a stop");
    Check(Levels(2, out) == 0, "a late ret hook changes the result to 0");
    CheckTrail("eEp!lL", "a late hook stops the next ones");
    Check(Levels(3, out) == 0, "an early ret hook stops with 0");
    CheckTrail("eE", "nothing runs after an early stop");
    Check(!strcmp(Title(7), "title 7"), "late hook on a function that returns an array");
    CheckTrail("T", "late hook ran once");

#if defined WITH_PP_VA
    Check(Spread(4, 5, 6) == 15, "pp_va spread into a hooked function");
    CheckTrail("3", "pp_va spread in a hook");
#endif

    new stack, heap, stack_after, heap_after;
    #emit lctrl 4
    #emit stor.s.pri stack
    #emit lctrl 2
    #emit stor.s.pri heap
    for (new i = 0; i < 20000; i++) { Plain(i); Number(); Levels(i & 3, out); trail[0] = EOS; }
    #emit lctrl 4
    #emit stor.s.pri stack_after
    #emit lctrl 2
    #emit stor.s.pri heap_after
    Check(stack == stack_after && heap == heap_after, "stack and heap are restored");

    printf("PP_HOOKS_FUNCTIONS_RESULT failures=%d", failures);
    SetTimer("Finish", 1, false);
}

forward Finish();
public Finish()
{
    SendRconCommand("exit");
}
