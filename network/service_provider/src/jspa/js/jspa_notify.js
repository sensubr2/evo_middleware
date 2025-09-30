(function(){
	var STBNotification = function() { };
	var TARGET = "http://127.0.0.1:4730/";

	function initializeEventSource() {
		if ((eventSource === undefined) || (eventSource == null)) {
			eventSource = new EventSource(TARGET + "jspa/event/source");
			/*eventSource.onmessage = function() {
				console.log("initializeEventSource: onmessage received ");
			};*/
			eventSource.onerror = function() {
				console.log("initializeEventSource: Error callback received");
				// TODO: Clean if already registered for eventTypes only for creating failure - How?
			};
		}
	}

	// Create the EventSource at the page load itself to keep the connection slot occupied
	// NOTE: If it is created at the addEventListener, then XHR requests reaches http server before
	// EventSource create request. Until this sync issues is sorted out in browser, we have to
	// do this.
	initializeEventSource();

	function initiateXHR(method, pathAndQuery, success, failure) {
		var url = TARGET + pathAndQuery;
		var xhr = new XMLHttpRequest();
		xhr.open(method, url, true);
		xhr.onreadystatechange = function() {
			if (xhr.readyState == 4) {
				if (xhr.status == 200) {
					if (success) {
						success(xhr.responseText);
					}
				}
				else {
					if (failure) {
						failure(xhr.statusText);
					}
				}
			}
		};
		xhr.send();
	}

	var eventSource;
	var eventTypeMap = {};
	var eventTypeInDispatchMode = -1;

	STBNotification.prototype.addEventListener = function(eventType, callback) {

		if ((!eventType) || (!callback)) {
			console.log("invalid parameters");
			return;
		}

		if ((typeof callback !== 'object') && (typeof callback !== 'function')) {
			console.log("invalid callback type - " + typeof callback);
			return;
		}

		// Ensure that Event Source is created
		initializeEventSource();

		// Register with MW for first time
		// Add Event Type to list with callback
		if (!eventTypeMap[eventType]) {
			// First Time Event Registration
			initiateXHR("GET", "jspa/event/register?type=" + eventType);

			// Add Event to list
			eventTypeMap[eventType] = new Array();
			eventSource.addEventListener(eventType, dispatchEvents);
		}

		// Duplicate callback registrations are not allowed
		if (eventTypeMap[eventType].indexOf(callback) == -1) {
			eventTypeMap[eventType].push(callback);
		}
	};

	STBNotification.prototype.removeEventListener = function(eventType, callback) {

		if ((!eventType) || (!callback)) {
			return;
		}

		if ((typeof callback !== 'object') && (typeof callback !== 'function')) {
			console.log("invalid callback type - " + typeof callback);
			return;
		}

		// Remove Event Type from the list with callback
		// Deregister with MW if count is 0
		if (eventTypeMap[eventType]) {
			if (eventTypeInDispatchMode == eventType) {
				invalidate(eventType, callback);
			} else {
				remove(eventType, callback);
			}
		}
		// EventSource is not destroyed after un-registring all event
		// types to keep the connection slot occupied
	};

	window.addEventListener("beforeunload", function() {
		destroyEventSource();
	});

	function destroyEventSource() {
		if (eventSource) {
			eventSource.close();

			var xhr = new XMLHttpRequest();
			xhr.open("GET", TARGET + "jspa/event/delete", false);
			xhr.send();

			eventSource = null;
		}

		eventTypeMap = {};
	}

	function dispatchEvents(event) {
		if (eventTypeMap[event.type]) {
			eventTypeInDispatchMode = event.type;

			// TODO: Need to implement Notification Event as per spec
			// Event <- CustomEvent <- NotificationEvent structure
			var eventParam = document.createEvent("CustomEvent");
			eventParam.initCustomEvent(event.type, false, false, event.data);

			for (var i = 0; i < eventTypeMap[event.type].length; i++) {
				var clbk = eventTypeMap[event.type][i];
				if (typeof clbk === 'object') {
					if (typeof clbk.handleEvent === 'function') {
						clbk.handleEvent(eventParam);
					}
				} else if (typeof clbk === 'function') {
					clbk(eventParam);
				}
			}
			eventTypeInDispatchMode = -1;
			compact(event.type);
		}
	}

	function remove(eventType, callback) {
		var eventArr = eventTypeMap[eventType];
		var index = eventArr.indexOf(callback);
		if (index >= 0) {
			eventArr.splice(index, 1);
		}
		validateList(eventType);
	}

	function invalidate(eventType, callback) {
		var index = eventTypeMap[eventType].indexOf(callback);
		if (index >= 0) {
			eventTypeMap[eventType][index] = undefined;
		}
	}

	function validateList(eventType) {
		if (eventTypeMap[eventType].length == 0) {
			initiateXHR("GET", "jspa/event/unregister?type=" + eventType);
			delete eventTypeMap[eventType];
		}
	}

	function compact(eventType) {
		for (var i = 0; i < eventTypeMap[eventType].length; i++) {
			if (eventTypeMap[eventType][i] == undefined) {
				eventTypeMap[eventType].splice(i, 1);
				i--;
			}
		}

		validateList(eventType);
	}

	var EventTypes =  function() { };
	function addReadonlyEventType(eventName, eventValue) {
		Object.defineProperty(EventTypes.prototype, eventName, {
			get : function() {
				return eventValue;
			},
			enumerable: true
		});
	}

	/* Add all new EventTypes declaration here */
	addReadonlyEventType("EVENT_PRESENTATION_STATUS_SIGNAL_LOST", "PRESENTATION_STATUS.SIGNAL_LOST");
	addReadonlyEventType("EVENT_PRESENTATION_STATUS_SIGNAL_LOCK", "PRESENTATION_STATUS.SIGNAL_LOCK");
	addReadonlyEventType("EVENT_SCHEDULE_UPDATE_SERVICE_LIST", "SCHEDULE_UPDATE.SERVICE_LIST");
	addReadonlyEventType("EVENT_SCHEDULE_UPDATE", "SCHEDULE_UPDATE.LTV_PROGRAMS");
	addReadonlyEventType("EVENT_PRESENTATION_STATUS_NEW_PROGRAM", "PRESENTATION_STATUS.NEW_PROGRAM");
	addReadonlyEventType("EVENT_NETWORK_STATUS", "NETWORK_STATUS");
	addReadonlyEventType("EVENT_BOOKING_REMINDER", "BOOKING_REMINDER");

	// Create the "cisco" namespace in the global scope if it does not exist.
	window.cisco = window.cisco || {};
	window.cisco.notification = window.cisco.notification || {};

	Object.defineProperty(window.cisco.notification, "NotificationService", {
	value: new STBNotification(),
		writable: false,
		enumerable: true
	});

	Object.defineProperty(window.cisco.notification, "EventTypes", {
		value: new EventTypes(),
		writable: false,
		enumerable: true
	});

	Object.freeze(window.cisco.notification.NotificationService);
	Object.freeze(window.cisco.notification.EventTypes);

}());
