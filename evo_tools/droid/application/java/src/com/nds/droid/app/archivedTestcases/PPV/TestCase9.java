package com.nds.droid.app.testcases.PPV;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.EPGTime;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.SIManager;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.stream.StreamException;
import com.nds.epg.videoguard.CAMessage;
import com.nds.epg.videoguard.CANotificationType;
import com.nds.epg.videoguard.CAStatus;
import com.nds.epg.videoguard.CAStatusListener;
import com.nds.epg.videoguard.Purchase;
import com.nds.epg.videoguard.PurchaseMode;
import com.nds.epg.videoguard.PurchaseOption;
import com.nds.epg.videoguard.PurchaseOptionFilter;
import com.nds.epg.videoguard.PurchaseOptionList;
import com.nds.epg.videoguard.UserRestrictions;
import com.nds.epg.videoguard.VideoGuardException;
import com.nds.epg.videoguard.VideoGuardManager;
import com.nds.epg.xtvsi.BookingCommitOptions;
import com.nds.epg.xtvsi.BookingOptions;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.HistoryInfoFilter;
import com.nds.epg.xtvsi.HistoryInfoList;
import com.nds.epg.xtvsi.XTVManager;
import com.nds.epg.xtvsi.XTVSortType;

/* Purchase an event, view the event and check  PPV history */

public class TestCase9 extends TestCase {

	private TestCaseParam tcp;

	private HistoryInfoFilter historyInfoFilter;

	public boolean purchaseRequested = false;

	public PurchaseOptionFilter purchaseOptionFilter;

	public PurchaseOptionList purchaseOptionList;

	public PurchaseOption purchaseOption;

	public Purchase purchase;

	public boolean purchaseSuccessfull = false;

	public TestCase9 curTestCase = this;

	public boolean endOfPurchaseWindow = false;

	public boolean waitCalled = false;

	private ServiceSelector serviceSelector;

	private CAStatusListener caListener;

	private byte[] password = new byte[4];

	private boolean passwordVerify = false;

	private boolean overrideRestriction = false;

	private HistoryInfoList historyInfoListBefore;

	private Event event = null;

	private int listSizeAfter;

	private HistoryInfoList historyInfoListAfter;

	public boolean freePreview = false;

	public BookingOptions bookingOptions;

	public EventLocator xtvEventLocator;

	public boolean offerPPV;

	private int listSizeBefore;

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.debug("TestCase9: Inside init");

		boolean retValue = true;

		tcp = param;

		try {

			historyInfoFilter = HistoryInfoFilter.getHistoryInfoFilter();

			historyInfoFilter
					.setContentType(HistoryInfoFilter.CONTENT_TYPE_PPV_MASK);

			historyInfoFilter.setViewType(HistoryInfoFilter.VIEW_TYPE_VIEWED);

			historyInfoListBefore = XTVManager.getInstance()
					.getHistoryInfoList(historyInfoFilter,
							XTVSortType.EVENT_PURCHASE_DATE);

			listSizeBefore = historyInfoListBefore.size();

			TestLog.debug("TestCase9: History list size : " + listSizeBefore);

			serviceSelector = new ServiceSelector();

			serviceSelector.tuneToChannel(ParameterExtractor.getIntParamValue(
					tcp, "2ndChannel"));

			TestLog.debug("TestCase9: current channel no is : "
					+ serviceSelector.getCurrentChannelNumber());

			VideoGuardManager.getInstance().registerCAStatusListener(
					caListener = new CAStatusParentalListener());

		} catch (IllegalArgumentException e) {
			TestLog.debug("TestCase9: IllegalArgumentException "
					+ e.getMessage());
			retValue = false;

		} catch (ServiceNotFoundException e) {
			TestLog.debug("TestCase9: ServiceNotFoundException "
					+ e.getMessage());
			retValue = false;

		} catch (InvalidLocatorException e) {
			TestLog
					.debug("TestCase9: InvalidLocatorException"
							+ e.getMessage());
			retValue = false;

		} catch (StreamException e) {
			TestLog.debug("TestCase9: StreamException " + e.getMessage());
			retValue = false;

		} catch (Exception e) {
			TestLog.debug("TestCase9: General Exception " + e.getMessage());
			retValue = false;
		}

		TestLog.debug("TestCase9: Wait for 60s");
		stall(60000);

		return retValue;

	}

	public void execute() {

		TestLog.debug("TestCase9: In execute");

		if (caListener != null) {
			try {
				TestLog.debug("TestCase9: De-Registering CAStatusListener");
				VideoGuardManager.getInstance().deRegisterCAStatusListener(
						caListener);
			} catch (InvalidParameterException e) {
				TestLog.debug("TestCase9: InvalidParameterException");
			}

		}
		caListener = null;

		if (purchaseSuccessfull) {
			try {
				historyInfoListAfter = XTVManager.getInstance()
						.getHistoryInfoList(historyInfoFilter,
								XTVSortType.EVENT_PURCHASE_DATE);

				listSizeAfter = historyInfoListAfter.size();

				if (listSizeAfter > 0) {
					TestLog.debug("TestCase9: Historyinfolist size is : "
							+ listSizeAfter);

					if (listSizeAfter == listSizeBefore + 1) {
						TestLog
								.debug("TestCase9: Purchased event watched is in history list");
						setResult(PASS);
					}

					else {
						TestLog
								.debug("TestCase9: Purchased event not in history list : Testcase failed");
						setResult(FAIL);
					}
				} else {
					TestLog.debug("TestCase9: History info listsize is zero");
					setResult(FAIL);
				}
			} catch (Exception e) {
				TestLog.debug("TestCase9: Exception : " + e.getMessage());
				setResult(FAIL);
			}
		} else {
			TestLog
					.debug("TestCase9: Purchase not successfull : TestCase failed");
			setResult(FAIL);
		}

	}

	public class CAStatusParentalListener implements CAStatusListener {

		public void caStatusChange(CAStatus caStatus, int purchaseStatus,
				EventLocator eventLocator, int notificationType) {

			TestLog.debug("TestCase9: Inside CAListener");

			if (notificationType == CANotificationType.CURRENT_EVENT) {
				TestLog
						.debug("TestCase9: Got CA Status Change Notification For Current Event");

				try {
					event = SIManager.getInstance().getServiceEvent(
							eventLocator);
				} catch (Exception e) {
					TestLog.debug("TestCase9: EXception : " + e.getMessage());

				}

				CAMessage caMsg = caStatus.getCAMessage();

				TestLog.debug("TestCase9: caMsg.getNumber()"
						+ caMsg.getNumber());

				if (caMsg.getNumber() == CAMessage.PARENTAL_RATING_EXCEEDED) {
					TestLog
							.debug("TestCase9: Got CA Status as PARENTAL_RATING_EXCEEDED");

					if (!overrideRestriction) {

						password[0] = (byte) (48 + ParameterExtractor
								.getIntParamValue(tcp, "password[0]"));
						password[1] = (byte) (48 + ParameterExtractor
								.getIntParamValue(tcp, "password[1]"));
						password[2] = (byte) (48 + ParameterExtractor
								.getIntParamValue(tcp, "password[2]"));
						password[3] = (byte) (48 + ParameterExtractor
								.getIntParamValue(tcp, "password[3]"));

						passwordVerify = VideoGuardManager.getInstance()
								.verifyPassword(password);

						TestLog.debug("TestCase9: passwordVerify = "
								+ passwordVerify);

						if (passwordVerify) {

							overrideRestriction = VideoGuardManager
									.getInstance()
									.overrideUserRestrictions(
											UserRestrictions.PARENTAL_SPENDING_LIMIT_MASK);

							TestLog.debug("TestCase9: overrideRestriction = "
									+ overrideRestriction);

						} else {
							TestLog
									.debug("TestCase9: Password verification failed");

							curTestCase.stall(50);
							TestLog.debug("TestCase9: Wait for 0.05s");

						}
					}
				}

				if (caMsg.getNumber() == CAMessage.OFFER_FREE_PREVIEW) {
					TestLog
							.debug("TestCase9: Go CA Status as OFFER_FREE_PREVIEW");

					if (!freePreview && !offerPPV) {

						freePreview = true;

						curTestCase.stall(ParameterExtractor.getIntParamValue(
								tcp, "freepreview"));
						TestLog.debug("Wait for free preview to get over");

					}

				}
				if (caMsg.getNumber() == CAMessage.OFFER_PPV) {

					TestLog.debug("Go CA Status as OFFER_PPV");

					if (!offerPPV) {
						try {

							TestLog
									.debug("TestCase9: Getting Purchase Option List");

							purchaseOptionFilter = PurchaseOptionFilter
									.getPurchaseOptionFilter();

							purchaseOptionFilter
									.setPurchaseOptionType(PurchaseOptionFilter.VIEWING_OPTION_MASK);
							purchaseOptionFilter.setBestOptionOnly(true);

							purchaseOptionList = VideoGuardManager
									.getInstance().getPurchaseOptionList(
											eventLocator, purchaseOptionFilter);

							if ((purchaseOptionList != null)
									&& (purchaseOptionList.size() > 0)) {

								offerPPV = true;
								purchaseOption = (PurchaseOption) purchaseOptionList
										.next();

								if (purchaseOption.isPurchasable()) {
									try {

										purchase = VideoGuardManager
												.getInstance()
												.purchase(
														PurchaseMode.PURCHASE_FROM_SUBSCRIBER_ACCOUNT,
														purchaseOption);

										bookingOptions = BookingOptions
												.getBookingOptions(BookingType.REMIND);

										TestLog
												.debug("TestCase9: Got booking options");

										bookingOptions.setPPVData(purchase);

										xtvEventLocator = XTVManager
												.getInstance().addEventBooking(
														event, bookingOptions);

										TestLog
												.debug("TestCase9: add eventbooking called");

										XTVManager
												.getInstance()
												.commitEventBooking(
														xtvEventLocator,
														BookingCommitOptions.IGNORE_ALL_CONFLICT);

										TestLog
												.debug("TestCase9: Commiteventbooking called");

										if (purchase != null) {
											TestLog
													.debug("TestCase9: Purchase successful");

											purchaseSuccessfull = true;

											TestLog
													.debug("TestCase9: Wait for event duration");

											curTestCase
													.stall((((event
															.getEventStartTime() * 1000)
															+ event
																	.getEventDuration() - (EPGTime
															.getUTCCurrentTime() * 1000)) + 30000));
											TestLog
													.debug("Wait for (in ms):"
															+ (((event
																	.getEventStartTime() * 1000)
																	+ event
																			.getEventDuration() - (EPGTime
																	.getUTCCurrentTime() * 1000)) + 30000));

										} else {
											TestLog
													.debug("TestCase9: Purchase failed");

											curTestCase.stall(50);
											TestLog
													.debug("TestCase9: Wait for 0.05s");

										}

									} catch (VideoGuardException e) {

										TestLog
												.debug("TestCase9: ERR: Video Guard Exception : "
														+ e.getMessage());

										curTestCase.stall(50);
										TestLog
												.debug("TestCase9: Wait for 0.05s");

									} catch (InvalidParameterException e) {

										TestLog
												.debug("TestCase9: ERR: Invalid Parameter Exception : "
														+ e.getMessage());

										curTestCase.stall(50);
										TestLog
												.debug("TestCase9: Wait for 0.05s");

									}
								} else {
									TestLog.debug("TestCase9: Not purchasable");

									curTestCase.stall(50);
									TestLog.debug("TestCase9: Wait for 0.05s");

								}

							} else {
								TestLog
										.debug("TestCase9: Purchase Options List size is zero");

							}

						} catch (Exception e) {
							TestLog.debug("TestCase9: General exception : "
									+ e.getMessage());

							curTestCase.stall(50);
							TestLog.debug("TestCase9: Wait for 0.05s");

						}
					}

				}
				if (caMsg.getNumber() == CAMessage.END_OF_PURCHASE_WINDOW) {
					if (!endOfPurchaseWindow && !offerPPV) {
						endOfPurchaseWindow = true;
						TestLog
								.debug("TestCase9: CAMessage as END_OF_PURCHASE_WINDOW : wait for next event");
						curTestCase.stall(event.getEventDuration());
						TestLog.debug("Wait for (in ms):"
								+ event.getEventDuration());
					}

				}
				if (caMsg.getNumber() == CAMessage.NO_PURCHASE_INFO) {
					TestLog
							.debug("TestCase9: Got CA Status as NO_PURCHASE_INFO");

				}

			}
		}
	}

	public void unInit() {

		TestLog.debug("TestCase9: In TestCase9 unit");

		if (caListener != null) {
			try {
				TestLog.debug("TestCase9: De-Registering CAStatusListener");
				VideoGuardManager.getInstance().deRegisterCAStatusListener(
						caListener);
			} catch (InvalidParameterException e) {
				TestLog.debug("TestCase9: InvalidParameterException");
			}

		}
		caListener = null;

		tcp = null;

		historyInfoFilter = null;

		purchaseOptionFilter = null;

		purchaseOptionList = null;

		purchaseOption = null;

		purchase = null;

		serviceSelector = null;

		historyInfoListBefore = null;

		historyInfoListAfter = null;

		event = null;

		curTestCase = null;

	}
}
