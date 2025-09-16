#ifndef _RCM_IF_H_
#define _RCM_IF_H_

#include "xdebug_ng.h"
#include "xt_t048.h"

typedef struct RCM_DEST_LOCATOR_
{
   XLOCATOR_DECODER  decoder;

} RCM_DEST_LOCATOR;

/*===========================================================================*/
/*===========================================================================*/
/** @brief Copies one decoder locator to another.
      @param[out] pDest_locator  Destination decoder locator
      @param[in] pSource_locator  Source decoder locator
      @return #XSTATUS_OK             Upon successful completion.
      @return Other #XSTATUS value if an error occurred.
      @see XMW_LOCATOR_Copy()
  
      @Called_By XTV PVR Services
  */
XSTATUS  RCM_DEST_LOCATOR_Copy(_out_ RCM_DEST_LOCATOR*       pDest_locator,
                                      _in_ const RCM_DEST_LOCATOR*  pSource_locator);

/*===========================================================================*/
/*\XRPC_OFF*/
/*===========================================================================*/
/** @brief Creates an #RCM_DEST_LOCATOR from an #XLOCATOR which contains a decoder locator.
    @param[in] pXloc   Locator in #XLOCATOR format
    @param[out] pDecoder   Decoder locator in #RCM_DEST_LOCATOR format
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see RCM_LOCATOR_MakeFromLocatorDecoder()

    @Called_By XTV PVR Services
*/
XSTATUS  RCM_DEST_LOCATOR_MakeFromXLoc(_in_ const XLOCATOR* pXloc, _out_ RCM_DEST_LOCATOR* pDest);

/*===========================================================================*/
/*===========================================================================*/
/*!<
    \Description: put the data provided into the XLOCATOR format
    \Parameters:
        \- decoder_id : identifier of a decoder
        \- pDecoder_locator : decoder locator
    \Returns: XSTATUS_OK on successful completion
          other XSTATUS value if error occured

  */
XSTATUS  RCM_DEST_LOCATOR_MakeFromDestId(_in_ const XULONG destination_id, _out_ XLOCATOR* pDest_locator);

/*===========================================================================*/
/*===========================================================================*/
/** @brief Creates an #XLOCATOR from an #RCM_DEST_LOCATOR, returning #XSTATUS.
    @param[in] pDecoder   The decoder's locator in #RCM_DEST_LOCATOR format
    @param[out] pXloc   The decoder's locator in #XLOCATOR format
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see RCM_LOCATOR_DECODER_MakeFromLocator()

    @Called_By XTV PVR Services
*/
XSTATUS  RCM_DEST_LOCATOR_MakeFromDestLocator(_in_ const RCM_DEST_LOCATOR* pDest, _out_ XLOCATOR* pXloc);

/*===========================================================================*/
/*===========================================================================*/
/*!<
    \Description: get the data from the XLOCATOR structure
    \Parameters:
        \- decoder_locator : decoder locator
        \- pDecoder_id : decoder identifier
    \Returns: XSTATUS_OK on successful completion
          other XSTATUS value if error occured
  */
XSTATUS  RCM_DEST_LOCATOR_ReadDestination(_in_ const XLOCATOR* destination_locator, _out_ XULONG* pDest_id);

/*===========================================================================*/
/*===========================================================================*/
#endif/*_RCM_IF_H_*/

