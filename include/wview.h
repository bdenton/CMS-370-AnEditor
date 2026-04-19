/*
 * wview.h
 *
 *  Created on: Mar 6, 2026
 *      Author: WilliamDenton
 */

#if !defined(WVIEW_H_)
#define WVIEW_H_

#include <wdefs.h>
#include <weditor.h>

typedef struct _VuLine VuLine;

struct _WView {
	WView     *nextView;
	WEditor   *editor;

	/* --------------------------------------------------------------*/
	/*   Logical screen geometry                                     */
	/* --------------------------------------------------------------*/
	int            viewSize;      /* total size in bytes             */
	short          rows, cols;    /* number of rows/columns in view  */
	short          tlrow, tlcol;  /* top-left coordinates            */
	short          brrow, brcol;  /* bottom-right coordinates        */
	short          linecnt;       /* number of file lines in View    */

	                              /* These are relative line#s       */
	short          curline;       /*   Current line line#            */
	short          midline;       /*   Middle line#                  */
	short          scaleline;     /*   Scale line#                   */
	short          tabsline;      /*   Tabs line#                    */
	short          cmdline;       /*   Input area line#              */
	short          msgline1;      /*   First message line#           */
	short          msgline2;      /*   Last message line#            */

	VuLine         vulines[0];    /* followed by 'rows' VuLines      */
};

struct  _VuLine {
	WLine         *fileLine;      /* -> associated file line         */
	char          *iBufPtr;       /* -> line in image buffer         */
	short          iBufLen;       /* line length in image buffer     */
	short          lineNo;        /* file line number                */
	short          psRow;         /* physical origin: row            */
	short          psCol;         /*                  column         */
	short          pfxRow;        /* prefix origin: row              */
	short          pfxCol;        /*                column           */
	char           color;         /* extended attrs: FG color        */
	char           bgcolor;       /*                 BG color        */
	char           hilite;        /*                 hilighting      */
	char           pss;           /*                 PSS             */
	                              /* Flags: (bit fields are not      */
	                              /* being used here because GCC     */
	                              /* emits aweful code for i370)     */
	Boolean        protected;     /*   protect line                  */
	Boolean        noprefix;      /*   bypass prefix                 */
	Boolean        isreserved;    /*   line is reserved              */
	Boolean		   hasarrow;      /*   line preceesed by arrow       */
	Boolean		   ishigh;        /*   is highlighted                */
	Boolean		   ismask;        /*   is the MASK line              */
	Boolean		   istabset;      /*   is the TABSET line            */
	Boolean		   istof;         /*   is the TOF/TOR line           */
	Boolean		   iseof;         /*   is the EOF/EOR line           */
	Boolean		   isshadow;      /*   is a shadow line              */
	Boolean		   wraped;        /*   line wraps to next line       */
	Boolean		   nullson;       /*   NULLS ON for this field       */
	Boolean		   reset;         /*   line is to be reset           */
	Boolean		   changed;       /*   line has changed              */

};


#endif /* WVIEW_H_ */
