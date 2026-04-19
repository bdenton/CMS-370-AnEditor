/*
 * wgrfio.h
 *
 *  AnEditor: Definitions and Interfaces to Low-Level Display
 *            Console I/O Methods in WGRFIO ASSEMBLE
 *
 *  Created on: Mar 6, 2026
 *      Author: WilliamDenton
 */

#if !defined(WGRFIO_H_)
#define WGRFIO_H_

#include <wdefs.h>

typedef struct _HWINDC HWINDC;
typedef struct _HWINRB HWINRB;

/*********************************************************************/
/*                                                                   */
/*    HWINDC  -  Full-Screen Window Manager Device Characteristics   */
/*                                                                   */
/*********************************************************************/

struct _HWINDC {               /* Full-Screen Device Characteristics */
	short          height;     /*  +0 Screen height (# rows)         */
	short          width;      /*  +2 Screen width (# columns)       */
	short          consaddr;   /*  +4 console virtual address        */

	Byte           constype;   /*  +6 Console device type            */
#define CONS3270   0x70        /*       3270 class display           */
#define CONSTTY    0x33        /*       TTY-class device (e.g. KSR33)*/
#define CONS2741   0x41        /*       2741 haradcopy device        */
#define CONS3215   0x15        /*       3210/3215 console            */
#define CONSDISC   0xDC	       /*       No physical device           */
#define CONSUNKN   0x00        /*       Unknown device type          */

    Byte           features;   /*  +7 Display device features        */
#define HAS_COLOR  0x80        /*     X....... Color                 */
#define HAS_XHIGH  0x40        /*     .X...... Extended highlight    */
#define HAS_PSS    0x20        /*     ..X..... Programmed Symbol Sets*/
#define HAS_BGCOL  0x10        /*     ...X.... Background color      */
#define HAS_TRANS  0x08        /*     ....X... Transparency          */
#define HAS_FLDOUT 0x04        /*     .....X.. Field Outlining       */
#define HAS_14BIT  0x01        /*     .......X 14-bit buffer addrs   */

	Byte           setopts;    /*  +8 SET command options            */
#define LINEDIT    0x80        /*     X....... LINEDIT ON            */
#define EMSGCODE   0x40        /*     .X...... EMSG CODE             */
#define EMSGTEXT   0x20        /*     ..X..... EMSG TEXT             */
#define EMSGON     0x60        /*     .XX..... EMSG ON               */

    Byte           termopts1;  /*  +9 TERMINAL command options       */
#define ATTN       0x80        /*     X....... ATTN on               */
#define APL        0x40        /*     .X...... APL on                */
#define TEXT       0x20        /*     ..X..... TEXT on               */
#define HILITE     0x10        /*     ...X.... HILIGHT on            */
#define SCRNSAVE   0x08        /*     ....X... SCRNSAVE on           */
#define AUTOCR     0x04        /*     .....X.. AUTOCR on             */
#define HOLDING    0x02        /*     ......X. HOLDING on            */
#define TIMESTMP   0x01        /*     .......X TIMESTAMP on          */
    Byte           termopts2;  /*  +A More TERMINAL command options  */
#define MODECP     0x80        /*     X....... MODE CP               */
#define CONMODE70  0x40        /*     .X...... CONMODE 3270          */
#define GUESTCTL   0x20        /*     ..X..... BREAKIN GUESTCTL      */

	Byte           brkkey;     /*  +B Terminal Brkkey (AID code)     */
	char           linend;     /*  +C Terminal Linend                */
	char           linedel;    /*  +D Terminal Linedel               */
	char           chardel;    /*  +E Terminal Chardel               */
	char           escape;     /*  +F Terminal Escape                */
	char           tabchar;    /* +10 Terminal Tabchar               */
	Byte           rdevtmcd;   /* +11 RDEVTMCD                       */
	short          linesize;   /* +12 Terminal Linesize              */
	short          more1;      /* +14 Terminal More NN mm            */
	short          more2;      /* +16 Terminal More nn MM            */

	union {
		Word       vdevinfo;   /* +18 Virtual Device CP information  */
	  struct {
		Byte       vdevtypc;   /* +18   VDEVTYPC                     */
	    Byte       vdevtype;   /* +19   VDEVTYPE                     */
	    Byte       vdevstat;   /* +1A   VDEVSTAT                     */
	    Byte       vdevflag;   /* +1B   VDEVFLAG                     */
	  };
	};
	union {
		Word       rdevinfo;   /* +1C Real Device CP information     */
	  struct {
		Byte       rdevtypc;   /* +1C   RDEVTYPC                     */
	    Byte       rdevtype;   /* +1D   RDEVTYPE                     */
	    Byte       rdevmdl;    /* +1E   RDEVMDL                      */
	    Byte       rdevllen;   /* +1F   RDEVLLEN                     */
	  };
	};
};

/* Interesting values for RDEVTYPC/RDEVTYPE & VDEVTYPC/VDEVTYPE      */
#define CLASTERM   0x80        /* Terminal Device Class              */
#define TYPTTY     0x20        /*    Teletype terminal               */
#define TYP2741    0x18        /*    2741 communications terminal    */
#define TYP3215    0x00        /*    3210/3215/1052 console          */
#define CLASGRAF   0x40        /* Graphics Device Class              */
#define TYP3277    0x04        /*    3277 display station            */
#define TYP3278    0x01        /*    3278 display console            */


/*********************************************************************/
/*                                                                   */
/*       HWINRB  -  Full-Screen WindoW Manager Request Block         */
/*                                                                   */
/*********************************************************************/

struct _HWINRB {               /* WindoW Manager Request Block       */
    HWINRB	      *nextRB;     /*  +0 --> Next RB                    */

    Byte           rbFunc;     /*  +4 Request Function:              */
#define RBSTATUS   0           /*     -- Get status                  */
#define	RBCONFIG   1           /*     -- Get configuration           */
#define	RBINIT     2           /*     -- Initialize                  */
#define	RBTERM     3           /*     -- Terminate                   */
	                           /*     Low-level I/O                  */
#define RBWRITE    4           /*     -- Raw write                   */
#define RBREAD     5           /*     -- Raw read                    */
	                           /*     Field-level management         */
#define RBFIELD    6           /*     -- Queue field for output      */
#define RBCURSOR   7           /*     -- Set cursor                  */
#define RBTRANS    8           /*     -- Transact                    */
#define RBNEXTF    9           /*     -- Get next field read         */

    Byte           rbFlag1;    /*  +5 Modifiers to function:         */
	                           /*     for WRITE & 1st FIELD          */
#define RBEW       0x80        /*     X....... Erase-Write           */
#define RBEWA      0xC0        /*     XX...... Erase-Write-Alt       */
	                           /*     for WRITE & TRANSact           */
#define RBTAKPA1   0x20        /*     ..X..... Appl control of PA1   */
#define RBCLRSCR   0x10        /*     ...X.... Clear screen first    */
#define RBCLR2CP   0x18        /*     ...XX... Clear to CP format    */
	                           /*     for READ                       */
#define RBRDBUF    0x80        /*     X....... Full read-buffer      */
#define RBNOWAIT   0x40        /*     .X...... Do not wait for ATTN  */
	                           /*     for TRANSact                   */
#define RBRESET    0x04        /*     .....X.. Reset MDTs & q'd inpt */
#define RBUNLOCK   0x02        /*     ......X. Unlock the keyboard   */
#define RBALARM    0x01        /*     .......X Sound alarm           */

    short          rbRetCode;  /*  +6 Return code                    */
	Word           rbRetVal;   /*  +8 Return value/addr/etc          */

	/* +------------------------------------*/
	/* |     Buffer controls                */
	/* +------------------------------------*/

    Byte          *rbOutBuf;   /*  +C Output buffer                  */
    short          rbOutBufSz; /* +10 Output buffer size             */
    short          rbOutLen;   /* +12 Output data length             */
    Byte          *rbInBuf;    /* +14 Input buffer                   */
    short          rbInBufSz;  /* +18 Input buffer size              */
    short          rbReadLen;  /* +1A Input data length              */

	/* +------------------------------------*/
	/* |     Field-level controls           */
	/* +------------------------------------*/

    short          rbBufAddr;  /* +1C Field data buffer address      */
    short          rbDataLen;  /* +1E Field data length              */
    Byte          *rbDataPtr;  /* +20 Field data address             */
                               /* Attributes:                        */
    Byte           rbFldAttr;  /* +24 Field attribute                */
    Byte           rbColor;    /* +25 Color                          */
    Byte           rbExtHi;    /* +26 Extended Hilighting            */
    Byte           rbPSS;      /* +27 Programmed Symbol Set          */
    Byte           rbBgColor;  /* +28 Background color               */
    Byte           rbTransp;   /* +29 Transparency                   */
    Byte           rbOutline;  /* +2A Field outlining                */
    Byte           rbValidate; /* +2B Field validation               */


	union {                    /* +10  Content based on function     */
	WRBMINLN EQU   *-&L               Basic HWINRB length
	         SPACE 1
	* +-----------------------------------------
	* |      Raw Write Functions
	* +-----------------------------------------
	         ORG   RBARGS
	RBRDATAD DS    A             +10  Address of output data
	RBRDATAL DS    H             +14  Length of output data
	WRBRAWWL EQU   *-&L               Length of Raw Write function
	         SPACE 1
	* +-----------------------------------------
	* |      Raw Read Functions
	* +-----------------------------------------
	         ORG   WRBARGS
	RBBUFFAD DS    A             +10  Address of input buffer
	RBBUFFLN DS    H             +14  Length of input buffer
	RBREADLN DS    H             +18  Length of data read
	WRBRAWRL EQU   *-&L               Length of Raw Write function
	         SPACE 1
	* +-----------------------------------------
	* |      Queue field for output
	* +-----------------------------------------
	         ORG   WRBARGS
	RBFROW   DS    H             +10  Field attribute row
	RBFCOL   DS    H             +12  ..              column
	RBFDATAD DS    A             +14  Field data address
	RBFDATAL DS    H             +18  Field data length
	RBFATTR  DS    XL1           +1A  Field attribute
	RBFCOLR  DS    XL1           +1B  ..    color
	RBFHILI  DS    XL1           +1C  ..    hilite
	RBFPSS   DS    XL1           +1D  ..    pss
	         DS    2XL1          +1E  (not used)
	RBFUWORD DS    XL4           +20  User word
	WRBQFLDL EQU   *-&L               Length of Raw Write function
	         SPACE 1
	* +-----------------------------------------
	* |      Set cursor
	* +-----------------------------------------
	         ORG   WRBARGS
	RBCSRROW DS    H             +10  Cursor location row
	RBCSRCOL DS    H             +12  ..              column
	         SPACE 1
	* +-----------------------------------------
	* |      Transact
	* +-----------------------------------------
	         ORG   WRBARGS
	*        Input parameters
	RBTBUFFA DS    A             +10  Read buffer address
	RBTBUFFL DS    H             +12  Read buffer length
	*        Result parameters
	RBTREADL DS    H             +14  Length of data read
	RBTCSROW DS    H             +16  Input cursor row
	RBTCSCOL DS    H             +18  ..           column
	RBTAID   DS    XL1           +1A  AID
	         SPACE 1
	* +-----------------------------------------
	* |      Get next input field
	* +-----------------------------------------
	         ORG   WRBARGS
	RBFLDROW DS    H             +10  Cursor location row
	RBFLDCOL DS    H             +12  ..              column
	RBFLDUWD DS    XL4           +14  User word



















	WDCDC         *dcdc;          /* Display Device Configuration       */
	Byte           writeopt;      /* Output Options:                    */
	Byte           readopt;       /* Input Options:                     */
	Byte           pad1[2];       /* (unused)                           */
	Byte          *writebuf;      /* -> Raw output buffer               */
	Byte          *readbuf;       /* -> Input buffer to be filled       */
	short          writelen;      /* Length of output data to write     */
	short          readbufsize;   /* Allocated size of input buffer     */
	short          readlen;       /* Length of input data read          */
	Byte           pad2[2];       /* (unused)                           */
};


/* The methods contained in WGRFIO ASSEMBLE */

extern int __gquery (WDCDC *results);
extern int __grfio (WDCRB *request);

#endif /* WGRFIO_H_ */
