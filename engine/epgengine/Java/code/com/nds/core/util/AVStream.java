/* ***************************************************************************
*  Copyright (c) 2002  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  PCR/PTS
*  Task/Module Name    :
*  File Name           :
*  Author              :  Vinod Mishra
*  Originated          :  Vinod Mishra
*
******************************************************************************/
package com.nds.core.util;


import com.nds.core.ServiceEnquiry;

/**
  * This class represents a AVStream containing a PTS and PCR value.
  *
  */

public class AVStream
{
	private long PTS;
	private long PCR;

    private static AVStream avStream = null;
	private native int natGetLastPTSPCR(int componentType);

	/*
	 * Private constructor.
	 */
	private AVStream()
	{
		PTS = -1;
		PCR = -1;
	}
    /**
	 * This API returns a instance of this class.
	 *
	 * @return AVStream : object of this class
	 *
	 */
	public static AVStream getInstance()
	{
		if(avStream == null)
		{
			avStream = new AVStream();
		}
		return avStream;
	}

	/**
	 * This API retrive PCR & PTS value.
	 * 
	 * @param comonentType
	 *            :COMPONENT_TYPE_AUDIO :COMPONENT_TYPE_VIDEO
	 * @throw IllegalArgumentException: if component type is not
	 *        COMPONENT_TYPE_AUDIO or COMPONENT_TYPE_VIDEO Exception : if data
	 *        is not able to retrive.
	 */
	public void retrivePTSPCR(int componentType)
			throws IllegalArgumentException, Exception {
		if (componentType < ServiceEnquiry.CT_VIDEO
				|| componentType > ServiceEnquiry.CT_TELETEXT) {
			throw new IllegalArgumentException();
		}
		final int status = natGetLastPTSPCR(componentType);
		if (status != 0) {
			throw new Exception();
		}
	}
	/**
	 * This API returns PTS value for the specified component.
	 *
	 * @return long : audio PTS value
	 *               -1 for error.
	 *
	 */
	public  long getPTS()
	{
		return PTS;
	}

	/**
	  * This API returns a PCR value for the specified component
	  *
	  * @return long : PCR value
	  *
	  * @Exception general Exception
	  */
	public long getPCR()
	{
		return PCR;
	}

}
