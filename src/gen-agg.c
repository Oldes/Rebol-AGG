//   ____  __   __        ______        __
//  / __ \/ /__/ /__ ___ /_  __/__ ____/ /
// / /_/ / / _  / -_|_-<_ / / / -_) __/ _ \
// \____/_/\_,_/\__/___(@)_/  \__/\__/_// /
//  ~~~ oldes.huhuman at gmail.com ~~~ /_/
//
// Project: Rebol/AGG extension
// SPDX-License-Identifier: MIT
// =============================================================================
// NOTE: auto-generated file, do not modify!
#include "gen-agg.h"

// Module header, command specs and mezzanine code. Not const: RL_Extend()
// takes a REBYTE*.
static char *agg_init_block = AGG_EXT_INIT_CODE;

u32* Agg_cmd_words = NULL;
u32* Agg_arg_words = NULL;

Agg_CommandPointer Agg_Command[] = {
	cmd_agg__init,
	cmd_agg_draw,
};

int cmd_agg__init(RXIFRM *frm, void *ctx) {
	Agg_cmd_words = RL_MAP_WORDS(RXA_SERIES(frm, 1));
	Agg_arg_words = RL_MAP_WORDS(RXA_SERIES(frm, 2));
	return Agg_Init() ? RXR_TRUE : RXR_FALSE;
}

int Agg_RX_Call(int cmd, RXIFRM *frm, void *ctx) {
	if (cmd < 0 || cmd >= CMD_AGG__MAX) return RXR_NO_COMMAND;
	return Agg_Command[cmd](frm, ctx);
}

#ifndef REB_EXT
/***********************************************************************
**
*/	RL_API void OS_Init_Ext_Agg(void)
/*
**	Registers the embedded extension with the boot-exts list.
**
**	Nothing else happens here - Agg_Init() does the real setup when
**	the module body evaluates, so that `Options: [delay]` can postpone it
**	until the module is first imported.
**
***********************************************************************/
{
	RL = RL_Extend(b_cast(agg_init_block), (RXICAL)&Agg_RX_Call);
}
#endif
