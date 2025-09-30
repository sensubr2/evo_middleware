#ifndef _OIPFPEER_DSMCC_H_
#define _OIPFPEER_DSMCC_H_

#ifdef SLIM_CONFIG_USE_HBBTV

#include <slim/hbbtv/oipfpeer_types.h>
#include <slim/slim.h>

#ifdef __cplusplus
extern "C"
{
#endif

#ifdef SLIM_CONFIG_USE_DVB_SCHEME

/*!
\addtogroup oipfDsmCC
@{
*/

/*!
 *	\brief <h2>Open a DVB stream for reading.</h2>
 *	\param in_fname		string containing the dvb:// uri INCLUDING the 'dvb://' part
 *	\param in_flag		reserved for future extending - always 1
 *
 *	\return success Return a stream descriptor integer >=0 if open succeeded.
 *					Otherwise return SLIM_E_GENERIC i.e. -1.
 *	\note	the function has to parse the dvb:// uri as described in ETSI TS 102 851 Digital Video Broadcasting (DVB) Uniform Resource Identifiers (URI) for DVB Systems
 */
SLIM_API slim_int slimDVBOpenPeer(slim_char *in_fname, slim_int in_flag);

/*!
 *	\brief <h2>Close a given DVB stream.</h2>
 *	\param in_desc		a DVB stream descriptor as returned by DVBOpenPeer()
 */
SLIM_API void slimDVBClosePeer(slim_int in_desc);

/*!
 *	\brief <h2>Read from a DVB stream.</h2>
 *	\param in_desc		a DVB stream descriptor as returned by DVBOpenPeer()
 *	\param out_buf		output buffer where the bytes read must be stored
 *	\param in_len		maximum number of bytes to be read from the DVB stream
 *
 *	\return success Return an integer >=0 i.e. the number of bytes read from the DVB stream.
 *					Otherwise return SLIM_E_WOULDBLOCK to be recalled as soon as possible if data not available yet.
 *					Otherwise return SLIM_E_IOSLEEP to be recalled after SLIM_DVB_SLEEP_TIME if data not available yet.
 *					Otherwise return SLIM_E_EOF if End Of Stream reached.
 *					Otherwise return SLIM_E_GENERICif an error occured while reading the stream.
 */
SLIM_API slim_int slimDVBReadPeer(slim_int in_desc, void *out_buf, slim_int in_len);

/*! @} */


#endif /* SLIM_CONFIG_USE_DVB_SCHEME */

#ifdef __cplusplus
}
#endif /* __cplusplus */
#endif /*SLIM_CONFIG_USE_HBBTV*/
#endif /* _OIPFPEER_DSMCC_H_ */
