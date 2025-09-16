#ifndef _DEV_RESOLVER_STUB_H_
#define _DEV_RESOLVER_STUB_H_

#include "xtvtypes.h" /* for PUBFUNC */

typedef enum
{
    E_STUB_DEV_TYPE_INVALID,	      /*!< @brief Invalid device type */
    E_STUB_DEV_TYPE_VIDEO_DECODER, /*!< @brief video decoder device type */	
    E_STUB_DEV_TYPE_AUDIO_DECODER, /*!< @brief Audio decoder device type */
    E_STUB_DEV_TYPE_CHUNK_INPUT,   /*!< @brief Chunk input device type */
    E_STUB_DEV_TYPE_DEMUX_OUTPUT,  /*!< @brief Demux output device type */
    E_STUB_DEV_TYPE_DEMUX_CONTROL, /*!< @brief Demux control device type */   
    E_STUB_DEV_TYPE_REMUX,         /*!< @brief Remux device type */
    E_STUB_DEV_TYPE_RASP,          /*!< @brief Rasp device type */
    E_STUB_DEV_TYPE_IP_FRONTEND,   /*!< @brief IP frontend device type */
    E_STUB_DEV_TYPE_IP_DGREADER,   /*!< @brief IP datagram reader device type */
    E_STUB_DEV_TYPE_LAST	 /*!< @brief Last value for bounds checking */
} STUB_DEVICE_TYPE;

PUBFUNC int DEV_RESOLVER_STUB_ResolveDeviceID(int 	xcon,
					      STUB_DEVICE_TYPE 	type);

PUBFUNC void DEV_RESOLVER_STUB_ResolveDevicePath(int 	    xcon,
						 STUB_DEVICE_TYPE   type,
						 char 		   *dev_path);

PUBFUNC char* DEV_RESOLVER_STUB_DevTypeToString(STUB_DEVICE_TYPE dev_type);


#endif /* _DEV_RESOLVER_STUB_H_ */
