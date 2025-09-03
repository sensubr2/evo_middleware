#ifndef __HDI2OSD_H__
#define __HDI2OSD_H__


typedef struct
{
    uint32_t surface_id;
    uint32_t in_x;
    uint32_t in_y;
    uint32_t in_width;
    uint32_t in_height;
    uint32_t out_x;
    uint32_t out_y;
    uint32_t out_width;
    uint32_t out_height;
}VideoBlitParams;

void  HDI2OSDGetVideoStatus(int32_t dec,VideoBlitParams *disp_params, int *status, uint32_t port_nb);


#endif

