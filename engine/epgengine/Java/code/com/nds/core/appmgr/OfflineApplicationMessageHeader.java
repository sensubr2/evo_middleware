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
 *  Task/Module Name    :  com.nds.core.appmgr.OfflineApplicationMessageHeader object implementation
 *  File Name           :  OfflineApplicationMessageHeader.java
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
 * The <code>OfflineApplicationMessageHeader</code> is a class that represents the header part for
 * the <code>OfflineApplicationMessage</code>.
 */
public class OfflineApplicationMessageHeader {

    /** Possible values for application IDs.*/
    public interface ApplicationID {
        /**
         * Invalid application id.
         */
        public static final int INVALID = 200;
        /**
         * Application id representing interactive applications.
         */
        public static final int ITV = 201;
        /**
         * Application id representing EPG.
         */
        public static final int EPG = 202;
        /**
         * Application id representing all applications.
         */
        public static final int ALL = 203;
    }

    /** Possible values for Message Priorities.*/
    public interface MessagePriority {
        /**
         * Representing low priority for message.
         */
        public static final int LOW = 300;
        /**
         * Representing medium priority for message.
         */
        public static final int MEDIUM = 301;
        /**
         * Representing high priority for message.
         */
        public static final int HIGH = 302;
    }

    private static final int INVALID_MSG_ID = -1;

    /** Private fields */
    private String senderAppName;
    private String recieverAppName;
    private String messageName;
    private byte[] senderData;
    private int messageId;
    private int senderId;
    private int receiverId;
    private int priority;
    private int messageSize;

     /**
      * Constructor to create ApplicationConfig instance for creating an application.
      * receiver id and priority will be by default initialized as {@link ApplicationID#ALL}
      * and {@link MessagePriority#LOW}.
      */
    public OfflineApplicationMessageHeader()
    {
        natFillSenderId();
        this.receiverId = ApplicationID.ALL;
        this.priority = MessagePriority.LOW;
        this.messageId = INVALID_MSG_ID;
    }

    /**
     * Protected Constructor with AppId - to be used internally.
     */
    OfflineApplicationMessageHeader(int messageId)
    {
        this.messageId = messageId;
    }

    /**
     * Sets the recieverAppName for Message.
     *
     * @param   recieverAppName    Name of the application for which this message is to be sent.
     * First 64 characters of the name will be considered if recieverAppName is more than 64 characters.
     * These changes will be reflected in original mesage if message exists.
     */
    public void setRecieverAppName(String recieverAppName)
    {
        this.recieverAppName = recieverAppName;
        if(this.messageId != INVALID_MSG_ID)
        {
            natReplaceheader();
        }
    }

    /**
     * Sets the messageName for Message.
     *
     * @param   messageName    Name of the message.
     * First 64 characters of the name will be considered if messageName is more than 64 characters.
     * These changes will be reflected in original mesage if message exists.
     */
    public void setMessageName(String messageName)
    {
        this.messageName = messageName;
        if(this.messageId != INVALID_MSG_ID)
        {
            natReplaceheader();
        }
    }

    /**
     * Sets the senderAppName for Message.
     *
     * @param   senderAppName    Sender Application Name.
     * First 64 characters of the name will be considered if senderAppName is more than 64 characters.
     * These changes will be reflected in original mesage if message exists.
     */
    public void setSenderAppName(String senderAppName)
    {
        this.senderAppName = senderAppName;
        if(this.messageId != INVALID_MSG_ID)
        {
            natReplaceheader();
        }
    }

    /**
     * Sets the senderData for Message.
     *
     * @param   senderData    Additional information to be kept in <code>OfflineApplicationMessageHeader</code>.
     * These changes will be reflected in original mesage if message exists.
     */
    public void setClientAdditionalHeaderData(byte[] data)
    {
        this.senderData = data;
        if(this.messageId != INVALID_MSG_ID)
        {
            natReplaceheader();
        }
    }

    /**
     * Sets the prioroty for Message.
     *
     * @param   Priority for the message.
     * These changes will be reflected in original mesage if message exists.
     */
    public void setPriority(int priority)
    {
        if( (priority < MessagePriority.LOW) || (priority > MessagePriority.HIGH) )
        {
            this.priority = MessagePriority.LOW;
        }
        else
        {
            this.priority = priority;
        }
        if(this.messageId != INVALID_MSG_ID)
        {
            natReplaceheader();
        }
    }

    /**
     * Sets the receiverId for Message.
     *
     * @param   receiverId for the message.
     * These changes will be reflected in original mesage if message exists.
     */
    public void setReceiverId(int receiverId)
    {
        if( (receiverId < ApplicationID.INVALID) || (receiverId > ApplicationID.ALL) )
        {
            this.receiverId = ApplicationID.ALL;
        }
        else
        {
            this.receiverId = receiverId;
        }
        if(this.messageId != INVALID_MSG_ID)
        {
            natReplaceheader();
        }
    }

    /**
     * Gets the senderId.
     *
     * @return   Sender Application ID for the message.
     */
    public int getSenderId()
    {
        return this.senderId;
    }

    /**
     * Gets the receiverId.
     *
     * @return   Receiver Application ID for the message.
     */
    public int getReceiverId()
    {
        return this.receiverId;
    }

    /**
     * Gets the priority.
     *
     * @return   priority associated for the message.
     */
    public int getPriority()
    {
        return this.priority;
    }

    /**
     * Gets the senderAppName.
     *
     * @return   Sender application name if any else null.
     */
    public String getSenderAppName()
    {
        return this.senderAppName;
    }

    /**
     * Gets the recieverAppName.
     *
     * @return   Receiver application name if any else null.
     */
    public String getRecieverAppName()
    {
        return this.recieverAppName;
    }

    /**
     * Gets the messageName.
     *
     * @return   Message name  if any else null.
     */
    public String getMessageName()
    {
        return this.messageName;
    }

    /**
     * Gets the senderData set while sending message by sender application.
     *
     * @return   Additional information kept in <code>OfflineApplicationMessageHeader</code>  if any else null.
     */
    public byte[] getClientAdditionalHeaderData()
    {
        return this.senderData;
    }

    /** Default access - can be accessed package level - application should not be bale to get message size and message Id*/
    int getMessageId()
    {
        return this.messageId;
    }

    int getMessageSize()
    {
        return this.messageSize;
    }
    /** native methods*/
    private native void natFillSenderId();
    private native void natReplaceheader();
}