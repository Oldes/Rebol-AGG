//   ____  __   __        ______        __
//  / __ \/ /__/ /__ ___ /_  __/__ ____/ /
// / /_/ / / _  / -_|_-<_ / / / -_) __/ _ \
// \____/_/\_,_/\__/___(@)_/  \__/\__/_// /
//  ~~~ oldes.huhuman at gmail.com ~~~ /_/
//
// SPDX-License-Identifier: MIT
// =============================================================================
// Rebol/AGG extension - image commands
//
// Like the Blend2D extension, `draw` takes image sources as PREMULTIPLIED -
// it never modifies them. A Rebol image! keeps straight alpha everywhere else
// (make image!, the decoders), so an image with translucent pixels is passed
// through `premultiply` once, before it is drawn. Opaque pixels are the same
// either way.
// =============================================================================

#include "agg-utils.h"

/***********************************************************************
**
*/	COMMAND cmd_agg_premultiply(RXIFRM *frm, void *ctx)
/*
**	premultiply: command [
**		image [image!] "Modified (all pixels, even when not at its head)"
**		/back "Undoes the premultiplication instead"
**	]
**
**	The forward conversion truncates, like the PREMULTIPLY native of the
**	interpreter: p = c * a / 255. At an alpha below 255 several colors
**	give the same `p` - all those in [p * 255 / a, (p + 1) * 255 / a) - so
**	the way back cannot know which one it was. It returns the middle of
**	that interval, which is the best estimate, and which premultiplies to
**	the very same `p` again (the interval is at least one wide).
**	A fully transparent pixel has nothing to divide by and is left alone.
**
***********************************************************************/
{
	REBSER *ser  = (REBSER*)RXA_ARG(frm, 1).image;
	REBCNT  len  = (REBCNT)RXA_IMAGE_WIDTH(frm, 1) * (REBCNT)RXA_IMAGE_HEIGHT(frm, 1);
	REBOOL  back = (REBOOL)RXA_REF(frm, 2);
	REBYTE *rgba;
	REBCNT  a, v;
	int     c;

	if (ser == NULL || len == 0) return RXR_VALUE;
	rgba = SERIES_DATA(ser);

	if (back) {
		for (; len > 0; len--, rgba += 4) {
			a = rgba[C_A];
			if (a == 0xFF || a == 0) continue;
			for (c = 0; c < 3; c++) {
				REBYTE *p = rgba + (c == 0 ? C_R : c == 1 ? C_G : C_B);
				// round(((p + 0.5) * 255) / a) in integers
				v = ((2 * (REBCNT)*p + 1) * 255 + a) / (2 * a);
				*p = (REBYTE)(v > 255 ? 255 : v);
			}
		}
	}
	else {
		for (; len > 0; len--, rgba += 4) {
			a = rgba[C_A];
			if (a == 0xFF) continue;
			rgba[C_R] = (REBYTE)(((REBCNT)rgba[C_R] * a) / 255);
			rgba[C_G] = (REBYTE)(((REBCNT)rgba[C_G] * a) / 255);
			rgba[C_B] = (REBYTE)(((REBCNT)rgba[C_B] * a) / 255);
		}
	}
	return RXR_VALUE; // slot 1 still holds the image - modified in place
}
