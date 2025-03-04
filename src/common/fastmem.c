/* fastmem.c - Memory related functions (fast version without virtual memory)
 *	Copyright (c) 1995-1997 Stefan Jokisch
 *
 * This file is part of Frotz.
 *
 * Frotz is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * Frotz is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301 USA
 */

/*
 * New undo mechanism added by Jim Dunleavy <jim.dunleavy@erha.ie>
 */

#include <stdio.h>
#include <string.h>
#include "frotz.h"
#include "memory.h"

#ifndef MSDOS_16BIT

#include <stdlib.h>

#ifndef SEEK_SET
#define SEEK_SET 0
#define SEEK_CUR 1
#define SEEK_END 2
#endif
#endif /* !MSDOS_16BIT */

#ifdef __WATCOMC__
zbyte huge *zmp = NULL;
zbyte huge *pcp = NULL;
#else
zbyte *zmp = NULL;
zbyte *pcp = NULL;
#endif

extern void refresh_text_style (void);
extern void script_open (void);
extern void script_close (void);

extern void (*op0_opcodes[]) (void);
extern void (*op1_opcodes[]) (void);
extern void (*op2_opcodes[]) (void);
extern void (*var_opcodes[]) (void);

/* char save_name[MAX_FILE_NAME + 1] = DEFAULT_SAVE_NAME; */
char auxiliary_name[MAX_FILE_NAME + 1] = DEFAULT_AUXILIARY_NAME;

FILE *story_fp = NULL;

extern zbyte huge *prev_zmp, *undo_diff;
extern undo_t huge *first_undo, huge *last_undo, huge *curr_undo;
extern int undo_count;


#ifdef __WATCOMC__
void huge *zrealloc(void huge *p, long size, size_t old_size)
{
	void huge *q = zmalloc(size);
	if (q == NULL)
		return NULL;
	_fmemcpy(q, p, size < old_size ? size : old_size);
	zfree(p);
	return q;
} /* zrealloc */
#endif /* __WATCOMC__ */


/*
 * init_memory
 *
 * Allocate memory and load the story file.
 *
 * Data collected from http://www.russotto.net/zplet/ivl.html
 * and from https://eblong.com/infocom/
 *
 */
void init_memory(void)
{
	long size;
	zword addr;
	unsigned n;
	int i, j;
	char errorstring[26]; /* Don't reuse this. */

#ifdef TOPS20
	zword checksum = 0;
	long li;
#endif
	/* Ensure undo slots don't exceed maximum */
	if (f_setup.undo_slots > MAX_UNDO_SLOTS) {
		sprintf(errorstring, "Maximum undo slots is %d", MAX_UNDO_SLOTS);
		os_fatal(errorstring);
	}

	/* Open story file */
	if ((story_fp = os_load_story()) == NULL)
		os_fatal("Cannot open story file");

	/* Allocate memory for story header */
	if ((zmp = (zbyte huge *) zmalloc(64)) == NULL)
		os_fatal("Out of memory");

	/* Load header into memory */
#ifdef TOPS20
	/* One byte at a time for 36-bit sanitization */
	for (i = 0; i < 64 ; i++) {
		if (fread(zmp + i, 1, 1, story_fp) != 1) {
			os_fatal ("Story file read error");
		}
		zmp[i] &= 0xff; /* No nine-bit craziness here! */
	}
#else
	if (fread(zmp, 1, 64, story_fp) != 64)
		os_fatal("Story file read error");
#endif

	/* Copy header fields to global variables */
	LOW_BYTE(H_VERSION, z_header.version);
	if (z_header.version < V1 || z_header.version > V8)
		os_fatal("Unknown Z-code version");
	LOW_BYTE (H_CONFIG, z_header.config);
	if (z_header.version == V3 && (z_header.config & CONFIG_BYTE_SWAPPED))
		os_fatal("Byte swapped story file");

	LOW_WORD(H_RELEASE, z_header.release);
	LOW_WORD(H_RESIDENT_SIZE, z_header.resident_size);
	LOW_WORD(H_START_PC, z_header.start_pc);
	LOW_WORD(H_DICTIONARY, z_header.dictionary);
	LOW_WORD(H_OBJECTS, z_header.objects);
	LOW_WORD(H_GLOBALS, z_header.globals);
	LOW_WORD(H_DYNAMIC_SIZE, z_header.dynamic_size);
	LOW_WORD(H_FLAGS, z_header.flags);

	for (i = 0, addr = H_SERIAL; i < 6; i++, addr++)
		LOW_BYTE(addr, z_header.serial[i]);

	LOW_WORD(H_ABBREVIATIONS, z_header.abbreviations);
	LOW_WORD(H_FILE_SIZE, z_header.file_size);
	story_id = get_story_id();

	/* Calculate story file size in bytes */
	if (z_header.file_size != 0) {
		story_size = (long) 2 * z_header.file_size;

		if (z_header.version >= V4)
			story_size *= 2;
		if (z_header.version >= V6)
			story_size *= 2;
	} else { /* some old games lack the file size entry */
		os_storyfile_seek(story_fp, 0, SEEK_END);
		story_size = os_storyfile_tell(story_fp);
		os_storyfile_seek(story_fp, 64, SEEK_SET);
	}

	LOW_WORD(H_CHECKSUM, z_header.checksum);
	LOW_WORD(H_ALPHABET, z_header.alphabet);
	LOW_WORD(H_FUNCTIONS_OFFSET, z_header.functions_offset);
	LOW_WORD(H_STRINGS_OFFSET, z_header.strings_offset);
	LOW_WORD(H_TERMINATING_KEYS, z_header.terminating_keys);
	LOW_WORD(H_EXTENSION_TABLE, z_header.extension_table);

	/* Zork Zero Macintosh doesn't have the graphics flag set */
	if (story_id == ZORK_ZERO && z_header.release == 296)
		z_header.flags |= GRAPHICS_FLAG;

	/* Adjust opcode tables */
	if (z_header.version <= V4) {
		op0_opcodes[0x09] = z_pop;
		op1_opcodes[0x0f] = z_not;
	} else {
		op0_opcodes[0x09] = z_catch;
		op1_opcodes[0x0f] = z_call_n;
	}

#ifdef DISK_PAGING
	/* Allocate memory for Z-machine dynamic memory */
	if ((zmp = (zbyte huge *) zrealloc(zmp, z_header.dynamic_size, 64)) == NULL)
		os_fatal("Out of memory");
#else
	/* Allocate memory for story data */
	if ((zmp = (zbyte huge *) zrealloc(zmp, story_size, 64)) == NULL)
		os_fatal("Out of memory");
#endif


#ifdef TOPS20
	/* Load and sanitize story file one byte at a time. */
	for (size = 64; size < story_size; size++) {
		if (fread(zmp + size, 1, 1, story_fp) != 1) {
			os_fatal("Story file read error");
		}
		zmp[size] &= 0xff; /* No nine-bit craziness here! */
	}
#else
	/* Load story file in chunks of 32KB */
	n = 0x8000;
	for (size = 64; size < story_size; size += n) {
		if (story_size - size < 0x8000)
			n = (unsigned) (story_size - size);
		SET_PC(size);
		if (fread(pcp, 1, n, story_fp) != n)
			os_fatal("Story file read error");
	}
#endif

	/* Read header extension table */
	z_header.x_table_size = get_header_extension(HX_TABLE_SIZE);
	z_header.x_unicode_table = get_header_extension(HX_UNICODE_TABLE);

#ifdef TOPS20
	/* Internal verification; is this where the PDP-10 is blowing up? */
	/* Sum all bytes in story file except header bytes */
	fseek(story_fp, 64, SEEK_SET);
	for (li = 64; li < story_size; li++)
		checksum = (checksum + (fgetc(story_fp) & 0xff)) & 0xffff;
	if (checksum != z_header.checksum)
		os_fatal("Checksum failed!");
#endif
} /* init_memory */


/*
 * reset_memory
 *
 * Close the story file and deallocate memory.
 *
 */
void reset_memory(void)
{
	if (story_fp != NULL)
		fclose(story_fp);
	story_fp = NULL;

	if (undo_diff) {
		free_undo(undo_count);
		zfree(undo_diff);
		zfree(prev_zmp);
	}

	undo_diff = NULL;
	undo_count = 0;
	prev_zmp = NULL;

	if (zmp)
		zfree(zmp);
	zmp = NULL;
} /* reset_memory */

