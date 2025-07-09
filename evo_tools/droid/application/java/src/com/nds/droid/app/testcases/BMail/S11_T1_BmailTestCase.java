/* ***************************************************************************
 *  Copyright (c) 2010  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name        	:  NDS Core EPG Engine
 *  Task/Module Name		:  BMail
 *  File Name           	:  S11_T1_BmailTestCase.java
 *  Author              	:  Copilot Merge
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.BMail;

import java.util.NoSuchElementException;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.videoguard.BMailManager;
import com.nds.epg.videoguard.Bmail;
import com.nds.epg.videoguard.BmailException;
import com.nds.epg.videoguard.BmailFilter;
import com.nds.epg.videoguard.BmailList;

/**
 * Merged BMail test case that performs:
 * 1. After receiving a new BMail, the status of received BMail should be Unread.
 * 2. Status of received Normal BMail Should not be Urgent.
 */
public class S11_T1_BmailTestCase extends TestCase
{
    public boolean init(String sequenceId, TestCaseParam param) 
    {
        TestLog.debug("Entering [S11_T1_BmailTestCase] [init()]");
        return true;
    }

    public void execute() 
    {
        boolean allPassed = true;
        boolean foundBMail0 = false;
        boolean foundBMail1 = false;
        boolean readMail0 = false;
        boolean urgentMail1 = false;

        TestLog.debug("Entering [S11_T1_BmailTestCase] [execute()]");
        try
        {
            TestLog.debug(" [S11_T1_BmailTestCase][execute] Creating BMailFilter");
            BmailFilter bmailFilter = BmailFilter.getBmailFilter();

            TestLog.debug(" [S11_T1_BmailTestCase][execute] Setting BMailFilter mask as NO_FILTER_MASK");
            bmailFilter.setBmailFilterMask(BmailFilter.NO_FILTER_MASK);

            BMailManager bmailManager = BMailManager.getInstance();

            // Get the list of BMails received, from which get the BMail with title "Mail0" and "Mail1"
            BmailList bmailList = bmailManager.getBMailList(bmailFilter);

            while(bmailList.hasNext())
            {
                Bmail bmailElement = (Bmail)bmailList.next();
                if(bmailElement.getTitle().equals(BMailSuite.BMAIL0))
                {
                    readMail0 = bmailElement.isRead();
                    foundBMail0 = true;
                }
                if(bmailElement.getTitle().equals(BMailSuite.BMAIL1))
                {
                    urgentMail1 = bmailElement.isUrgent();
                    foundBMail1 = true;
                }
            }

            // Test 1: Mail0 should be unread
            TestLog.info("[S11_T1_BmailTestCase] [execute()] BMail with title "
                          + BMailSuite.BMAIL0 + " is "
                          + (readMail0 ? "Read" : "UnRead"));
            if(!readMail0)
            {
                TestLog.info(" [S11_T1_BmailTestCase][execute] Test 1 PASS: BMail0 is Unread as expected.");
            }
            else
            {
                TestLog.debug(" [S11_T1_BmailTestCase][execute] Test 1 FAIL: Expected BMail0 to be unread but it is Read or not found.");
                allPassed = false;
            }

            // Test 2: Mail1 should not be urgent
            TestLog.info("[S11_T1_BmailTestCase] [execute()] BMail with title "
                         + BMailSuite.BMAIL1 + " is "
                         + (urgentMail1 ? "Urgent" : "Regular"));
            if(!urgentMail1)
            {
                TestLog.info(" [S11_T1_BmailTestCase][execute] Test 2 PASS: BMail1 is Regular as expected.");
            }
            else
            {
                TestLog.info(" [S11_T1_BmailTestCase][execute] Test 2 FAIL: Expected status of BMail1 is Regular but was Urgent or not found.");
                allPassed = false;
            }

            if(allPassed)
                setResult(PASS);
            else
                setResult(FAIL);

        }
        catch(BmailException e)
        {
            TestLog.debug(" [S11_T1_BmailTestCase][execute] Exception Caught:BmailException ");
            setResult(FAIL);
        }
        catch(NoSuchElementException e)
        {
            TestLog.debug(" [S11_T1_BmailTestCase][execute] Exception Caught:NoSuchElementException ");
            setResult(FAIL);
        }
        catch(Exception e)
        {
            TestLog.debug(" [S11_T1_BmailTestCase][execute] Exception Caught:Exception ");
            setResult(FAIL);
        }
    }

    public void unInit() 
    {
        TestLog.debug("Entering [S11_T1_BmailTestCase] [unInit()]");
    }
}