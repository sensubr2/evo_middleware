package com.nds.droid.app.testcases.Astro6ADynamicFilter;

import java.util.Hashtable;
import java.util.Vector;

import com.nds.droid.framework.util.TestLog;
import com.nds.epg.metadata.Classification;
import com.nds.epg.metadata.ClassificationTypes;
import com.nds.epg.metadata.MetadataDescriptor;
import com.nds.epg.metadata.MetadataDescriptorList;
import com.nds.epg.metadata.MetadataException;
import com.nds.epg.metadata.MetadataList;
import com.nds.epg.metadata.MetadataManager;
import com.nds.epg.metadata.MetadataPropertyType;
import com.nds.epg.metadata.MetadataRequest;
import com.nds.epg.metadata.MetadataResponseEvent;
import com.nds.epg.metadata.ParamBag;
import com.nds.epg.metadata.RequestInfo;

public class DynamicFilterHelper {

	/**
	 * 20sec wait time
	 * */
	public static final int TEST_WAIT_FOR_20_SEC = 60 * 1000;

	/**
	 * Language
	 * */
	public static final String TEST_LANG_VALUE = "eng";

	/**
	 * expand level
	 * */
	public static final int TEST_EXPAND_LEVEL = 3;

	/**
	 * 40 sec wait time
	 * */
	public static final int TEST_WAIT_FOR_40_SEC = 40 * 1000;

	/**
	 * Classification Type is Button
	 * */
	public static final int TEST_CLASSIFICATION_TYPE_BUTTON = 11;

	/**
	 * Classification Type is Filter
	 * */
	public static final int TEST_CLASSIFICATION_TYPE_FILTER = 24;

	/**
	 * Search Stall time
	 * */
	public static final int TEST_SEARCH_STALL_TIME = 50 * 1000;

	/**
	 *stall to Acquire IP
	 **/
	public static final int TEST_WIAT_FOR_IP_TO_ACQUIRE = 20 * 1000;

	/**
	 * Catalogue Id used in test cases for ASTRO HEAD END
	 **/
	public static final String TEST_CATALOGUE_ID_DROID_STRING = "24802";

	/**
	 * Region Id used in test cases for ASTRO HEAD END
	 **/
	public static final String TEST_REGION_ID_DROID_STRING = "24802";

	/**
	 * Catalogue Id used in test cases for ASTRO HEAD END
	 **/
	public static final int TEST_CATALOGUE_ID_DROID_INT = 24802;

	/**
	 * 
	 * Classification Id used in test cases for ASTRO HEAD END
	 * */
	public static String CLASSIFICATION_ID = "65504";
	
	/**
	 * 
	 * Classification Id used in test cases for filter type
	 * */
	//public static String CLASSIFICATION_ID_FILTER = "1115";
	public static String CLASSIFICATION_ID_FILTER = "1920";
	
	/**
	 * 
	 * Classification Id used in test cases for button type
	 * */
	//public static String CLASSIFICATION_ID_BUTTON = "818";
	
	/**
	 * 
	 * Classification Id used in test cases for button type
	 * */
	public static String CLASSIFICATION_ID_BUTTON = "1918";

	private String className = "DynamicFilterHelper ";
	private MetadataManager manager;
	private RequestInfo requestInfo;
	private boolean isclassificationIdGot;
	public static String classificationID;

	/**
	 * to make null all instances used in helper class
	 * */
	public void detroy() {

		manager = null;
		requestInfo = null;
	}

	/* constructor */
	public DynamicFilterHelper() {
		manager = MetadataManager.getInstance();
	}

	/**
	 * to get ParamBag
	 * 
	 * @param params
	 *            array of int.
	 * 
	 *            return ParamBag.
	 * */
	public ParamBag getParamBag(int[] params) throws IllegalArgumentException,
			MetadataException {
		ParamBag paramBag = manager.createParamBag(params);
		return paramBag;
	}

	/**
	 * 
	 * Method get Request Info instance
	 * 
	 * @param requestType
	 *            Request type that could be {@link #CLASSIFICATION_DETAIL} or
	 *            {@link #CLASSIFICATION_HIERARCHY} or {@link #CONTENT_DELIVERY}
	 *            or {@link #CONTENT_DETAIL} or {@link #CONTENT_OFFER_LIST} or
	 *            {@link #CONTENT_OFFER_PROPERTY} or {@link #CATALOGUE_ID}
	 * @param reqDataTable
	 *            Request data table corresponding to the type passed i.e.
	 *            {@link Hashtable}
	 * 
	 *            retrun type RequestInfo
	 * 
	 */
	public RequestInfo getrequestInfo(int requestType, Hashtable reqDataTable) {

		requestInfo = manager.createRequestInfo();

		requestInfo.setRequestData(requestType, reqDataTable);
		TestLog.info("getrequestInfo 4");
		return requestInfo;
	}

	/**
	 * Method get create the <code>MetadataRequest</code> object.
	 * 
	 * <p>
	 * <code>MetadataRequest</code> object can be used to set information that
	 * is associated with request object like <code>RequestInfo</code>,
	 * <code>ParamBag</code> and <code>MetadataRequestListener</code>. <br>
	 * Application can make use of the same <code>MetadataRequest</code> object
	 * just by changing either of the above request parameters.
	 * </p>
	 * 
	 * @param reqInfo
	 *            {@link RequestInfo}
	 * @param reqParamBag
	 *            {@link ParamBag}
	 * @return {@link MetadataRequest}, Unique content request object.
	 * 
	 * 
	 */
	public MetadataRequest getMDMRequest(RequestInfo reqInfo,
			ParamBag reqParamBag) throws IllegalArgumentException,
			MetadataException {
		MetadataRequest metadataRequest = manager.createMetadataRequest(
				requestInfo, reqParamBag);
		return metadataRequest;
	}

	/**
	 * to destroy MDM request and respone
	 * 
	 * @param metadataRequest
	 *            {@link MetadataRequest}
	 * @param responseEvent
	 *            {@link MetadataResponseEvent}
	 * 
	 * */
	public boolean destroyAll(MetadataRequest metadataRequest,
			MetadataResponseEvent responseEvent) {

		boolean status = false;
		if (metadataRequest != null) {
			try {
				metadataRequest.destroy();
				status = true;
			} catch (MetadataException e) {
				e.printStackTrace();
			}

		}

		if (responseEvent != null) {
			responseEvent.destroy();
			status = true;
		}

		return status;
	}

	/**
	 * method to Get ClassificationKeys
	 * 
	 * 
	 * @return type :Vector
	 * 
	 * */

	public Integer[] getClassificationKeys() {
		Integer[] arrayOfClassificationKeys = new Integer[16];
		arrayOfClassificationKeys[0] = new Integer(ClassificationTypes.AZ);
		
		arrayOfClassificationKeys[1] = new Integer(ClassificationTypes.LISTING);
		
		arrayOfClassificationKeys[2] = new Integer(ClassificationTypes.CONTENT_TYPE);
		
		arrayOfClassificationKeys[3] = new Integer(ClassificationTypes.GENRE);
		
		arrayOfClassificationKeys[4] = new Integer(ClassificationTypes.LABEL);
		
		arrayOfClassificationKeys[5] = new Integer(ClassificationTypes.BARKER);
		
		arrayOfClassificationKeys[6] = new Integer(ClassificationTypes.CREDITS);
		
		arrayOfClassificationKeys[7] = new Integer(ClassificationTypes.EDITORIALLY_CONTROLLED);
		
		arrayOfClassificationKeys[8] = new Integer(ClassificationTypes.MEDIA);
		
		arrayOfClassificationKeys[9] = new Integer(ClassificationTypes.PARENTAL_RATING);
		
		arrayOfClassificationKeys[10] = new Integer(ClassificationTypes.PERSONALISED_RECOMMENDATIONS);
		
		arrayOfClassificationKeys[11] = new Integer(ClassificationTypes.PROMOTIONS);
		
		arrayOfClassificationKeys[12] = new Integer(ClassificationTypes.PROVIDE_GROUP);
		
		arrayOfClassificationKeys[13] = new Integer(ClassificationTypes.RANK);
		
		arrayOfClassificationKeys[14] = new Integer(ClassificationTypes.RANKING);
		
		arrayOfClassificationKeys[15] = new Integer(ClassificationTypes.RECOMMENDATIONS);
		

		return arrayOfClassificationKeys;
	}

	/**
	 * Method To get classification
	 * 
	 * @param metadataDescriptorList
	 *            {@link MetadataDescriptorList}
	 * */
	public Vector getClassification(
			MetadataDescriptorList metadataDescriptorList) {
		Vector classificationKeys = new Vector();
		TestLog.info(className + " getClassification()->: start");
		if (metadataDescriptorList != null) {
			TestLog.info(className
					+ " getClassification():  metadataDescriptorList Size: "
					+ metadataDescriptorList.size());
			if (metadataDescriptorList.size() > 0) {

				for (int i = 0; i < metadataDescriptorList.size(); i++) {

					MetadataDescriptor metadataDescriptor = (MetadataDescriptor) metadataDescriptorList
							.elementAt(i);

					try {
						Classification classification = (Classification) metadataDescriptor
								.getProperty(MetadataPropertyType.PROPERTY_BASE_CLASSIFICATION);

						if (classification != null) {
							printClassification(classification);
							classificationKeys.addElement(new Integer(
									classification.getType()));
						}
						Boolean isLeaf = (Boolean) metadataDescriptor
								.getProperty(MetadataPropertyType.PROPERTY_CLASSIFICATION_LEAF_INFORMATION);
						TestLog.info(className + "  isLeaf :" + isLeaf);
						String classificationId = (String) metadataDescriptor
								.getProperty(MetadataPropertyType.PROPERTY_CLASSIFICATION_ID);
						TestLog.info(className + "  classificationId :"
								+ classificationId);
						/**
						 * 
						 * if classification is type LABEL and it in not a leaf
						 * then only query for sub classification
						 * */
						if (isLeaf.booleanValue() == false
								&& classification.getType() == ClassificationTypes.LABEL) {
							TestLog
									.info(className
											+ " not a leaf and classification type is  ClassificationTypes.LABEL, so query again sub classification  ");
							MetadataDescriptorList subClassificationList = classification
									.getSubClassificationList();

							if (subClassificationList != null) {
								TestLog.info(className
										+ " size of sub classification "
										+ subClassificationList.size());
								if (subClassificationList.size() > 0) {
									getClassification(subClassificationList);
								} else {
									TestLog.info(className
											+ " subClassificationListin zero ");
								}
							} else {
								TestLog.info(className
										+ " subClassificationListin null ");
							}

						}

						if (isclassificationIdGot == false) {
							classificationID = classificationId;
							isclassificationIdGot = true;
							TestLog
									.info(className
											+ "  Got classification ID to go with MDM Query MDM "
											+ classificationID);
						}

						MetadataList md = classification.getMediaList();
						if (md != null) {
							TestLog.info(className
									+ " MD is not null and list size is  "
									+ md.size());
						}

					} catch (IllegalArgumentException e) {
						TestLog.info(className + " IllegalArgumentException "
								+ e.getMessage());
					} catch (MetadataException e) {
						TestLog.info(className + " MetadataException "
								+ e.getMessageId());
					} catch (Exception e) {
						TestLog.info(className + " Exception ");
					}
				}

				TestLog.info(className + "Classification key  "
						+ classificationKeys);
			} else
				TestLog.info(className + " metadataDescriptorList is Zero ");
		} else
			TestLog.info(className + " metadataDescriptorList is null ");

		return classificationKeys;
	}

	/**
	 * Method To get sub classification of classifications
	 * 
	 * @param metadataDescriptorList
	 *            {@link MetadataDescriptorList}
	 * */
	public boolean getSubClassification(
			MetadataDescriptorList metadataDescriptorList) {
		boolean subClassifictionGot = false;
		if (metadataDescriptorList != null) {
			TestLog.info(className
					+ " getSubClassification():  metadataDescriptorList Size: "
					+ metadataDescriptorList.size());
			if (metadataDescriptorList.size() > 0) {

				for (int i = 0; i < metadataDescriptorList.size(); i++) {
					MetadataDescriptor metadataDescriptor = (MetadataDescriptor) metadataDescriptorList
							.elementAt(i);

					try {
						Classification classification = (Classification) metadataDescriptor
								.getProperty(MetadataPropertyType.PROPERTY_BASE_CLASSIFICATION);

						Boolean isLeaf = (Boolean) metadataDescriptor
								.getProperty(MetadataPropertyType.PROPERTY_CLASSIFICATION_LEAF_INFORMATION);
						TestLog.info(className
								+ " getSubClassification:  isLeaf :" + isLeaf);
						String classificationId = (String) metadataDescriptor
								.getProperty(MetadataPropertyType.PROPERTY_CLASSIFICATION_ID);
						TestLog.info(className
								+ " getSubClassification : classificationId :"
								+ classificationId);

						printClassification(classification);

						/**
						 * 
						 * if classification is type LABEL and it in not a leaf
						 * then only query for sub classification
						 * */
						if (isLeaf.booleanValue() == false
								&& (classification.getType() == ClassificationTypes.LABEL || classification
										.getType() == ClassificationTypes.FILTER)) {
							TestLog
									.info(className
											+ " not a leaf so query again sub classification  ");
							MetadataDescriptorList subClassificationList = classification
									.getSubClassificationList();

							if (subClassificationList != null) {
								TestLog.info(className
										+ " size of sub classification "
										+ subClassificationList.size());
								if (subClassificationList.size() > 0) {
									getClassification(subClassificationList);
									subClassifictionGot = true;
								} else {
									TestLog.info(className
											+ " subClassificationListin zero ");
								}
							} else {
								TestLog.info(className
										+ " subClassificationListin null ");
							}

						}
					} catch (IllegalArgumentException e) {
						TestLog.info(className + " IllegalArgumentException "
								+ e.getMessage());

					} catch (MetadataException e) {
						TestLog.info(className + " MetadataException "
								+ e.getMessageId());
					} catch (Exception e) {
						TestLog.info(className + " General Exception ");
						e.printStackTrace();
					} catch (Throwable e) {
						TestLog.info(className + " Throwable Exception ");
						e.printStackTrace();
					}
				}
			} else
				TestLog.info(className + " metadataDescriptorList is Zero ");
		} else
			TestLog.info(className + " metadataDescriptorList is null ");

		return subClassifictionGot;
	}

	/**
	 * Method to display the Classification information .
	 * 
	 * @param classification
	 *            Classification object.
	 */
	public void printClassification(Classification classification) {
		if (classification != null) {

			TestLog
					.info(className
							+ "  printClassification ----->: srart ************************** ");
			TestLog.info(className + "  Name:" + classification.getName());
			TestLog.info(className + "  Type:" + classification.getType());
			TestLog.info(className + "  Short Name:"
					+ classification.getShortName());
			TestLog.info(className + "  calssification obj:" + classification);
			TestLog.info(className + "  calssification key:"
					+ classification.getClassificationKey());
			TestLog.info(className + "Classification Key: "
					+ classification.getClassificationKey());
			TestLog.info(className + "Name: " + classification.getName());
			TestLog.info(className + "Parental Rating: "
					+ classification.getParentalRating());
			TestLog.info(className + "Short Name: "
					+ classification.getShortName());
			TestLog.info(className + "Type: " + classification.getType());
			TestLog.info(className + "Is Adult: " + classification.isAdult());
			TestLog.info(className + "Is Default: "
					+ classification.isDefault());
			TestLog.info(className + "Is Hidden: " + classification.isHidden());
			TestLog
					.info(className
							+ "  printClassification -----> ENDS ****************************: ");
		} else {
			TestLog.info(className
					+ " printClassification :Classification is null : ");
		}
	}
}
