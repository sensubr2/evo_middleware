#ifndef SVM_CONFIG_TABLE_H
#define SVM_CONFIG_TABLE_H

STATUS FindTableArrayOnSatelliteFrontend(CORE_CONNECTION *pcc, TABLE_PARAM *table_array);

STATUS FindTableArrayOnIPFrontend(CORE_CONNECTION *pcc, TABLE_PARAM *table_array);
/* ULive01465851 */
void FindTableArrayOnMemoryFrontendForTS(TABLE_PARAM *table_array);

void GetStepScanTableArray(TABLE_PARAM *table_array);

#endif
