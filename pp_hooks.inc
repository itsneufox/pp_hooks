// pp_hooks v2.0.0 - public and native function hooks using PawnPlus.
// Based on pawn-plus-hooks by AGraber.

// The compiler only includes a file once when using -Z+. Including this file again
// has to work, since that is what gives each hook its own name.
#if defined _inc_pp_hooks
	#undef _inc_pp_hooks
#endif

#if defined _INC_y_hooks
	#error Not compatible with y_hooks
#endif

#include <PawnPlus>
#include <pp_unique>

#if defined _pp_hooks_included
	#endinput
#endif
#define _pp_hooks_included

native pawn_call_public_s(ConstAmxString:function, const format[], AnyTag:...) = pawn_call_public;
native CallbackHandler:pawn_register_callback_s(ConstAmxString:callback, ConstAmxString:handler, handler_flags:flags=handler_default, const additional_format[]="", AnyTag:...) = pawn_register_callback;
native NativeHook:pawn_add_hook_s(ConstAmxString:function, const format[], ConstAmxString:handler, const additional_format[]="", AnyTag:...) = pawn_add_hook;
native pawn_public_exists_s(ConstAmxString:function) = pawn_public_exists;
native pawn_native_exists_s(ConstAmxString:function) = pawn_native_exists;
native pawn_create_callback_s(ConstAmxString:callback, Expression:action) = pawn_create_callback;

#define @pH_public%0\32;%1(%2);%3(%4) @pH_%0%1(%2);@pH_%0%1(%2)
#define @pH_native%0\32;%1(%2);%3(%4) @Hp_%0%1(%2);@Hp_%0%1(%2)
#define @pH_ret%0\32;%1(%2);%3(%4) @p_H%0%1(%2);@p_H%0%1(%2)

#define hook%1(%2) forward PP_UNIQUE_NAME<@pH_%1@...>(%2);PP_UNIQUE_NAME<@pH_%1@...>(%2)

// What a hook returns. In a plain hook, any other value than 0 also stops, and becomes the
// result of the callback. In a ret hook, `ret` is the result.
#define HOOK_CONTINUE (0)
#define HOOK_STOP (1)

#if !defined PP_DEFAULT_PUBLIC_HOOK_METHOD
	#define PP_DEFAULT_PUBLIC_HOOK_METHOD handler_default
#endif

// Strip spaces from the generated function names.
#define @pH_%0\32; @pH_
#define @_pH%0\32; @_pH
#define @Hp_%0\32; @Hp_
#define @p_H%0\32; @p_H

// Let hooks use a short name: DEFINE_HOOK_REPLACEMENT(Checkpoint, CP)
#define DEFINE_HOOK_REPLACEMENT(%0,%1) DEFINE_HOOK_REPLACEMENT__(%0,%1)
#define DEFINE_HOOK_REPLACEMENT__(%0,%1) forward @_pH%0(); public @_pH%0() { _PP_HOOKS_Replacement(#%0, #%1); }

// Create the default replacements.
DEFINE_HOOK_REPLACEMENT__(Checkpoint, CP )
DEFINE_HOOK_REPLACEMENT__(Container , Cnt)
DEFINE_HOOK_REPLACEMENT__(Inventory , Inv)
DEFINE_HOOK_REPLACEMENT__(Dynamic   , Dyn)
DEFINE_HOOK_REPLACEMENT__(TextDraw  , TD )
DEFINE_HOOK_REPLACEMENT__(Update    , Upd)
DEFINE_HOOK_REPLACEMENT__(Object    , Obj)
DEFINE_HOOK_REPLACEMENT__(Command   , Cmd)
// The streamer plugin really uses CP in these names.
DEFINE_HOOK_REPLACEMENT__(DynamicCP , DynamicCP)
DEFINE_HOOK_REPLACEMENT__(DynamicRaceCP, DynamicRaceCP)

// What a callback returns if it only exists as hooks and none of them stopped the chain.
// Anything not listed returns 1: DEFINE_HOOK_RETURN(OnSomething, 0)
#define DEFINE_HOOK_RETURN(%0,%1) forward @_pD%0(); public @_pD%0() { return %1; }

// Returning 1 in these means that the script handled it: the server then
// doesn't call them in the other scripts.
DEFINE_HOOK_RETURN(OnPlayerCommandText, 0)
DEFINE_HOOK_RETURN(OnDialogResponse, 0)
DEFINE_HOOK_RETURN(OnRconCommand, 0)
DEFINE_HOOK_RETURN(OnPlayerClickTextDraw, 0)
DEFINE_HOOK_RETURN(OnPlayerClickPlayerTextDraw, 0)
DEFINE_HOOK_RETURN(OnIncomingConnection, 0)
DEFINE_HOOK_RETURN(OnPlayerClickMap, 0)
DEFINE_HOOK_RETURN(OnPlayerClickPlayer, 0)
DEFINE_HOOK_RETURN(OnPlayerEditAttachedObject, 0)
DEFINE_HOOK_RETURN(OnPlayerEditObject, 0)
DEFINE_HOOK_RETURN(OnPlayerGiveDamage, 0)
DEFINE_HOOK_RETURN(OnPlayerGiveDamageActor, 0)
DEFINE_HOOK_RETURN(OnPlayerSelectObject, 0)
DEFINE_HOOK_RETURN(OnPlayerTakeDamage, 0)
DEFINE_HOOK_RETURN(OnVehicleDamageStatusUpdate, 0)

static List:ReplacementList;

forward _pp@on_init@PPHooks();
public _pp@on_init@PPHooks()
{
	#if defined PPHOOKS_WAIT_TICK
	wait_ticks(1);
	#endif

	new const
		public_count = amx_num_publics()
	;

	ReplacementList = list_new();

	// Without this, calling a native from its own hook can crash the server.
	if(pawn_native_exists("pp_native_hook_recursive"))
	{
		pawn_call_native("pp_native_hook_recursive", "i", false);
	}

	// Check if script is dealing with SAMPGDK incompatibility
	{
		new const original = pp_public_min_index(0);

		if(original == -1)
		{
			print("[PPHooks] pp_public_min_index forced to 0 to evade SAMPGDK incompatibility");
		}
	}

	// Set up replacements
	for(new i; i < public_count; ++i)
	{
		new String:public_name = amx_public_name_s(i);

		if(str_match(public_name, "^@_pH"))
		{
			pawn_call_public(amx_encode_public(i), "");
		}

		str_delete(public_name);
	}

	// Sort replacements list
	list_sort_expr(ReplacementList, expr_parse("str_len($arg0[1]) > str_len($arg1[1])"));

	// Check existence and call replacements
	for(new i; i < public_count; ++i)
	{
		new String:public_name = amx_public_name_s(i);

		// Public hook
		new List:regex_results = str_extract(public_name, "^@pH_(.*?)@.*$");
		if(regex_results)
		{
			new String:callback = list_get_str_s(regex_results, 1);
			PPHooks_DoReplacement(callback);

			if(!pawn_public_exists_s(callback))
			{
				pawn_create_callback_s(callback, expr_const(PPHooks_GetDefaultReturn(callback)));
			}

			list_delete_deep(regex_results);
		}
		else if((regex_results = str_extract(public_name, "^@p_H(.*?)@.*$"))) // Ret hook
		{
			new String:callback = list_get_str_s(regex_results, 1);
			PPHooks_DoReplacement(callback);

			if(!pawn_public_exists_s(callback))
			{
				pawn_create_callback_s(callback, expr_const(PPHooks_GetDefaultReturn(callback)));
			}

			list_delete_deep(regex_results);
		}

		str_delete(public_name);
	}

	// The publics are sorted by name, which puts plain hooks before ret hooks. Order
	// them by the number that pp_unique gave them instead: the order they were included in.
	new List:ordered = list_new();
	for(new i; i < public_count; ++i)
	{
		new String:public_name = amx_public_name_s(i);

		if(str_match(public_name, "^@(pH_|p_H|Hp_)"))
		{
			new entry[2];
			entry[0] = PPHooks_GetOrder(public_name);
			entry[1] = i;
			list_add_arr(ordered, entry);
		}

		str_delete(public_name);
	}
	list_sort(ordered, 0, 1);

	// Register everything
	for(new i, count = list_size(ordered); i < count; ++i)
	{
		new String:public_name = amx_public_name_s(list_get(ordered, i, 1));

		// Public hook
		new List:regex_results = str_extract(public_name, "^@pH_(.*?)@.*$");
		if(regex_results)
		{
			new String:callback = list_get_str_s(regex_results, 1);
			PPHooks_DoReplacement(callback);

			pawn_register_callback_s(callback, public_name, PP_DEFAULT_PUBLIC_HOOK_METHOD);

			list_delete(regex_results);
		}
		else if((regex_results = str_extract(public_name, "^@p_H(.*?)@.*$"))) // Ret hook
		{
			new String:callback = list_get_str_s(regex_results, 1);
			PPHooks_DoReplacement(callback);

			pawn_register_callback_s(callback, public_name, handler_return);

			list_delete(regex_results);
		}
		else if((regex_results = str_extract(public_name, "^@Hp_(.*?)@.*$"))) // Native hook
		{
			new String:callback = list_get_str_s(regex_results, 1);
			PPHooks_DoReplacement(callback);

			// Hooking a missing native is a run time error, which would skip the remaining hooks.
			if(pawn_native_exists_s(callback))
			{
				pawn_add_hook_s(callback, "-", public_name);
			}
			else
			{
				new name[64];
				str_get(callback, name);
				printf("[PPHooks] Native `%s` does not exist: its hook is ignored", name);
			}

			list_delete(regex_results);
		}

		str_delete(public_name);
	}

	list_delete(ordered);
	list_delete_deep(ReplacementList);
	return 1;
}

PPHooks_GetOrder(String:public_name)
{
	// `@pH_OnPlayerConnect@012` -> 12
	new order, length = str_len(public_name);
	for(new i = str_findc(public_name, '@', 1) + 1; i < length; ++i)
	{
		new character = str_getc(public_name, i);
		if(!('0' <= character <= '9')) break;
		order = order * 10 + character - '0';
	}
	return order;
}

PPHooks_GetDefaultReturn(String:callback)
{
	new String:name = str_cat(str_new("@_pD"), callback), value = 1;
	if(pawn_public_exists_s(name))
	{
		value = pawn_call_public_s(name, "");
	}
	str_delete(name);
	return value;
}

PPHooks_DoReplacement(String:callback)
{
	for(new Iter:i=list_iter(ReplacementList);iter_inside(i);iter_move_next(i))
	{
		new String:longName = String:iter_get(i, 0), String:shortName = String:iter_get(i, 1);

		new pos = str_find(callback, shortName);
		if(pos != -1 )
		{
			new character = str_getc(callback, pos + str_len(shortName));
			if(('a' <= character <= 'z'))
			{
				continue;
			}

			str_set_replace_s(callback, callback, shortName, longName, pos);
			break;
		}
	}
}

_PP_HOOKS_Replacement(const longName[], const shortName[])
{
	new String:array[2];
	array[0] = str_new(longName);
	array[1] = str_new(shortName);

	list_add_arr(ReplacementList, array);
}
