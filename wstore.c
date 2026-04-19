/*
 * wstore.c
 *
 *  Created on: Apr 12, 2026
 *      Author: WilliamDenton
 */

/*
    STORAGE MANAGEMENT OVERVIEW
    ===========================

    When a file is edited, a block of free storage is
    obtained and split in two parts:
       -- one block of free lines
       -- line descriptors

    File lines are added to the free storage block as
    follows:
       -- line data is added in fixed length (file's WIDTH)
          slots from low storage upward
       -- line descriptors are built from high storage down

    Initially, the newly allocated block of storage is cleared
    and a block header (WStorBlok)is set up in the highest
    storage location within the new storage block.  It contains
    the description of the storage block and its block of free
    lines.  This header will point to the beginning and ending
    of the storage block. It also points to the beginning of the
    list of free lines used when creating new file lines.
    Initially, no lines have been created and the storage block
    looks like the following:

                               high address
    Orig+Len-->+--------------+--------------+--------------+
      Anchor-->|   next blok  | //////////// |    FreeLo    | >--+
               +--------------+--------------+--------------+    |
      FreeHi-->|                                            |    |
               =             block of free lines            =    |
               =                    and                     =    |
               =            free line descriptors           =    |
               |                                            | <--+
      Origin-->+--------------------------------------------+
                               low address

    As the file is read in or lines are created, corresponding
    line descriptors must be created to describe these new
    lines.  The new line data is saved at the lowest address
    (WsbFreeLo) in the block of free lines.  The new block
    descriptor is created at the highest address (WsbFreeHi)
    in the block of free lines and descriptors.  All
    other line descriptors remain in place.  This process
    continues for all new lines until the used lines collides
    with the block descriptors somewhere in the middle of the
    storage block.  When this occurs, another storage block is
    used to create the new line.

    The following shows the storage block after a line has been
    created :

                               high address
    Orig+Len-->+--------------+--------------+--------------+
      Anchor-->|   next blok  | //////////// |    FreeLo    | >----+
               +--------------+--------------+--------------+      |
    LineList-->|   fwd ptr    |   back ptr   |  line1 addr  | >--+ |
               +--------------+--------------+--------------+    | |
      FreeHi-->|                                            |    | |
               =             block of free lines            =    | |
               =                    and                     =    | |
               =            free line descriptors           =    | |
               |                                            | <--+ |
               +--------------------------------------------+      |
               |             line #1 data                   | <----+
      Origin-->+--------------------------------------------+
                              low address

    A storage block with multiple used and free lines might look
    like this:

                               high address
    Orig+Len-->+--------------+--------------+--------------+
      Anchor-->|   next blok  | //////////// |    FreeLo    |
               +--------------+--------------+--------------+
    LineList-->|   fwd ptr    |   back ptr   |  line1 addr  |
               +--------------+--------------+--------------+
               |   fwd ptr    |   back ptr   |  line2 addr  |
               +--------------+--------------+--------------+
    FragList-->|   fwd ptr    |              | free line ad | >--+
               +--------------+--------------+--------------+    |
               |   fwd ptr    |   back ptr   |  line3 addr  |    |
               +--------------+--------------+--------------+    |
      FreeHi-->|                                            |    |
               =             block of free lines            =    |
               =                    and                     =    |
               =            free line descriptors           =    |
      FreeLo-->|                                            |    |
               +--------------------------------------------+    |
               |                                            |    |
               =             other used lines               =    |
               |                                            |    |
               +--------------------------------------------+    |
               |             line #3 data                   |    |
               +--------------------------------------------+    |
               |  free line (embedded within used lines)    | <--+
               +--------------------------------------------+
               |             line #2 data                   |
               +--------------------------------------------+
               |             line #1 data                   |
      Origin-->+--------------------------------------------+
                              low address

*        the block of free lines is used when the editor needs
*        storage to handle the lines of a file.  initially the
*        size of the block is computed to handle 500 lines, or
*        for larger file the size of the file + 10%.  when the
*        block  is full, the editor  will create another block
*        (adding 100 lines), until all storage is used.
*
*        when another file  is edited,  the editor  will built
*        another block as described above.  if no more storage
*        is  available, the editor will try to put the file in
*        the free space of all the available blocks.  if it is
*        impossible, then the message 'file too large' will be
*        given.
*
*        when  a quit subcommand is issued the editor tries to
*        recombine free  lines  in  all  the  blocks to  avoid
*        storage  fragmentation.  however free lines which are
*        embedded  with  lines  of  other  files  are  chained
*        together in a free list.


















*/







#include <cmssys.h>
#include <wdefs.h>
#include <wglobal.h>
#include <weditor.h>
#include <wstore.h>

typedef struct _FreeStats {
	int freeLineCnt;
	int maxContigCnt;
	WStorBlok *maxContigBlok;
} FreeStats;

static int countFreeLines (WEditor *editor, FreeStats *results);
static int allocNewStorage (WEditor *editor, int lines);
static int allocInPieces (WEditor *editor, int lines);
static void initStorageBlock (WEditor *editor, void *origin, int length);

#define FREELOWE 0x0514
#define MAINHIGH 0x0510


/*
  * +-----------------------------------------------------------------+
  * |                                                                 |
  * |  Method: InitFileStorage (                                      |
  * |                             WEditor *editor,                    |
  * |                             int linecount                       |
  * |                          )                                      |
  * |                                                                 |
  * |  Initialize storage in preparation for loading a new            |
  * |  file into an Editor.  This involves making sure that           |
  * |  sufficient storage has been obtained from CMS.                 |
  * |                                                                 |
  * |  Returns: 0  - New storage block successfully added             |
  * |                (the "fastload" flag might also set              |
  * |                 in WEditor if there is contiguous               |
  * |                 storage lines to hold the whole file)           |
  * |                                                                 |
  * |           32 - Insufficient storage space was available         |
  * |                                                                 |
  * +-----------------------------------------------------------------+
*/
extern int wsfinit (WEditor *ed, int linecnt) {
	WGlobal       *glb = CMSGetPG();
	int            result = 0;
	Boolean        success = FALSE;
	int            rc, count, wanted;
	FreeStats      freestats;
	WLine         *tof, *eof;

/*
 	 The number of lines of file storage we need is
     the larger of the number of lines in the file
     plus 20% or the minimum of 100 lines.
     The result ends up in 'allocnt'.
*/
	count = linecnt + 2;
	if (count < MINLINESPERFILE) {
		wanted = MINLINESPERFILE;
	} else {
		wanted = count + (count * PCTFREELINES) / 100;
	}
/*
     At this point:

     wanted  = Ideal number of items requested + 20%
               or a minimum of 100
     count   = Actual number requested + 2 for tof/eof

     Calculate the number of free lines there are in existing
     file storage. This results in two values:
     -- Number of free lines in all allocated blocks
     -- Maximum number of contiguous lines in any block

     Compare the number needed from step 1 (wanted):
     -- First to the number of contiguous lines. This will
        result in finishing the new file initialization and
        passing a RC indicating the "fast read" option back
        to caller
     -- If the new file fits in the "loose" free lines (worst
        case), then just finish the new file initialization.
 */
	countFreeLines(ed, &freestats);

/*
     This main allocation loop will examine current storage
     allocations against the space "needed" to hold the new
     file.  If the current allocation can't fit the desired
     number of lines, then new storage will be allocated.
     There is also an attempt to have sufficient continuous
     space available so the file FASTLOAD option can be used.

     wanted  =  The desired number of lines. This starts out
                as requested count plus 20% (minimum = 100).
                Then if that doesn't fit, this amount will
                be reduced to see if less expansion space
                can be accommodated.
*/
	while (TRUE) {
	/*
	     If we can satisfy that we want in existing contiguous
	     space, then set the FASTLOAD flag and skip to just
	     initializing the TOF and EOF lines.
	*/
		if (wanted <= freestats.maxContigBlok) {
			ed->fFlag1 |= FASTLOAD;
			success = TRUE;
			break;
		}
    /*
         If sufficient non-contiguous space is already
         allocated, then use that.
    */
		if (wanted <<= freestats.freeLineCnt) {
			success = TRUE;
			break;
		}
	/*
         Try to allocate a new storage block for the
         "wanted" number of lines. If that fails,
         then try it again with a reduced "wanted"
         count as long as that is still enough to fit
         the actual file without any expansion amount.
    */
		rc = allocNewStorage(ed, wanted);
        if (0 == rc) {
    		ed->fFlag1 |= FASTLOAD;
			success = TRUE;
        	break;
        }
    /*
         Can't fit "wanted" into existing storage.
         Reduce the amount by 20% and retry with
         the smaller amount as long as that is still
         at least as big as the requested amount.
    */
        wanted -= (wanted * PCTFREELINES) / 100;
        if (wanted < count) {
        	break;
        }
	} /* end of while(TRUE) */

	if (!success) {
    /*
         So, using existing storage blocks or allocating a
         new block of contiguous storage is not possible.
         We are now must allocate new pieces of storage
         sufficient to allow the whole new file to be loaded.
    */
        wanted = count - freestats.freeLineCnt;
		rc = allocInPieces(ed, wanted);
		if (0 == rc) {
			success = TRUE;
		}
	}

/*
     If the allocations were all successful, then
     create and initialize the TOF and EOF lines.
     Otherwise, pass failure return back to caller.
*/
	if (success) {
    /*
         Allocate two lines for the Top-of-File and
         End-Of-File lines. THen link then together.
         The file's lines will be inserted between
         these as the file is read into storage
    */
        tof = GetStorageLine(ed);
        eof = GetStorageLine(ed);
        ed->tofLineDesc = tof;
        ed->currentLineDesc = tof;
        ed->currentLineData = tof->wlDataPtr;
        tof->wlFwdPtr = eof;
        eof->wlFwdPtr = tof;
        tof->wlBakPtr = eof;
        eof->wlBakPtr = tof;

        result = 0;

	} else {
		result = 32;
	}

    return result;
}


/*
  * +-----------------------------------------------------------------+
  * |                                                                 |
  * |  Method: GetStorageLine (                                       |
  * |                            WEditor *editor,                     |
  * |                            WLine   *after                       |
  * |                         )                                       |
  * |                                                                 |
  * |  Allocate a single line of file storage, initialize it,         |
  * |  and, optionally, add it into the existing linked list          |
  * |  of file lines                                                  |
  * |                                                                 |
  * |  Returns: WLine* : pointer to the newly allocated               |
  * |                    storage line or NULL if no line              |
  * |                    could be allocated                           |
  * |                                                                 |
  * +-----------------------------------------------------------------+
*/
extern WLine *wsalloc (WEditor *ed, WLine *after) {
	WGlobal       *glb = CMSGetPG();
	WLine         *result = NULL;

	WStorBlok     *stg;
	WLine         *line, *prevline;
	Boolean        success = FALSE;
	int            lenPerLine, freesize, rc;
	Byte          *newData;

/*
     1. Take the first eligible fragment from a
        storage block that has the same width lines
*/
	for (stg = glb->fileStoreAnchor; stg != NULL && result == NULL; stg = stg->wsbFwdPtr) {
		if (stg->wsbLineSz == ed->lineWidth) {
			prevline = (WLine *)&(stg->wsbFrags);
			for (line = stg->wsbFrags; line != NULL; line = line->wlFwdPtr) {
				if ((line->wlFlag2 & WLUSERDEL) == WLUSERDEL) {
					result = line;
					break;
				}
				prevline = line;
			}
		}
	}

/*
     If found, remove the fragment from the list
*/
	if (result != NULL) {
		prevline->wlFwdPtr = result->wlFwdPtr;
		newData = result->wlDataPtr;

	} else {
		lenPerLine = ed->lineWidth + sizeof(WLine);
/*
     2. Loop back thru the storage blocks looking for one
        with the right line width that has some space
*/
		for (stg = glb->fileStoreAnchor; stg != NULL; stg = stg->wsbFwdPtr) {
			if (stg->wsbLineSz == ed->lineWidth) {
				freesize = stg->wsbFreeHi - stg->wsbFreeLo;
				if (freesize >= lenPerLine) {
					result = stg->wsbFreeHi;
					newData = stg->wsbFreeLo - ed->lineWidth;

					stg->wsbFreeHi -= sizeof(WLine);
					stg->wsbFreeLo += ed->lineWidth;
					break;
				}
			}
		}
	}
/*
     3. If still no line available, need to allocate a new
        storage block. The new block will be large enough
        for 1/8 of the current number of file lines. If that
        can't be allocated, reduce the amount by half and retry
*/
	if (NULL == result) {
		freesize = ed->lineCount >> 3;
		if (freesize < EXPANDLINECNT) {
			freesize = EXPANDLINECNT;
		}
		while (freesize > 0 && NULL == success) {
			rc = allocNewStorage(ed, freesize);
	        if (0 == rc) {
	        	stg = glb->fileStoreAnchor;
				result = stg->wsbFreeHi;
				newData = stg->wsbFreeLo - ed->lineWidth;

				stg->wsbFreeHi -= sizeof(WLine);
				stg->wsbFreeLo += ed->lineWidth;
				break;
	        } else {
	        	freesize >>= 1;
	        }
		}
	}
/*
     If we were successful, the new line needs to be initialized
     and hooked up to its line data area. If the caller asked for
     is, then the new line is added to the file's line list.
*/
	if (success) {
		memset(result, '\0', sizeof(WLine));
		memset(newData, '\0', ed->lineWidth);

		result->wlDataPtr = newData;
		result->wlFlag1 |= WLINSERT + WLREDISP;
		result->wlFlag2 = WLACTIVE;
		result->wlSelect = ed->selectLvl1;

		if (after != NULL) {
			line = after->wlFwdPtr;
			after->wlFwdPtr = result;
			result->wlBakPtr = after;
			line->wlBakPtr = result;
			result->wlFwdPtr = line;
		}
	}

	return result;
}


/*
  * +-----------------------------------------------------------------+
  * |                                                                 |
  * |  Method: GetStorageBlock (                                      |
  * |                             WEditor   *editor,                  |
  * |                             int        linecnt,                 |
  * |                             WLine     *after,                   |
  * |                             WLineBlok *result                   |
  * |                          )                                      |
  * |                                                                 |
  * |  Allocate a block of lines from the contiguous free lines       |
  * |  section of an existing storage block.  Initialize the new      |
  * |  line descriptors and line data areas. Link the new line        |
  * |  descriptors together and, optionally, insert the new           |
  * |  block of descriptors into the existing file line list.         |
  * |                                                                 |
  * |  If the requested number of free lines is not available in      |
  * |  a contiguous block, then the next largest contiguous set       |
  * |  of lines will be allocated.  The WLineBlok results will        |
  * |  reflect the actual number of lines allocated.                  |
  * |                                                                 |
  * |  Returns: the number of lines allocated or 0 if no contiguous   |
  * |           space of the correct width is available.              |
  * |                                                                 |
  * |           The WlineBlok results structure is completed          |
  * |           with information describing the allocates lines       |
  * |                                                                 |
  * +-----------------------------------------------------------------+
*/
extern int *wsgetblk (WEditor *ed, int linecnt,
		              WLine *after, WLineBlok *results) {
	WGlobal       *glb = CMSGetPG();
	WStorBlok     *stg, *maxstg, *target;
	WLine         *line, *prevline;
	Byte          *data;
	int            lenPerLine, needed;
	int            freesize, maxsize;
	int            count, i;

/*
     Initialize the results structure
*/
	results->lineCount = 0;
	results->firstLine = results->lastLine = NULL;
	results->dataOrg = NULL;
	results->dataLen = 0;

/*
     First try to satisfy the whole request from
     the free space in existing storage blocks
*/
	lenPerLine = ed->lineWidth + sizeof(WLine);
	needed = lenPerLine * linecnt;
	maxsize = 0;
	target = NULL;

	for (stg = glb->fileStoreAnchor; stg != NULL; stg = stg->wsbFwdPtr) {
		if (stg->wsbLineSz == ed->lineWidth) {
			freesize = stg->wsbFreeHi - stg->wsbFreeLo;
			if (freesize >= needed) {
				target = stg;
				break;
			}
			if (freesize > maxsize) {
				freesize = maxsize;
				maxstg = stg;
			}
		}
	}
/*
     If the whole request can't be satisfied, then just
     allocate the largest available contiguous space
*/
	if (NULL == target && maxstg != NULL) {
		target = maxstg;
	}

/*
     Initialize and link the new line descriptors
*/
	if (target != NULL) {
		freesize = stg->wsbFreeHi - stg->wsbFreeLo;
		count = freesize / lenPerLine;
		results->lineCount = count;

		line = target->wsbFreeHi;
		results->firstLine = line;
		prevline = NULL;

		data = target->wsbFreeLo;
		results->dataOrg = data;
		results->dataLen = count * ed->lineWidth;

		for (i = 0; i < count; i++) {
			memset(line, '\0', sizeof(WLine));
			memset(data, '\0', ed->lineWidth);

			line->wlDataPtr = data;
			line->wlFlag1 |= WLINSERT + WLREDISP;
			line->wlFlag2 = WLACTIVE;
			line->wlSelect = ed->selectLvl1;

			if (prevline != NULL) {
				prevline->wlFwdPtr = line;
				line->wlBakPtr = prevline;
			}

			results->lastLine = line;
			prevline = line;

			/* descriptors go high to low */
			line -= sizeof(WLine);
			target->wsbFreeHi = line;

			/* data goes low to high */
			data += ed->lineWidth;
			target->wsbFreeLo = data;
		}

/*
     Then either link the new block into a ring or
     insert the block into an existing line list
*/
		if (after != NULL) {
			line = after->wlFwdPtr;
			/* insert between 'after' and 'line' */
			after->wlFwdPtr = results->firstLine;
			results->firstLine->wlBakPtr = after;

			line->wlBakPtr = results->lastLine;
			results->lastLine->wlFwdPtr = line;
		} else {
			/* like Cerberus, head<->tail */
			results->firstLine->wlBakPtr = results->lastLine;
			results->lastLine->wlFwdPtr = results->firstLine;
		}
	}
	return results->lineCount;
}


/*
  * +-----------------------------------------------------------------+
  * |                                                                 |
  * |  Method: ReleaseStorageLine (                                   |
  * |                               WEditor *editor,                  |
  * |                               WLine   *line                     |
  * |                               Boolean  userdel                  |
  * |                             )                                   |
  * |                                                                 |
  * |  Allocate a single line of file storage, initialize it,         |
  * |  and, optionally, add it into the existing linked list          |
  * |  of file lines                                                  |
  * |                                                                 |
  * |  Returns: WLine* : pointer to the newly allocated               |
  * |                    storage line or NULL if no line              |
  * |                    could be allocated                           |
  * |                                                                 |
  * +-----------------------------------------------------------------+
*/
extern int  wsfree (WEditor *ed, WLine *line, Boolean userdel) {
	WGlobal       *glb = CMSGetPG();
	WStorBlok     *stg;
	Byte          *data;
	int            result;

/*
     First, locate the storage block that contains
     the line to be released.
*/
	for (stg = glb->fileStoreAnchor; stg != NULL; stg = stg->wsbFwdPtr) {
    /*
         The line descriptor must be between the address
         of the block header and the FreeHi lower limit
         of line descriptors in this block
    */
		if (line > stg->wsbFreeHi && line < stg) {
			break;
		}
	}

/*
    Mark this line as "deleted" and either place it on the
    fragment list or put it back in the free line block
    if this is the lowest descriptor in the block
*/
	if (stg != NULL) {
	/*
		 We must first remove this line from the list
		 of lines
	*/
		if (line->wlFwdPtr != NULL && line->wlBakPtr != NULL
         && line->wlFwdPtr != line->wlBakPtr) {
			line->wlBakPtr->wlFwdPtr = line->wlFwdPtr;
			line->wlFwdPtr->wlBakPtr = line->wlBakPtr;
			/* link to self */
			line->wlFwdPtr = line->wlBakPtr = line;
		}
	/*
		 Then it is safe to change the line's state
	*/
		line->wlFlag2 &= ~WLSTATE;  /* clear prior state   */
		line->wlFlag2 |= WLDELETED; /* new state = deleted */
		if (userdel) {
			line->wlFlag2 |= WLUSERDEL; /* save for RECOVER */
		}

    /*
	     Put this line back in the free line block if
	     the descriptor and line data are adjacent to
	     the existing free line block
	*/
		data = line->wlDataPtr;
		if (stg->wsbFreeHi == (line - sizeof(WLine))
         && stg->wsbFreeLo == (data + ed->lineWidth)) {

			stg->wsbFreeHi = line;
			stg->wsbFreeLo = data;

		} else {
    /*
	     Otherwise, put the deleted line on the
	     list of reusable single lines (fragments)
	     in LIFO order.
	*/
			line->wlFwdPtr = stg->wsbFrags;
			stg->wsbFrags = line;

		}

		result = 0;

	} else {

		result = 24;
	}
	return result;
}


/*
  * +-----------------------------------------------------------------+
  * |                                                                 |
  * |  Method: countFreeLines (                                       |
  * |                            WEditor editor,                      |
  * |                            FreeStats *results                   |
  * |                         )                                       |
  * |                                                                 |
  * |  Count the number of free file lines of the right size          |
  * |  in already allocated storage blocks                            |
  * |                                                                 |
  * |  Returns: Total free line count along with:                     |
  * |             results.freeLineCnt = total free line count         |
  * |             results.maxContigCnt = largest continuous           |
  * |             block of free lines.                                |
  * |                                                                 |
  * +-----------------------------------------------------------------+
*/
static int countFreeLines (WEditor *ed, FreeStats *results) {
	WGlobal       *glb = CMSGetPG();
	WStorBlok     *stg;
	WLine         *frag;
	int            lenPerLine, ctr;

	memset(results, '\0', sizeof(FreeStats));

	lenPerLine = ed->lineWidth + sizeof(WLine);

	for (stg = glb->fileStoreAnchor; stg != NULL; stg = stg->wsbFwdPtr) {
		if (stg->wsbLineSz == ed->lineWidth) {

			/* first count fragments */
			for (ctr = 0, frag = stg->wsbFrags; frag != NULL; ctr++, frag = frag->wlFwdPtr);
			results->freeLineCnt += ctr;

			/* then check contiguous space */
			ctr = (stg->wsbFreeHi - stg->wsbFreeLo) / lenPerLine;
			if (ctr > 0) {
				results->freeLineCnt += ctr;
				if (ctr > results->maxContigCnt) {
					results->maxContigCnt = ctr;
					results->maxContigBlok = stg;
				}
			}
		}
	}
    return results->freeLineCnt;
}


/*
  * +-----------------------------------------------------------------+
  * |                                                                 |
  * |  Method: allocNewStorage (                                      |
  * |                            WEditor editor,                      |
  * |                            int linecount                        |
  * |                          )                                      |
  * |                                                                 |
  * |  Build a new File Line Storage Block                            |
  * |                                                                 |
  * |  Returns: 0  - New storage block successfully added             |
  * |           24 - Requested amount exceeds maximum allowed         |
  * |           32 - No storage is available                          |
  * |                                                                 |
  * +-----------------------------------------------------------------+
*/
static int allocNewStorage (WEditor *ed, int linecnt) {
	void          *alloc;
	int            needed, maxsize;

	/*
	     Calculate the space required for the
	     requested number of lines:

	     #lines * (WIDTH + L'WLine) + L'Header
	*/
	needed = (linecnt * (ed->lineWidth + sizeof(WLine))) + sizeof(WStorBlok);

	/*
	     Calculate the max allowed (90% of AREA=HIGH free space)

	     (FREELOWE - MAINHIGH) * 90%
	*/
	maxsize = CMSGetNUCON(FREELOWE) - CMSGetNUCON(MAINHIGH);
	maxsize -= (maxsize * MINPCTFREELEFT) / 100;

	if (needed <= maxsize) {
		/*
		     Try to allocate the new Storage BLock using
		     the requested size;
		*/
		alloc = CMSmemoryAlloc(needed, CMS_USER);
		if (alloc != NULL) {
			/*
			     Initialize the new Storage Block
			*/
			initStorageBlock(ed, alloc, needed);
			return 0;

		} else {
			/*
			     No more storage is available
			*/
			return 32;
		}
	} else {
		/*
		     Requested amount of storage exceeds max allowed
		*/
		return 24;
	}
}


/*
  * +-----------------------------------------------------------------+
  * |                                                                 |
  * |  Method: allocInPieces (                                        |
  * |                          WEditor editor,                        |
  * |                          int linecount                          |
  * |                        )                                        |
  * |                                                                 |
  * |  Get all the storage needed to load the file.                   |
  * |  (Storage will likely to be fragmented across                   |
  * |  multiple storage blocks)                                       |
  * |                                                                 |
  * |  Returns: 0  - New storage block successfully added             |
  * |           32 - Insufficient storage space was available         |
  * |                                                                 |
  * +-----------------------------------------------------------------+
*/
static int allocInPieces (WEditor *ed, int linecnt) {
	WGlobal       *glb = CMSGetPG();
	WStorBlok     *saveAnchor = glb->fileStoreAnchor;
	Boolean        fragErr = FALSE;
	WStorBlok     *stg, *nxtstg;
	int            lenPerLine, minAllocBytes, tryBytes;
	int            needed, allocLnCnt, allocBytes;
	CMSmem         memAlloc;

	/*
	     Calculate the total space to be allocated
	     for a single file line:
         (WIDTH + L'WLine)
	*/
	lenPerLine = ed->lineWidth + sizeof(WLine);
	minAllocBytes = lenPerLine + sizeof(WStorBlok);

	/*
         Top of the loop to allocate as many storage
         fragments as it takes to hold the whole file
    */
	needed = linecnt;
    while (!fragErr && needed > 0) {
    /*
         1. Calculate the number of dwords still needed
            and attempt to allocate a new storage fragment
    */
    	tryBytes = (needed * lenPerLine) + sizeof(WStorBlok);

    	memAlloc = CMSmemoryAllocV(tryBytes, minAllocBytes, CMS_USER);
    	if (0 = memAlloc.memSize) {
    		fragErr = TRUE;

    	} else {
    /*
         2. Figure out how many file lines can fit in
            the newly allocated block:

            #lines = (size - L'WStorBlok) / lenPerLine
            #bytes = (#lines * lenPerLine) + L'WStorBlok
    */
    		allocLnCnt = (memAlloc.memSize - sizeof(WStorBlok)) / lenPerLine;
    		allocBytes = allocLnCnt * lenPerLine + sizeof(WStorBlok);
    /*
         3. Initialize the new file line storage block
    */
    		initStorageBlock(ed, memAlloc.memAddr, allocBytes);
    /*
         4. Reduce the line count by the number just allocated
            and loop back to try to get the rest
    */
    		needed -= allocLnCnt;
    	}
    }

    if (fragErr) {
    /*
         ERROR: insufficient storage exists to allocate

            All storage fragments allocated in this call
            must now be returned back to CMS so storage
            might be available for the user to edit a
            different, smaller file
    */
        stg = glb->fileStoreAnchor;
        while (stg != saveAnchor) {
        	nxtstg = glb->fileStoreAnchor = stg->wsbFwdPtr;
            CMSmemoryFree(stg);
            stg = nxtstg;
        }
    	return 32;
    }

    /*
         Success!! let caller know
    */
    return 0;
}


static void initStorageBlock (WEditor *ed, void *origin, int length) {
	WGlobal       *glb = CMSGetPG();
	WStorBlok     *stg = origin + length - sizeof(WStorBlok);

	memset(stg, '\0', sizeof(WStorBlok));

	stg->wsbOrigin = origin;
	stg->wsbBlkLen = length;
	stg->wsbLineSz = ed->lineWidth;
	stg->wsbFreeLo = origin;
	stg->wsbFreeHi = stg;
	/*
	     Puch new block onto the list of blocks
	*/
	stg->wsbFwdPtr = glb->fileStoreAnchor;
	glb->fileStoreAnchor = stg;
}
