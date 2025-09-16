/*****************************************************************************\
  Copyright (C) 2005  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose:  hidden space calculations. Common part of platforms xtvfs_config.h 

  ===========================================================================
  
\*****************************************************************************/


#ifndef _HIDDEN_SPACE_CALC_H_
#define _HIDDEN_SPACE_CALC_H_

#include "xtvfs.h" 

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/* Macros */ 
/* Convert m into Bytes, dividing by stream cluster size to get number of stream clusters.
   break multiplaction into two to avoid overflow */
#define MBYTES2CLUSTERS(m)			 (  1000UL * m / g_StreamAllocationUnit * 1000UL / 512 ) 

/* calculate stream part proportional to stream partition size */
#define STREAM_PART(v)		( (v)*(100 - DATA_STREAM_RATIO) / 100 ) 

/* dependent constants */
/* perform the calculation using integers only */
#define STREAM_HIDDEN_SPACE			STREAM_PART( RESERVED_SPACE - USER_SPACE_MARGIN )  /* MBytes */

									 

/* Convert STREAM_HIDDEN_SPACE into Bytes, dividing by stream cluster size to get number of hidden stream clusters.
   break multiplIcAtion into two to avoid overflow */
#define STREAM_HIDDEN_CLUSTERS		MBYTES2CLUSTERS(STREAM_HIDDEN_SPACE)  

#if TOTAL_RELEASED_SPACE > (RESERVED_SPACE-USER_SPACE_MARGIN) 
#undef TOTAL_RELEASED_SPACE
#define TOTAL_RELEASED_SPACE  (RESERVED_SPACE-USER_SPACE_MARGIN)
#endif

/* perform the calculation using integers only */
#define STREAM_TOTAL_RELEASED_SPACE		STREAM_PART( TOTAL_RELEASED_SPACE ) /* MBytes */


/* Convert STREAM_TOTAL_RELEASED_SPACE into Bytes, dividing by stream cluster size to get number of total released stream clusters.
   break multiplaction into two to avoid overflow */
#define STREAM_TOTAL_RELEASED_CLUSTERS1		MBYTES2CLUSTERS(STREAM_TOTAL_RELEASED_SPACE)  
#define STREAM_TOTAL_RELEASED_CLUSTERS ((STREAM_TOTAL_RELEASED_CLUSTERS1 > STREAM_HIDDEN_CLUSTERS)? \
										STREAM_HIDDEN_CLUSTERS : STREAM_TOTAL_RELEASED_CLUSTERS1 )
#define ACTUAL_RESERVED_SPACE			(RESERVED_SPACE-USER_SPACE_MARGIN)


#define DEFINE_HIDDEN_SPACE_STR const char xtvfs_hidden_space_str[] = \
	{ '@', '(', '#', ')', 'X', 'T', 'V', 'F', 'S', ' ', \
	'H','i','d','d','e','n',' ','s','p','a','c','e',':', 'R','e','s','e','r','v','e','d','=',' ', \
	NUM_TO_STR_6(ACTUAL_RESERVED_SPACE) \
	 ' ','M','B','y','t','e','s',',',' ','M','a','r','g','i','n','=', \
 	NUM_TO_STR_3(USER_SPACE_MARGIN) \
	' ','M','B','y','t','e','s',',',' ','R','e','l','e','a','s','e','d','=',' ', \
	NUM_TO_STR_6(TOTAL_RELEASED_SPACE) \
	'M','B', 0 }


#endif  /* _HIDDEN_SPACE_CALC_H_ */
