/* 
   Copyright (c) NDS Limited 2005 
   P R O P R I E T A R Y  & C O N F I D E N T I A L 
   The copyright of this code and related documentation together with 
   any other associated intellectual property rights are vested in 
   NDS Limited and may not be used except in accordance with the terms 
   of the licence that you have entered into with NDS Limited. 
   Use of this material without an express licence from NDS Limited 
   shall be an infringement of copyright and any other intellectual 
   property rights that may be incorporated with this material. 
*/

#ifndef _GRID_H_
#define _GRID_H_


/**
 * 
 * @file   grid.h
 * @author Ariel Zentner
 * @date   Tue Jan 16 16:35:53 2007
 * 
 * @brief  
 * 
 * 
 */


#include "pmt.h"

/** 
 * @brief prints the grid
 * 
 */
void print_grid(void);

/** 
 * @brief gets the pmt of requested service from the grid
 * 
 * @param[in] service_idx the service number that you want to tune to
 * @param[out] p_pmt will hold the pmt of the requested service
 * 
 * @return 0 for success -1 for failure.
 */
int grid_get_pmt(int service_idx, TEST_PMT_DATA *p_pmt);

#endif /* _GRID_H_ */
