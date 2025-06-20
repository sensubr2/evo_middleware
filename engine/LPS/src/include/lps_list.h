/*******************************************************************************
 *            Copyright (c) 2013       : NDS - NDS is now CISCO                *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 *******************************************************************************/

/*! \file lps_list.h
 *  \brief LPS event listing.
 *
 *  Internal interfaces to LPS event listing Module
 *
 *  $$Author: $
 *
 */

#ifndef _LPS_LIST_H_
#define _LPS_LIST_H_

/*******************************************************************************
 *                               Includes                                       *
 *******************************************************************************/

/*******************************************************************************
 *                               Defines                                       *
 *******************************************************************************/

/*******************************************************************************
 *                            Typedefs                                         *
 ***************************************************************************** */

/*******************************************************************************
 *                            Typedef enumerations                             *
 ***************************************************************************** */
typedef enum
    _XTV_EVENT_COLLECTION_TYPE_MASK
    {
        XTV_EVENT_COLLECTION_TYPE_MASK_SERIES                        = 0x00000001,
        XTV_EVENT_COLLECTION_TYPE_MASK_XPUSH                         = 0x00000002,
        XTV_EVENT_COLLECTION_TYPE_MASK_MANUAL_RECORD_RECURRENCE      = 0x00000004,
        XTV_EVENT_COLLECTION_TYPE_MASK_SERIES_PLUS_MANUAL_RECURRENCE = 0x00000008,
        XTV_EVENT_COLLECTION_TYPE_MASK_UNKNOWN                       = 0xFFFFFFFF
    }XTV_EVENT_COLLECTION_TYPE_MASK;

 /*******************************************************************************
 *                            Typedef Structures                               *
 ***************************************************************************** */

/*******************************************************************************
 *                          Public Function Prototypes                         *
 ***************************************************************************** */
STATUS LPSLIST_GetPriceValueFromString(UBYTE* pubBuffer, ULONG* pulPriceVal,
                                        UBYTE* currencyFormatNumber);

/******************************************************************************
 *
 *  Function Name : LPSLIST_FormStringFromPriceValue
 *  Description   : Form the price string from price value and currency format number.
 *  Returns       : void
 *  Parameters    : _in_  price_value: price value of event event.
 *                  _in_  currency_format_number:currency_format_num is nvram currency
 *                                              format index for a given program.
 *                  _out_ pub_buffer: Price string which is created with the
 *                                    input parameters.
 *
 *****************************************************************************/
void LPSLIST_FormStringFromPriceValue(_in_ ULONG price_value,
                                              _in_ UBYTE currency_format_number,
                                              _out_ UBYTE* pub_buffer);

STATUS LPSLIST_ReadAndValidateBookedProgramHistory(
                    _in_out_ NVRAM_BOOKED_PROGRAM_HISTORY *booked_prog,
                    _in_ USHORT  nvram_slot_number);


/*******************************************************************************
 * Function:        LPSLIST_GetNumOfBookingsBasedonPPVFlag
 *
 * Description: Gets the number of bookings based on the PPV flag.
 *
 * Returns:
 *   count of PPV or Non PPV bookings
 *
 *
 * Parameters:      _in_ BOOLEAN param_ppv_flag if TRUE function will get the
 *                   number of PPV bookings  else Non PPV bookings
 *******************************************************************************/
USHORT LPSLIST_GetNumOfBookingsBasedonPPVFlag(_in_ BOOLEAN param_ppv_flag);
#endif /* _LPS_LIST_H_ */

