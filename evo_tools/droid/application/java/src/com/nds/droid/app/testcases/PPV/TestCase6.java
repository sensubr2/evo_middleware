/* ***************************************************************************
 *  Copyright (c) 2009  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name            :  NDS Core EPG Engine
 *  Task/Module Name  :  PPV
 *  File Name               :  TestCase6.java
 *  Author                  :  tusharp
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.PPV;

import java.util.Vector;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.si.SIManager;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.epg.videoguard.CAStatus;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.videoguard.CAMessage;
import com.nds.epg.system.SystemManager;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.epg.system.VideoGuardControl;
import com.nds.epg.videoguard.CAStatusListener;
import com.nds.epg.videoguard.CANotificationType;
import com.nds.epg.videoguard.VideoGuardManager;
import com.nds.epg.si.MonitorSITableStatusListener;
import com.nds.droid.framework.testapp.TestHarnessController;
import com.nds.core.epg.system.VideoGuardControlImpl;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.UnableToSetParameterException;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.videoguard.UserRestrictions;
import com.nds.epg.videoguard.Purchase;
import com.nds.epg.videoguard.PurchaseMode;
import com.nds.epg.videoguard.PurchaseOption;
import com.nds.epg.videoguard.PurchaseOptionList;
import com.nds.epg.videoguard.PurchaseOptionFilter;
import com.nds.core.epg.videoguard.VideoGuardManagerImpl;
import com.nds.epg.videoguard.VideoGuardException;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.epg.appbase.Locator;
/**
 * Handle purchase status in Free preview / Purchasable period.
 */

public class TestCase6 extends TestCase {

    private TestCaseParam tcp                   = null;

    private boolean         passwordVerify      = false;

    private byte[]          password            = new byte[4];

    private boolean         overrideRestriction = false;

    private boolean         purchaseRequested   = false;

    private TestCase6       currTestcase        = null;

    ServiceSelector         serviceSelector     = null;

    CAStatusListener        listener                = null;

    PurchaseOptionFilter    purchaseOptionFilter    = null;

    PurchaseOptionList      purchaseOptionList  = null;

    PurchaseOption      purchaseOption      = null;

    SITableStatListener siListener          = null;

    SIManager           SI_MGR              = SIManager.getInstance();

    public boolean init(String SequenceId, TestCaseParam param) {
        
    TestLog.info("Entering TestCase6: init ");
    
    tcp = param;

    currTestcase = this;

    try {
        
        serviceSelector = new ServiceSelector();

        serviceSelector.tuneToChannel(ParameterExtractor.getIntParamValue(tcp, "1stChannel"));

        TestLog.logResult("Current Channel : " + ParameterExtractor.getIntParamValue(tcp, "1stChannel"));
                    
        stall(30000);

    } catch (Exception e) {
            
        TestLog.info("ERR: General Exception: "+e.getMessage());
        setResult(FAIL);
    }
    
    return true;
    
    }

    public void execute() {

        TestLog.info("Entering TestCase6: execute ");
    
        try {

                SI_MGR.monitorSITableStatus(SIManager.ALL_TABLE_ID_MASK, siListener = new SITableStatListener());

                serviceSelector.tuneToChannel(ParameterExtractor.getIntParamValue(tcp, "2ndChannel"));
                TestLog.logResult("Current Channel : " + ParameterExtractor.getIntParamValue(tcp, "2ndChannel"));

                stall(30000);

            } catch (Exception e) {
            
                TestLog.info("ERR: General Exception: "+e.getMessage());
                setResult(FAIL);
            }
    }

       private class SITableStatListener implements MonitorSITableStatusListener {

        boolean GOT_NIT = false, GOT_BAT = false, GOT_SDT = false, GOT_EIT_PF = false, GOT_EIT_SCH = false;

        public void siTableAquired(int tableID, Vector object) {

            TestLog.info("SITableAcquired >>> [Table ID : "+tableID+"]");

            if(tableID == MonitorSITableStatusListener.NIT_TABLE_ID) {
            GOT_NIT = true; TestLog.info("GOT NIT");
            } else if(tableID == MonitorSITableStatusListener.BAT_TABLE_ID) {
            GOT_BAT = true; TestLog.info("GOT BAT");
            } else if(tableID == MonitorSITableStatusListener.SDT_TABLE_ID) {
            GOT_SDT = true; TestLog.info("GOT SDT");
            } else if(tableID == MonitorSITableStatusListener.EIT_SCH_TABLE_ID) {
            GOT_EIT_SCH = true; TestLog.info("GOT EIT_SCH");
            } else if(tableID == MonitorSITableStatusListener.EIT_PF_TABLE_ID) {
            GOT_EIT_PF = true;  TestLog.info("GOT EIT_PF");
            }

            if(GOT_EIT_PF) {

            TestLog.info("Current Channel Number : " + serviceSelector.getCurrentChannelNumber());
            
            try {
                password[0] = (byte) (48 + ParameterExtractor
                        .getIntParamValue(tcp, "password[0]"));
                password[1] = (byte) (48 + ParameterExtractor
                        .getIntParamValue(tcp, "password[1]"));
                password[2] = (byte) (48 + ParameterExtractor
                        .getIntParamValue(tcp, "password[2]"));
                password[3] = (byte) (48 + ParameterExtractor
                        .getIntParamValue(tcp, "password[3]"));

                passwordVerify = VideoGuardManager.getInstance().verifyPassword(password);

                TestLog.info("passwordVerify = "+passwordVerify);

                if(passwordVerify)
                {
                    VideoGuardManager.getInstance().registerCAStatusListener(listener = new CAStatusParentalListener());
                
                    overrideRestriction = VideoGuardManager.getInstance().overrideUserRestrictions(UserRestrictions.PARENTAL_SPENDING_LIMIT_MASK);

                    TestLog.info("overrideRestriction = " + overrideRestriction);
                }
                else
                {
                    setResult(FAIL);
                }
            } catch (InvalidParameterException e) {
            
                TestLog.info("ERR: Invalid Parameter : "+e.getMessage());
                setResult(FAIL);
                
            } catch (Exception e) {
            
                TestLog.info("ERR: General Exception: "+e.getMessage());
                setResult(FAIL);
                
            }

            TestLog.info("De-Registering MonitorSITableStatusListener");
            SI_MGR.clearSITableStatusMonitor(SIManager.ALL_TABLE_ID_MASK, siListener);
            siListener = null;
            
            }
        } 
    }

    public class CAStatusParentalListener implements CAStatusListener {

        public void caStatusChange(CAStatus caStatus, int purchaseStatus,
            Locator eventLocator, int notificationType){

            TestLog.info("Got caStatusChange Callback" + notificationType);

            if (notificationType == CANotificationType.CURRENT_EVENT)
            {
                TestLog.info("Got CA Status Change Notification For Current Event");

                TestLog.info("Current Channel Number : " + serviceSelector.getCurrentChannelNumber());

                CAMessage caMsg = caStatus.getCAMessage();

                TestLog.info("caMsg.getNumber()" + caMsg.getNumber());
                
                if(caMsg.getNumber() == caMsg.PARENTAL_RATING_EXCEEDED)
                {
                       TestLog.info("Got CA Status as PARENTAL_RATING_EXCEEDED");
                    setResult(FAIL);
                }
                else if(caMsg.getNumber() == caMsg.OFFER_FREE_PREVIEW)
                {
                    TestLog.info("Go CA Status as OFFER_FREE_PREVIEW");

                    if(!purchaseRequested)
                    {
                        try {
                            
                            TestLog.info("Getting Purchase Option List");
                            
                            purchaseOptionFilter = PurchaseOptionFilter.getPurchaseOptionFilter();
                            
                            purchaseOptionFilter.setPurchaseOptionType(PurchaseOptionFilter.VIEWING_OPTION_MASK);
                            purchaseOptionFilter.setBestOptionOnly(true);
                            
                            purchaseOptionList = VideoGuardManager.getInstance().getPurchaseOptionList(eventLocator, purchaseOptionFilter);
                            
                            if ((purchaseOptionList != null) && (purchaseOptionList.size() > 0))
                            {
                                purchaseOption = (PurchaseOption) purchaseOptionList.next();

                                TestLog.info("Got Purchase options");                           

                                boolean purchaseble = true;
                                
                                if (purchaseOption == null)
                                {
                                    purchaseble = false;
                                    TestLog.info("Purchase option not valid");
                                }
                                else if (purchaseOption.isPurchasable())
                                {
                                    TestLog.info("Ready for purchase");
                                    purchaseble = true;
                                }
                                else if (!purchaseOption.isPurchasable())
                                {
                                    purchaseble = false;
                                    TestLog.info("Not purchasable");
                                }
                                else if (purchaseOption.isAlreadyPurchased())
                                {
                                    purchaseble = false;
                                    TestLog.info("Already Purchased");
                                }

                                if (purchaseble == true)
                                {
                                    Purchase purchase = null;
                                    
                                    try {

                                        purchaseRequested = true;
                                            
                                        purchase = VideoGuardManager.getInstance().purchase(PurchaseMode.PURCHASE_FROM_SUBSCRIBER_ACCOUNT, purchaseOption);

                                        if(purchase != null)
                                        {
                                            TestLog.info("Purchase successful");
                                            
                                            setResult(PASS);

                                            if(listener != null)
                                            {
                                                TestLog.info("De-Registering CAStatusListener");
                                            
                                                VideoGuardManager.getInstance().deRegisterCAStatusListener(listener);

                                                listener = null;

                                                TestLog.info("Calling wait for 19 minutes.");
                                        
                                                currTestcase.stall(1140000);
                                            }
                                        }
                                        else
                                        {
                                            TestLog.info("Purchase failed");
                                            setResult(FAIL);
                                        }
                            
                                    } catch (VideoGuardException e) {

                                        TestLog.info("ERR: Video Guard Exception : "+e.getMessage());
                                        setResult(FAIL);

                                    } catch (Exception e) {

                                        TestLog.info("ERR: General Exception : "+e.getMessage());
                                        setResult(FAIL);
                                        
                                    }
                                }
                                else
                                {
                                    setResult(FAIL);
                                }
            
                            }
                            else
                            {
                                TestLog.info("Invalid Purchase Options List");
                                setResult(FAIL);                            
                            }

                        } catch (Exception e) {
                
                            TestLog.info("ERR: General Exception: "+e.getMessage());
                            setResult(FAIL);
                            
                        }
                    }
                }
                else if(caMsg.getNumber() == caMsg.OFFER_PPV)
                {
                    TestLog.info("Got CA Status as OFFER_PPV");

                    if(!purchaseRequested)
                    {
                        try {
                            
                            TestLog.info("Getting Purchase Option List");
                            
                            purchaseOptionFilter = PurchaseOptionFilter.getPurchaseOptionFilter();
                            
                            purchaseOptionFilter.setPurchaseOptionType(PurchaseOptionFilter.VIEWING_OPTION_MASK);
                            purchaseOptionFilter.setBestOptionOnly(true);
                            
                            purchaseOptionList = VideoGuardManager.getInstance().getPurchaseOptionList(eventLocator, purchaseOptionFilter);
                            
                            if ((purchaseOptionList != null) && (purchaseOptionList.size() > 0))
                            {
                                purchaseOption = (PurchaseOption) purchaseOptionList.next();
                                
                                TestLog.info("Got Purchase options");

                                boolean purchaseble = true;
                                
                                if (purchaseOption == null)
                                {
                                    purchaseble = false;
                                    TestLog.info("Purchase option not valid");
                                }
                                else if (purchaseOption.isPurchasable())
                                {
                                    TestLog.info("Ready for purchase");
                                    purchaseble = true;
                                }
                                else if (!purchaseOption.isPurchasable())
                                {
                                    purchaseble = false;
                                    TestLog.info("Not purchasable");
                                }
                                else if (purchaseOption.isAlreadyPurchased())
                                {
                                    purchaseble = false;
                                    TestLog.info("Already Purchased");
                                }

                                if (purchaseble == true)
                                {
                                    Purchase purchase = null;
                                    
                                    try {
                                        
                                        purchaseRequested = true;
                                        
                                        purchase = VideoGuardManager.getInstance().purchase(PurchaseMode.PURCHASE_FROM_SUBSCRIBER_ACCOUNT, purchaseOption);

                                        if(purchase != null)
                                        {
                                            TestLog.info("Purchase successful");
                                            
                                            setResult(PASS);
                                            
                                            if(listener != null)
                                            {
                                                TestLog.info("De-Registering CAStatusListener");
                                                
                                                VideoGuardManager.getInstance().deRegisterCAStatusListener(listener);

                                                listener = null;

                                                TestLog.info("Calling wait for 9 minutes.");
                                        
                                                currTestcase.stall(540000);
                                            }
                                        }
                                        else
                                        {
                                            TestLog.info("Purchase failed");
                                            setResult(FAIL);
                                        }
                            
                                    } catch (VideoGuardException e) {

                                        TestLog.info("ERR: Video Guard Exception : "+e.getMessage());
                                        setResult(FAIL);

                                    } catch (Exception e) {

                                        TestLog.info("ERR: general Exception : "+e.getMessage());
                                        setResult(FAIL);
                                        
                                    }
                                }
                                else
                                {
                                    setResult(FAIL);
                                }
                            }
                            else
                            {
                                TestLog.info("Invalid Purchase Options List");
                                setResult(FAIL);                            
                            }

                        } catch (Exception e) {
                
                            TestLog.info("ERR: General Exception: "+e.getMessage());
                            setResult(FAIL);
                            
                        }
                    }
                }
                else if(caMsg.getNumber() == caMsg.END_OF_PURCHASE_WINDOW)
                {
                    TestLog.info("Got CA Status as END_OF_PURCHASE_WINDOW");
                    
                    setResult(FAIL);
                    
                    try {

                        TestLog.info("Calling wait for 5 minutes.");
                        
                        currTestcase.stall(300000);
                        
                    } catch (Exception e) {
                            TestLog.info("ERR: General Exception: "+e.getMessage());
                            setResult(FAIL);        
                    }
                }
                else if(caMsg.getNumber() == caMsg.NO_PURCHASE_INFO)
                {
                    TestLog.info("Got CA Status as NO_PURCHASE_INFO");
                    setResult(FAIL);
                }
                else
                {
                    TestLog.info("No CA Status as PARENTAL_RATING_EXCEEDED / PPV");
                    setResult(FAIL);
                }
            }
            else if (notificationType == CANotificationType.FUTURE_EVENT)
            {
                TestLog.info("Got CA Status Change Notification For Future Event");
                setResult(PASS);
            }
            else
            {
                TestLog.info("No CA Status Change Notification!");
                setResult(PASS);
            }
        }
    }

    public void unInit() {

        TestLog.info("Entering TestCase6: unInit");

        if(listener != null)
        {
            try {
                
                TestLog.info("De-Registering CAStatusListener");
                                                
                VideoGuardManager.getInstance().deRegisterCAStatusListener(listener);
                
            } catch (InvalidParameterException e) {
            
                TestLog.info("ERR: Invalid Parameter : "+e.getMessage());
                
            } 

            listener = null;
        }

        if(serviceSelector != null)
        {
            serviceSelector = null;
        }

        if(purchaseOptionFilter != null)
        {
            purchaseOptionFilter = null;
        }

        if(purchaseOptionList != null)
        {
            purchaseOptionList = null;
        }

        if(purchaseOption != null)
        {
            purchaseOption = null;
        }

        if(siListener != null)
        {
            TestLog.info("De-Registering MonitorSITableStatusListener");
            SI_MGR.clearSITableStatusMonitor(SIManager.ALL_TABLE_ID_MASK, siListener);
            siListener = null;
        }

        currTestcase = null;
        
    }
}

