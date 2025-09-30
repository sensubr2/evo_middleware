
#include <stdio.h>
#include <stdarg.h>
#include<string.h>
#include <time.h>
#include "type.h"
#include "device.h"

/* Middleware specific includes */
#include "apitype.h"

#include "nfengine_intf.h"
#include "netfrontdebug.h"
#include "nffile.h"

#ifdef SLIM_CONFIG_USE_DVB_SCHEME
#include <slim/hbbtv/oipfpeer.h>


#ifdef NF_DEBUG
    #define NF_DBG(params)              NF_HBBTV_DBG(params)
#else
    #define NF_DBG(params)              /* NOP */
#endif /* NF_DEBUG */


extern slim_int slimDVBPlusOpenPeer(slim_byte *in_fname, slim_int in_flag);

extern void slimDVBPlusClosePeer(slim_int in_desc);

extern slim_int slimDVBPlusReadPeer(slim_int in_desc, void *out_buf, slim_int in_len);


 /* TODO: define a real DSMCC content open routine that communicates with the middleware */

   /* TODO:
      - parse the address
         dvb://<original_network_id>.[<transport_stream_id>][.<service_id>[.<component_set>[$<dvb_carousel_id>]][<dvb_event_constraint>]][<path-absolute>]
         dvb://'<textual_service_identifier>'[.<component_set>[$<dvb_carousel_id>]][<dvb_event_constraint>][<path-absolute>]
      - open the stream/file
      - return an integer descriptor if succeeded or -1 if failed */

   /* TODO:
      in case of dvb:///exit:blah_blah
      send an exit event to the app manager
      return -1
   */

   /* TODO:
      in case of
         dvb://current
         dvb://current.av
         dvb://current.audio
         dvb://current.video
         dvb://original
      send the appropriate event to the middleware
      return SLIM_E_GENERIC or a stream descriptor if appropriate
   */

   /* TODO:
      in case of
         dvb://current.ait/orgid.appid?param1=val1&...
           dvb://dvb_service_without_event.ait/orgid.appid?param1=val1&...
         send the appropriate event to the middleware/application manager
         return SLIM_E_GENERIC or a stream descriptor if appropriate
   */


/*!
 *   \brief <h2>Open a DVB stream for reading.</h2>
 *   \param in_fname      string containing the dvb:// uri INCLUDING the 'dvb://' part
 *   \param in_flag      reserved for future extending - always 1
 *
 *   \return success Return a stream descriptor integer >=0 if open succeeded.
 *               Otherwise return SLIM_E_GENERIC i.e. -1.
 */

SLIM_API slim_int slimDVBOpenPeer(slim_char *in_fname, slim_int in_flag)
{
    slim_int return_val = SLIM_E_GENERIC;
    NF_ENTRY_DBG(("slimDVBOpenPeer"));
    return_val = NFFILE_Open(in_fname, in_flag, NULL, NULL);

    if (return_val == FILE_OPEN_ERROR_NOT_FOUND)
    {
        return_val = FILE_OPEN_ERROR;
    }
    
    NF_EXIT_DBG(("slimDVBOpenPeer"));
    return return_val;
}

/*!
 *   \brief <h2>Close a given DVB stream.</h2>
 *   \param in_dsc      a DVB stream descriptor as returned by DVBOpenPeer()
 */
SLIM_API void slimDVBClosePeer(slim_int in_desc)
{
    NF_ENTRY_DBG(("slimDVBClosePeer"));
    NFFILE_Close(in_desc);
    NF_EXIT_DBG(("slimDVBClosePeer"));
}


/*!
 *   \brief <h2>Read from a DVB stream.</h2>
 *   \param in_dsc      a DVB stream descriptor as returned by DVBOpenPeer()
 *   \param out_buf      output buffer where the bytes read must be stored
 *   \param in_len      maximum number of bytes to be read from the DVB stream
 *
 *   \return success Return an integer >=0 i.e. the number of bytes read from the DVB stream.
 *               Otherwise return SLIM_E_WOULDBLOCK to be recalled as soon as possible if data not available yet.
 *               Otherwise return SLIM_E_IOSLEEP to be recalled after SLIM_DVB_SLEEP_TIME if data not available yet.
 *               Otherwise return SLIM_E_EOF if End Of Stream reached.
 *               Otherwise return SLIM_E_GENERICif an error occured while reading the stream.
 */
SLIM_API slim_int slimDVBReadPeer(slim_int in_desc, void *out_buf, slim_int in_len)
{
    slim_int ret_val = SLIM_E_GENERIC;
    NF_ENTRY_DBG(("slimDVBReadPeer"));
    ret_val = NFFILE_Read(in_desc, out_buf, in_len);
    NF_EXIT_DBG(("slimDVBReadPeer"));
    return ret_val;
}

#endif /*SLIM_CONFIG_USE_DVB_SCHEME*/

