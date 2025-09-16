#include <stdint.h>
#include "device_resolver_stub.h"
#include "mdm_device.h"

/* private function declaration */
PRVFUNC STUB_DEVICE_TYPE ConvertFromMDMDevType(MDM_DEVICE_TYPE mdm_dev_type);


/* public function impelementation */

int iMDM_DEVICE_ResolveName(uint32_t 	 xcon, 
			    MDM_DEVICE_TYPE  	 mdm_dev_type,
			    char 		*dev_path)
{
    DEV_RESOLVER_STUB_ResolveDevicePath(
	xcon,
	ConvertFromMDMDevType(mdm_dev_type),
	dev_path);

    return 0;
}

int iMDM_DEVICE_ResolveID(_in_ uint32_t 	 xcon,
                          _in_ MDM_DEVICE_TYPE 	 mdm_dev_type,
                          _out_ uint32_t 	*device_id)
{

/* YB: is this new signature (_out_ uint32_t *device_id the right one?) */
    *device_id = DEV_RESOLVER_STUB_ResolveDeviceID( 
 	xcon,
	ConvertFromMDMDevType(mdm_dev_type));
    
    return 0;
}



/* private function impelementation */

PRVFUNC STUB_DEVICE_TYPE ConvertFromMDMDevType(MDM_DEVICE_TYPE mdm_dev_type)
{
    switch (mdm_dev_type)
    {
	case MDM_DEVICE_VIDEO_DECODER:
	    return E_STUB_DEV_TYPE_VIDEO_DECODER;

	case MDM_DEVICE_AUDIO_DECODER:
	    return E_STUB_DEV_TYPE_AUDIO_DECODER;

	case MDM_DEVICE_DEMUX_CHUNK_INPUT:
	    return E_STUB_DEV_TYPE_CHUNK_INPUT;

	case MDM_DEVICE_DEMUX_OUTPUT:
	    return E_STUB_DEV_TYPE_DEMUX_OUTPUT;
	    
	case MDM_DEVICE_DEMUX:
	    return E_STUB_DEV_TYPE_DEMUX_CONTROL;

	case MDM_DEVICE_DEMUX_REMUX:
	    return E_STUB_DEV_TYPE_REMUX;

	case MDM_DEVICE_DEMUX_RASP:    
	    return E_STUB_DEV_TYPE_RASP;

	case MDM_DEVICE_IP_FRONTEND:
	    return E_STUB_DEV_TYPE_IP_FRONTEND;

	case MDM_DEVICE_IP_DGREADER:
	    return E_STUB_DEV_TYPE_IP_DGREADER;

	default:
	    return E_STUB_DEV_TYPE_INVALID;
	    break;
    }
    
    return E_STUB_DEV_TYPE_INVALID;
}
