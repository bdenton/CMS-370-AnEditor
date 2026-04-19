/*
 * wstore.h
 *
 *  AnEditor: Definitions and Interfaces to manage file storage
 *
 *  Created on: Apr 10, 2026
 *      Author: WilliamDenton
 *
 *  File Line storage is allocated in blocks. Each File Line is
 *  stored in a fixed size space equal to the file's WIDTH and
 *  has an associated File Line  Descriptor. Each Storage Block
 *  is organized as follows:
 *
 *  High Address:
 *          +--------------+-----------------------
 *          | ->Next Blok  |  rest or header
 *          +--------------+-----------------------
 *          |  Line Descriptor #1
 *          +--------------------------------------
 *          |  Line Descriptor #2
 *          +--------------------------------------
 *          |  . . .
 *          +--------------------------------------
 *          |  Line Descriptor #n
 *          +--------------------------------------
 *          :
 *          :  Free Space
 *          :
 *          +--------------------------------------
 *          |  Line data #n
 *          +--------------------------------------
 *          |  . . .
 *          +--------------------------------------
 *          |  Line data #2
 *          +--------------------------------------
 *          |  Line data #1
 *          +--------------------------------------
 *  Low Address:
 *
 *  Line Descriptors are allocated starting just after the Header
 *  and working downward toward the block's origin address
 *
 *  Line data is allocated starting at the block's origin address
 *  and working upward.
 *
 *  The block is full when the size of the Free Space is less than
 *  the sizes of a Line Descriptor and the file's data WIDTH.
 *
 */

#if !defined(WSTORE_H_)
#define WSTORE_H_

#include <wdefs.h>


/*********************************************************************/
/*                                                                   */
/*    WStgBlok  -  File Line Storage Block                           */
/*                                                                   */
/*********************************************************************/

struct _WStorBlok {            /* File Line Storage BLock Header     */

    WStorBlok     *wsbFwdPtr;  /*  +0 Storage Block forward pointer  */
    size_t         wsbBlkLen;  /*  +4 Storage Block length (bytes)   */
    void          *wsbOrigin;  /*  +8 Storage Block origin address   */
    void          *wsbFreeLo;  /*  +C Available space start          */
    void          *wsbFreeHi;  /* +10 Available space end            */
    WLine         *wsbFrags;   /* +14 Fragment list anchor           */
    size_t         wsbLineSz;  /* +18 Storage Block element size     */

};


int wsfinit (WEditor *editor, int linect);
#define InitFileStorage (ed, ct) wsinit((ed), (ct))

WLine *wsalloc (WEditor *editor, WLine *after);
#define GetStorageLine(ed, wln) wsalloc((ed), (wln))

int wsgetblk (WEditor *editor, int count, WLine *after, WLineBlok *results);
#define GetStorageBlock(ed, ct, wln, res) wsgetblk((ed), (ct), (wln), (res))

int wsfree (WEditor *editor, WLine *line, Boolean byuser);
#define ReleaseStorageLine(ed, wln, by) wsfree((ed), (wln), (by))

int wsrelblk (WEditor *editor, WLineBlok *block, Boolean byuser);
#define ReleaseStorageBlock(ed, blk, by) wsrelblk((ed), (blk), (by))

#endif /* WSTORE_H_ */
