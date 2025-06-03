package com.nds.droid.app.testcases.MediaSharePlayBack;

import com.nds.core.Environment;
import com.nds.core.STBException;
import com.nds.droid.framework.testapp.Suite;

import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

public class MediaSharePlayBackSuite extends Suite {

     public static final String http_url = "http://indtiex-w50.in.nds.com:42200/getres/video/mp2tmpeg1;res=240x180;fps=24_1;vb=24611/543/_f_.ts";

    public static final int INITIAL_NUMERATOR = 0;

    public static final int INITIAL_DENOMINATOR = 0;

    public static final int DEFAULT_INITIAL_NUMERATOR = 1;

    public static final int DEFAULT_INITIAL_DENOMINATOR = 1;

    public static final int NUMERATOR_MINUS_ONE = -1;

    public static final int NUMERATOR_TWO = 2;

    public static final int NUMERATOR_FOUR = 4;

    public static final int NUMERATOR_MINUS_TWO = -2;

    public static final int NUMERATOR_MINUS_FOUR = -4;

    public static final int DENOMINATOR_MINUS_ONE = -1;

    public static final int DENOMINATOR_FOUR = 4;

    public static final int POSITION = -1;

    public void init(TestCaseParam param) {

        TestLog.debug("Registering HTTP URL <<<< " +http_url+ " >>>>");

        Environment env = new Environment();

        try {
            env.configureUserAgent("(STBSERIALNO: 8f-12345678 / 9f-12345678; OSD: 32; HNCLIENTPRODUCTID: Yes MediaShare - NDS");
        } catch (STBException e) {
            TestLog.debug("STBWException -->" + e.getExceptionID());
        }

        stall(10000);

    }

    public void unInit() {

    }

}
