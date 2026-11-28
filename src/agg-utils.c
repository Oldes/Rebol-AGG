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


//== log level ================================================================

int  agg_log_level = AGG_LOG_SILENT;
char agg_error[256];

#define MOLD_LIMIT 40 // characters of one molded value

// Appends the molded values from..to (exclusive) of a block to agg_error.
static void append_values(REBSER *cmds, REBCNT from, REBCNT to) {
	RXIARG val;
	REBCNT i, type, len;
	REBSER *str = (REBSER*)RL_MAKE_STRING(MOLD_LIMIT + 8, FALSE);
	for (i = from; i < to && i < SERIES_TAIL(cmds); i++) {
		type = RL_GET_VALUE(cmds, i, &val);
		if (RL_FORM_VALUE(str, val, type, MOLD_LIMIT, 1 /* mold */) < 0) break;
		len = (REBCNT)strlen(agg_error);
		if (len + 2 >= sizeof(agg_error)) break;
		snprintf(agg_error + len, sizeof(agg_error) - len, "%s%s",
			(i > from ? " " : ""), SERIES_TEXT(str));
	}
}

REBOOL agg_report_error(const char *dialect, REBSER *cmds, REBCNT cmd_pos, REBCNT index, REBOOL known) {
	REBCNT from;
	if (agg_log_level == AGG_LOG_SILENT) return FALSE;
	// cmd_pos is past the command (or the value which is not one)
	from = cmd_pos > 0 ? cmd_pos - 1 : 0;
	if (index < cmd_pos) index = cmd_pos;
	snprintf(agg_error, sizeof(agg_error), "%s: %s at %u: ", dialect,
		known ? "invalid arguments" : "not a command", (unsigned)(from + 1));
	append_values(cmds, from, known ? index : cmd_pos);
	if (agg_log_level == AGG_LOG_WARNING) {
		RL_PRINT((const REBYTE*)"** AGG warning: %s\n", agg_error);
		return FALSE;
	}
	return TRUE;
}

void agg_trace_command(const char *dialect, REBSER *cmds, REBCNT pos) {
	snprintf(agg_error, sizeof(agg_error), "%s %u: ", dialect, (unsigned)(pos + 1));
	append_values(cmds, pos, pos + 1);
	RL_PRINT((const REBYTE*)"-- %s\n", agg_error);
}
