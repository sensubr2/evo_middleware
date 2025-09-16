

#ifndef __RASP__H
#define __RASP__H


/*
 * interface to feed transport packets
 */
void FeedPacketsToRaspLow(void * pBuf, unsigned long numPackets, XCONNECTION conn);

 /*
 * Starts the RASP simulator
 */
XSTATUS Rasp_Init();

/*
 * Stops the RASP simulator
 */
XSTATUS Rasp_Shut();


#endif

