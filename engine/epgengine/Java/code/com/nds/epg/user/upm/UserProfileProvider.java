//[FEATURE_DUPM_SUPPORT_START]//
/****************************************************************************
 *  Copyright (c) 2011  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.epg.user.upm
 *  File Name           :  UserProfileProvider.java
 *  Author              :  Devendhiran Subbaiah
 *  Originated          :
 *
 *  Description         :  Manage User Profile Provider information.
 *
 ******************************************************************************/
package com.nds.epg.user.upm;

/**
 * <code>UserProfileProvider</code> defines interfaces to create property,
 * request and get the response.
 * 
 * <p>
 * <strong>For Example: </strong>
 * <p>
 * <strong> USECASE 1: If application is interested in setting the rating of the
 * content then they need to set the below fields: </strong>
 * 
 * <p>
 * <B>Code Snippet:</B>
 * 
 * <pre>
 * UserManager userManager = UserManager.getInstance();
 * UserProfileProvider provider = userManager.getUserProfileProvider();
 * 
 * // Create input params
 * Hashtable reqData = new Hashtable();
 * reqData.put(new Integer(UserProfilePropertyFilterTypes.LOCATOR), locator);
 * reqData.put(new Integer(UserProfilePropertyFilterTypes.PROFILE_ID), new Integer(1));
 * reqData.put(new Integer(UserProfilePropertyFilterTypes.PANEL_ID), new Integer(100));
 * 
 * // Rating value
 * Integer userRatingValue = new Integer(5);
 * 
 * // Create user property for set user rating
 * UserProfileProperty[] property = new UserProfileProperty[1];
 * property[0] = provider.createUserProfileProperty(
 * 		UserProfilePropertyType.PROPERTY_TYPE_USER_RATING);
 * property[0].setInputData(reqData);
 * property[0].setValue(userRatingValue);
 * 
 * UserProfileRequest request = provider.createUserProfileRequest(
 * 		UserProfileRequest.REQUEST_TYPE_SET, property);
 * 
 * // If application is interested in response then listener need to be registered
 * request.registerUserProfileRequestListener(UserProfileRequestListener);
 * 
 * // Send the request to the user profile manager
 * int status = request.send();
 * 
 * // UserProfileRequestListener#notifyResponse(UserProfileResponseEvent responseEvent)
 * // will be notified with the registered listener
 * 
 * // Application can query the response using 
 * provider.getUserProfileResponse(UserProfileRequest);
 * 
 * // Application must destroy the request once they done with the request object by
 * request.destroy();
 *  
 * <strong> 
 * USECASE 2: Getting the subscription status </strong>
 * 
 * // Create user property for subscription status
 * final UserProfileProperty[] property1 = new UserProfileProperty[1];
 * 
 * property1[0] = provider
 *  .createUserProfileProperty(UserProfilePropertyType.PROPERTY_TYPE_NPVR_SUBSCRIPTION_INFO);
 * 
 * // Create the request object
 * final UserProfileRequest request = provider.createUserProfileRequest(
 *              UserProfileRequest.REQUEST_TYPE_GET, property1);
 * 
 * // Send the request to the user profile manager
 * try {
 *      final int status = request.send();
 * } catch (UserProfileException e) {
 *      // Failed to send the response 
 * }
 * 
 * // Application can query the response,
 * UserProfileResponse response = provider.getUserProfileResponse(request);
 * 
 * // Can get the status from response.getStatus() and
 * // response.getUserProfilePropertyDescription() will give result
 * 
 * UserProfileResponseStatus status = response.getStatus();
 * 
 * UserProfilePropertyDescription[] propDesc = response.getUserProfilePropertyDescription();
 * 
 * for (int i = 0; i < propDesc.length; i++) {
 * 		UserProfileProperty prop = propDesc[i]
 * 				.getUserProfileProperty();
 * 		switch (prop.getType()) {
 * 		case UserProfilePropertyType.PROPERTY_TYPE_NPVR_SUBSCRIPTION_INFO:
 * 			SubscriptionInfo subInfo = (SubscriptionInfo) prop.getValue();
 * 			// subInfo.getStatus() will give subscription status.
 * 			break;
 * 		}
 * 	}
 * 
 *  * <strong> 
 * USECASE 3: Getting the house hold id </strong>
 * 
 * // Create user property for provision info
 * final UserProfileProperty[] property2 = new UserProfileProperty[1];
 * 
 * property2[0] = provider
 *  .createUserProfileProperty(UserProfilePropertyType.PROPERTY_TYPE_HOUSE_HOLD_ID);
 * 
 * // Create the request object
 * final UserProfileRequest request = provider.createUserProfileRequest(
 *              UserProfileRequest.REQUEST_TYPE_GET, property2);
 * 
 * // Send the request to the user profile manager
 * try {
 *      final int status = request.send();
 * } catch (UserProfileException e) {
 *      // Failed to send the response 
 * }
 * 
 * // Application can query the response,
 * UserProfileResponse response = provider.getUserProfileResponse(request);
 * 
 * // Can get the status from response.getStatus() and
 * // response.getUserProfilePropertyDescription() will give result
 * 
 * UserProfileResponseStatus status = response.getStatus();
 * 
 * UserProfilePropertyDescription[] propDesc = response.getUserProfilePropertyDescription();
 * 
 * for (int i = 0; i < propDesc.length; i++) {
 * 		UserProfileProperty prop = propDesc[i]
 * 				.getUserProfileProperty();
 * 		switch (prop.getType()) {
 * 		case UserProfilePropertyType.PROPERTY_TYPE_HOUSE_HOLD_ID:
 * 			String houseHoldId = (String) prop.getValue();
 * 			break;
 * 		}
 * 	}
 * 
 * <strong> 
 * USECASE 4: Getting the most recent house hold id value </strong>
 *
 * // Create user property for provision info
 * final UserProfileProperty[] property2 = new UserProfileProperty[1];
 * 
 * property2[0] = provider
 *  .createUserProfileProperty(UserProfilePropertyType.PROPERTY_TYPE_HOUSE_HOLD_ID);
 * 
 * // Create the request object
 * final UserProfileRequest request = provider.createUserProfileRequest(
 *              UserProfileRequest.REQUEST_TYPE_GET_RECENT_DATA, property2);
 * 
 * // application has to register
 * request.registerUserProfileRequestListener(UserProfileRequestListener);
 *
 * // Send the request to the user profile manager
 * try {
 *      final int status = request.send();
 * } catch (UserProfileException e) {
 *      // Failed to send the response 
 * }
 *
 * // UserProfileRequestListener#notifyResponse(UserProfileResponseEvent responseEvent)
 * // will be notified with the registered listener
 * 
 * // Application can query the response using 
 * provider.getUserProfileResponse(UserProfileRequest);
 *
 * // Can get the status from response.getStatus() and
 * // response.getUserProfilePropertyDescription() will give result
 * 
 * UserProfileResponseStatus status = response.getStatus();
 * 
 * UserProfilePropertyDescription[] propDesc = response.getUserProfilePropertyDescription();
 * 
 * for (int i = 0; i < propDesc.length; i++) {
 * 		UserProfileProperty prop = propDesc[i]
 * 				.getUserProfileProperty();
 * 		switch (prop.getType()) {
 * 		case UserProfilePropertyType.PROPERTY_TYPE_HOUSE_HOLD_ID:
 * 			String hhid = (String) prop.getValue();
 * 			break;
 * 		}
 * }
 *
 * <strong> USECASE 5: Monitor provision info and subscription info </strong>
 * int[] propertyTypeArr = {UserProfilePropertyType.PROPERTY_TYPE_HOUSE_HOLD_ID,
 * 				 UserProfilePropertyType.PROPERTY_TYPE_UPM_SERVER_INFO,
 * 				 UserProfilePropertyType.PROPERTY_TYPE_NPVR_SUBSCRIPTION_INFO};
 * 
 * provider.addPropertyChangeListener(propertyTypeArr, PropertyChangeListener);
 * 
 * // PropertyChangeListener.notifyPropertyChange(PropertyChangeEvent event) will be notified
 * 
 * UserProfilePropertyDescription[] propDesc = event.getUserProfilePropertyDescription();
 * 
 * for (int i = 0; i < propDesc.length; i++) {
 * 		UserProfileProperty prop = propDesc[i]
 * 				.getUserProfileProperty();
 * 		switch (prop.getType()) {
 * 		case UserProfilePropertyType.PROPERTY_TYPE_HOUSE_HOLD_ID:
 * 			String houseHoldId = (String) prop.getValue();
 * 			break;
 * 		case UserProfilePropertyType.PROPERTY_TYPE_NPVR_SUBSCRIPTION_INFO:
 * 			SubscriptionInfo subInfo = (SubscriptionInfo) prop
 * 					.getValue();
 * 			break;
 * 		case UserProfilePropertyType.PROPERTY_TYPE_CMDC_SERVER_INFO:
 * 		case UserProfilePropertyType.PROPERTY_TYPE_UPM_SERVER_INFO:
 * 		case UserProfilePropertyType.PROPERTY_TYPE_PPS_SERVER_INFO:
 * 		case UserProfilePropertyType.PROPERTY_TYPE_PRM_SERVER_INFO:
 * 			ServerInfo servInfo = (ServerInfo)prop.getValue();
 * 			break;
 * 		}
 * }
 * 
 * <strong> 
 * USECASE 6: Getting the catalog id </strong>
 * 
 * // Create user property for provision info
 * final UserProfileProperty[] property3 = new UserProfileProperty[1];
 * 
 * property3[0] = provider
 *  .createUserProfileProperty(UserProfilePropertyType.PROPERTY_TYPE_VOD_CATALOG_ID);
 * 
 * // Create the request object
 * final UserProfileRequest request = provider.createUserProfileRequest(
 *              UserProfileRequest.REQUEST_TYPE_GET, property3);
 * 
 * // Send the request to the user profile manager
 * try {
 *      final int status = request.send();
 * } catch (UserProfileException e) {
 *      // Failed to send the response 
 * }
 * 
 * // Application can query the response,
 * UserProfileResponse response = provider.getUserProfileResponse(request);
 * 
 * // Can get the status from response.getStatus() and
 * // response.getUserProfilePropertyDescription() will give result
 * 
 * UserProfileResponseStatus status = response.getStatus();
 * 
 * UserProfilePropertyDescription[] propDesc = response.getUserProfilePropertyDescription();
 * 
 * for (int i = 0; i < propDesc.length; i++) {
 * 		UserProfileProperty prop = propDesc[i]
 * 				.getUserProfileProperty();
 * 		switch (prop.getType()) {
 * 		case UserProfilePropertyType.PROPERTY_TYPE_VOD_CATALOG_ID:
 * 			String catalogId = (String) prop.getValue();
 * 			break;
 * 		}
 * }
 * 
 * </p>
 */
public interface UserProfileProvider {

	/**
	 * Method to get the User Profile property object.
	 * 
	 * @param propertyType
	 *            can be any of the below, <br>
	 *            {@link UserProfilePropertyType#PROPERTY_TYPE_USER_RATING},<br>
	 *            {@link UserProfilePropertyType#PROPERTY_TYPE_USER_RATING_POST},<br>
	 *            {@link UserProfilePropertyType#PROPERTY_TYPE_HOUSE_HOLD_ID},<br>
	 *            {@link UserProfilePropertyType#PROPERTY_TYPE_NPVR_SUBSCRIPTION_INFO}
	 *            ,<br>
	 *            {@link UserProfilePropertyType#PROPERTY_TYPE_VOD_CATALOG_ID} ,<br>
	 *            {@link UserProfilePropertyType#PROPERTY_TYPE_TBR_SUBSCRIPTION_INFO}
	 *            ,<br>
	 *            {@link UserProfilePropertyType#PROPERTY_TYPE_TUNER_QUOTA_INFO}
	 *            ,<br>
	 *            {@link UserProfilePropertyType#PROPERTY_TYPE_DISK_QUOTA_INFO}
	 *            ,<br>
	 *            {@link UserProfilePropertyType#PROPERTY_TYPE_CMDC_REGION_ID}
	 * 
	 * @return UserProfileProperty object
	 * 
	 * @throws IllegalArgumentException
	 *             If the propertyType other than mentioned above.
	 */
	public UserProfileProperty createUserProfileProperty(final int propertyType);

	/**
	 * Method to set the request data and operation type for which user data
	 * requested for.
	 * 
	 * <p>
	 * Application will provide the Request data along with the request type.
	 * The request will be a set of
	 * <code><Property type, Input filters, Property value></code>.
	 * </p>
	 *
	 *<p>
	 * Note: Example usecase for parameter reqType {@link UserProfileRequest#REQUEST_TYPE_GET_RECENT_DATA}
	 * is when application is intrested in fetching most recent data of 
	 * {@link UserProfilePropertyType#PROPERTY_TYPE_HOUSE_HOLD_ID}
	 *</p>
	 * 
	 * @param reqType
	 *            Operation type that could be
	 *            {@link UserProfileRequest#REQUEST_TYPE_GET} or
	 *            {@link UserProfileRequest#REQUEST_TYPE_SET} or
	 *            {@link UserProfileRequest#REQUEST_TYPE_GET_RECENT_DATA}
	 * @param property
	 *            Request data consist of property type, input filters and
	 *            property value. {@link UserProfileProperty}
	 * @throws IllegalArgumentException
	 *             If input parameter is other than reqType mentioned or <br>
	 *             if the property passed is null or <br>
	 *             if property set improper
	 * 
	 * @see UserProfileRequest
	 */
	public UserProfileRequest createUserProfileRequest(final int reqType,
			final UserProfileProperty[] property);

	/**
	 * Method to get the response data
	 * 
	 * <strong>NOTE:</strong> {@link UserProfileRequest#destroy()} should be
	 * called after completing the request even though failed to get the
	 * response
	 * 
	 * @param request
	 * 
	 * @return {@link UserProfileResponse} object
	 * 
	 * @throws UserProfileException
	 *             FAILED - when failed to get the response. <br>
	 *             INVALID_OPERATION - called before response sent or after
	 *             cancel or destroy called. <br>
	 *             REQUEST_IN_PROGRESS - called before response received.
	 * @throws IllegalArgumentException
	 *             If the request is null
	 */
	public UserProfileResponse getUserProfileResponse(
			final UserProfileRequest request) throws UserProfileException;

	/**
	 * Method to add the User profile property change listener for the property
	 * types.
	 * 
	 * <p>
	 * When any of the user profile property values changed, application will be
	 * notified using this registered listener.
	 * </p>
	 * 
	 * @param propertyType
	 *            Array of Property types which needs change notification.<br>
	 *            Can be any of below,<br>
	 *            {@link UserProfilePropertyType#PROPERTY_TYPE_HOUSE_HOLD_ID} <br>
	 *            {@link UserProfilePropertyType#PROPERTY_TYPE_CMDC_SERVER_INFO}
	 *            ,<br>
	 *            {@link UserProfilePropertyType#PROPERTY_TYPE_UPM_SERVER_INFO},<br>
	 *            {@link UserProfilePropertyType#PROPERTY_TYPE_PPS_SERVER_INFO},<br>
	 *            {@link UserProfilePropertyType#PROPERTY_TYPE_PRM_SERVER_INFO},<br>
	 *            {@link UserProfilePropertyType#PROPERTY_TYPE_NPVR_SUBSCRIPTION_INFO}
	 *            ,<br>
	 *            {@link UserProfilePropertyType#PROPERTY_TYPE_VOD_CATALOG_ID} ,<br>
	 *            {@link UserProfilePropertyType#PROPERTY_TYPE_TBR_SUBSCRIPTION_INFO}
	 *            ,<br>
	 *            {@link UserProfilePropertyType#PROPERTY_TYPE_TUNER_QUOTA_INFO}
	 *            ,<br>
	 *            {@link UserProfilePropertyType#PROPERTY_TYPE_DISK_QUOTA_INFO}
	 *            ,<br>
	 *            {@link UserProfilePropertyType#PROPERTY_TYPE_CMDC_REGION_ID}
	 * 
	 * @param listener
	 *            {@link PropertyChangeListener} object which needs to be
	 *            notified.
	 * 
	 * @throws IllegalArgumentException
	 *             If propertyType is null or <br>
	 *             If propertyType array size is zero or <br>
	 *             If propertyType other than mentioned above or <br>
	 *             if listener is null
	 */
	public void addPropertyChangeListener(final int[] propertyType,
			final PropertyChangeListener listener);

	/**
	 * Method to remove the listener object
	 * 
	 * @param propertyType
	 *            Property don't need change notification which was registered
	 *            already with the <br>
	 *            {@link #addPropertyChangeListener(int[], PropertyChangeListener)}
	 * 
	 * @param listener
	 *            {@link PropertyChangeListener} object which needs to removed.
	 * 
	 * @throws IllegalArgumentException
	 *             If propertyType is null or <br>
	 *             If propertyType array size is zero or <br>
	 *             If propertyType other than mentioned above or <br>
	 *             if propertyType doesn't registered earlier or <br>
	 *             If listener is null
	 */
	public void removePropertyChangeListener(final int[] propertyType,
			final PropertyChangeListener listener);
}
//[FEATURE_DUPM_SUPPORT_END]//
