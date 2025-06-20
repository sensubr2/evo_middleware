/* ***************************************************************************
 *  Copyright (c) 2002-2003  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  EPG Engine
 *  Task/Module Name    :  com.nds.core.appmgr.ApplicationMessageFilter object implementation
 *  File Name           :  ApplicationMessageFilter.java
 *  Author              :  Mazahir Andaleeb
 *  Originated          :
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.0  $$Author:   mazahira  $$Date:   May 17 2011 18:53:00  $
 *
 ******************************************************************************/

package com.nds.core.appmgr;

/**
 * The <code>ApplicationMessageFilter</code> is a class that represents the application message filter
 * used to read message. <code>ApplicationMessageFilter</code> is applicable only for offline messages.
 */
public class ApplicationMessageFilter {

    /** Possible values for Message Filter type*/
    public interface MessageFilterType {
        /**
         * Filter type for all applications.
         */
        public static final int ALL_MESSAGES = 100;

        /**
         * Filetr type for messages sent by priority. Permissible value for filter value for this filter type
         * is {@link com.nds.core.appmgr.OfflineApplicationMessageHeader.MessagePriority#LOW},
         * {@link com.nds.core.appmgr.OfflineApplicationMessageHeader.MessagePriority#MEDIUM},
         * and {@link com.nds.core.appmgr.OfflineApplicationMessageHeader.MessagePriority#HIGH}.
         */
        public static final int PRIORITY = 101;

        /**
         * Filetr type for messages sent by any application (ITV or EPG). Permissible value for filter value for this filter type
         * is {@link com.nds.core.appmgr.OfflineApplicationMessageHeader.ApplicationID#ITV},
         * {@link com.nds.core.appmgr.OfflineApplicationMessageHeader.ApplicationID#EPG},
         * and {@link com.nds.core.appmgr.OfflineApplicationMessageHeader.ApplicationID#ALL}.
         */
        public static final int SENDER_ID = 102;

        /**
         * Filetr type for messages sent for any application (ITV or EPG). Permissible value for filter value for this filter type
         * is {@link com.nds.core.appmgr.OfflineApplicationMessageHeader.ApplicationID#ITV},
         * {@link com.nds.core.appmgr.OfflineApplicationMessageHeader.ApplicationID#EPG},
         * and {@link com.nds.core.appmgr.OfflineApplicationMessageHeader.ApplicationID#ALL}.
         */
        public static final int RECEIVER_ID = 103;

        /**
         * Filetr type for messages sent by any application by name(ITV or EPG). For using this filter type,
         * sender applications name must be provided using {@link ApplicationMessageFilter#setSenderAppName}.
         */
        public static final int SENDER_APP_NAME = 104;

        /**
         * Filetr type for messages sent for any application by name(ITV or EPG). For using this filter type,
         * sender applications name must be provided using {@link ApplicationMessageFilter#setRecieverAppName}.
         */
        public static final int RECEIVER_APP_NAME = 105;

        /**
         * Filetr type for messages sent with name. For using this filter type,
         * sender applications name must be provided using {@link ApplicationMessageFilter#setMessageName}.
         */
        public static final int MESSAGE_NAME = 106;

    }

    /** Private fields */
    private String senderAppName;
    private String recieverAppName;
    private String messageName;
    private int filterType;
    private int filterValue;


     /**
     * Constructor to create <code>ApplicationMessageFilter</code> instance for reading offline messages.
     * Creates <code>ApplicationMessageFilter</code> with filter type {@link MessageFilterType#ALL_MESSAGES}.
     */
    public ApplicationMessageFilter()
    {
        this.filterType = MessageFilterType.ALL_MESSAGES;
    }


    /**
    * Sets the filterType.
    *
    * @param   filterType    Filter Type. Valid values for filter type
    * defined in {@link MessageFilterType}.
    */
    public void setFilterType(int filterType)
    {
        this.filterType = filterType;
    }

    /**
    * Sets the filterValue.
    *
    * @param   filterValue    Filter value. For valid values of filterValue for any filterType
    * see individual filterTypes defined in {@link MessageFilterType}
    */
    public void setFilterValue(int filterValue)
    {
        this.filterValue = filterValue;
    }

    /**
    * Sets the senderAppName.
    *
    * @param   senderAppName    Sender Application Name.
    */
    public void setSenderAppName(String senderAppName)
    {
        this.senderAppName = senderAppName;
    }

    /**
    * Sets the recieverAppName.
    *
    * @param   recieverAppName    Receiver Application Name.
    */
    public void setRecieverAppName(String recieverAppName)
    {
        this.recieverAppName = recieverAppName;
    }

    /**
    * Sets the messageName.
    *
    * @param   messageName    Message Name.
    */
    public void setMessageName(String messageName)
    {
        this.messageName = messageName;
    }

    /**
    * Gets the filterType.
    *
    * @return   message filter type.
    */
    public int getFilterType()
    {
        return this.filterType;
    }

    /**
    * Gets the filterValue.
    *
    * @return   filter value.
    */
    public int getFilterValue()
    {
        return this.filterValue;
    }

    /**
    * Gets the senderAppName.
    *
    * @return   Sender Application name if any else null.
    */
    public String getSenderAppName()
    {
        return this.senderAppName;
    }

    /**
    * Gets the recieverAppName.
    *
    * @return   Reciever Application name if any else null.
    */
    public String getReceiverAppName()
    {
        return this.recieverAppName;
    }

    /**
    * Gets the messageName.
    *
    * @return   Message name if any else null.
    */
    public String getMessageName()
    {
        return this.messageName;
    }

    /** native methods if any*/
}