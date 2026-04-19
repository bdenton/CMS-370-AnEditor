/*
 * weditor.h
 *
 *  Created on: Mar 6, 2026
 *      Author: WilliamDenton
 */

#if !defined(WEDITOR_H_)
#define WEDITOR_H_

typedef struct _WLine WLine;
typedef struct _WLineBlok WLineBlok;
typedef struct _WLineName WLineName;
typedef struct _WLnPrefix WLnPrefix;

struct _WEditor {
	WEditor    *next;
	WEditor    *prev;
	char                fname[9];
	char                ftype[9];
	char                fmode[3];
	char                ofname[9];
	char                oftype[9];
	char                ofmode[3];

	unsigned int
			updmode : 1,
			usectl  : 1,
			seq8    : 1,
			merge   :1
		;
	char            ctlfname[9];
	char            sidcode[9];
	char            untilopt[9];

	int lineWidth;
	int lineCount;

	Byte fFlag1;
#define FPACKED 0x80
#define FASTLOAD 0x40
	Byte selectLvl1, selectLvl2;

	WLine     *currentLineDesc;
	WLine     *tofLineDesc;
	Byte      *currentLineData;
};


struct _WLine {
	WLine         *wlFwdPtr;   /*  +0 Forward pointer                */
	WLine         *wlBakPtr;   /*  +4 Backward pointer               */
	Byte          *wlDataPtr;  /*  +8 Line data address              */
	WLineName     *wlNames;    /*  +C List of line names             */
	WLnPrefix     *wlPending;  /* +10 List of pending prefix commands*/
	Byte           wlCsrPrty;  /* +14 Cursor priority level          */
	Byte           wlSelect;   /* +15 Selection level                */
	Byte           wlFlag1;    /* +16 Line status                    */
#define WLINSERT   0x80        /*     X....... line inserted         */
#define WLUPDATED  0x40        /*     .X...... line changed          */
#define WLNEXTDEL  0x20        /*     ..X..... Followed by deleted   */
#define WLCURRENT  0x10        /*     ...X.... curline after profile */
#define WLCURSOR   0x08        /*     ....X... set cursor this line  */
#define WLEXTEND   0x04        /*     .....X.. line s/b extended     */
#define WLBYPRFX   0x02        /*     ......X. inserted by prfx cmd  */
#define WLREDISP   0x01        /*     .......X line to be displayed  */
	Byte           wlFlag2;    /* +17 More line status flags         */
#define WLSTATE    0xE0        /*     XXX..... Descriptor status     */
#define WLACTIVE   0x80        /*     X....... -- active descriptor  */
#define WLDELETED  0x40        /*     .X...... -- deleted line       */
#define WLUSERDEL  0x60        /*     .XX..... -- deleted by user    */
};

struct _WLineBlok {
	int            lineCount;
	WLine         *firstLine;
	WLine         *lastLine;
	Byte          *dataOrg;
	size_t         dataLen;
};

#endif /* WEDITOR_H_ */
