/*
 * wglobal.h
 *
 *  Created on: Mar 6, 2026
 *      Author: WilliamDenton
 */

#if !defined(WGLOBAL_H_)
#define WGLOBAL_H_

#include <wdefs.h>
#include <wstore.h>

/* +===============================================================+ */
/* |                                                               | */
/* |   WGlobal: the root structure for An Editor                   | */
/* |                                                               | */
/* |   There is one instance of this structure allocated when      | */
/* |   the editor is called from the CMS command line. This is     | */
/* |   anchored in the GCCCRAB at 'process_global'                 | */
/* |                                                               | */
/* +===============================================================+ */

typedef struct _WGlobal {
	/* --------------------------------------------------------------*/
	/*   Work areas for up to eight subcommand parameters            */
	/* --------------------------------------------------------------*/

	typedef enum {
		ARGMISSING,               /* Operand is missing              */
		ARGNUMBER,                /* Operand is a number             */
		ARGSTRING,                /* Operand is a string             */
		ARGNEGSTRING,             /* Operand is a !string            */
		ARGSTAR,                  /* Operand is an asterisk          */
		ARGTARGET                 /* Operand is a target             */
	} ArgType;

	typedef struct _Argument {
		ArgType    type;
		union {
			int    number;
			String string[MAXSTRLEN+1];
		};
	} Argument;

	int argCnt;                   /* Number of operands parsed       */
	Argument arguments[MAXARGS];  /* and thrie parsed values         */

	/* --------------------------------------------------------------*/
	/*   Anchors for the ring of files being edited                  */
	/* --------------------------------------------------------------*/

	WEditor *editAnchor;          /* Anchor for the ring of files    */
	WEditor *curEditor;

	/* --------------------------------------------------------------*/
	/*   Global settings                                             */
	/* --------------------------------------------------------------*/

	/* --------------------------------------------------------------*/
	/*   Global settings                                             */
	/* --------------------------------------------------------------*/


    WStorBlok *fileStoreAnchor;
};



#endif /* WGLOBAL_H_ */
