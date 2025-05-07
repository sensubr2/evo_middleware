#ifndef BARB_API_H_
#define BARB_API_H_


typedef void (*pvr_monitor_fct) (char* barb_msg);
void pvr_barb_driver_register (pvr_monitor_fct report);

#endif
