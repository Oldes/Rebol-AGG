//   ____  __   __        ______        __
//  / __ \/ /__/ /__ ___ /_  __/__ ____/ /
// / /_/ / / _  / -_|_-<_ / / / -_) __/ _ \
// \____/_/\_,_/\__/___(@)_/  \__/\__/_// /
//  ~~~ oldes.huhuman at gmail.com ~~~ /_/
//
// SPDX-License-Identifier: MIT
// =============================================================================
// Rebol/AGG extension - font handles (AGGFontFace)
//
// A font handle keeps a copy of the font file, so `draw` loads the face from
// memory instead of reading the file each time.

#include "agg-commands.h"
#include <stdlib.h>
#include <string.h>

#ifdef AGG2D_USE_FREETYPE
#include <ft2build.h>
#include FT_FREETYPE_H
#endif

#ifdef _WIN32
#include <wchar.h>
#endif

static const REBYTE* ERR_FONT_READ    = (const REBYTE*)"Failed to read the font file!";
static const REBYTE* ERR_FONT_INVALID = (const REBYTE*)"Not a font which AGG can use!";
static const REBYTE* ERR_FONT_HANDLE  = (const REBYTE*)"Failed to make a font handle!";
static const REBYTE* ERR_FONT_MEMORY  = (const REBYTE*)"Not enough memory for the font!";


//== handle callbacks ==========================================================
// Registered by Agg_Init (agg.c), hence the C linkage.

extern "C" {

int AGGFontFace_free(void *data) {
	AGG_FONT_FACE *face = (AGG_FONT_FACE*)data;
	if (!face) return 0;
	debug_print("releasing AGG font: %p size: %u\n", (void*)face->data, face->size);
	free(face->data);
	face->data = NULL;
	face->size = 0;
	return 0;
}

static void set_string(REBCNT *type, RXIARG *arg, const char *str) {
	REBSER *ser = RL_DECODE_UTF_STRING((REBYTE*)str, (REBCNT)strlen(str), 8, FALSE, FALSE);
	if (!ser) { *type = RXT_NONE; return; }
	arg->series = ser;
	arg->index  = 0;
	*type = RXT_STRING;
}

int AGGFontFace_get_path(REBHOB *hob, REBCNT word, REBCNT *type, RXIARG *arg) {
	AGG_FONT_FACE *face = (AGG_FONT_FACE*)hob->data;
	if (!face || !face->data) return PE_BAD_SELECT; // released
	word = RL_FIND_WORD(Agg_arg_words, word);
	switch (word) {
	case W_AGG_ARG_FAMILY: set_string(type, arg, face->family); break;
	case W_AGG_ARG_STYLE:  set_string(type, arg, face->style);  break;
	case W_AGG_ARG_FILE:
		// the file! value given to agg/font, else none
		if (!hob->series || RL_GET_VALUE(hob->series, 0, arg) != RXT_FILE) *type = RXT_NONE;
		else *type = RXT_FILE;
		break;
	case W_AGG_ARG_SIZE:         *type = RXT_INTEGER; arg->int64 = face->size;         break;
	case W_AGG_ARG_GLYPHS:       *type = RXT_INTEGER; arg->int64 = face->glyphs;       break;
	case W_AGG_ARG_UNITS_PER_EM: *type = RXT_INTEGER; arg->int64 = face->units_per_em; break;
	case W_AGG_ARG_ASCENDER:     *type = RXT_INTEGER; arg->int64 = face->ascender;     break;
	case W_AGG_ARG_DESCENDER:    *type = RXT_INTEGER; arg->int64 = face->descender;    break;
	case W_AGG_ARG_HEIGHT:       *type = RXT_INTEGER; arg->int64 = face->height;       break;
	case W_AGG_ARG_FIXED_WIDTH:  *type = RXT_LOGIC;   arg->int32a = face->fixed_width ? 1 : 0; break;
	default:
		return PE_BAD_SELECT;
	}
	return PE_USE;
}

int AGGFontFace_set_path(REBHOB *hob, REBCNT word, REBCNT *type, RXIARG *arg) {
	return PE_BAD_SET;
}

int AGGFontFace_mold(REBHOB *hob, REBSER *str) {
	int len;
	AGG_FONT_FACE *face;
	if (!str || !hob || !(face = (AGG_FONT_FACE*)hob->data)) return 0;
	SERIES_TAIL(str) = 0;
	APPEND_STRING(str, "0#%lx \"%s %s\"", (unsigned long)(uintptr_t)face->data, face->family, face->style);
	return len;
}

} // extern "C"


//== helpers ===================================================================

// Reads a whole file into a malloc'ed buffer. Returns NULL on failure.
static REBYTE* read_font_file(RXIARG *arg, REBCNT *size) {
	FILE   *fp;
	long    len;
	REBYTE *data = NULL;
#ifdef _WIN32
	// FreeType (and fopen) would take the path in the ANSI code page.
	REBSER *path = RL_TO_LOCAL_PATH(arg, TRUE, FALSE);
	if (!path) return NULL;
	fp = _wfopen((const wchar_t*)SERIES_DATA(path), L"rb");
#else
	REBSER *path = RL_TO_LOCAL_PATH(arg, TRUE, TRUE);
	if (!path) return NULL;
	fp = fopen(SERIES_TEXT(path), "rb");
#endif
	if (!fp) return NULL;
	if (fseek(fp, 0, SEEK_END) == 0 && (len = ftell(fp)) > 0 && fseek(fp, 0, SEEK_SET) == 0) {
		data = (REBYTE*)malloc((size_t)len);
		if (data && fread(data, 1, (size_t)len, fp) != (size_t)len) {
			free(data);
			data = NULL;
		}
	}
	fclose(fp);
	if (data) *size = (REBCNT)len;
	return data;
}

// Whether FreeType can open a face from the data; if so, the info about it
// is stored into the font face.
static bool read_font_info(const REBYTE *data, REBCNT size, AGG_FONT_FACE *info) {
#ifdef AGG2D_USE_FREETYPE
	FT_Library lib;
	FT_Face    face;
	bool       ok = false;
	if (!data || size == 0) return false;
	if (FT_Init_FreeType(&lib)) return false;
	if (!FT_New_Memory_Face(lib, (const FT_Byte*)data, (FT_Long)size, 0, &face)) {
		ok = true;
		snprintf(info->family, sizeof(info->family), "%s", face->family_name ? face->family_name : "");
		snprintf(info->style,  sizeof(info->style),  "%s", face->style_name  ? face->style_name  : "");
		info->glyphs       = (REBINT)face->num_glyphs;
		info->units_per_em = (REBINT)face->units_per_EM;
		info->ascender     = (REBINT)face->ascender;
		info->descender    = (REBINT)face->descender;
		info->height       = (REBINT)face->height;
		info->fixed_width  = FT_IS_FIXED_WIDTH(face) ? TRUE : FALSE;
		FT_Done_Face(face);
	}
	FT_Done_FreeType(lib);
	return ok;
#else
	return false; // fonts from data need FreeType
#endif
}


//== command ===================================================================

COMMAND cmd_agg_font(RXIFRM *frm, void *reb_ctx) {
	REBYTE *data = NULL;
	REBCNT  size = 0;
	REBHOB *hob;
	AGG_FONT_FACE *face, info;

	if (RXA_TYPE(frm, 1) == RXT_FILE) {
		data = read_font_file(&RXA_ARG(frm, 1), &size);
		if (!data) RETURN_ERROR(ERR_FONT_READ);
	}
	else { // binary!, from its position
		REBSER *bin = (REBSER*)RXA_SERIES(frm, 1);
		REBCNT  idx = RXA_INDEX(frm, 1);
		if (idx < SERIES_TAIL(bin)) {
			size = SERIES_TAIL(bin) - idx;
			data = (REBYTE*)malloc(size);
			if (!data) RETURN_ERROR(ERR_FONT_MEMORY);
			memcpy(data, SERIES_DATA(bin) + idx, size);
		}
	}
	memset(&info, 0, sizeof(info));
	if (!read_font_info(data, size, &info)) {
		free(data);
		RETURN_ERROR(ERR_FONT_INVALID);
	}
	hob = RL_MAKE_HANDLE_CONTEXT(Handle_AGGFontFace);
	if (!hob) {
		free(data);
		RETURN_ERROR(ERR_FONT_HANDLE);
	}
	face = (AGG_FONT_FACE*)hob->data;
	*face = info;
	face->data = data;
	face->size = size;
	if (RXA_TYPE(frm, 1) == RXT_FILE) {
		// the file, for the `file` accessor (the series is kept by the GC)
		hob->series = (REBSER*)RL_MAKE_BLOCK(1);
		RL_SET_VALUE(hob->series, 0, RXA_ARG(frm, 1), RXT_FILE);
	}
	RETURN_HANDLE(hob);
}
