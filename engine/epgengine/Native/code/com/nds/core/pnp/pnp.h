#ifndef _PNP_H_
#define _PNP_H_



typedef void (*PnpHandler)(UBYTE PnpState,UBYTE pnp_device_num);

void
    APIRegisterPnpHandler(PnpHandler handler);


STATUS Pnp_ParsePayload(PL_PNP_DEVICE_STATUS *pnp_payload);

STATUS APIPnp_DeviceInfo(PNP_DEVICE_INFO **pnp_dev_info,USHORT *num_of_dev);

PNP_DEVICE_INFO* APIPnp_GetDeviceinfo(void);

STATUS ENGINE_GetDeviceInfo(UBYTE deviceNum, PNP_DEVICE_INFO *deviceInfo );


#endif


