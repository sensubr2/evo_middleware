/*-----------------04-11-02 9:04AM------------------
 * DESCRIPTION: _this class represents a carousel type of source.
 * --------------------------------------------------*/
#ifndef CAROUSEL_H
#define CAROUSEL_H

#include "mlc2opentvx.h"
#include "mlc2general.h"
#include "source.h"
#include "source_private.h"

typedef struct _carousel carousel;

/*-----------------04-11-02 9:16AM------------------
 * carousel_construct
 *
 * construct a carousel object.
 * memory is allocated by the constructor.
 * _this must be initialized to NULL for correct coding. _this will be asserted.
 * --------------------------------------------------*/
source * carousel_construct(const char source_locator[]);

/*----------------------------------------------------
 * carousel_actualLoadModule
 * 
 * Requests the load module from OPENTV - should be called only
 * by the TASK component !!!!!!!!
 *
 * params:
 *		moduleName - pointer to a module name string to download
 *		mli		   - 
 * --------------------------------------------------*/
void carousel_actualLoadModule(carousel * const this, 
							   char * const moduleName, 
							   o_module_load_info * const mli);

/*----------------------------------------------
 * carousel_actualStopModule
 * 
 * Requests the stop a module load from OPENTV
 * by the TASK component !!!!!!!!
 *
 * params:
 *		mli		   - module load info
 * --------------------------------------------------*/
void carousel_actualStopModule(o_module_load_info * const mli);


/*----------------------------------------------
 * carousel_actualOpen
 * 
 * Requests the open of a carousel
 * by the TASK component !!!!!!!!
 *
 * params:
 *		mli		   - module load info
 * --------------------------------------------------*/
void carousel_actualOpen(carousel * const this);

/*----------------------------------------------------
 * carousel_receiveOTVmsg
 * 
 * Receives an opentv msg, and handles it
 *
 * params:
 *		msg - a standart opentv msg
 * --------------------------------------------------*/
void carousel_receiveOtvMsg(carousel * const this, optv_message * const otvMsg);


#endif /* CAROUSEL_H */
