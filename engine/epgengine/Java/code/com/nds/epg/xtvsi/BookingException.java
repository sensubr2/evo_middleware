/* ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems              *
 *                                                                              *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L               *
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.        *
 * without whose prior written permission its contents must not be published,   *
 * adapted or reproduced in any form or disclosed or issued to any third party. *
 ********************************************************************************
 *                                                                              *
 *  Project Name        :  VMEngine                                             *
 *  Task/Module Name    :  com.nds.epg.xtvsi                                    *
 *  File Name           :  BookingException.java                    *
 *  Author              :  Ramaraj Bijur                                        *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :  Interface to deal with various SI module             *
 *                      :                                                       *
 *                                                                              *
 ********************************************************************************
 *                                                                              *
 *  Last Modification  (Ref. PVCS for Modification History)                     *
 *  -------------------------------------------------------                     *
 *  $Revision:   1.3  $$Author:   dipankard  $$Date:   Jun 04 2007 23:10:18  $  *
 *                                                                              *
 ****************************************************************************** */
package com.nds.epg.xtvsi;

import com.nds.buildconfig.BuildConfig;

/**
 * <code>BookingException</code> represents the Exception for the event which
 * are related to the booking.
 * <p>
 * It will be thrown on different booking operations.
 * </p>
 */
public class BookingException extends Exception {

    /**
     * Exception Raised due to Invalid Parameters
     */
    public static final int INVALID_PARAMETER = 0;

    /**
     * Exception Raised due to Booking Failure
     */
    public static final int BOOKING_FAILED = 1;

    /**
     * Exception Raised due if Cancel Fails
     */
    public static final int CANCEL_FAILED = 2;

    /**
     * Exception Raised due if event not found
     */
    public static final int EVENT_NOT_FOUND = 3;

    /**
     * Exception Raised in case of Invalid Event
     */
    public static final int INVALID_EVENT = 4;

    /**
     * Exception Raised in case of invalid filters
     */
    public static final int INVALID_FILTER = 5;

    /**
     * Exception Raised if Get Failed
     */
    public static final int GET_FAILED = 6;

    /**
     * Exception Raised if set fails
     */
    public static final int SET_FAILED = 7;

    /**
     * Exception Raised if list is empty
     */
    public static final int LIST_EMPTY = 8;

    /**
     * Exception Raised if list creation fails
     */
    public static final int LIST_CREATION_FALIED = 9;

    /**
     * Exception Raised if event not booked
     */
    public static final int EVENT_NOT_BOOKED = 10;

    /**
     * Exception Raised if event is not recorded
     */
    public static final int EVENT_NOT_RECORDED = 11;

    /**
     * Exception Raised if XTV Fails
     */
    public static final int XTV_FAILED = 12;

    /**
     * Exception Raised if event is already booked
     */
    public static final int ALREADY_BOOKED = 13;

    /**
     * Exception Raised if maximum number of bookings is exceeded
     */
    public static final int EXCEEDS_MAX_BOOKINGS = 14;

    /**
     * Exception Raised if event is not booked as Collection
     */
    public static final int EVENT_NOT_FOUND_IN_COLLECTION = 15;

    /**
     * Exception Raised if event merging fails
     */
    public static final int UNABLE_TO_MEARGE_EVENT_WITH_COLLECTION = 16;

    /**
     * Exception Raised if unable to set the collection property
     */
    public static final int UNABLE_TO_SET_COLLECTION_PROPERTY = 17;

    /**
     * Exception Raised if unable to get the collection property
     */
    public static final int UNABLE_TO_GET_COLLECTION_PROPERTY = 18;

    /**
     * Exception Raised if unable to delete the collection
     */
    public static final int UNABLE_TO_DELETE_COLLECTION = 19;

    /**
     * Exception Raised if maximum number of collection bookings is exceeded
     */
    public static final int EXCEEDS_MAX_COLLECTION_BOOKINGS = 20;

    /**
     * Exception Raised if maximum number of Series link bookings is exceeded
     */
    public static final int UNSUPPORTED_OPERATION = 21;

    /**
     * Exception Raised if system time is not available.
     */
    public static final int SYSTEM_TIME_NOT_AVAILABLE = 22;

    /**
     * skip points operation failed.
     */
    public static final int BOOKMARK_FAILED = 23;

    /**
     * bookmark limit exceeds for this recorded program.
     */
    public static final int EXCEEDS_MAX_BOOKMARKS = 24;

    /**
     * Exception raised if smart card is not authorized for recording.
     */
    public static final int XTV_NOT_SUPPORTED = 25;

    /**
     * Exception raised if smart card is not inserted for current tuned
     * scrambled service
     */
    public static final int CARD_NOT_INSERTED = 26;

    /**
     * Exception raised if smart card is not paired with box for current tuned
     * scrambled service
     */
    public static final int CARD_NOT_PAIRED = 27;

    /**
     * Exception raised if booking type is not correct in current context
     */
    public static final int INCORRECT_BOOKING_TYPE = 28;

    /**
     * Exception raised if Engine fails to get OPPV Identifier from Catalog.
     */
    public static final int OPPV_IDENTIFIER_QUERY_FAILED = 29;

    /**
     * Exception raised if the remote server cannot process the request.
     */
    public static final int BOOKING_PROCESSING_FAILURE = 30;

    /**
     * Exception raised if the booking being done raises a conflict on the server.
     */
    public static final int BOOKING_CONFLICT = 31;

    /**
     * Exception raised if no hard disk is connected in the server.
     */
    public static final int NO_MEDIA = 32;

    /**
     * Exception raised if sufficient space is not there in the hard disk connected to the server .
     */
    public static final int MEDIA_NO_SPACE = 33;

    /**
     * Exception raised if an error occurs in the hard disk connected to the server.
     */
    public static final int MEDIA_ERROR = 34;

    /**
     * Exception raised if the event being tried to book requires a purchase.
     */
    public static final int PURCHASE_REQUIRED = 35;

    /**
    * Exception raised if booking server is unavailble.
    */
    public static final int BOOKING_SERVER_NOT_PRESENT = 36;

    /**
     * Message Id of the Exception.
     */
    private int msgID;

    /**
     * Constructor which takes a message id is as the input.
     * 
     * @param msgID
     */
    public BookingException(final int msgID) {
        this.msgID = msgID;
    }

    /**
     * Constructor which takes a message id and strings are the input.
     * 
     * @param msgID
     * @param msg
     */
    public BookingException(final int msgID, final String msg) {
        super(msg);
        this.msgID = msgID;
    }

    /**
     * Method reterview the message id.
     * 
     * @return the message id.
     */
    public long getMessageId() {
        return msgID;
    }

    /**
     * Gets the reason for the message in String
     * 
     * @see java.lang.Throwable#getMessage()
     */
    public String getMessage() {
        return (getMessage(msgID));
    }

    /**
     * Gets the reason for the message in String
     * 
     * @param exceptionID
     *            exception identifier range 0 - 14
     * 
     * @return String message
     */
    public static String getMessage(final int exceptionID) {

        String message = null;

        if (BuildConfig.IS_DEBUG_BUILD) {
            switch (exceptionID) {
            case INVALID_PARAMETER:
                message = "Invalid parameter type";
                break;
            case BOOKING_FAILED:
                message = "Booking an event Failed";
                break;
            case CANCEL_FAILED:
                message = "Booking cancel Failed";
                break;
            case EVENT_NOT_FOUND:
                message = "Event not found";
                break;
            case INVALID_EVENT:
                message = "Invalid Event";
                break;
            case INVALID_FILTER:
                message = "Invalid Filter";
                break;
            case GET_FAILED:
                message = "Unable to get";
                break;
            case SET_FAILED:
                message = "Unable to set";
                break;
            case LIST_EMPTY:
                message = "List Empty";
                break;
            case LIST_CREATION_FALIED:
                message = "List creation failed";
                break;
            case EVENT_NOT_BOOKED:
                message = "Event Not Booked";
                break;
            case EVENT_NOT_RECORDED:
                message = "Event not recorded";
                break;
            case XTV_FAILED:
                message = "XTV general exception";
                break;

            case ALREADY_BOOKED:
                message = "The Event is already Booked";
                break;

            case EXCEEDS_MAX_BOOKINGS:
                message = "Exceeds the allowed maximum number of bookings";
                break;
            case EVENT_NOT_FOUND_IN_COLLECTION:
                message = "Event not found in Collection";
                break;

            case UNABLE_TO_MEARGE_EVENT_WITH_COLLECTION:
                message = "Event merging fails";
                break;

            case UNABLE_TO_SET_COLLECTION_PROPERTY:
                message = "Unable to set collection property";
                break;

            case UNABLE_TO_GET_COLLECTION_PROPERTY:
                message = "Unable to get collection property";
                break;

            case UNABLE_TO_DELETE_COLLECTION:
                message = "Unable to delete the collection";
                break;

            case EXCEEDS_MAX_COLLECTION_BOOKINGS:
                message = "Maximum number of collection bookings is exceeded";
                break;

            case UNSUPPORTED_OPERATION:
                message = "Operation not supported";
                break;

            case SYSTEM_TIME_NOT_AVAILABLE:
                message = "System Time Not Available";
                break;

            case OPPV_IDENTIFIER_QUERY_FAILED:
                message = "Unable to get OPPV ID";
                break;

            case BOOKING_PROCESSING_FAILURE:
                message = "Cannot process the booking request";
                break;

            case BOOKING_CONFLICT:
                message = "Conflict while booking";
                break;

            case NO_MEDIA:
                message = "No Media Present to book on";
                break;

            case MEDIA_NO_SPACE:
                message = "No Space in the Media";
                break;

            case MEDIA_ERROR:
                message = "Media Error";
                break;

            case PURCHASE_REQUIRED:
                message = "Purchase required";
                break;

            case BOOKING_SERVER_NOT_PRESENT:
                message = "Booking server not present";
                break;

            default:
                message = "Unkown reason";
                break;
            }
        }

        return message;
    }

}
