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
