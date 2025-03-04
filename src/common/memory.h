

/* Memory attributes of the various versions of the Z-machine
 * V1 through V3 are called V3 for memory purposes.
 * See Z-machine Standard section 1.1.4
 *
 * The Infocom Files include minimum sizes, but so far I can't find an example
 * of minimums being checked or enforced.
 */

#define BLOCKSIZE	512	/* Each block is 512 bytes */
#define V3_MAXBLOCKS	256	/* 128 kbytes; ZIP */
#define V3_MINMEM	48
#define V4_MAXBLOCKS	512	/* 256 kbytes; EZIP/LZIP */
#define V4_MINMEM	48
#define V5_MAXBLOCKS	512	/* 256 kbytes; XZIP */
#define V5_MINMEM	128
#define V6_MAXBLOCKS	1024	/* 512 kbytes; YZIP */
#define V6_MINMEM	???
#define V7_MAXBLOCKS	640	/* 320 kbytes */
#define V7_MINMEM	???
#define V8_MAXBLOCKS	1024	/* 512 kbytes */
#define V8_MINMEM	???


/*
 * Data for the undo mechanism.
 * This undo mechanism is based on the scheme used in Evin Robertson's
 * Nitfol interpreter.
 * Undo blocks are stored as differences between states.
 */
typedef struct undo_struct undo_t;
struct undo_struct {
	undo_t *next;
	undo_t *prev;
	long pc;
	long diff_size;
	zword frame_count;
	zword stack_size;
	zword frame_offset;
	/* undo diff and stack data follow */
};


extern zbyte huge *prev_zmp;
extern zbyte *undo_diff;
extern undo_t huge *first_undo, huge *last_undo, huge *curr_undo;
extern int undo_count;

zword get_header_extension(int);
void free_undo(int);
void restart_header(void);
enum story get_story_id(void);
