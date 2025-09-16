/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: Coding standards C file template

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $

\*****************************************************************************/
typedef int THIS_DEFINE_IS_ONLY_TO_AVOID_A_WARNING_ABOUT_AN_EMPTY_FILE;

#ifdef XTVFS_UNIT		/* only for debug */

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#ifndef __KERNEL__
#include <string.h>
#include <assert.h>
#else
#include <linux/string.h>
#endif /*__KERNEL__*/
/* project include files */
#define XTVFS_IN_ERRSIM
#include "xtvtypes.h"
#include "xtvhd.h"
#include "errsim.h"
#include "xtvdisk.h"
#include "xporting.h"

#include "xtvfs_xdebug.h"
/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("errsim.c",XFS)

#define ERR_REG_CNT_MAX 100
#ifndef XSTATUS_OK
#define XSTATUS_OK X_OK
#endif
/*****************************************************************************\
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/
static XHddLow_DRIVE_INFO	s_info[MAX_NUM_DISKS] ;
static XSECTOR				s_Start[MAX_NUM_DISKS][ERR_REG_CNT_MAX] ;
static XSECTOR				s_End[MAX_NUM_DISKS][ERR_REG_CNT_MAX];
static XSECTOR				s_DfatSector[MAX_NUM_DISKS];
static XULONG				s_Type[MAX_NUM_DISKS][ERR_REG_CNT_MAX];
static int					s_ErrRegCnt[MAX_NUM_DISKS];
static int					s_PowerStateDelay[MAX_NUM_DISKS] ;
static int					s_NoOff[MAX_NUM_DISKS] ;
static int					s_CheckLowWrite[MAX_NUM_DISKS];
static XULONG				s_ErrTimer[MAX_NUM_DISKS] ;
static XULONG				s_DiskTimeoutDur[MAX_NUM_DISKS]; /* The amount of time the disk is busy working on 1 bad sector */
static XULONG				s_DriverTimeoutDur[MAX_NUM_DISKS] ;  /* The amount of time it takes the driver to return error */
/* s_DiskTimeoutDur and s_DriverTimeOutDur should be initiated
 *  to default value. ErrSimInit function can be used for this purpose */

/* A flag that states whether to return the real HD power state or the value set in s_PowerStateRetVal
 *  0 - Returns the HD's real power state.
 *  1 - Returns the value that is set in s_PowerStateRetVal. */
static int 					s_UsePowerStateRetVal[MAX_NUM_DISKS] ;
/* The power state value to return on any call to XHddLowGetPowerState (if  's_UsePowerStateRetVal' is set to '1'). */
static XTV_POWER_STATE		s_PowerStateRetVal[MAX_NUM_DISKS] ;
/*****************************************************************************\
  \Functions Declarations
\*****************************************************************************/
static void ErrSimClearAll(void);
/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
/*---------------------------------------------------------------------------*/

XSTATUS ErrSimInit()/* temporary instead of DsimInit !!! ; change return value !!!*/
{
	XSTATUS stat = X_OK;
	ErrSimClearAll();
	return stat;
}

XSTATUS ErrSimSetDiskTimeout(int diskno,XULONG timeInTicks)
/*!<
  \Description: Sets disk error timeout duration in ticks
  \Parameters:
      \- diskno      : in: disk number
      \- timeInTicks : in: error timeout duration in ticks
  \Returns: X_OK
\*---------------------------------------------------------------------------*/
{
	s_DiskTimeoutDur[diskno] = timeInTicks;
/*	XDBG_Printf("\n ErrSimSetDiskTimeout :diskno = %d ,timeInTicks  = %u\n",diskno, timeInTicks);*/
	return X_OK;
}


XSTATUS ErrSimSetDriverTimeout(int diskno,XULONG timeInTicks)
/*!<
  \Description: Sets FS driver error timeout duration in ticks
  \Parameters:
      \- diskno      : in: disk number.
      \- timeInTicks : in: error timeout duration in ticks
  \Returns: X_OK
\*---------------------------------------------------------------------------*/
{
	s_DriverTimeoutDur[diskno] = timeInTicks;
/*	XDBG_Printf("\n ErrSimSetDriverTimeout : diskno = %d , timeInTicks  = %u\n",diskno, timeInTicks);*/
	return X_OK;
}


/*---------------------------------------------------------------------------*/
static int ErrSimFindLba(int diskno,XSECTOR lba, int start)
/*!<
  \Description: Find error simulation record including lba
  \Parameters:
      \- diskno  : in: disk number.
      \- lba     : in: lba to find
      \- start   : in: start record number
  \Returns: found record number on succeess, s_ErrRegCnt, if not found
\*---------------------------------------------------------------------------*/
/* post: (i == s_ErrRegCnt[diskno]) || (s_End[diskno][i] >= lba && s_End[diskno][i-1] < lba)*/
{
	int i;
	for(i = start; (i < s_ErrRegCnt[diskno]) && (s_End[diskno][i] < lba); i++);
	return i;
}

/*---------------------------------------------------------------------------*/
XSTATUS ErrSimAddError(int diskno,XSECTOR lba,XUSHORT count, XULONG type)
/*!<
  \Description: Simulate error on read from sectors region
  \Parameters:
      \- diskno  : in: disk number.
      \- lba     : in: Start region LBA
      \- count   : in: Count of sectors in region.
      \- type : in :	Type of error to emulate. Can be:.
		ERRSIM_BAD_SECTOR
		ERRSIM_CORRUPT_ZERO
		ERRSIM_CORRUPT_55

\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(ErrSimAddError) /* automatically added */ 
	int j, i;
	XSECTOR end = lba + count - 1;


/*	XDBG_Printf("\n ErrSimAddError : lba = %u, count = %u\n", lba, count);*/
	i = ErrSimFindLba(diskno,lba, 0);	/* (s_End[i - 1] < lba) && ((i == s_ErrRegCnt[diskno]) || (s_End[i] >= lba)) */
	if((i > 0) && (s_End[diskno][i - 1] + 1 == lba))  /* added region immediatly after i-1 */
		i--;
	if(i < s_ErrRegCnt[diskno]){	/* s_End[i] >= lba && s_End[i - 1] < lba */
		if(s_Start[diskno][i] <= end){ /* the same region, may be extended */
			if(s_Start[diskno][i] > lba) /* add to current region */
				s_Start[diskno][i] = lba;

			if(s_End[diskno][i] < end){ /* add to current region */
				s_End[diskno][i] = end;
				s_Type[diskno][i] = type;
				for (j = i + 1; (j < s_ErrRegCnt[diskno]) && (s_Start[diskno][j] <= end); j++); /* check the next */
				/* (j == s_ErrRegCnt) || (s_Start[diskno][j] > end) */
				if(j > i+1){	/*  collapse some entries */
					j = j - 1;
					if(s_End[diskno][j] > end)
						s_End[diskno][i] = s_End[diskno][j];
					while( ++j <  s_ErrRegCnt[diskno] ){
						s_End[diskno][++i] = s_End[diskno][j];
						s_Start[diskno][i] = s_Start[diskno][j];
						s_Type[diskno][i] = s_Type[diskno][j];
					}

					/* Cleaning the end of the arrays. */
					j=i;
					while( ++j <  s_ErrRegCnt[diskno]){
						s_End[diskno][j] = 0;
						s_Start[diskno][j] = 0;
						s_Type[diskno][j] = 0 ;
					}

					s_ErrRegCnt[diskno] = i + 1;
				}
			}
			return X_OK;
		}
		/* (s_End[diskno][i - 1] < lba) && (s_Start[diskno][i] > end), should add in the middle */
		if (s_ErrRegCnt[diskno] >= ERR_REG_CNT_MAX){
			XDEBUG_ERROR_1(0u," ErrSimAddError : diskno = %d, no space in the table !!!!!",diskno);
			return X_ERROR; /* no space in the table */
		}
		for (j = s_ErrRegCnt[diskno]++; j > i; j--){
			s_End[diskno][j] = s_End[diskno][j - 1];
			s_Start[diskno][j] = s_Start[diskno][j - 1];
			s_Type[diskno][j] = s_Type[diskno][j-1] ;
		}
		s_End[diskno][i] = end;
		s_Start[diskno][i] = lba;
		s_Type[diskno][i] = type;
		return X_OK;
	}
	/* (i == s_ErrRegCnt[diskno]) */
	if (s_ErrRegCnt[diskno] >= ERR_REG_CNT_MAX)
		return X_ERROR;
	/* add to the table end */
	s_Start[diskno][s_ErrRegCnt[diskno]] = lba;
	s_End[diskno][s_ErrRegCnt[diskno]] = end;
	s_Type[diskno][s_ErrRegCnt[diskno]++] = type;
	return X_OK;
}

/*---------------------------------------------------------------------------*/
XSTATUS ErrSimDelError(int diskno,XSECTOR lba,XUSHORT count)
/*!<
  \Description: Stop error simulation on read from the sector range
  \Parameters:
      \- diskno  : in: disk number.
      \- lba     : in: Start region LBA
      \- count   : in: Count of sectors in region.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(ErrSimDelError) /* automatically added */ 
	int j, k, i;
	XSECTOR end = lba + count - 1;
    int prev_ErrRegCnt;
	i = ErrSimFindLba(diskno,lba, 0);		/* (s_End[diskno][i] >= lba && s_End[diskno][i - 1] < lba) || (i == s_ErrRegCnt[diskno]) */
	if((end < s_Start[diskno][i]) || (i >= s_ErrRegCnt[diskno]))
		return X_OK; /* Not in the list */
	XDBG_Printf("\n ErrSimDelError : diskno = %d, lba = "XSECTOR_FORMAT_STRING", count = %u", diskno,lba, count);
	/* (s_End[diskno][i] >= lba) && (end >= s_Start[diskno][i]) */
	if(lba > s_Start[diskno][i]){	/*truncate region */
		if(end < s_End[diskno][i]){ /* (lba > s_Start[diskno][i]) && (end < s_End[diskno][i]) : make hole */
			if (s_ErrRegCnt[diskno] >= ERR_REG_CNT_MAX){
				XDEBUG_ERROR_0(0u," ErrSimDelError : no space in the table !!!!!");
				return X_ERROR;			/* no space in the tables */
			}
           /*shift whole entrances right in order to create an empty entrace right after i entrance*/
			for (j = s_ErrRegCnt[diskno]++; j > i + 1; j--){
				s_End[diskno][j] = s_End[diskno][j - 1];
				s_Start[diskno][j] = s_Start[diskno][j - 1];
			}
			s_End[diskno][i + 1] = s_End[diskno][i];
			s_Start[diskno][i + 1] = end + 1;
			s_End[diskno][i] = lba - 1;
			return X_OK;			/* finished */
        }else {/* (s_Start[diskno][i] < lba) && (end >= s_End[diskno][i]) */

           if(end == s_End[diskno][i]){
              s_End[diskno][i] = lba - 1;
           }
           else { /* end > s_End[diskno][i] */
              j = ErrSimFindLba(diskno,end, i + 1) ;

              if((j < s_ErrRegCnt[diskno]) && (s_End[diskno][j] == end))
                j++;
              else if((j < s_ErrRegCnt[diskno]) && (s_End[diskno][j] > end) && (s_Start[diskno][j] <= end)){
                  s_Start[diskno][j] =  end +1;
              }
              i++;
              if (j > i){
                /*shift left items between i to j*/
                  prev_ErrRegCnt = s_ErrRegCnt[diskno];
  			      s_ErrRegCnt[diskno] -= (j - i);
			      for(k = i; k <  s_ErrRegCnt[diskno];k++, j++ ){
					    s_End[diskno][k] = s_End[diskno][j];
					    s_Start[diskno][k] = s_Start[diskno][j];
                  }
                  for(;k<prev_ErrRegCnt;k++){
  					    s_End[diskno][k] = 0;
					    s_Start[diskno][k] = 0;

		}
              }
              s_End[diskno][i-1] = lba - 1;
           }

        }


/*fix of ours s_End[diskno][i] = end - 1;*/

      /* TODO: end might be large enough to contain also the next entries, and we should delete them !!! */
	} else {
		if(end < s_End[diskno][i]){ 	/* (lba <= s_Start[diskno][i]) && (end < s_End[diskno][i]) */
			s_Start[diskno][i] = end + 1;
			return X_OK;
		}
		if(end == s_End[diskno][i]){	/* (lba <= s_Start[diskno][i]) && (end == s_End[diskno][i]) delete region i */
			for (j = i + 1; j < s_ErrRegCnt[diskno]; j++){
				s_End[diskno][j - 1] = s_End[diskno][j];
				s_Start[diskno][j - 1] = s_Start[diskno][j];
			}
            s_End[diskno][s_ErrRegCnt[diskno] - 1] = 0;
			s_Start[diskno][s_ErrRegCnt[diskno] - 1] = 0;
			s_ErrRegCnt[diskno]--;
		} else { /* (lba <= s_Start[diskno][i]) && (end > s_End[diskno][i]) */
			j = ErrSimFindLba(diskno,end, i + 1);		/* s_End[diskno][j] >= end && s_End[diskno][j - 1] < end :delete region [i, j-1]*/
            if((j < s_ErrRegCnt[diskno]) && (s_End[diskno][j] == end))
                j++;
            else if((j < s_ErrRegCnt[diskno]) && (s_Start[diskno][j] <= end)){
                s_Start[diskno][j] = end + 1;
            }

            prev_ErrRegCnt = s_ErrRegCnt[diskno];
			s_ErrRegCnt[diskno] -= (j - i);
				for(k = i; k <  s_ErrRegCnt[diskno];k++, j++ ){
					s_End[diskno][k] = s_End[diskno][j];
					s_Start[diskno][k] = s_Start[diskno][j];
				}
				if( s_Start[diskno][i] <= end ){
					s_Start[diskno][i] = end + 1;
				}
            for(;k<prev_ErrRegCnt;k++){
  				s_End[diskno][k] = 0;
				s_Start[diskno][k] = 0;

            }

		}
	}
	return X_OK;			/* finished */
}


/*---------------------------------------------------------------------------*/
static XULONG ReadError(int diskno,XSECTOR lba, XUSHORT count)
/*!<
  \Description: Check, if read error should be simulated.
  \Parameters:
      \- diskno  : in: disk number.
      \- lba     : in: Start read region LBA
      \- count   : in: Count of sectors to read.
  \Returns:
\*---------------------------------------------------------------------------*/
{
	int i = ErrSimFindLba(diskno,lba, 0); /* s_End[diskno][i] >= lba && s_End[diskno][i - 1] < lba */
	XSECTOR end = lba + count -1;
	 if((i < s_ErrRegCnt[diskno]) && (s_Start[diskno][i] <= end))
		 return s_Type[diskno][i];
	 return 0 ;
}


/*---------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------*/
XSTATUS ErrSimXHddLowOpen(int diskno, XHddLow_DRIVE_INFO* pinfo)
/*!<
  \Description: XHddLowOpen "decorator", save XHddLow_DRIVE_INFO
  \Parameters:
      \- diskno : in: HD to open. currently should be equal to 0.
      \- pinfo  : out: disk information.
  \Returns: XSTATUS_OK on success.
\*---------------------------------------------------------------------------*/
{
	XSTATUS stat = XHddLowOpen(diskno, pinfo);

	memcpy(&s_info[diskno], pinfo, sizeof(XHddLow_DRIVE_INFO));
	return stat;
}


/*---------------------------------------------------------------------------*/
XSTATUS ErrSimXHddLowRead(int driveno, XSECTOR lba, void *buffer, XUSHORT count)
/*!<
  \Description: XHddLowRead "decorator", simulating disk error
  \Parameters:
      \- driveno : in: HD  to read.  The identifier of the hard disk drive
      \- lba    : in : start sector to read
      \- buffer : in : where to read
      \- count : in: count of sectors to read
  \Returns: XSTATUS_OK on success, X_ERROR on real or simulated disk error
\*---------------------------------------------------------------------------*/
{
	unsigned long delayInTicks = 0,val;
	unsigned long current_time = X_NDS_OS_Get_Time_In_Ticks();
	int diskno = 0;
	XSTATUS res;

	res = Driveno2Diskno(driveno, &diskno);
	if (res != X_OK){
		return X_ERROR;
	}

	if ( (0 != s_UsePowerStateRetVal[diskno]) && !XHddLowPowerReady(driveno, s_PowerStateRetVal[diskno]) ){
		/* Simulation of disk access error since the power state doesn't allow it. */
		XDBG_Printf("\nErrSimXHddLowRead : Power state that is set (%d) "
					"doesn't allow disk access\n", s_PowerStateRetVal[diskno]);
		return X_ERROR;
	}

	if(s_ErrTimer[diskno] > current_time){
		XDBG_Printf("\nErrSimXHddLowRead : Timeout error, lba = "XSECTOR_FORMAT_STRING", count = %u, current_time = %u\n",
			lba, count, current_time);
		return X_ERROR;
	}
	else
		s_ErrTimer[diskno] = 0;

	val = ReadError(diskno,lba, count);
	if(val){
		XDBG_Printf("\nErrSimXHddLowRead : make error lba = "XSECTOR_FORMAT_STRING", count = %d", lba, (int)count);

		/* delayInTicks should be the minimum between s_DiskTimeoutDur and s_DriverTimeOutDur. */
		if ( s_DiskTimeoutDur[diskno] > s_DriverTimeoutDur[diskno] ){
			delayInTicks = s_DriverTimeoutDur[diskno];

			/* In this case, we'll need to return errors also on
			 *  next accesses to the disk (until the disk timeout expires). */
			s_ErrTimer[diskno] = X_NDS_OS_Get_Time_In_Ticks() + s_DiskTimeoutDur[diskno];
			XDBG_Printf("\nErrSimXHddLowRead : Starting Timeout, current_time = %u\n", current_time);
		}
		else{
			delayInTicks = s_DiskTimeoutDur[diskno];
		}

		if ( delayInTicks > 0 ){
			X_NDS_OS_Time_Delay(delayInTicks);
		}
		if (val==ERRSIM_CORRUPT_ZERO) {
			memset(buffer,count*512,0);
			return X_OK;
		}
		else if (val==ERRSIM_CORRUPT_55) {
			memset(buffer,0x55,(size_t)count*512);
			return X_OK;
		}
		return X_ERROR;
	}
	return XHddLowRead(driveno, lba, buffer, count);

}

/*---------------------------------------------------------------------------*/
XSTATUS ErrSimXHddLowWrite(int driveno, XSECTOR lba, void *buffer, XUSHORT count)
/*!<
  \Description: XHddLowWrite "decorator", checking, that "dirty" bit is always dirty
				and that never write to sector 64 (FS INFO).
  \Parameters:
      \- diskno : in : HD to write. The identifier of the hard disk drive
      \- lba    : in : start sector to write
      \- buffer : in : where to write
      \- count  : in : count of sectors to write
  \Returns: XSTATUS_OK on success, X_ERROR on disk error. Assert on failed checks
\*---------------------------------------------------------------------------*/
{
	unsigned long current_time = X_NDS_OS_Get_Time_In_Ticks();
	unsigned long delayInTicks = 0;
	XSTATUS stat = X_ERROR;
	int diskno = 0;
	XSTATUS res;

	XDEBUG_DEFINE_FUNC(ErrSimXHddLowWrite);

	res = Driveno2Diskno(driveno, &diskno);
	XERR_GO(res == X_OK);

	if(s_UsePowerStateRetVal[diskno]){
		XERR_GO(XHddLowPowerReady(diskno, s_PowerStateRetVal[diskno]));
	}

	XERR_GO(s_ErrTimer[diskno] <= current_time);
		s_ErrTimer[diskno] = 0;

	if(0 != s_CheckLowWrite[diskno]){
		if(s_DfatSector[diskno] && (s_DfatSector[diskno] == lba)){ /* check that FAT is always marked dirty */
			assert(!(((char*)buffer)[8] & 8));
		}
/*		assert(lba != 64);*/
	}
	ErrSimDelError(diskno,lba, count);  /* write fixes error */

	/* The following code enables to return error to XHddLowWrite.
	   For this to work, the previous line of ErrSimDelError() must be commented out */
	if(ReadError(diskno,lba, count)){
		XDEBUG_LOW_REPORT_3(0u," make error diskno = %d,lba = "XSECTOR_FORMAT_STRING", count = %d", diskno,lba, (int)count);

		/* delayInTicks should be the minimum between s_DiskTimeoutDur and s_DriverTimeOutDur. */
		if ( s_DiskTimeoutDur[diskno] > s_DriverTimeoutDur[diskno] ){
			delayInTicks = s_DriverTimeoutDur[diskno];

			/* In this case, we'll need to return errors also on
			 *  next accesses to the disk (until the disk timeout expires). */
			s_ErrTimer[diskno] = X_NDS_OS_Get_Time_In_Ticks() + s_DiskTimeoutDur[diskno];
			XDEBUG_LOW_REPORT_2(0u,"Starting Timeout, diskno = %d, current_time = %lu", 
				diskno,current_time);
		}
		else{
			delayInTicks = s_DiskTimeoutDur[diskno];
		}

		if ( delayInTicks > 0 ){
			X_NDS_OS_Time_Delay(delayInTicks);
		}
		XERR_RAISE(stat, X_ERROR);
	}

	 stat = XHddLowWrite(driveno, lba, buffer, count);
XDEBUG_EXIT_POINT
	 return stat;
}


/*---------------------------------------------------------------------------*/
XSTATUS ErrSimXHddLowSetPowerState(int driveno, XTV_POWER_STATE powerState)
/*!<
  \Description: XHddLowSetPowerState "decorator", simulating
	1. "slow" power switch
	2. "refuse" to power off
  \Parameters:
      \- driveno     :   The identifier of the hard disk drive  
      \- powerState : power State to switch to
  \Returns: XSTATUS_OK on success
\*---------------------------------------------------------------------------*/
{
	int diskno = 0;
	XSTATUS res;

	res = Driveno2Diskno(driveno, &diskno);
	if (res != X_OK){
		return X_ERROR;
	}

	if(s_PowerStateDelay[diskno])
		X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec() * 60);
	if(s_NoOff[diskno] && (powerState == E_XTV_POWER_STATE_OFF))
		return X_ERROR;
	if(s_UsePowerStateRetVal[diskno] && (s_PowerStateRetVal[diskno] != powerState))
/*		return 0;*/
		return X_ERROR;
	return XHddLowSetPowerState(driveno, powerState);
}

/*---------------------------------------------------------------------------*/
void ErrSimSetPowerStateDelay(int diskno,int delay)
/*!<
  \Description: Set power State switch slow or fast
  \Parameters:
      \- diskno  : in: disk number.
      \- delay   : in:  1 - slow down power state switch, 0 - don't slow down.
\*---------------------------------------------------------------------------*/
{
	s_PowerStateDelay[diskno] = delay;
}

/*---------------------------------------------------------------------------*/
void ErrSimNoOFF(int diskno,int noOff)
/*!<
  \Description: Set if HDD should refuse to power off
  \Parameters:
      \- diskno  : in: disk number.
      \- noOff   : in: 1:  refuse to power off; 0 - not refuse to power off
\*---------------------------------------------------------------------------*/
{
	s_NoOff[diskno] = noOff;
}


/*---------------------------------------------------------------------------*/
XSTATUS ErrSimXHddLowGetPowerState(int driveno, XTV_POWER_STATE *powerState)
/*!<
  \Description: XHddLowGetPowerState "decorator",
  				  simulating the same value being returned in each call
  \Parameters:
      \- driveno     : in :  Hard Disk . The identifier of the hard disk drive  
      \- powerState : out: The HD's power State
  \Returns: XSTATUS_OK on success
\*---------------------------------------------------------------------------*/
{
	int 	diskno = 0;
	XSTATUS res;

	res = Driveno2Diskno(driveno, &diskno);
	if (res != X_OK){
		return X_ERROR;
	}

	if ( 0 != s_UsePowerStateRetVal[diskno] ){
		*powerState = s_PowerStateRetVal[diskno];
		/* TODO: Should we always return 'XSTATUS_OK' ? */
		return XSTATUS_OK;
	}
	else{
		return XHddLowGetPowerState(driveno, powerState);
	}
}


/*---------------------------------------------------------------------------*/
XSTATUS ErrSimSetPowerStateRetVal(int diskno,int useRetVal, XTV_POWER_STATE powerState)
/*!<
  \Description: Set whether the same power state should be
 				 returned in each call to XHddLowGetPowerState,
 				  and if yes, what this state should be.
  \Parameters:
      \- diskno          : in: disk number.
      \- useRetVal : in:
 		  0 - return the real HD's power state in XHddLowGetPowerState;
 		  1 - return the same state in each call to XHddLowGetPowerState;
      \- powerState : in: The power state to return
 						   in each call to XHddLowGetPowerState.
 						  This parameter is used only if useRetVal is '1'.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(ErrSimSetPowerStateRetVal) /* automatically added */ 
	XSTATUS status = XSTATUS_OK;
	s_UsePowerStateRetVal[diskno] = useRetVal;

	if ( 0 != s_UsePowerStateRetVal[diskno] ){
		s_PowerStateRetVal[diskno] = powerState;
		XDEBUG_ERROR_2(0u," ErrSimSetPowerStateRetVal : diskno = %d,The only possible power state set to %d !!!!!",diskno,s_PowerStateRetVal[diskno]);
	}
	return status;
}


/*---------------------------------------------------------------------------*/
void ErrSimSetCheckLowWrite(int diskno,int b_checkLowWrite)
/*!<
  \Description: set if ErrSimXHddLowWrite should do checks
  \Parameters:
      \- diskno          : in: disk number.
      \- b_checkLowWrite : in: 1 - do checks, 0 - don't do checks
\*---------------------------------------------------------------------------*/
{
	s_CheckLowWrite[diskno] = b_checkLowWrite;
}

/*---------------------------------------------------------------------------*/
void ErrSimGetFatInfo(int ppartno,FAT_INFO *dfat, FAT_INFO *vfat)
/*!<
  \Description: Provide FAT placement information
  Note: This function is not working well when there are many physical partitions
        onr one disk because it sets the data of logical partitions in disk data
	  \Parameters:
      \- ppartno : in : Physical partition number
      \- dfat    : out: Data FAT info
      \- vfat    : out: Stream FAT info
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(ErrSimGetFatInfo) /* automatically added */ 
    LPARTITION  *plpart = 0;
   	XSECTOR	    lba;
    int         diskno = PPARTNO_TO_DISKNO(ppartno);
	/* Get Pointer to the structure of data partition */
	plpart =  pc_prtno2prt(ppartno,DATA_PARTITION,TRUE); 
	if (!plpart) {
		XDEBUG_ERROR_2(0u,"XTVFS::ErrSimGetFatInfo,diskno = %d,ppartno = %d,DFAT is not supported on this HDD!!!!!",diskno,ppartno);
		return ;
	}

	lba	  = plpart->fatblock;
	MapLba(0 , &lba, 1);
	dfat->FatStart[0]	 = lba;
	dfat->FatStart[1]	 = dfat->FatStart[0] + plpart->secpfat;
	dfat->FatSize = (XUSHORT)plpart->secpfat;
	s_DfatSector[diskno] = plpart->fatblock;
	
	plpart = pc_prtno2prt(ppartno,STREAM_PARTITION,TRUE);
	if (!plpart ) {
		XDEBUG_ERROR_2(0u,"XTVFS::ErrSimGetFatInfo,diskno = %d,ppartno = %d,XFAT is not supported on this HDD!!!!!",diskno,ppartno);
		return ;
   }
	lba	  = plpart->fatblock;
	MapLba(1 , &lba, 1);
	vfat->FatStart[0]	 = lba;
	vfat->FatStart[1]	 = vfat->FatStart[0] + plpart->secpfat;
	vfat->FatSize = (XUSHORT)plpart->secpfat;

}

void ErrSimClearAllErrors(void)
{
    memset(s_ErrRegCnt,0,sizeof(s_ErrRegCnt));
	memset(s_Type,0,sizeof(s_Type));
    memset(s_ErrTimer,0,sizeof(s_ErrTimer));
    memset(s_Start,0,sizeof(s_Start));
    memset(s_End,0,sizeof(s_End));
    memset(s_DfatSector,0,sizeof(s_DfatSector));
}
/*---------------------------------------------------------------------------*/
static void ErrSimClearAll(void)
/*!<
  \Description: Initialize all data structures of all disks.
                Should be called on xtvfs initialization.
  \Parameters: None
      
\*---------------------------------------------------------------------------*/
{
	int i = 0;

    ErrSimClearAllErrors();
	memset(s_info,0,sizeof(s_info));
	memset(s_PowerStateDelay,0,sizeof(s_PowerStateDelay));
	memset(s_NoOff,0,sizeof(s_NoOff));
	memset(s_CheckLowWrite,0,sizeof(s_CheckLowWrite));
	memset(s_DiskTimeoutDur,0,sizeof(s_DiskTimeoutDur));
	memset(s_DriverTimeoutDur,0,sizeof(s_DriverTimeoutDur));
	memset(s_UsePowerStateRetVal,0,sizeof(s_UsePowerStateRetVal));
	for(i = 0; i < MAX_NUM_DISKS;i++){
		s_PowerStateRetVal[i] = E_XTV_POWER_STATE_ON;
	}
}
#endif /* DEBUG		/ only for debug */
