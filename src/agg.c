//   ____  __   __        ______        __
//  / __ \/ /__/ /__ ___ /_  __/__ ____/ /
// / /_/ / / _  / -_|_-<_ / / / -_) __/ _ \
// \____/_/\_,_/\__/___(@)_/  \__/\__/_// /
//  ~~~ oldes.huhuman at gmail.com ~~~ /_/
//
// Project: Rebol/AGG extension
// SPDX-License-Identifier: MIT
// =============================================================================
// Entry points of the AGG binding.
//
//   REB_EXT defined ... standalone agg-x64.rebx
//   REB_EXT absent .... compiled into the host
//
// One-time setup lives in Agg_Init(), called from the generated `_init`
// command when the module body evaluates - not from the entry points, so that
// `Options: [delay]` can postpone it until the module is first imported.
//

#include "agg-utils.h"

#ifdef REB_EXT
// Standalone builds are their own binary and must supply the storage.
// Embedded builds use host-lib.c's definition, declared extern by reb-lib.h.
RL_LIB *RL;
#endif


// Symbol of the registered handle type. Declared in the generated header
// (from the spec's `c-header:`), defined here.
REBCNT Handle_AGGFontFace = 0;

// Font handle callbacks (agg-commands-font.cpp)
int AGGFontFace_free(void *data);
int AGGFontFace_get_path(REBHOB *hob, REBCNT word, REBCNT *type, RXIARG *arg);
int AGGFontFace_set_path(REBHOB *hob, REBCNT word, REBCNT *type, RXIARG *arg);
int AGGFontFace_mold(REBHOB *hob, REBSER *str);


// Registers the font handle type.
//
// Returns plain TRUE/FALSE, NOT an RXR_* code: RXR_FALSE is 3, which is
// truthy in C. The generated handler maps the result onto RXR_TRUE/RXR_FALSE.
int Agg_Init(void) {
	REBHSP spec;

	CLEARS(&spec);
	spec.size     = sizeof(AGG_FONT_FACE);
	spec.free     = AGGFontFace_free;     // gets the AGG_FONT_FACE (no hob flag)
	spec.get_path = AGGFontFace_get_path;
	spec.set_path = AGGFontFace_set_path; // all fields are read-only
	spec.mold     = AGGFontFace_mold;
	Handle_AGGFontFace = RL_REGISTER_HANDLE_SPEC((REBYTE*)"AGGFontFace", &spec);
	return TRUE;
}


// The four entry points below are the only symbols this library needs to
// export - it is built with -fvisibility=hidden (see the nest file), so the
// statically linked AGG code does not leak into the process' flat namespace.
// `RXIEXT` carries API_EXPORT, so the entry points opt back in on their own.

#ifdef REB_EXT

/***********************************************************************
**  Standalone extension library
***********************************************************************/

RXIEXT const char *RX_Init(int opts, RL_LIB *lib) {
	REBYTE ver[8];
	RL = lib;
	RL_VERSION(ver);
	debug_print("RX_Init agg; Rebol v%i.%i.%i\n", ver[1], ver[2], ver[3]);

	if (MIN_REBOL_VERSION > VERSION(ver[1], ver[2], ver[3])) {
		debug_print("Needs at least Rebol v%i.%i.%i!\n", MIN_REBOL_VER, MIN_REBOL_REV, MIN_REBOL_UPD);
		return 0;
	}
	if (!CHECK_STRUCT_ALIGN) {
		trace("CHECK_STRUCT_ALIGN failed!");
		return 0;
	}
	return AGG_EXT_INIT_CODE;
}

RXIEXT int RX_Quit(int opts) {
	return 0;
}

// Reports the RL_API ABI this was built against, so `load-extension`
// can refuse an incompatible host. An absent symbol means ABI 0.
RXIEXT int RX_Abi(void) {
	return RL_ABI_VERSION;
}

// Resolved by name, so the spelling is fixed. The bounds-checked
// dispatcher is generated into gen-agg.c.
RXIEXT int RX_Call(int cmd, RXIFRM *frm, void *ctx) {
	return Agg_RX_Call(cmd, frm, ctx);
}

#endif
