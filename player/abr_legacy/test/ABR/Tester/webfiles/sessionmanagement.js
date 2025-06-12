var position_query_timers = new Array();

var last_session_data_serial = 0;

function apply_session_list(responseDoc) {
  $(responseDoc).find("sessionlist").each(function() {
    // Found a session list.
	$("#dynamiccontent").innerHTML = "";
	$("#dynamiccontent").transform({
	    xmlobj: responseDoc,
		xsl: "view/dynamiccontent.xsl"
	  });
    // :(
    setTimeout('tab_func();', 100);
  });
}

function apply_session_data(responseDoc) {
  $(responseDoc).find("sessiondata").each(function() {
      var $this = $(this);
	  var session_id = $(this).attr("sessionid");
	  
	  $this.find("current_position").each(function() {
	    var $this = $(this);
		$("#session_" + session_id + "_current_position_value").html($this.attr('value'));
		$("#session_" + session_id + "_current_position_formatted").html($this.attr('formatted'));
	  });
      if ($('#session_' + session_id + '_position_query_frequency').val() > 0) {
        position_query_timers[session_id] = setTimeout("issue_position_query('" + session_id + "');", $('#session_' + session_id + '_position_query_frequency').val());
	  }
  });
}

function apply_session_details(responseDoc) {
  $(responseDoc).find("session_details").each(function() {
      var $this = $(this);
	  last_session_data_serial = $this.attr("serial");
	  $this.find("session_data").each(function() {
	    var $this = $(this);
		var session_id = $(this).attr("name");
		$("#session_" + session_id + "_asset_type").html($this.attr("asset_type_formatted"));
		$("#session_" + session_id + "_asset_duration").html($this.attr("asset_duration_formatted"));
		$("#session_" + session_id + "_last_status").html($this.attr("last_status_formatted"));
		$("#session_" + session_id + "_buffer_level_bytes").html($this.attr("buffer_level_bytes"));
		$("#session_" + session_id + "_buffer_duration").html($this.attr("buffer_duration"));
		$("#session_" + session_id + "_observed_bitrate").html($this.attr("observed_bitrate"));
		$("#session_" + session_id + "_downloaded_chunk_no").html($this.attr("downloaded_chunk_no"));
		$("#session_" + session_id + "_decoder_chunk_no").html($this.attr("decoder_chunk_no"));
		$("#session_" + session_id + "_downloaded_chunk_size").html($this.attr("downloaded_chunk_size"));
		$("#session_" + session_id + "_decoder_chunk_size").html($this.attr("decoder_chunk_size"));
		$("#session_" + session_id + "_downloaded_chunk_bitrate").html($this.attr("downloaded_chunk_bitrate"));
		$("#session_" + session_id + "_decoder_chunk_bitrate").html($this.attr("decoder_chunk_bitrate"));
		$("#session_" + session_id + "_downloaded_chunk_observed_bitrate").html($this.attr("downloaded_chunk_observed_bitrate"));
		$("#session_" + session_id + "_decoder_chunk_observed_bitrate").html($this.attr("decoder_chunk_observed_bitrate"));
	});
  });
}

function handle_response(responseDoc) {
	$(responseDoc).find("response").each(function() {
	   var $this = $(this);
	   if ($this.attr("result") == "OK") {
	     apply_session_list(responseDoc);
		 apply_session_data(responseDoc);
		 apply_session_details(responseDoc);
	   } else if ($this.attr("message")) {
	     alert($this.attr("message"));
	   } else {
	     alert("An error occurred but there was no associated error message."); 
	   }
	});
}

function create_session() {
  var options = {
    error: function(msg) { alert("Error: " + msg.d); },
	type: "POST",
	url: 'control/create_session',
	data: "sessionname=" + $('#sessionname').val() + "&" +
		  "sessiontype=" + $('#sessiontype').val() + "&" +
		  "ptsburstadaptationms=" + $('#ptsburstadaptationms').val() + "&" +
		  "delaystartms=" + $('#delaystartms').val() + "&" +
		  "reviewbufferexpirationnoticems=" + $('#reviewbufferexpirationnoticems').val() + "&" +
		  "maximummemorypoolsize=" + $('#maximummemorypoolsize').val() + "&" +
		  "maxdeliveryperhandledata=" + $('#maxdeliveryperhandledata').val() + "&" +
		  "blocksizemax=" + $('#blocksizemax').val() + "&" +
		  "blocksizemin=" + $('#blocksizemin').val() + "&" +
		  "blocksizestep=" + $('#blocksizestep').val() + "&" +
		  "blockaddressalignment=" + $('#blockaddressalignment').val(),
  		async: false,
	    success: handle_response };
		
  $.ajax(options);
}

function load_session_list() {
  var options = {
    error: function(msg) { alert("Error: " + msg.d); },
	type: "GET",
	url: 'query/list_sessions',
	async: true,
	success: handle_response };
  $.ajax(options);
}

function destroy_session(session_id) {
  var options = {
    error: function(msg) { alert("Error: " + msg.d); },
	type: "POST",
	url: 'control/destroy_session',
	data: "sessionname=" + session_id,
  		async: false,
	    success: handle_response };
		
  $.ajax(options);
}

function control_rewind(session_id) {
  var options = {
    error: function(msg) { alert("Error: " + msg.d); },
	type: "POST",
	url: 'control/rewind',
	data: "sessionname=" + session_id,
  		async: false,
	    success: handle_response };
		
  $.ajax(options);
}

function control_pause(session_id) {
  var options = {
    error: function(msg) { alert("Error: " + msg.d); },
	type: "POST",
	url: 'control/pause',
	data: "sessionname=" + session_id,
  		async: false,
	    success: handle_response };
		
  $.ajax(options);
}

function control_stop(session_id) {
  var options = {
    error: function(msg) { alert("Error: " + msg.d); },
	type: "POST",
	url: 'control/stop',
	data: "sessionname=" + session_id,
  		async: false,
	    success: handle_response };
		
  $.ajax(options);
}

function control_play(session_id) {
  var options = {
    error: function(msg) { alert("Error: " + msg.d); },
	type: "POST",
	url: 'control/play',
	data: "sessionname=" + session_id + "&" +
	      "url=" + $('#session_' + session_id + '_url').val(),
  		async: false,
	    success: handle_response };
		
  $.ajax(options);
}

function control_fastforward(session_id) {
  var options = {
    error: function(msg) { alert("Error: " + msg.d); },
	type: "POST",
	url: 'control/fast_forward',
	data: "sessionname=" + session_id,
  		async: false,
	    success: handle_response };
		
  $.ajax(options);
}

function set_output_location(session_id) {
  var options = {
    error: function(msg) { alert("Error: " + msg.d); },
	type: "POST",
	url: 'control/set_output',
	data: "sessionname=" + session_id + "&" +
	      "output=" + $('#session_' + session_id + '_output').val(),
  		async: false,
	    success: handle_response };
		
  $.ajax(options);
}

function issue_position_query(session_id) {
  var options = {
    error: function(msg) { alert("Error: " + msg.d); },
	type: "GET",
	url: 'query/direct/get_current_position',
	data: "sessionname=" + session_id + "&" +
	      "position_mode=" + $('#session_' + session_id + '_position_query_relative_to').val(),
	  async: true,
	  success: handle_response };
	  
  $.ajax(options);
}

function handle_position_query_frequency_change(session_id) {
  try {
    var timer_var = position_query_timers[session_id];
    cancelTimeout(position_query_timer);
  } catch (e) {
    // Ignore
  }
  if ($('#session_' + session_id + '_position_query_frequency').val() > 0) {
    issue_position_query(session_id);
  }
}

function perform_seek(session_id) {
  var options = {
    error: function(msg) { alert("Error: " + msg.d); },
	type: "GET",
	url: 'control/direct/seek',
	data: "sessionname=" + session_id + "&" +
	      "seek_position=" + $('#session_' + session_id + '_position_set_ms').val() + "&" +
	      "seek_mode=" + $('#session_' + session_id + '_position_set_relative_to').val(),
	  async: true,
	  success: handle_response };
	  
  $.ajax(options);
}

var logRequest = new XMLHttpRequest();
var lastLogLength = 0;

function log_data_arrived() {
  if (logRequest.readyState == 1) {
    $('#logcontent').html('');
    lastLogLength = 0;
  } else if (logRequest.readyState == 3) {
    var currLength = $('#logcontent').html().length;
    $('#logcontent').append(logRequest.responseText.substr(lastLogLength));
	lastLogLength = logRequest.responseText.length;
	if ($('#autoscroll').val() == 1) {
      $('#logcontent').scrollTop($('#logcontent').scrollTop()+1000);
	}
  }
}

function retrieve_log_data() {
  try {
    logRequest.abort();
  } catch (e) {
    // Oooh. Maybe the request isn't active.
  }
  logRequest.open('GET', 'query/log?min_log_level=' + $('#logfilter').val());
  logRequest.onreadystatechange = log_data_arrived;
  logRequest.send(null);
}

function handle_session_retrieve_response(responseDoc) {
  handle_response(responseDoc);
  retrieve_session_data();
}

function retrieve_session_data() {
  var options = {
    error: function(msg) { alert("Error: " + msg.d); },
	type: "GET",
	url: 'query/statistics',
	data: "serial=" + last_session_data_serial,
	async: true,
	success: handle_session_retrieve_response };
	  
  $.ajax(options);
}

var chart_session = null; 
var chart_data = null;
var chart_graph = null;
var graph_timer = null;
var hover_detail = null;

function toggle_show_chart(sessionName, statLabel) {
  if (chart_session != null) {
    hide_chart();
  } else {
    chart_session = sessionName;
	chart_data = statLabel;
	$('#charttitle').html('Graph of ' + statLabel.replace(/_/g, ' ') + ' for ' + sessionName);
    $('#chartdiv').fadeIn(500);
    $('#content_' + chart_session).fadeOut(1);
	$('#chart').empty();
	
	try {
	  if (graph_timer != null) {
	    graph_timer.cancel();
      }
	} catch (e) {
	}
	
	var updateFrequencyMs = 1000;
	
	var graph = new Rickshaw.Graph( {
		element: document.getElementById("chart"),
		width: 800,
		height: 500,
		renderer: 'line',
		series: new Rickshaw.Series.FixedDuration([{ name: 'value' }], undefined, {
			timeInterval: updateFrequencyMs,
			maxDataPoints: 250,
			timeBase: new Date().getTime() / 1000
		}) 
	} );

	graph.render();
	
	graph_timer = setInterval( function() {

	var data = { value: $('#session_' + chart_session + '_' + chart_data).html() * 1 };
	graph.series.addData(data);
	graph.render();

	hoverDetail = new Rickshaw.Graph.HoverDetail( {
	graph: graph,
	formatter: function(series, x, y) {
		var date = '<span class="date">' + new Date(x * 1000).toUTCString() + '</span>';
		var swatch = '<span class="detail_swatch" style="background-color: ' + series.color + '"></span>';
		var content = swatch + series.name + ": " + parseInt(y) + '<br>' + date;
		return content;
	}
	});
	
}, updateFrequencyMs);

  }
}

function hide_chart() {
  $('#chartdiv').fadeOut(500);
  $('#content_' + chart_session).fadeIn(1);
  chart_session = null;
}
