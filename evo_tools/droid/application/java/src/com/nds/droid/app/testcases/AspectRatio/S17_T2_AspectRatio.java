/* ***************************************************************************
 *  Copyright (c) 2025  : Synamedia Pvt Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in Synamedia Pvt Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name         :  Evo Platform L3
 *  Task/Module Name     :  AspectRatio
 *  File Name            :  S17_T2_AspectRatio.java
 *  Author               :  Merged from TC2, TC10 by AI Assistant
 *****************************************************************************
 */
package com.nds.droid.app.testcases.AspectRatio;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.UnableToSetParameterException;
import com.nds.epg.system.ControlException;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.VideoControl;
import com.nds.epg.system.VideoOutputGroup;
import com.nds.epg.system.persistentstore.PersistentStoreException;

/**
 * Negative scenario for Aspect Ratio settings
 */
public class S17_T2_AspectRatio extends TestCase {
    private TestCaseParam testCaseParam;
    private VideoControl videoControl;
    private VideoOutputGroup[] videoOutputGroups;
    private VideoOutputGroup videoOutputGroup;
    private int inputVideoChannel;
    private int aspectRatio;
    private int displayFormat;

    public boolean init(String sequenceId, TestCaseParam param) {
        TestLog.debug(" Entering [S17_T2_AspectRatio] [init()]");
        this.testCaseParam = param;
        try {
            inputVideoChannel = ParameterExtractor.getIntParamValue(testCaseParam, "INPUT_VIDEO_SERVICE");
            TestLog.debug(" [S17_T2_AspectRatio] [init()] Input Video Channel is " + inputVideoChannel);
            aspectRatio = ParameterExtractor.getIntParamValue(testCaseParam, "ASPECT_RATIO");
            TestLog.debug(" [S17_T2_AspectRatio] [init()] Aspect Ratio is " + AspectRatioSuite.getAspectRatioString(aspectRatio));
            displayFormat = ParameterExtractor.getIntParamValue(testCaseParam, "DISPLAY_FORMAT");
            TestLog.debug(" [S17_T2_AspectRatio] [init()] Display Format is " + AspectRatioSuite.getDisplayFormatString(displayFormat));
        } catch (IllegalArgumentException e) {
            TestLog.debug(" [S17_T2_AspectRatio][init()] Exception Caught: IllegalArgumentException ");
            return false;
        }
        return true;
    }

    public void execute() {
        TestLog.debug(" Entering [S17_T2_AspectRatio] [execute()]");
        try {
            videoControl = SystemManager.getInstance().getVideoControl();
        } catch (PersistentStoreException e) {
            TestLog.debug(" [S17_T2_AspectRatio][execute()] Exception Caught: PersistentStoreException ");
            setResult(FAIL);
        }
        try {
            videoOutputGroups = videoControl.getVideoOutputGroups();
        } catch (ControlException e) {
            TestLog.debug(" [S17_T2_AspectRatio][execute()] Exception Caught: ControlException ");
            setResult(FAIL);
        }
        // Helper method to execute for a given group type
        if (!executeForGroup(VideoOutputGroup.VIDEO_OUTPUT_GROUP_TYPE_SD, "SD group"))
        {
        	setResult(FAIL);
        }
        if (!executeForGroup(VideoOutputGroup.VIDEO_OUTPUT_GROUP_TYPE_HD, "HD group"))
        {
        	setResult(FAIL);
        }
        setResult(PASS);
    }

    /**
    * Executes the aspect ratio and display format setting and applying for the given group type.
    */
    private boolean executeForGroup(int groupType, String groupLabel) {
            if (!getVideoOutputGroup(groupType)) {
            	if (groupType == VideoOutputGroup.VIDEO_OUTPUT_GROUP_TYPE_HD)
            	{
            		return true; /*If HD videooutput group not available, handle gracefully */
            	}
                return false;
            }
            TestLog.debug(" [S17_T2_AspectRatio] [executeForGroup()] Setting the Preferred AspectRatio:"
                + AspectRatioSuite.getAspectRatioString(aspectRatio)
                + " and DisplayFormat:"
                + AspectRatioSuite.getDisplayFormatString(displayFormat)
                + " in local cache (" + groupLabel + ") ");
            try {
                videoOutputGroup.setPreferredAspectRatioDisplayFormat(aspectRatio, displayFormat);
            } catch (IllegalArgumentException e) {
                TestLog.debug(" [S17_T2_AspectRatio][executeForGroup()] Exception Caught: IllegalArgumentException (" + groupLabel + "), Reason : " + e.getMessage());
                return false;
            }
            TestLog.debug(" [S17_T2_AspectRatio] [executeForGroup()] Applying the Preferred AspectRatio and DisplayFormat to MW (" + groupLabel + ") ");
            try {
                videoOutputGroup.applyPreferredAspectRatioDisplayFormat();
                TestLog.debug(" [S17_T2_AspectRatio][executeForGroup()] Expected UnableToSetParameterException to be thrown but it is not thrown (" + groupLabel + ") ");
                return false;
            } catch (UnableToSetParameterException e) {
                TestLog.debug(" [S17_T2_AspectRatio][executeForGroup()] Exception Caught: UnableToSetParameterException (" + groupLabel + ") ");
                return true;
            }
    }

    public void unInit() {
        TestLog.debug(" Entering [S17_T2_AspectRatio] [unInit()]");
        videoControl = null ;
        videoOutputGroup = null ;
        if (videoOutputGroups != null) {
            for (int i = 0; i < videoOutputGroups.length; i++) {
                videoOutputGroups[i] = null ;
            }
        }
        testCaseParam = null ;
    }

    /**
	 * Gets the appropriate VideoOutputGroup based on the specified group type (SD/HD)
	 * @param groupType VideoOutputGroup.VIDEO_OUTPUT_GROUP_TYPE_SD or VIDEO_OUTPUT_GROUP_TYPE_HD
	 * @return true if group found and assigned, false otherwise
	 */
	protected boolean getVideoOutputGroup(int groupType)
	{
		videoOutputGroup = null;
		for (int i = 0; i < videoOutputGroups.length; i++)
		{
			int type = videoOutputGroups[i].getGroupType();
			if (type != VideoOutputGroup.VIDEO_OUTPUT_GROUP_TYPE_SD &&
				type != VideoOutputGroup.VIDEO_OUTPUT_GROUP_TYPE_HD)
			{
				TestLog.debug(" [S17_T2_AspectRatio][getVideoOutputGroup()] VideoOutputGroup Type is neither SD nor HD ");
				continue;
			}
			if (type == groupType)
			{
				videoOutputGroup = videoOutputGroups[i];
				break;
			}
		}
		if (videoOutputGroup == null)
		{
			String typeStr = (groupType == VideoOutputGroup.VIDEO_OUTPUT_GROUP_TYPE_SD) ? "SD" :
							 (groupType == VideoOutputGroup.VIDEO_OUTPUT_GROUP_TYPE_HD) ? "HD" : "Unknown";
			TestLog.debug(" [S17_T2_AspectRatio][getVideoOutputGroup()] Expected VideoOutputGroup Type is " + typeStr + " but not found");
			return false;
		}
		return true;
	}
}
