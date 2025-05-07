/********************************************************************
 * P_TIVOHR_TIMER.H
 * ----------
 * 
 * HPK / POSIX subset implementation for timer
 *
 * (C)Copyright 2009 NDS Ltd. - All Rights Reserved.
 *
 *******************************************************************/
#ifndef H_P_TIVOHR_TIMER
#define H_P_TIVOHR_TIMER


/**************************************************
*   NDS_OS_WaitOnTimer
**************************************************
* Description: Init and create a timer clock.
**************************************************
* Parameters: callback_func - callback function.
*             second        - Amount of time before the timer would have expired.
*             p_timer_id    - An handle to the timer.
**************************************************
*  Return values:
*  STATUS_OK    - on success.
*  STATUS_FAIL  - if failed to start the timer.
*/

int  NDS_OS_WaitOnTimer(void     *callback_func,
                        int       second,
                        void    **pp_timer_id);

/**************************************************
*   NDS_OS_AbortTimer
**************************************************
* Description: Delete timer.
**************************************************
* Parameters: p_timer_id - An handle to the timer
**************************************************
*  Return values:
*  STATUS_OK    - on success.
*  STATUS_FAIL  - if failed to abort the timer.
*/

int  NDS_OS_AbortTimer(void  *p_timer_id);


/**************************************************
*   NDS_GetCurrentTime
**************************************************
* Description: Get the current GMT (UTC) time.
**************************************************
* Parameters: pDate_time - Pointer to current time.
**************************************************
*  Return values:
*  STATUS_OK    - on success.
*  STATUS_FAIL  - if failed to get the current time.
*/

int  NDS_OS_GetCurrentTime(XTIME *pDate_time);



/**************************************************
*   NDS_OS_GetUserPartitionFreeSpaceKb
**************************************************
* Description: Returns the available free space in Kb of the TiVo User partition.
**************************************************
* Parameters: pUserFreeSpace - User free space in Kb
**************************************************
*  Return values:
*  STATUS_OK   - on success.
*  STATUS_FAIL - if failed to get the user free space.
*/
int  NDS_OS_GetUserPartitionFreeSpaceKb(XI64h* pUserFreeSpace);

/**************************************************
*   NDS_OS_GetUserPartitionTotalSpaceKb
**************************************************
* Description: Returns the total size in Kb of the TiVo User partition.
**************************************************
* Parameters: pUserTotalSpace - User total size in Kb.
**************************************************
*  Return values:
*  STATUS_OK   - on success.
*  STATUS_FAIL - if failed to get the total user space.
*/
int  NDS_OS_GetUserPartitionTotalSpaceKb(XI64h* pUserTotalSpace);

 
/**************************************************
*   NDS_OS_GetReservedPartitionFreeSpaceKb
**************************************************
* Description: Returns the available free space in Kb of the TiVo Reserved partition. 
* Note:        This partition has not been implemented yet but is targeted
*              for DirecTV's speculative PPV.
**************************************************
* Parameters:  pReservedFreeSpace- Resereved free size in Kb.
**************************************************
*  Return values:
*  STATUS_OK   - on success.
*  STATUS_FAIL - if failed to get the resereved free size.
*/
int  NDS_OS_GetReservedPartitionFreeSpaceKb(XI64h* pReservedFreeSpace);


/**************************************************
*   NDS_OS_GetReservedPartitionTotalSpaceKb
**************************************************
* Description: Returns the total size in Kb of the TiVo Reserved partition. 
* Note:        This partition has not been implemented yet but is targeted
*              for DirecTV's speculative PPV.
**************************************************
* Parameters: pReservedTotalSpace - Resereved total size in Kb.
**************************************************
*  Return values:
*  STATUS_OK   - on success.
*  STATUS_FAIL - if failed to get the resereved total size.
*/
int  NDS_OS_GetReservedPartitionTotalSpaceKb(XI64h* pReservedTotalSpace);


#endif /* H_P_TIVOHR_TIMER */

