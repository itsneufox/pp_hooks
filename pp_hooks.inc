// pp_hooks - public and native function hooks using PawnPlus.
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
native NativeHook:pawn_add_filter_s(ConstAmxString:function, const format[], ConstAmxString:handler, filter_type:type=filter_in, const additional_format[]="", AnyTag:...) = pawn_add_filter;
native pawn_public_exists_s(ConstAmxString:function) = pawn_public_exists;
native pawn_native_exists_s(ConstAmxString:function) = pawn_native_exists;
native pawn_create_callback_s(ConstAmxString:callback, Expression:action) = pawn_create_callback;

#define @pH_public%0\32;%1(%2);%3(%4) @pH_%0%1(%2);@pH_%0%1(%2)
#define @pH_native%0\32;%1(%2);%3(%4) @Hp_%0%1(%2);@Hp_%0%1(%2)
#define @pH_ret%0\32;%1(%2);%3(%4) @p_H%0%1(%2);@p_H%0%1(%2)
#define @pH_early%0\32;%1(%2);%3(%4) @eH_%0%1(%2);@eH_%0%1(%2)
#define @eH_native%0\32;%1(%2);%3(%4) @He_%0%1(%2);@He_%0%1(%2)
#define @eH_ret%0\32;%1(%2);%3(%4) @e_H%0%1(%2);@e_H%0%1(%2)
#define @pH_late%0\32;%1(%2);%3(%4) @lH_%0%1(%2);@lH_%0%1(%2)
#define @lH_native%0\32;%1(%2);%3(%4) @Hl_%0%1(%2);@Hl_%0%1(%2)
#define @lH_ret%0\32;%1(%2);%3(%4) @l_H%0%1(%2);@l_H%0%1(%2)

// @fF_ stores the parameter list of a filter, which is where its argument types come from.
#define @pH_filter%0\32;%1(%2);%3(%4) @fF_%0%1();@fF_%0%1(){PPHooks_FilterParams(#(%2));}forward @Fi_%0%1(%2);@Fi_%0%1(%2)
#define @eH_filter%0\32;%1(%2);%3(%4) @fF_%0%1();@fF_%0%1(){PPHooks_FilterParams(#(%2));}forward @Ei_%0%1(%2);@Ei_%0%1(%2)
#define @lH_filter%0\32;%1(%2);%3(%4) @fF_%0%1();@fF_%0%1(){PPHooks_FilterParams(#(%2));}forward @Li_%0%1(%2);@Li_%0%1(%2)
#define @fF_out%0\32; @fF_
#define @Fi_out%0\32;%1(%2);%3(%4) @Fo_%0%1(%2);@Fo_%0%1(%2)
#define @Ei_out%0\32;%1(%2);%3(%4) @Eo_%0%1(%2);@Eo_%0%1(%2)
#define @Li_out%0\32;%1(%2);%3(%4) @Lo_%0%1(%2);@Lo_%0%1(%2)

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
#define @eH_%0\32; @eH_
#define @e_H%0\32; @e_H
#define @He_%0\32; @He_
#define @lH_%0\32; @lH_
#define @l_H%0\32; @l_H
#define @Hl_%0\32; @Hl_
#define @fF_%0\32; @fF_
#define @Fi_%0\32; @Fi_
#define @Fo_%0\32; @Fo_
#define @Ei_%0\32; @Ei_
#define @Eo_%0\32; @Eo_
#define @Li_%0\32; @Li_
#define @Lo_%0\32; @Lo_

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

#define PPHOOKS_EARLY (1)
#define PPHOOKS_NORMAL (2)
#define PPHOOKS_LATE (4)
#define PPHOOKS_CALLBACK (8)
#define PPHOOKS_NATIVE (16)
#define PPHOOKS_RET (32)
#define PPHOOKS_FILTER (64)
#define PPHOOKS_OUT (128)

// handler_after_base | handler_base_unhandled, which older PawnPlus includes don't have.
#define PPHOOKS_LATE_FLAGS (handler_flags:48)

static List:ReplacementList;
static PPHooks_Params[512];

forward bool:PPHooks_LateSupported();
forward bool:PPHooks_FilterFormat(const params[], types[], size = sizeof types);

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

	// Every hook, ordered by the number that pp_unique gave it: the order they were included in.
	// The publics themselves are sorted by name.
	new List:hooks = list_new();
	for(new i; i < public_count; ++i)
	{
		new String:public_name = amx_public_name_s(i);

		if(PPHooks_GetType(public_name) != -1)
		{
			new entry[2];
			entry[0] = PPHooks_GetOrder(public_name);
			entry[1] = i;
			list_add_arr(hooks, entry);
		}

		str_delete(public_name);
	}
	list_sort(hooks, 0, 1);

	new const count = list_size(hooks);
	new bool:late_supported = true;
	for(new i; i < count; ++i)
	{
		new String:public_name = amx_public_name_s(list_get(hooks, i, 1));
		new type = PPHooks_GetType(public_name);
		str_delete(public_name);

		if(type & PPHOOKS_LATE && !(type & PPHOOKS_NATIVE))
		{
			late_supported = PPHooks_LateSupported();
			if(!late_supported)
			{
				print("[PPHooks] `hook late` needs a PawnPlus version with handler_after_base: late hooks are ignored");
			}
			break;
		}
	}

	// Each early hook is put in front of the others, so add them from last to first.
	for(new i = count - 1; i >= 0; --i)
	{
		PPHooks_Register(list_get(hooks, i, 1), PPHOOKS_CALLBACK | PPHOOKS_EARLY, late_supported);
	}
	for(new i; i < count; ++i)
	{
		PPHooks_Register(list_get(hooks, i, 1), PPHOOKS_CALLBACK | PPHOOKS_NORMAL, late_supported);
		PPHooks_Register(list_get(hooks, i, 1), PPHOOKS_CALLBACK | PPHOOKS_LATE, late_supported);
	}

	// Native hooks run the other way around: the last one added is called first.
	for(new level = PPHOOKS_LATE; level >= PPHOOKS_EARLY; level >>= 1)
	{
		for(new i; i < count; ++i)
		{
			PPHooks_Register(list_get(hooks, i, 1), PPHOOKS_NATIVE | level, late_supported);
		}
	}

	list_delete(hooks);
	list_delete_deep(ReplacementList);
	return 1;
}

// Returns the PPHOOKS_ flags of a hook, or -1 for other publics.
PPHooks_GetType(String:public_name)
{
	if(str_len(public_name) < 5 || str_getc(public_name, 0) != '@') return -1;

	new name[5];
	str_get(public_name, name, sizeof name, 0, 4);
	static const prefixes[][] = {"@pH_", "@p_H", "@Hp_", "@eH_", "@e_H", "@He_", "@lH_", "@l_H", "@Hl_", "@Fi_", "@Fo_", "@Ei_", "@Eo_", "@Li_", "@Lo_"};
	static const types[] = {
		PPHOOKS_CALLBACK | PPHOOKS_NORMAL, PPHOOKS_CALLBACK | PPHOOKS_NORMAL | PPHOOKS_RET, PPHOOKS_NATIVE | PPHOOKS_NORMAL,
		PPHOOKS_CALLBACK | PPHOOKS_EARLY, PPHOOKS_CALLBACK | PPHOOKS_EARLY | PPHOOKS_RET, PPHOOKS_NATIVE | PPHOOKS_EARLY,
		PPHOOKS_CALLBACK | PPHOOKS_LATE, PPHOOKS_CALLBACK | PPHOOKS_LATE | PPHOOKS_RET, PPHOOKS_NATIVE | PPHOOKS_LATE,
		PPHOOKS_NATIVE | PPHOOKS_NORMAL | PPHOOKS_FILTER, PPHOOKS_NATIVE | PPHOOKS_NORMAL | PPHOOKS_FILTER | PPHOOKS_OUT,
		PPHOOKS_NATIVE | PPHOOKS_EARLY | PPHOOKS_FILTER, PPHOOKS_NATIVE | PPHOOKS_EARLY | PPHOOKS_FILTER | PPHOOKS_OUT,
		PPHOOKS_NATIVE | PPHOOKS_LATE | PPHOOKS_FILTER, PPHOOKS_NATIVE | PPHOOKS_LATE | PPHOOKS_FILTER | PPHOOKS_OUT
	};
	for(new i; i < sizeof prefixes; ++i)
	{
		if(!strcmp(name, prefixes[i])) return types[i];
	}
	return -1;
}

PPHooks_Register(index, kind, bool:late_supported)
{
	new String:public_name = amx_public_name_s(index);
	new type = PPHooks_GetType(public_name);

	if((type & kind) != kind)
	{
		str_delete(public_name);
		return;
	}

	// `@pH_OnPlayerConnect@012` -> OnPlayerConnect
	new String:callback = str_sub(public_name, 4, str_findc(public_name, '@', 4));
	PPHooks_DoReplacement(callback);

	if(type & PPHOOKS_NATIVE)
	{
		// Hooking a missing native is a run time error, which would skip the remaining hooks.
		if(pawn_native_exists_s(callback))
		{
			if(type & PPHOOKS_FILTER)
			{
				PPHooks_RegisterFilter(callback, public_name, (type & PPHOOKS_OUT) ? filter_out : filter_in);
			}
			else pawn_add_hook_s(callback, "-", public_name);
		}
		else
		{
			new name[64];
			str_get(callback, name);
			printf("[PPHooks] Native `%s` does not exist: its hook is ignored", name);
		}
	}
	else if(!(type & PPHOOKS_LATE) || late_supported)
	{
		if(!pawn_public_exists_s(callback))
		{
			pawn_create_callback_s(callback, expr_const(PPHooks_GetDefaultReturn(callback)));
		}

		new handler_flags:flags = (type & PPHOOKS_RET) ? handler_return : PP_DEFAULT_PUBLIC_HOOK_METHOD;
		if(type & PPHOOKS_EARLY) flags |= handler_add_first;
		if(type & PPHOOKS_LATE) flags |= PPHOOKS_LATE_FLAGS;
		pawn_register_callback_s(callback, public_name, flags);
	}

	str_delete(callback);
	str_delete(public_name);
}

stock PPHooks_FilterParams(const params[])
{
	PPHooks_Params[0] = EOS;
	// Remove the parentheses. The macro adds them because # stops at a comma otherwise.
	strcat(PPHooks_Params, params[1]);
	PPHooks_Params[strlen(PPHooks_Params) - 1] = EOS;
}

PPHooks_RegisterFilter(String:native_name, String:public_name, filter_type:type)
{
	// `@Fi_SetPlayerPos@012` -> `@fF_SetPlayerPos@012`
	new String:params_name = str_cat(str_new("@fF_"), str_sub(public_name, 4));
	pawn_call_public_s(params_name, "");
	str_delete(params_name);

	new types[33];
	if(PPHooks_FilterFormat(PPHooks_Params, types))
	{
		pawn_add_filter_s(native_name, types, public_name, type);
	}
	else
	{
		new name[64];
		str_get(native_name, name);
		printf("[PPHooks] Filter on `%s` is ignored: it needs `&result` first, then `&value`, `text[]` or `reference[1]` for each argument", name);
	}
}

// `&result, &playerid, const text[]` -> "is"
bool:PPHooks_FilterFormat(const params[], types[], size = sizeof types)
{
	new count, pos;
	while(params[pos])
	{
		new bool:is_ref, bool:is_array, bool:is_cell, bool:is_const, bool:is_rest, depth;
		while(params[pos] == ' ' || params[pos] == '\t') pos++;
		is_ref = params[pos] == '&';
		is_const = !strcmp(params[pos], "const ", false, 6);
		for(; params[pos] && (params[pos] != ',' || depth); ++pos)
		{
			switch(params[pos])
			{
				case '{': depth++;
				case '}': depth--;
				case '[':
				{
					is_array = true;
					is_cell = params[pos + 1] == '1' && params[pos + 2] == ']';
				}
				case '.': if(params[pos + 1] == '.') is_rest = true;
			}
		}
		if(params[pos]) pos++;

		if(!count && !is_ref) return false;
		if(is_rest) break;
		if(!is_ref && !is_array) return false;
		if(count >= size) return false;
		// `&result` isn't part of the format.
		if(count) types[count - 1] = is_cell ? '*' : is_array ? (is_const ? 's' : 'S') : 'i';
		count++;
	}
	if(!count) return false;
	types[count - 1] = EOS;
	// An empty format makes PawnPlus read out of bounds.
	if(count == 1) strcat(types, "-", size);
	return true;
}

// Older PawnPlus versions ignore the late flags, and run the handler before the callback.
static PPHooks_ProbeTrail;

forward PPHooks_Probe();
public PPHooks_Probe()
{
	PPHooks_ProbeTrail = PPHooks_ProbeTrail * 10 + 1;
	return 1;
}

forward PPHooks_ProbeAfter();
public PPHooks_ProbeAfter()
{
	PPHooks_ProbeTrail = PPHooks_ProbeTrail * 10 + 2;
	return 0;
}

bool:PPHooks_LateSupported()
{
	new CallbackHandler:handler = pawn_register_callback("PPHooks_Probe", "PPHooks_ProbeAfter", PPHOOKS_LATE_FLAGS);
	PPHooks_ProbeTrail = 0;
	CallLocalFunction("PPHooks_Probe", "");
	pawn_unregister_callback(handler);
	return PPHooks_ProbeTrail == 12;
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
