/*
 * wscreen.h
 *
 *  Created on: Mar 6, 2026
 *      Author: WilliamDenton
 */

#if !defined(WSCREEN_H_)
#define WSCREEN_H_

struct _WScreen {

	short          screenRows;
	short          screenCols;

    char          *imageBuffer;
    char          *outBuffer;
    char          *inBuffer;
};


#endif /* WSCREEN_H_ */
