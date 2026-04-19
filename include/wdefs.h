/*
 * wdefs.h
 *
 *  Created on: Mar 6, 2026
 *      Author: WilliamDenton
 */

#if !defined(WDEFS_H_)
#define WDEFS_H_

#include <stddef.h>

/* ------------------------------------------------------------------*/
/*   Commonly used definitions and limits                            */
/* ------------------------------------------------------------------*/

#define MAXSTRLEN 256
#define MAXARGS 8

/*      Constants used in storage management     */
#define MINLINESPERFILE 100      /* Minimum number of lines per file */
#define PCTFREELINES 20     /* Pct extra free lines for larger files */
#define MINPCTFREELEFT 10    /* Max alloc size = FREELOWE - MAINHIGH */
#define EXPANDLINECNT 100        /* Default storage expansion amount */




/* ------------------------------------------------------------------*/
/*   Common type definitions used throughout the editor              */
/* ------------------------------------------------------------------*/

typedef unsigned char Boolean;
#define FALSE ((Boolean)0)
#define TRUE ((Boolean)1)

typedef unsigned char      Byte;
typedef unsigned int       Word;
typedef unsigned long long Dword;

typedef struct _String {
	short len;
	char  value[MAXSTRLEN+1];
} String;

/*
 *  These are the major data structures for An Editor:
 *  -- WGlobal : everything common to all files in the ring
 *  -- WEditor : root structure for each file in the ring
 *  -- WView   : controls for each logical display
 */
typedef struct _WGlobal WGlobal;
typedef struct _WEditor WEditor;
typedef struct _WView   WView;

/*  Window management structure */
typedef struct _WScreen WScreen;

/*  File Line Storage Descriptor */
typedef struct _WFile WFile;

/*  File Line Storage Block */
typedef struct _WStorBlok WStorBlok;

#define DWORDS(val) (((val) + 7) >> 3)

#endif /* WDEFS_H_ */
