//   ____  __   __        ______        __
//  / __ \/ /__/ /__ ___ /_  __/__ ____/ /
// / /_/ / / _  / -_|_-<_ / / / -_) __/ _ \
// \____/_/\_,_/\__/___(@)_/  \__/\__/_// /
//  ~~~ oldes.huhuman at gmail.com ~~~ /_/
//
// SPDX-License-Identifier: MIT
// =============================================================================
// Rebol/AGG extension utils
//
// Shared by the entry points (agg.c) and the command sources. Includes the
// generated header, which has no include guard of its own - so include THIS
// header, never gen-agg.h directly. From C++ it is included by
// agg-commands.h, inside `extern "C"`.
// =============================================================================

#ifndef AGG_UTILS_H
#define AGG_UTILS_H

#include "gen-agg.h"

//== dialect evaluation buffers ==============================================
// Sizes of the per-call scratch buffers (`doubles` and `arg`) which the
// RESOLVE_* macros below write into. These are locals of each dialect
// function - not globals - so the dialect stays re-entrant and nothing
// unprefixed lands in the binary of an embedded build.
#define DOUBLE_BUFFER_SIZE 16
#define ARG_BUFFER_SIZE    8

// Reads a word at `index` and maps it through `words`; TRUE when it is one.
REBOOL agg_fetch_word(REBSER *cmds, REBCNT index, u32* words, REBCNT *cmd);

// One keyword which is valid at some position of the dialect, and the value
// it stands for. A table of them ends with a zero `word`.
typedef struct {
	REBCNT word;  // W_AGG_ARG_*
	int    value;
} AGG_KEYWORD;

// Reads a keyword argument at `*index`: a word or lit-word which is in `keys`,
// taken before it would be evaluated (so a native or variable named the same
// does not hide it), else a value which resolves to such a word. On a match it
// stores the keyword's value, moves past it and returns TRUE; else it returns
// FALSE and consumes nothing.
REBOOL agg_fetch_keyword(REBSER *cmds, REBCNT *index, const AGG_KEYWORD *keys, int *value);

//== log level ================================================================
// How an invalid command is reported (see `set-log-level`).
enum {
	AGG_LOG_SILENT,   // skipped
	AGG_LOG_WARNING,  // printed and skipped
	AGG_LOG_ERROR,    // thrown
	AGG_LOG_DEBUG,    // thrown, and every command is traced
};
extern int  agg_log_level;
extern char agg_error[256]; // the message of the error being thrown

// Reports an invalid command of a dialect: the command (the value at
// cmd_pos - 1) and its arguments up to `index`. `known` is FALSE when the
// value is not a command of the dialect at all. Returns TRUE when the
// evaluation must stop (the message is then in agg_error).
REBOOL agg_report_error(const char *dialect, REBSER *cmds, REBCNT cmd_pos, REBCNT index, REBOOL known);
// Prints the command at `pos` (level AGG_LOG_DEBUG only).
void agg_trace_command(const char *dialect, REBSER *cmds, REBCNT pos);


#ifndef PI
#define PI 3.14159265358979323846264338327950288
#endif

#define TO_RADIANS(value) ((value) *= PI / 180.0)
#define AS_RADIANS(value) (value * PI / 180.0)

// Rebol tuple (r.g.b or r.g.b.a) to AGG's color. A tuple shorter than four
// bytes is fully opaque.
#define AS_RGBA(t) agg::rgba8((t).tuple_bytes[0], (t).tuple_bytes[1], (t).tuple_bytes[2], \
	(t).tuple_len < 4 ? 255 : (t).tuple_bytes[3])

#define ARG_SERIES(n) (REBSER*)arg[n].series
#define ARG_INDEX(n)           arg[n].index
#define ARG_BOOL(n)  (bool)arg[n].int32a
#define ARG_PAIR_X(n) (double)arg[n].pair.x
#define ARG_PAIR_Y(n) (double)arg[n].pair.y
#define ARG_PAIR(n)  ARG_PAIR_X(n), ARG_PAIR_Y(n)
#define ARG_COLOR(n) AS_RGBA(arg[n])
#define ARG_DOUBLE(n)(double)arg[n].dec64
#define ARG_INT64(n) (double)arg[n].int64
#define ARG_WORD(n) RL_FIND_WORD(Agg_arg_words, arg[n].int32a);
#define ARG_NUMBER(n) (type==RXT_INTEGER ? ARG_INT64(n) : ARG_DOUBLE(n))

#define TYPE_IS_NUMBER (type == RXT_INTEGER || type == RXT_DECIMAL || type == RXT_PERCENT)
#define TYPE_IS_LOGIC  (type == RXT_LOGIC || type == RXT_NONE)


//== dialect argument resolution ==============================================
// Each macro consumes one value of the command block at `index` and expects
// these locals to be in scope: `cmds`, `index`, `type`, `arg[]`, `doubles[]`
// and an `error:` label. `a` is a slot in `arg`, `d` a slot in `doubles`.

#define FETCH_2_PAIRS(c,i, a1, a2) (\
	   RXT_PAIR == RL_GET_VALUE(c, i,   &a1) \
	&& RXT_PAIR == RL_GET_VALUE(c, i+1, &a2))

#define FETCH_3_PAIRS(c,i, a1, a2, a3) (\
	   RXT_PAIR == RL_GET_VALUE(c, i,   &a1) \
	&& RXT_PAIR == RL_GET_VALUE(c, i+1, &a2) \
	&& RXT_PAIR == RL_GET_VALUE(c, i+2, &a3))

#define RESOLVE_ARG(a) (type = RL_GET_VALUE_RESOLVED(cmds, index++, &arg[a]));

#define RESOLVE_ARG_PAIR(a) RESOLVE_ARG(a) \
	if (type != RXT_PAIR) goto error;
#define RESOLVE_ARG_NUMBER(a) RESOLVE_ARG(a) \
	if (!TYPE_IS_NUMBER) goto error;

#define RESOLVE_ARG_PAIR_OPTIONAL(a) RESOLVE_ARG(a) \
	if (type != RXT_PAIR) { type = 0; index--; };

#define RESOLVE_ARG_PAIR_DOUBLES(a, d) RESOLVE_ARG(a) \
	if (type != RXT_PAIR) goto error; \
	doubles[d]   = arg[a].pair.x; \
	doubles[d+1] = arg[a].pair.y;

#define RESOLVE_ARG_PAIR_DOUBLES_OPTIONAL(a, d) RESOLVE_ARG(a) \
	if (type == RXT_PAIR) { \
		doubles[d]   = arg[a].pair.x; \
		doubles[d+1] = arg[a].pair.y; \
	} else { type = 0; index--; }

#define RESOLVE_INT_ARG(a) RESOLVE_ARG(a) \
	if (type != RXT_INTEGER) goto error;

#define RESOLVE_INT_ARG_OPTIONAL(a) RESOLVE_ARG(a) \
	if (type != RXT_INTEGER) {type = 0; index--; }

#define RESOLVE_NUMBER_ARG(a, d) RESOLVE_ARG(a) \
	if (type == RXT_DECIMAL || type == RXT_PERCENT) doubles[d] = arg[a].dec64; \
	else if (type == RXT_INTEGER) doubles[d] = (double)arg[a].int64; \
	else goto error;

#define RESOLVE_NUMBER_ARG_OPTIONAL(a, d) RESOLVE_ARG(a) \
	if (type == RXT_DECIMAL || type == RXT_PERCENT) doubles[d] = arg[a].dec64; \
	else if (type == RXT_INTEGER) doubles[d] = (double)arg[a].int64; \
	else { type = 0; index--;}

#define RESOLVE_NUMBER_OR_PAIR_ARG(a, d) RESOLVE_ARG(a) \
	if (type == RXT_DECIMAL || type == RXT_PERCENT) doubles[d] = doubles[d+1] = arg[a].dec64; \
	else if (type == RXT_INTEGER) doubles[d] = doubles[d+1] = (double)arg[a].int64; \
	else if (type == RXT_PAIR) {\
		doubles[d]   = arg[a].pair.x; \
		doubles[d+1] = arg[a].pair.y; \
	} else goto error;

#define RESOLVE_STRING_ARG(a) RESOLVE_ARG(a) \
	if (type != RXT_STRING) goto error;

#define GET_PAIR(a, d) RESOLVE_ARG(a) \
	if (type != RXT_PAIR) goto error; \
	doubles[d]   = arg[a].pair.x; \
	doubles[d+1] = arg[a].pair.y;

#define ARG_X(n) (arg[n].pair.x)
#define ARG_Y(n) (arg[n].pair.y)

#endif //AGG_UTILS_H
