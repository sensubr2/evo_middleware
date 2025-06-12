
  // DOM element where the Timeline will be attached
  var eventContainer = document.getElementById('eventsViz');
  var bufferContainer = document.getElementById('bufferLevelViz');
  var bitrateContainer = document.getElementById('bitrateViz');
  
  function highlightSlots(canvas, area, g) {
    visual_height = area.h / 8;

    let slotsStateVdim = { top: area.y, height: visual_height },
    slotStyle = [ { fill : "rgba(255, 100, 100, 0.3)", __proto__ :slotsStateVdim  },
                  { fill : "rgba(255, 172, 172, 0.3)", __proto__ :slotsStateVdim  } ];
    delayStyle = { fill : "rgba(172, 100, 100, 0.7)",
                  top: area.y + visual_height - visual_height/4, height: visual_height/4 };

    let bwpolStateVdim = { top: area.y + visual_height, height: visual_height };
    bwpolStateStyles = [
        { fill : "#e0e0e080", __proto__: bwpolStateVdim }, // UNKNOWN
        { fill : "#fe806590", __proto__: bwpolStateVdim }, // PRE-FLIGHT
        { fill : "#feb565A0", __proto__: bwpolStateVdim }, // TRANSITION
        { fill : "#fee06580", __proto__: bwpolStateVdim }, // BUFFER-FILL
        { fill : "#fff39c60", __proto__: bwpolStateVdim }, // LOOK_AHEAD
    ];

      function drawLabel(label, top) {
        label_size = 15;
        canvas.font = String(label_size) + 'px sans-serif';
        canvas.textBaseline = 'middle';
        canvas.fillStyle = 'green';
        canvas.fillText(label, area.x + label_size/2, top + visual_height/2);
      }

      function setupStyle(p_style) {
          if (p_style == undefined)
              return ;

          if (p_style.fill != undefined) {
              canvas.fillStyle = p_style.fill;
          }
          if (p_style.stroke != undefined) {
              if (p_style.stroke.color != undefined) {
                  canvas.strokeStyle = p_style.stroke.color;
              } else {
                  canvas.strokeStyle = "black";
              };
              if (p_style.stroke.width != undefined) {
                  canvas.lineWidth = p_style.stroke.width;
              } else {
                  canvas.lineWidth = 1;
              }
          }
      }

      function highlight_period(x_start, x_end, p_style) {
          const period_left_x = g.toDomXCoord(x_start);
          const period_width = g.toDomXCoord(x_end) - period_left_x;
          setupStyle(p_style);
          if (p_style.fill != undefined) {
              canvas.fillRect(period_left_x, p_style.top, period_width, p_style.height);
          }
          if (p_style.stroke != undefined) {
              canvas.strokeRect(period_left_x, p_style.top, period_width, p_style.height);
          }
      }

      function draw_marker(x_start, x_end, p_style) {
          const period_left_x = g.toDomXCoord(x_start);
          const period_width = g.toDomXCoord(x_end) - period_left_x;
          setupStyle(p_style);
          if (p_style.stroke != undefined) {
              canvas.beginPath();
              canvas.lineWidth = p_style.stroke.width;
              canvas.moveTo(period_left_x, p_style.top+p_style.height/4);
              canvas.lineTo(period_left_x, p_style.top+p_style.height);
              canvas.lineWidth = p_style.height/4;
              canvas.moveTo(period_left_x, p_style.top+(p_style.height/2));
              canvas.lineTo(period_left_x+period_width, p_style.top+(p_style.height/2));
              canvas.stroke();
          }
      }

    function clip(v, min, max) {
        var clipped = v;
        if (clipped < min) {
            clipped = min;
        }
        if (clipped > max) {
            clipped = max;
        }
        return clipped;
    }

    var min_data_x = g.getValue(0,0);
    var max_data_x = g.getValue(g.numRows()-1,0);
    var prevSlot
    var prevStartSlot
    for (i in slots) {
      if (prevSlot === undefined) {
         if(slots[i][1] == null) {
         } else {
           prevSlot = slots[i]
           prevStartSlot = slots[i]
         }
      } else {
         if(slots[i][1] == null) {
             prevSlot = slots[i]
         } else {
           var clipped_x_low = clip(prevStartSlot[0].getTime(), min_data_x, max_data_x);
           var clipped_x_low_delay = clip(prevSlot[0].getTime(), min_data_x, max_data_x);
           var clipped_x_high = clip(slots[i][0].getTime(), min_data_x, max_data_x);
           if(clipped_x_low != clipped_x_high) {
              highlight_period(clipped_x_low, clipped_x_high, slotStyle[slots[i][1] % 2]);
              // draw_marker(clipped_x_low, clipped_x_high, slotStyle);
              if (clipped_x_low_delay != clipped_x_low) {
                highlight_period(clipped_x_low_delay, clipped_x_high, delayStyle);
              }
           }
           prevStartSlot = slots[i]
           prevSlot = slots[i]
         }
      }
    }
    drawLabel("Slots and delay:", slotsStateVdim.top);

    for (i in bwpol) {
        // const from_x = clip(bwpol[i][0].getTime(), min_data_x, max_data_x);
        // const to_x = clip(bwpol[i][1].getTime(), min_data_x, max_data_x);
        const from_x = bwpol[i][0].getTime();
        const to_x = bwpol[i][1].getTime();
        highlight_period(from_x, to_x, bwpolStateStyles[bwpol[i][2]]);
    }
    drawLabel('BW Policy State', bwpolStateVdim.top);
  }
  
  var timelineHeight = 220;
  // Configuration for the Timeline
  var optionsTimeline = {
    height: timelineHeight,
    maxHeight: 400,
    showCurrentTime: false,
    stack: false,
    margin: { item : {  horizontal : 0 } },
    // padding: 5,
    // margin: { item: 2, padding: 3,}
    moment: function(date) {
        return vis.moment(date).utcOffset('+08:00');
    }
  };
    
  var eventGroups = [
  {
    id: 'delay',
    content: 'Delay',
    style: 'color: orange',
    subgroupOrder: 'subgroup',
    subgroupStack: true,
  },
  {
    id: 'playlist',
    content: 'playlist',
    style: 'color: red',
    subgroupOrder: 'subgroup',
  },
  {
    id: 'segment',
    content: 'segment',
    style: 'color: green',
    subgroupOrder: 'subgroup',
  },
];
    
  // Configuration for the Graph
  var optionsBufferGraph = {
      labels: ['Timestamp', 'Buffer', 'Audio', 'Internal Buffer', 'LDPTS'],
      rightGap: 0,
      includeZero: true,
      connectSeparatedPoints: true,
      stepPlot: true,
      underlayCallback: highlightSlots,
      ylabel: 'Buffer Level (s)',
      y2label: 'LDPTS',
      fillAlpha: 0.07,
      fillGraph: true,
      series : {
          'Buffer': { strokeWidth: 2, color: '#008000' },
          'Audio': { strokeWidth: 1, color: '#fff700' },
          'Internal Buffer': { strokeWidth: 1, color: '#4c00ff', strokePattern: Dygraph.DASHED_LINE },
          'LDPTS': { strokeWidth: 1.5, color: '#A0A080', axis: 'y2' },
      },
      axes: {
          y2: {
              labelsKMB: true,
              independentTicks: true,
              valueRange: [ldptsMin, ldptsMax],
          }
      },
      visibility: [true, true, false, false]
    };
  var optionsBitrateGraph = {
      labels: ['Timestamp', 'Profile', 'Observed', 'Average'],
      rightGap: 54, // LDPTS gutter
      includeZero: true,
      connectSeparatedPoints: true,
      drawPoints: true,
      pointSize: 2,
      stepPlot: true,
      axes: {
        y: {
          // set axis-related properties here
          labelsKMB: true
        },
      },
      ylabel: 'Bandwidth (bps)',
      series : {
          'Profile': { strokeWidth: 3, color: '#EE2000' },
          'Observed': { strokeWidth: 1 },
          'Average': { strokeWidth: 2 },
      }
    };
  // Create a Timeline
  var timeline = new vis.Timeline(eventContainer, eventDataSet, eventGroups, optionsTimeline);
  var bufferGraph = new Dygraph(bufferContainer, bufferLevels, optionsBufferGraph);
  var bitrateGraph = new Dygraph(bitrateContainer, bitrates, optionsBitrateGraph);

//  graph2d.on('rangechanged', function(properties) { timeline.setWindow(properties.start, properties.end); } );
  timeline.on('rangechanged', function(properties) { 
  bufferGraph.updateOptions({dateWindow: [properties.start, properties.end]});
  bitrateGraph.updateOptions({dateWindow: [properties.start, properties.end]});
  } );

  function matchTimelineAndGraphLength() {
    var timelineWidth = eventContainer.offsetWidth
    bufferGraph.resize(timelineWidth - 30, 320);
    bitrateGraph.resize(timelineWidth - 30, 320);
  }
  
  function matchTimelineAndGraphRange() {
    var timelineDateWindow = timeline.getWindow()
    bufferGraph.updateOptions({dateWindow: [timelineDateWindow.start, timelineDateWindow.end]});
    bitrateGraph.updateOptions({dateWindow: [timelineDateWindow.start, timelineDateWindow.end]});
  }
  
  var initialTimelineWindow = null // filled in with initial range for reset function
  bufferGraph.ready(function() {
    initialTimelineWindow = timeline.getWindow()
    matchTimelineAndGraphLength();
    matchTimelineAndGraphRange();
  });
    
  var addEvent = function(elem, type, eventHandle) {
    if (elem == null || typeof(elem) == 'undefined') return;
    if ( elem.addEventListener ) {
        elem.addEventListener( type, eventHandle, false );
    } else if ( elem.attachEvent ) {
        elem.attachEvent( "on" + type, eventHandle );
    } else {
        elem["on"+type]=eventHandle;
    }
  };
  addEvent(window, "resize", matchTimelineAndGraphLength);
  
  function setLdptsDisplay(cb) {
      bufferGraph.setVisibility(3, cb.checked);
  }

  function setLdptsAxisInverted(cb) {
      if (cb.checked) {
          bufferGraph.updateOptions({ axes: { y2: { valueRange: [ldptsMax, ldptsMin] } } });
      } else {
          bufferGraph.updateOptions({ axes: { y2: { valueRange: [ldptsMin, ldptsMax] } } });
      }
  }

  function setPendingBufferLevelDisplay(cb) {
      bufferGraph.setVisibility(2, cb.checked);
  }

  function setNetworkBandwidthDisplay(cb) {
      bitrateGraph.setVisibility(1, cb.checked);
      bitrateGraph.setVisibility(2, cb.checked);
  }
  
  function resetZoom() {
    if (initialTimelineWindow == null) {
    var timelineRange = timeline.getItemRange()
      timeline.setWindow(timelineRange.min, timelineRange.max, null, matchTimelineAndGraphRange)
    } else {
      timeline.setWindow(initialTimelineWindow.start, initialTimelineWindow.end, null, matchTimelineAndGraphRange)
    }
  }
  
  function getDetails(arrayBuffer, indexDate, indexValue) {
    var minLevel = Infinity
    var maxLevel = 0
    var lastLevel = 0
    var avgLevelSum = 0
    var avgLevelCount = 0
    var bufferFoundStart = false
    var changes = 0
    
    for(i = 0; i < arrayBuffer.length-1; i++) {
        var level = arrayBuffer[i][indexValue]
        if(level != null) {
            if(!bufferFoundStart) {
                if(level > 0) {
                    bufferFoundStart = true
                    minLevel = level
                    maxLevel = level
                }
            }
            if(bufferFoundStart) {
                avgLevelSum += level
                avgLevelCount += 1
                if(level > maxLevel) {
                    maxLevel = level
                }
                if(level < minLevel) {
                    minLevel = level
                }
                if(level != lastLevel) {
                    changes += 1
                }
            }
            lastLevel = level
        }
    }
    var avgLevel = avgLevelSum / avgLevelCount
    return { min: minLevel, max: maxLevel, avg: avgLevel, changes: changes }
  }
  
  var bufferLevelsStats = getDetails(bufferLevels, 0, 1)
  var bitratesStats = getDetails(bitrates, 0, 1)
   document.getElementById("bufferLevelStats").innerHTML 
    = "Buffer level stats = "
      + "Min: " + bufferLevelsStats['min'].toFixed(2) 
      + " Max: " + bufferLevelsStats['max'].toFixed(2) 
      + " Avg: " + bufferLevelsStats['avg'].toFixed(3)
   document.getElementById("bitrateStats").innerHTML 
    = "Bandwidth stats = "
      + "Min: " + bitratesStats['min'].toFixed(0) 
      + " Max: " + bitratesStats['max'].toFixed(0) 
      + " Avg: " + bitratesStats['avg'].toFixed(0) 
      + " Changes: " + bitratesStats['changes']
