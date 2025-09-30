{
    "/hep/purchaseTransaction": [
        "123456",       
        {"purchase": [{"purchaseId": "ff3bef32-2e5c-4d3a-a0b6-744913ca4da7", "rentalPeriod": "48", "offerId": "123456"}]},
        "789101",
		{
			"purchase": [
				{
					"offerId": "545185",
					"purchaseId": "ff3bef32-2e5c-4d3a-a0b6-744913ca4da7"
				}, 
				{
					"offerId": "985411",
					"purchaseId": "adc45fc2-975c-4dc4-5936-74d593ca23ac"
				}
			]
		},
		"application/json; charset=\"utf-8\"",
		200,
		500,
		200
	],
	
	"/hep/setViewedEvent": [
        "32225",       
        "",
        "application/json; charset=\"utf-8\"",
		200,
		500,
		200
	],
	
	"/hep/checkAuthorization?deviceId=6789&deviceIdType=GATEWAY&offerId=10": [
		{
				"item" : [
					{
						"offerId": ["10", "20", "30"],
						"isAuthorized": true,
						"expirationDate": "2013-12-01T09:30:00Z"
					}
				]
		},
        "application/json; charset=\"utf-8\"",
		200,
		500,
		200		
	],
	
	"/hep/checkAuthorization?deviceId=6789&deviceIdType=GATEWAY&offerId=12345&offerId=34567&offerId=87678": [
		{
			"item" : [
				{
					"offerId": "123456",
					"isAuthorized": true,
					"expirationDate": "2013-12-01T09:30:00Z"
				},
				{
					"offerId": "45284",
					"isAuthorized": true,
					"expirationDate": ["2013-12-01T09:30:00Z", "2014-12-01T09:30:00Z"]
				}, 
				{
					"offerId": "69547",
					"isAuthorized": false
				}
			]
		},
        "application/json; charset=\"utf-8\"",
		200,
		500,
		200		
	],
	
	"/hep/resolvePurchaseOptions": [
        "127095",       
        {
            "purchaseInfo": [
                {
                    "offerId": ["12505", "123"],
                    "isAuthorized": false,
                    "purchaseOption": [
                        {
                            "uid": "541632ed-3f65-4337-9e31-296aa1ec75c5",
                            "offerId": "12345",
                            "listedPrice": [3,4],
                            "swapOffer": {
                                "offerToSwap": [
                                    {
                                        "offerId": "667",
                                        "description": "Sport Channel 1"
                                    },
                                    {
                                        "offerId": "668",
                                        "description": "Sport Channel 2"
                                    }
                                ]
                            }
                        },
                        {
                            "uid": "541632ed-3f65-4337-9e31-296aa1ec75c6",
                            "offerId": "12345",
                            "listedPrice": 5,
                            "bundleReselect": {
                                "bundleId": "6785",
                                "bundleDescription": "Sport package bundle",
                                "offerToReselect": [
                                    {
                                        "offerId": "4444",
                                        "description": "Sport Channel 1"
                                    },
                                    {
                                        "offerId": "55555",
                                        "description": "Sport Channel 2"
                                    }
                                ]
                            }
                        },
                        {
                            "uid": "541632ed-3f65-4337-9e31-296aa1ec75c7",
                            "offerId": "12345",
                            "listedPrice": 7,
                            "newBundle": {
                                "bundleId": "9876",
                                "bundleDescription": "Advanced sport package bundle",
                                "childOffer": [
                                    {
                                        "offerId": "1111",
                                        "description": "Sport Channel 1"
                                    },
                                    {
                                        "offerId": "2222",
                                        "description": "Sport Channel 2"
                                    },
                                    {
                                        "offerId": "6666",
                                        "description": "Sport Channel 3"
                                    },
                                    {
                                        "offerId": "7777",
                                        "description": "Sport Channel 4"
                                    },
                                    {
                                        "offerId": "8888",
                                        "description": "Sport Channel 5"
                                    },
                                    {
                                        "offerId": "9999",
                                        "description": "Sport Channel 6"
                                    }
                                ],
                                "pickNum": 6,
                                "bundlePrice": 5,
                                "retentionPeriod": 30
                            }
                        },
						{
							"uid": "541632ed-3f65-4337-9e31-296aa1ec75c7",
							"offerId": "12345",
							"listedPrice": 7,
							"monetary": {
								"type" : "DISCOUNT",
								"expiration" : ["2012-10-01T09:30:00Z","2013-10-01T09:30:00Z"],
								"promotion" : 300
							}
						}
                    ]
                }
            ],
            "cookie": "41394644363445313243"
        },
        "application/json; charset=\"utf-8\"",
		200,
		500,
		200
	],
	
	
	"/hep/checkAuthorization?deviceId=6789&deviceIdType=GATEWAY&offerId=5989": [
		{
			"code": "113",
			"message": "Authorization type {PPV} in purchase request does not match offer type {TVOD}.",
			"errorData": [
				{
					"name": "AuthType",
					"value": "PPV"
				},
				{
					"name": "OfferType",
					"value": "TVOD"
				}
			]
		},
        "application/json; charset=\"utf-8\"",
		404,
		500,
		200		
	],
	
	"/hep/purchaseHistory?deviceId=6789&deviceIdType=GATEWAY&offerId=5989&PurchaseStatus=4&Expiration=3&pageNum=2&pageSize=10&sort=%2bpurchaseDate": [
		{
	"householdId": "123456",
	"numRecords": 2,
	"totalRecords": 2,
	"isFirstPage": true,
	"isLastPage": true,	
	"requiredBytes": 1204,
	"record": [
		{
			"purchasingDevice": {
				"deviceId": "87541253",
				"idType": "CARD_ID"
			},
			"bundleOffer": {
				"offerId": "18556"
			},      
			"purchaseOption": {
                "uid": "541632ed-3f65-4337-9e31-296aa1ec75c5",
                "offerId": "12345",
                "listedPrice": [3,4],
                "swapOffer": {
                            "offerToSwap": [
                        {
                            "offerId": "667",
                            "description": "Sport Channel 1"
                        },
                        {
                            "offerId": "668",
                            "description": "Sport Channel 2"
                        }
                    ]
                }
			},			
			"offerId": "18556",
			"itemStatus": 1,
			"purchaseId": "3faf6320-c3c9-4060-849b-3caf922f93ac",
			"purchaseDate": "2011-12-17T09:30:47Z",
			"expirationDate": "2012-02-17T09:30:47Z",
			"price": 9.99,
			"billingRecord": "biilingRecord",
			"metadata": {
				"displayPrice": 9.99,
				"authorizationType": "Subscription",
				"purchasedEntity": "purchasedEntity",
				"productName": "Channel Name",
				"productDescription": "About the channel",
				"assetTitle": "Movie Name",
				"startDate": "2001-12-17T09:30:47Z",
				"endDate": "2012-02-17T09:30:47Z",
				"profileId": "profileId",
				"contentId": "contentId",
				"purchaseStatus": "PURCHASE_COMPLETED",
				"smsId": "1",
				"properties": {
					"property": {
					"name": "property_name",
					"value": "property_value"
						}
					}
			},
			"paymentInfo": {
				"paymentType": 1,
				"metadata": "payment_metadata"
			}
		}, {
			"purchasingDevice": {
				"deviceId": "87541253",
				"idType": "CARD_ID"
			},
			"bundleOffer": {
				"offerId": "18556"
			},      
			"purchaseOption": {
                "uid": "541632ed-3f65-4337-9e31-296aa1ec75c5",
                "offerId": "12345",
                "listedPrice": [3,4],
                "swapOffer": {
                            "offerToSwap": [
                        {
                            "offerId": "667",
                            "description": "Sport Channel 1"
                        },
                        {
                            "offerId": "668",
                            "description": "Sport Channel 2"
                        }
                    ]
                }
			},			
			"offerId": "18556",
			"itemStatus": 1,
			"purchaseId": "3faf6320-c3c9-4060-849b-3caf922f93ac",
			"purchaseDate": "2011-12-17T09:30:47Z",
			"expirationDate": "2012-02-17T09:30:47Z",
			"price": 100.00,
			"billingRecord": "biilingRecord",
			"metadata": {
				"displayPrice": 9.99,
				"authorizationType": "Subscription",
				"purchasedEntity": "purchasedEntity",
				"productName": "Channel Name",
				"productDescription": "About the channel",
				"assetTitle": "Movie Name",
				"startDate": "2001-12-17T09:30:47Z",
				"endDate": "2012-02-17T09:30:47Z",
				"profileId": "profileId",
				"contentId": "contentId",
				"purchaseStatus": "PURCHASE_COMPLETED",
				"smsId": "1",
				"properties": {
					"property": {
					"name": "property_name",
					"value": "property_value"
						}
					}
			},
			"paymentInfo": {
				"paymentType": 1,
				"metadata": "payment_metadata"
			}
		}]
},
        "application/json; charset=\"utf-8\"",
		200,
		500,
		200		
	]
}