/* diskmem.c - Memory related functions (paging version for virtual memory)
 *      Copyright (c) 2025 David Griffith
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




typedef struct cache {
	struct cache *flink;
	int page;
} cache_t;

zbyte		*cache_data;	/* For the pages themselves */
cache_t		*cache_memory;	/* For the cache entries */

/* Cache chain anchor */

static cache_t *cache = NULL;


void load_cache(void)
{
	unsigned long file_size;
	unsigned int i, file_pages, data_pages, cache_pages;
	cache_t *cachep;

	/* Allocate output and status line buffers. */

	/* Must have at least one cache page for memory calculation. */

	/* Calculate dynamic cache pages required. */

	/* Allocate static data area and initialize it. */

	/* Allocate memory for undo. */

	/* Allocate cache pages and initialize them. */


} /* load_cache */


void unload_cache(void)
{
	cache_t	*cachep, *nextp;

	/* Make sure all output has been flushed. */

	/* Free output buffer, status line, and data memory. */

	/* Free cache memory. */

} /* unload_cache */



/*
 * calc_data_pages
 *
 * Compute the best size for the data area cache. Some games have the data size
 * header parameter set too low. This causes a write outside of data area on
 * some games. To alleviate this problem the data area size is set to the
 * maximum of the restart size, the data size and the end of the dictionary. An
 * attempt is made to put the dictionary in the data area to stop paging during
 * a dictionary lookup. Some games have the dictionary end very close to the
 * 64K limit which may cause problems for machines that allocate memory in
 * 64K chunks.
 *
 */
static unsigned int calc_data_pages(void)
{

	/* Calculate end of data area, use restart size if data size is too low. */

} /* cacl_data_pages */


/*
 * update_cache
 *
 * Called on a code or data page cache miss to find the page in the
 * cache or read the page in front disk.  The chain is kept as a seimple
 * LRU chain.  If a page cannot be found, then the page on the end of
 * the chain is used. If the page is found or reused, it is moved to the
 * front of the chain.
 *
 */
static cache_t *update_cache(int page_number)
{
	cache_t *cachep, *lastp;

	/* Search the cache chain for the page. */

	/* If no page in chain, read it from disk. */

	/* Load the new page number and the page contents from disk. */

	/* If page is not at front of cache chain, move it there. */



	return cachep;
} /* update_cache */
