#include <assert.h>
#include <stdio.h>
#include "device_resolver_stub.h"
#include "CDL_DeviceManager.h"


/* private function declarations */
static int StubDeviceToCdlDevice(STUB_DEVICE_TYPE stub_type);

/* public function implementations */
PUBFUNC int DEV_RESOLVER_STUB_ResolveDeviceID(int   	xcon,
					      STUB_DEVICE_TYPE 	type)
{
    int dev_index;
    int ret_val = CDL_GetDeviceID(xcon,
				  StubDeviceToCdlDevice(type), &dev_index);

    assert(ret_val == 0);
    return dev_index;
}

PUBFUNC void DEV_RESOLVER_STUB_ResolveDevicePath(int 	    xcon,
						 STUB_DEVICE_TYPE   type,
						 char 		   *dev_path)
{
    int ret_val = CDL_GetDevice_string(xcon,
				       StubDeviceToCdlDevice(type), dev_path);
    assert(ret_val == 0);
}

PUBFUNC char* DEV_RESOLVER_STUB_DevTypeToString(STUB_DEVICE_TYPE dev_type)
{
    printf("function DEV_RESOLVER_STUB_DevTypeToString "
	   "not implemented with CDL\n");
    return "unsupported function!!!";
}


/* private function implementations */
static int StubDeviceToCdlDevice(STUB_DEVICE_TYPE stub_type)
{
    switch(stub_type)
    {
	case E_STUB_DEV_TYPE_VIDEO_DECODER:
	    return CDL_DEVICE_TYPE_VIDEO_DECODER;
	    
	case E_STUB_DEV_TYPE_AUDIO_DECODER: 
	    return CDL_DEVICE_TYPE_AUDIO_DECODER;
	    
	case E_STUB_DEV_TYPE_CHUNK_INPUT:   
	    return CDL_DEVICE_TYPE_DEMUX_CHUNK_INPUT;
	    
	case E_STUB_DEV_TYPE_DEMUX_OUTPUT:  
	    return CDL_DEVICE_TYPE_DEMUX_OUTPUT;

	case E_STUB_DEV_TYPE_DEMUX_CONTROL: 
	    return CDL_DEVICE_TYPE_DEMUX_CONTROL;
	    
	case E_STUB_DEV_TYPE_REMUX:         
	    return CDL_DEVICE_TYPE_DEMUX_REMUX;
	    
	case E_STUB_DEV_TYPE_RASP:
	    return CDL_DEVICE_TYPE_DEMUX_RASP;

	case E_STUB_DEV_TYPE_IP_FRONTEND:
	    return CDL_DEVICE_TYPE_IP_FRONTEND;

	case E_STUB_DEV_TYPE_IP_DGREADER:
	    return CDL_DEVICE_TYPE_IP_DGREADER;
	    
	case E_STUB_DEV_TYPE_LAST:
	    return CDL_DEVICE_TYPE_LAST;

	default:
	    return -1;
    }

    return -1;

}
