//   ____  __   __        ______        __
//  / __ \/ /__/ /__ ___ /_  __/__ ____/ /
// / /_/ / / _  / -_|_-<_ / / / -_) __/ _ \
// \____/_/\_,_/\__/___(@)_/  \__/\__/_// /
//  ~~~ oldes.huhuman at gmail.com ~~~ /_/
//
// SPDX-License-Identifier: MIT
// =============================================================================
// Rebol/AGG extension - the log level: how `draw` reports invalid commands

#include "agg-utils.h"

COMMAND cmd_agg_log_level(RXIFRM *frm, void *reb_ctx) {
	RXA_INT64(frm, 1) = agg_log_level;
	RXA_TYPE(frm, 1)  = RXT_INTEGER;
	return RXR_VALUE;
}

COMMAND cmd_agg_set_log_level(RXIFRM *frm, void *reb_ctx) {
	REBI64 level = RXA_INT64(frm, 1);
	RXA_INT64(frm, 1) = agg_log_level;
	if (level < AGG_LOG_SILENT) level = AGG_LOG_SILENT;
	if (level > AGG_LOG_DEBUG)  level = AGG_LOG_DEBUG;
	agg_log_level = (int)level;
	return RXR_VALUE;
}
