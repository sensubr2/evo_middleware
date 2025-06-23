/* ***************************************************************************
 *  Copyright (c) 2006  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  package com.nds.core.epg.si;
 *  File Name           :  MosaicCellLocator
 *  Author              :  Dipankar Dey
 *  Originated          :
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.0  $Author:   dipankard  $Date:   Apr 3, 2006 2:30:31 PM
 *
 ******************************************************************************/
//[FEATURE_MOSAIC_START]//
package com.nds.core.epg.si.service;

/**
 * This class holds the left, right, up and down cell index w.r.t current index
 * position.
 */
class MosaicCellLocator {
	/*
	 * Left index w.r.t current index
	 */
	public int left;

	/*
	 * Right index w.r.t current index
	 */
	public int right;

	/*
	 * Cell id
	 */
	public int cellId;

	/*
	 * Up index w.r.t current index
	 */
	public int up;

	/*
	 * Down index w.r.t current index
	 */
	public int down;

	/**
	 * Default constructor for MosaicCellLocator initializes the private
	 * member variables to -1.
	 *
	 */
	public MosaicCellLocator() {
		left 	= -1;
		right 	= -1;
		up 		= -1;
		down 	= -1;
		cellId 	= -1;
	}
}
//[FEATURE_MOSAIC_END]//
