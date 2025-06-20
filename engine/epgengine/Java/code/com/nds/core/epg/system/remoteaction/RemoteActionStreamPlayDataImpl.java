/* ******************************************************************************
 *           Copyright (c) 2011       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  EPGEngine                                            *
 *  Task/Module Name    :  com.nds.core.epg.system.remoteAction					*
 *  File Name           :  RemoteActionStreamPlayDataImpl    						*
 *  Author              :                                      	    *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface implementation Class for Stream Play remote requests     		*
 *                                                                            	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.core.epg.system.remoteaction;
//[FEATURE_MEDIA_EXTENDER_START]//
import com.nds.core.dlna.HNDObject;
//[FEATURE_MEDIA_EXTENDER_END]//
import com.nds.epg.system.remoteaction.RemoteActionStreamPlayData;
import com.nds.epg.appbase.Locator;
import com.nds.core.content.Content;
import com.nds.core.epg.si.service.DVBServiceLocatorImpl;
import com.nds.core.epg.xtvsi.XTVEventLocatorImpl;
import com.nds.epg.stream.PlaybackConfig;
import com.nds.core.epg.stream.PlaybackConfigImpl;
import com.nds.epg.stream.StreamType;

public class RemoteActionStreamPlayDataImpl implements RemoteActionStreamPlayData {
    private Locator locator;
    private PlaybackConfig playbackConfig;
    private int streamType;

    public RemoteActionStreamPlayDataImpl() {
        locator = null;
        playbackConfig = null;
        streamType = 0;
    }

    public int getStreamType() {
        return streamType;
    }

    public Locator getLocator() {
        if(null == locator)
        {
            if ((StreamType.LIVE == streamType) || (StreamType.RB_PLAYBACK == streamType))
            {
                locator = new DVBServiceLocatorImpl();
            }
            else if (StreamType.PLAYBACK == streamType)
            {
                locator = new XTVEventLocatorImpl();
            }
            natGetLocatorByType(locator);
        }

        return locator;
    }

    public PlaybackConfig getPlayBackParams() {
        if (null == playbackConfig)
        {
            if ((StreamType.RB_PLAYBACK == streamType)||(StreamType.PLAYBACK == streamType) ||
                (StreamType.LIVE == streamType))
            {
                playbackConfig = new PlaybackConfigImpl();
                natGetRemotePlaybackConfigs(playbackConfig);
            }
        }

        return playbackConfig;
    }

    public String getServerUdn() {
        return natGetServerUdn();
    }

	/**
	* Method that gives the HNDObject of the given item type.
	*
	*/
	public Content getPlayContent() {
        Content content = null;
//[FEATURE_MEDIA_EXTENDER_START]//
        final int objectType = natgetHNDObjectType();

        final HNDObject objectRef =(HNDObject)(HNDObject.getDLNAObject(objectType));

        natGetHNDObject(objectRef);
        content = (Content) objectRef;
//[FEATURE_MEDIA_EXTENDER_END]//
       return (content);
    }

    private static native void natGetLocatorByType(Locator locator);
    private static native String natGetServerUdn();
    private static native void natGetRemotePlaybackConfigs(PlaybackConfig playbackConfig);
//[FEATURE_MEDIA_EXTENDER_START]//
    private static native void natGetHNDObject(HNDObject hndObject);
//[FEATURE_MEDIA_EXTENDER_END]//
    private static native int natgetHNDObjectType();

}

