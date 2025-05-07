#ifndef CONFIG_TABLE_H
#define CONFIG_TABLE_H
typedef  void (*NewTransportStreamCB)(TRANSPORT_REF *tsref, XCONNECTION xconn);
typedef  void (*ScheduleDescheduleTableCB)(XCONNECTION xconn);
typedef void (*CA_DISABLEENABLE_CAT)(ULONG xconn);

void ProcessTables(XCONNECTION xconn,
                             CA_DISABLEENABLE_CAT ca_cb_func,
                             ScheduleDescheduleTableCB update_table[]);
void GetTableParam(XCONNECTION xconn, TABLE_PARAM *table_param);

#endif
