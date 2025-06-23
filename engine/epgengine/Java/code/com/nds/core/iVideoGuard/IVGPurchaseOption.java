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
*  Project Name        :  Krakatoa 2
*  Task/Module Name    :  iVideoGuard access (CA Status)
*  File Name           :  IVGCaStatus.java
*  Author              :  Will Gibson
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.1  $$Author:   gibsonw  $$Date:   Mar 11 2004 15:10:50  $
*
******************************************************************************/

package com.nds.core.iVideoGuard;
//[FEATURE_IVG_START]//
/**
 * <P>The <CODE>IVGPurchaseOption</CODE> object provides the ability to
 * represent a purchase option that is offered by the iVerifier.</P>
 *
 * <P STYLE="color: red"><B>IMPORTANT:</B> <CODE>IVGPurchaseOption</CODE>
 * objects should only be created as a result of calling
 * {@link com.nds.core.iVideoGuard.IVGCaStatus#getPurchaseOption(int)}.</P>
 */
public final class IVGPurchaseOption
{
    /* IMPORTANT: DO NOT CHANGE THE ORDER OF THESE STATIC CLASS FIELDS
       AS THE NATIVE CODE RELIES ON THIS TO ACCESS THE FIELDS NAMED RETURN*.
       STATIC CLASS OBJECT FIELDS WILL ALWAYS APPEAR BEFORE ANY OTHER STATIC
       CLASS FIELD TYPES IN THE ACCESS STRUCTURE USED BY NATIVE CODE
       REGARDLESS OF THE ORDERING OF FIELDS HERE. HOWEVER THE ORDERING HERE
       REFLECTS THE ACTUAL LAYOUT IN THE NATIVE STRUCTURE. */
    private static String returnString;
    private static int returnInt;
    private static boolean returnBool;

    /**
     * <I>Pay-Per-View</I> entitlement type
     */
    public static final int ENTITLEMENT_PAY_PER_VIEW = 0;

    /**
     * <I>XTV Rent</I> entitlement type
     */
    public static final int ENTITLEMENT_XTV_RENT     = 1;

    /**
     * <I>Purchase Allowed</I> purchase status.  There are no CA exceptions
     * that need to be overcome before a purchase can take place.
     */
    public static final int PURCHASE_STATUS_ALLOWED     = 0;

    /**
     * <I>Purchase Not Allowed</I> purchase status.  A purchase is not allowed
     * and never will be.
     */
    public static final int PURCHASE_STATUS_NOT_ALLOWED = 1;

    /**
     * <I>Purchase Negotiable</I> purchase status.  There are CA exceptions
     * that must be overcome before a purchase will be allowed.
     */
    public static final int PURCHASE_STATUS_NEGOTIABLE  = 2;

    /**
     * No spending limit problem type
     */
    public static final int SPENDING_LIMIT_PROBLEM_NONE       = 0;

    /**
     * Individual spending limit problem type
     */
    public static final int SPENDING_LIMIT_PROBLEM_INDIVIDUAL = 1;

    /**
     * Cumulative spending limit problem type
     */
    public static final int SPENDING_LIMIT_PROBLEM_CUMULATIVE = 2;

    /**
     * <I>Purchase Successful</I> purchase action status.  The purchase
     * option was successfully purchased without any problems.
     */
    public static final int PURCHASE_ACTION_OK            = 0;

    /**
     * <I>Purchase Failed</I> purchase action status.  The purchase option
     * could not be purchased.
     */
    public static final int PURCHASE_ACTION_FAILED        = 1;

    /**
     * <I>Purchase Record Failed</I> purchase action status.  The purchase
     * option was successfully purchased but no purchase record could be
     * stored in the EPG's purchase history.
     */
    public static final int PURCHASE_ACTION_RECORD_FAILED = 2;

    /* Internal information identifiers */
    private static final int INFO_ENTITLEMENT_TYPE            = 0;
    private static final int INFO_PURCHASE_STATUS             = 1;
    private static final int INFO_IS_CREDIT_LIMIT_EXCEEDED    = 2;
    private static final int INFO_IS_PARENTAL_RATING_EXCEEDED = 3;
    private static final int INFO_IS_SPENDING_LIMIT_EXCEEDED  = 4;
    private static final int INFO_SPENDING_LIMIT_PROBLEM      = 5;
    private static final int INFO_PRICE                       = 6;
    private static final int INFO_CA_OSD_NUMBER               = 7;

    /* Internal status codes */
    private static final int PO_STATUS_OK                     = 0;
    private static final int PO_STATUS_ACTION_FAILED          = 1;

    /* Instance fields */
    private int eventHandle;
    private int optionIndex;

    /* Native methods */
    private static native int getOptionInfo(int requestHandle, int index, int infoId);
    private static native int doPurchase(int requestHandle, int index, String title);


    private void throwException(int status)
    {
        if (status == PO_STATUS_ACTION_FAILED)
        {
            throw new IVGActionFailedException();
        }
    }

    /**
     * Get the entitlement type
     *
     * @return  An entitlement type constant.  The following values are
     *          supported:
     *          {@link #ENTITLEMENT_PAY_PER_VIEW},
     *          {@link #ENTITLEMENT_XTV_RENT}
     *          {@link #IVG_ISU_PURCHASE}
     * @throws  IVGActionFailedException if an error occurred
     */
    public int getEntitlement() throws IVGActionFailedException
    {
    	final int status = getOptionInfo(eventHandle, optionIndex, INFO_ENTITLEMENT_TYPE);

        throwException(status);

        return returnInt;
    }

    /**
     * Get the purchase status
     *
     * @return  A purchase status constant.  The following values are supported:
     *          {@link #PURCHASE_STATUS_ALLOWED},
     *          {@link #PURCHASE_STATUS_NOT_ALLOWED},
     *          {@link #PURCHASE_STATUS_NEGOTIABLE}
     *
     * @throws  IVGActionFailedException if an error occurred
     */
    public int getPurchaseStatus() throws IVGActionFailedException
    {
    	final int status = getOptionInfo(eventHandle, optionIndex, INFO_PURCHASE_STATUS);

        throwException(status);

        return returnInt;
    }

    /**
     * Determine whether the cost of the option exceeds the credit limit
     *
     * @return  <CODE>true</CODE> if the credit limit is exceeded
     *
     * @throws  IVGActionFailedException if an error occurred
     */
    public boolean isCreditLimitExceeded() throws IVGActionFailedException
    {
    	final int status = getOptionInfo(eventHandle, optionIndex, INFO_IS_CREDIT_LIMIT_EXCEEDED);

        throwException(status);

        return returnBool;
    }

    /**
     * Determine whether the option exceeds the parental rating limit
     *
     * @return  <CODE>true</CODE> if the parental rating limit is exceeded
     *
     * @throws  IVGActionFailedException if an error occurred
     */
    public boolean isParentalRatingExceeded() throws IVGActionFailedException
    {
    	final int status = getOptionInfo(eventHandle, optionIndex, INFO_IS_PARENTAL_RATING_EXCEEDED);

        throwException(status);

        return returnBool;
    }

    /**
     * Determine whether the cost of the option exceeds either the cumulative
     * or individual spending limit.  {@link #getSpendingLimitProblem()}
     * should be used to determine the type of spending limit that has been
     * exceeded.
     *
     * @return  <CODE>true</CODE> if a spending limit is exceeded
     *
     * @throws  IVGActionFailedException if an error occurred
     */
    public boolean isSpendingLimitExceeded() throws IVGActionFailedException
    {
    	final int status = getOptionInfo(eventHandle, optionIndex, INFO_IS_SPENDING_LIMIT_EXCEEDED);

        throwException(status);

        return returnBool;
    }

    /**
     * Get the spending limit problem
     *
     * @return  A spending limit problem constant.  The following values are
     *          supported:
     *          {@link #SPENDING_LIMIT_PROBLEM_NONE},
     *          {@link #SPENDING_LIMIT_PROBLEM_INDIVIDUAL},
     *          {@link #SPENDING_LIMIT_PROBLEM_CUMULATIVE}
     *
     * @throws  IVGActionFailedException if an error occurred
     */
    public int getSpendingLimitProblem() throws IVGActionFailedException
    {
    	final int status = getOptionInfo(eventHandle, optionIndex, INFO_SPENDING_LIMIT_PROBLEM);

        throwException(status);

        return returnInt;
    }

    /**
     * Get the option price
     *
     * @return  A string containing the option price formatted according to
     *          the currently acquired currency table
     *
     * @throws  IVGActionFailedException if an error occurred
     */
    public String getPrice() throws IVGActionFailedException
    {
    	final int status = getOptionInfo(eventHandle, optionIndex, INFO_PRICE);

        throwException(status);

        return returnString;
    }

    /**
     * Purchase the option.  A successful purchase will cause the iVerifier to
     * send a new CA status event for each encrypted component that the purchased
     * option was associated with.  The new CA status event(s) will no longer
     * indicate the presence of the option.
     *
     * @param   title   A string containing the title to use for the purchase
     *                  record (must not be an empty string)
     *
     * @return  A purchase action status constant.  The following values are
     *          supported:
     *          {@link #PURCHASE_ACTION_OK},
     *          {@link #PURCHASE_ACTION_FAILED},
     *          {@link #PURCHASE_ACTION_RECORD_FAILED}
     *
     * @throws  IVGActionFailedException if an error occurred
     */
    public int purchase(String title) throws IVGActionFailedException
    {
    	final int status = doPurchase(eventHandle, optionIndex, title);

        throwException(status);

        return returnInt;
    }

    /**
     * Get the CA OSD number. This can be used to provide a more detailed
     * description of a problem when purchasing is not allowed.
     *
     * @return  A CA OSD message code value.  The following values are supported:
     *          <P>
     *          <TABLE BORDER="1" CELLPADDING="0" CELLSPACING="0">
     *          <COLGROUP>
     *          <COL STYLE="text-align: center">
     *          <COL STYLE="text-align: left">
     *          </COLGROUP>
     *          <TR><TD><B>Code Value</B></TD><TD><B>Description</B></TD></TR>
     *          <TR><TD>0</TD><TD>(clear screen)</TD></TR>
     *          <TR><TD>1</TD><TD>Please insert your card.</TD></TR>
     *          <TR><TD>2</TD><TD>Card communication failure.</TD></TR>
     *          <TR><TD>4</TD><TD>This service is not authorised.</TD></TR>
     *          <TR><TD>5</TD><TD>Invalid packet.</TD></TR>
     *          <TR><TD>6</TD><TD>This card is not authorised.</TD></TR>
     *          <TR><TD>9</TD><TD>This service is blacked out.</TD></TR>
     *          <TR><TD>11</TD><TD>Please call (security problem).</TD></TR>
     *          <TR><TD>12</TD><TD>No empty IPPV slots.</TD></TR>
     *          <TR><TD>13</TD><TD>Insufficient credit on card.</TD></TR>
     *          <TR><TD>14</TD><TD>This is the wrong card for this IRD (pairing error).</TD></TR>
     *          <TR><TD>15</TD><TD>Purchase not permitted without callback ability.</TD></TR>
     *          <TR><TD>16</TD><TD>Use new card (old card already chained).</TD></TR>
     *          <TR><TD>17</TD><TD>End of purchase window.</TD></TR>
     *          <TR><TD>21</TD><TD>Purchase Failed (bad IPPV packet). Please call.</TD></TR>
     *          <TR><TD>22</TD><TD><QUOTE>Special<QUOTE> reason bit set. Please call.</TD></TR>
     *          <TR><TD>25</TD><TD>Inserted card is not a TV viewing card.</TD></TR>
     *          <TR><TD>26</TD><TD>Preparation of the new card in progress. Please wait.</TD></TR>
     *          <TR><TD>27</TD><TD>This VOD service isn't addressed to your viewing card.</TD></TR>
     *          <TR><TD>28</TD><TD>Inserted card is being initialised. Please wait.</TD></TR>
     *          <TR><TD>29</TD><TD>Unviewable service. Waiting for approval.</TD></TR>
     *          <TR><TD>255</TD><TD>Undefined OSD. Unable to resolve CA OSD.</TD></TR>
     *          </TABLE>
     *          </P>
     *          <P><I>
     *          The exact wording of the OSDs may be determined by the broadcaster
     *          in accordance with the descriptions listed above.
     *          </I></P>
     *
     * @throws  IVGActionFailedException if an error occurred
     */
    public int getCaOsdNumber() throws IVGActionFailedException
    {
    	final int status = getOptionInfo(eventHandle, optionIndex, INFO_CA_OSD_NUMBER);

        throwException(status);

        return returnInt;
    }

    /**
     * Creates a new IVGPurchaseOption object using the request handle and
     * option index provided.
     * <P STYLE="color: red"><B>IMPORTANT:</B>
     * {@link com.nds.core.iVideoGuard.IVGCaStatus#getPurchaseOption(int)}
     * should always be used to create a <CODE>IVGPurchaseOption</CODE> object.
     * This constructor should not be called directly.</P>
     *
     * @param   requestHandle   A request handle received from the iVerifier
     * @param   index           A purchase option index that indexes a
     *                          particular option within the group of options
     *                          associated with the request handle
     */
    public IVGPurchaseOption(int requestHandle, int index)
    {
        eventHandle = requestHandle;
        optionIndex = index;
    }
}
//[FEATURE_IVG_END]//