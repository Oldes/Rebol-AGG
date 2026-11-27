//   ____  __   __        ______        __
//  / __ \/ /__/ /__ ___ /_  __/__ ____/ /
// / /_/ / / _  / -_|_-<_ / / / -_) __/ _ \
// \____/_/\_,_/\__/___(@)_/  \__/\__/_// /
//  ~~~ oldes.huhuman at gmail.com ~~~ /_/
//
// SPDX-License-Identifier: MIT
// =============================================================================
// Rebol/AGG extension utils
// =============================================================================


#include "agg-utils.h"

REBOOL agg_fetch_word(REBSER *cmds, REBCNT index, u32* words, REBCNT *cmd) {
	RXIARG arg;
	REBCNT type = RL_GET_VALUE(cmds, index, &arg);
	//debug_print("fetch_word: %u type: %u\n", index, type);
	return ((RXT_LIT_WORD == type || RXT_WORD == type) && (cmd[0] = RL_FIND_WORD(words, arg.int32a)));
}

static REBOOL find_keyword(REBCNT type, RXIARG *arg, const AGG_KEYWORD *keys, int *value) {
	REBCNT word;
	if (type != RXT_WORD && type != RXT_LIT_WORD) return FALSE;
	word = RL_FIND_WORD(Agg_arg_words, arg->int32a);
	if (!word) return FALSE;
	for (; keys->word; keys++) {
		if (keys->word == word) { *value = keys->value; return TRUE; }
	}
	return FALSE;
}

REBOOL agg_fetch_keyword(REBSER *cmds, REBCNT *index, const AGG_KEYWORD *keys, int *value) {
	RXIARG arg;
	REBCNT type = RL_GET_VALUE(cmds, *index, &arg);
	if (!find_keyword(type, &arg, keys, value)) {
		// Not a keyword as written; maybe a variable holding one.
		if (type != RXT_WORD && type != RXT_GET_WORD) return FALSE;
		type = RL_GET_VALUE_RESOLVED(cmds, *index, &arg);
		if (!find_keyword(type, &arg, keys, value)) return FALSE;
	}
	(*index)++;
	return TRUE;
}
