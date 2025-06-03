package com.nds.droid.app.testcases.PPV;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.SIManager;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventLocator;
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
import com.nds.epg.xtvsi.CancelOption;
import com.nds.epg.xtvsi.XTVManager;

/* TestCase to purchase an event in free preview and cancel it before viewing */

public class TestCase8 extends TestCase {

	private TestCaseParam tcp;
	private ServiceSelector serviceSelector;
	private byte[] password = new byte[4];
	private boolean passwordVerify = false;
	private boolean overrideRestriction = false;
	public PurchaseOptionFilter purchaseOptionFilter;
	public PurchaseOptionList purchaseOptionList;
	public PurchaseOption purchaseOption;
	public Purchase purchase;
	public TestCase8 curTestCase = this;
	private CAStatusParentalListener caListener;
	public boolean offerPPV = false;
	public boolean endOfPurchaseWindow = false;
	public boolean purchaseSuccessfull = false;
	public boolean purchaseCancelled = false;
	public Event event;
	public BookingOptions bookingOptions;
	public EventLocator xtvEventLocator;
	public boolean offerFreePreview = false;

	public boolean init(String sequenceId, TestCaseParam param) {

		boolean retValue = true;

		TestLog.debug("TestCase8: Entering TestCase8: init ");

		tcp = param;

		try {

			serviceSelector = new ServiceSelector();

			serviceSelector.tuneToChannel(ParameterExtractor.getIntParamValue(
					tcp, "2ndChannel"));
			TestLog.debug("TestCase8: current channel no is : "
					+ serviceSelector.getCurrentChannelNumber());

			VideoGuardManager.getInstance().registerCAStatusListener(
					caListener = new CAStatusParentalListener());
			stall(60000);
			TestLog.debug("TestCase8: Wait for 60s");

		} catch (Exception e) {

			TestLog.debug("TestCase8: ERR: General Exception: "
					+ e.getMessage());
			retValue = false;
			setResult(FAIL);
		}

		return retValue;

	}

	public void execute() {

		TestLog.debug("TestCase8: Entering TestCase8: execute ");

		if (caListener != null) {
			try {

				TestLog.debug("TestCase8: De-Registering CAStatusListener");

				VideoGuardManager.getInstance().deRegisterCAStatusListener(
						caListener);

			} catch (InvalidParameterException e) {

				TestLog.debug("TestCase8: ERR: Invalid Parameter : "
						+ e.getMessage());

			}

			caListener = null;
		}

		if (purchaseCancelled) {

			TestLog.debug("Purchase has been cancelled");
			setResult(PASS);
		} else {
			TestLog.debug("TestCase8: Purchase not successfull/cancelled");
			setResult(FAIL);
		}

	}

	public class CAStatusParentalListener implements CAStatusListener {

		public void caStatusChange(CAStatus caStatus, int purchaseStatus,
				EventLocator eventLocator, int notificationType) {

			TestLog.debug("TestCase8: Inside CAListener");

			if (notificationType == CANotificationType.CURRENT_EVENT) {
				TestLog
						.debug("TestCase8: Got CA Status Change Notification For Current Event");

				try {
					event = SIManager.getInstance().getServiceEvent(
							eventLocator);
				} catch (Exception e) {
					TestLog.debug("TestCase8: EXception : " + e.getMessage());
				}

				CAMessage caMsg = caStatus.getCAMessage();

				TestLog.debug("TestCase8: caMsg.getNumber()"
						+ caMsg.getNumber());

				if (caMsg.getNumber() == CAMessage.PARENTAL_RATING_EXCEEDED) {
					TestLog
							.debug("TestCase8: Got CA Status as PARENTAL_RATING_EXCEEDED");

					if (!overrideRestriction) {

						try {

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

							TestLog.debug("TestCase8: passwordVerify = "
									+ passwordVerify);

							if (passwordVerify) {

								overrideRestriction = VideoGuardManager
										.getInstance()
										.overrideUserRestrictions(
												UserRestrictions.PARENTAL_SPENDING_LIMIT_MASK);

								TestLog
										.debug("TestCase8: overrideRestriction = "
												+ overrideRestriction);
							} else {
								TestLog
										.debug("TestCase8: Password verification failed");

							}
						} catch (Exception e) {
							TestLog.debug("TestCase8: Exception : "
									+ e.getMessage());

						}
					}
				}
				if (caMsg.getNumber() == CAMessage.OFFER_FREE_PREVIEW) {
					TestLog
							.debug("TestCase8: Go CA Status as OFFER_FREE_PREVIEW");

					if (!offerFreePreview) {
						try {

							TestLog
									.debug("TestCase8: Getting Purchase Option List");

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

								offerFreePreview = true;
								purchaseOption = (PurchaseOption) purchaseOptionList
										.next();

								TestLog
										.debug("TestCase8: Got Purchase options");

								if (purchaseOption.isPurchasable()) {
									try {
										purchase = VideoGuardManager
												.getInstance()
												.purchase(
														PurchaseMode.PURCHASE_FROM_SUBSCRIBER_ACCOUNT,
														purchaseOption);

										TestLog
												.debug("TestCase8: Event Purchased");

										bookingOptions = BookingOptions
												.getBookingOptions(BookingType.REMIND);

										TestLog
												.debug("TestCase8: Got booking options");

										bookingOptions.setPPVData(purchase);

										xtvEventLocator = XTVManager
												.getInstance().addEventBooking(
														event, bookingOptions);

										TestLog
												.debug("TestCase8: add eventbooking called");

										XTVManager
												.getInstance()
												.commitEventBooking(
														xtvEventLocator,
														BookingCommitOptions.IGNORE_ALL_CONFLICT);

										TestLog
												.debug("TestCase8: Commiteventbooking called");

										if (purchase != null) {

											TestLog
													.debug("TestCase8: Purchase successful");
											purchaseSuccessfull = true;

											TestLog
													.debug("TestCase8: cancelling the purchase");
											VideoGuardManager.getInstance()
													.cancelPurchase(purchase);

											TestLog
													.debug("TestCase8: Purchased event cancelled");

											XTVManager
													.getInstance()
													.cancelXTVEvent(
															xtvEventLocator,
															CancelOption.DELETE);
											TestLog
													.debug("TestCase8:CancelOption.DELETE called");

											purchaseCancelled = true;

											stall(5000);
											TestLog.debug("Wait for 5s");

										} else {
											TestLog
													.debug("TestCase8: Purchase failed");

											curTestCase.stall(50);
											TestLog
													.debug("TestCase8: wait for 0.05 seconds");
										}

									} catch (VideoGuardException e) {

										TestLog
												.debug("TestCase8: ERR: Video Guard Exception : "
														+ e.getMessage());

										curTestCase.stall(50);
										TestLog
												.debug("TestCase8: wait for 0.05 seconds");

									} catch (InvalidParameterException e) {

										TestLog
												.debug("TestCase8: ERR: Invalid Parameter Exception : "
														+ e.getMessage());

										curTestCase.stall(50);
										TestLog
												.debug("TestCase8: wait for 0.05 seconds");

									}
								} else {
									TestLog.debug("TestCase8: Not purchasable");

									curTestCase.stall(50);
									TestLog
											.debug("TestCase8: wait for 0.05 seconds");

								}

							} else {
								TestLog
										.debug("TestCase8: Purchase Options List size is zero");

							}

						} catch (Exception e) {
							TestLog.debug("TestCase8: General exception : "
									+ e.getMessage());

							curTestCase.stall(50);
							TestLog.debug("TestCase8: wait for 0.05 seconds");

						}

					}

				}
				if (caMsg.getNumber() == CAMessage.OFFER_PPV) {

					TestLog.debug("TestCase8: CAMessage as ofeer PPV");

					if (!offerPPV && !offerFreePreview) {
						offerPPV = true;
						TestLog.debug("TestCase8: wait for next event");
						TestLog.debug("Wait for (in ms):"
								+ event.getEventDuration());
						curTestCase.stall(event.getEventDuration());
					}
				}
				if (caMsg.getNumber() == CAMessage.END_OF_PURCHASE_WINDOW) {

					TestLog
							.debug("TestCase8: CAMessage as END_OF_PURCHASE_WINDOW");

					if (!endOfPurchaseWindow && !offerFreePreview) {
						endOfPurchaseWindow = true;
						TestLog.debug("TestCase8: wait for next event:");
						TestLog.debug("Wait for (in ms):"
								+ event.getEventDuration());
						curTestCase.stall(event.getEventDuration());
					}

				}
				if (caMsg.getNumber() == CAMessage.NO_PURCHASE_INFO) {
					TestLog
							.debug("TestCase8: Got CA Status as NO_PURCHASE_INFO");

				}

			}

		}
	}

	public void unInit() {
		TestLog.debug("TestCase8: Entering TestCase8: unInit");

		if (caListener != null) {
			try {

				TestLog.debug("TestCase8: De-Registering CAStatusListener");

				VideoGuardManager.getInstance().deRegisterCAStatusListener(
						caListener);

			} catch (InvalidParameterException e) {

				TestLog.debug("TestCase8: ERR: Invalid Parameter : "
						+ e.getMessage());

			}

			caListener = null;
		}

		serviceSelector = null;

		purchaseOptionFilter = null;

		purchaseOptionList = null;

		purchaseOption = null;

		purchase = null;

		curTestCase = null;

		bookingOptions = null;

		xtvEventLocator = null;

	}

}
