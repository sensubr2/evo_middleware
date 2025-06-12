<?xml version='1.0'?>
<xsl:stylesheet xmlns:xsl='http://www.w3.org/1999/XSL/Transform' version='1.0'>

<xsl:output method="html" encoding="ISO-8859-1" indent="yes"/> 

<xsl:template match='/response/sessionlist'> 
<ul class='tabs'>
  <li id='createsession' title='Create a new session'>
  <h2>Create session</h2>
  Create a new ABR session by using the following form.  Once you have created the session, you can configure the session for playback from the new session tab.
	<table id='createsessiontable'>
	  <tr>
	    <td class='formheader' colspan='2'>Session details:</td>
      </tr>
	  <tr>
	    <td class='formlabel'>Session name:</td>
		<td><input id='sessionname' name='sessionname' value='session1'/></td>
      </tr>
	  <tr>
	    <td class='formheader' colspan='2'>Output configuration:</td>
      </tr>
	  <tr>
	    <td class='formlabel'>Session type:</td>
		<td>
		  <select id='sessiontype' name='sessiontype'>
		    <option value='playback'>Playback</option>
			<option value='download'>Download</option>
		  </select>
		</td>
	  </tr>
	  <tr>
	    <td class='formlabel'>PTS burst adaptation (ms)</td>
		<td><input id='ptsburstadaptationms' name='ptsburstadaptationms' value='0' /></td>
	  </tr>
	  <tr>
	    <td class='formlabel'>Delay start (ms)</td>
		<td><input id='delaystartms' name='delaystartms' value='0' /></td>
	  </tr>
	  <tr>
	    <td class='formlabel'>Review buffer expiration notice (ms)</td>
		<td><input id='reviewbufferexpirationnoticems' name='reviewbufferexpirationnoticems' value='0' /></td>
	  </tr>
	  <tr>
	    <td class='formlabel'>Maximum memory pool size (bytes)</td>
		<td><input id='maximummemorypoolsize' name='maximummemorypoolsize' value='10000000' /></td>
	  </tr>
	  <tr>
	    <td class='formlabel'>Maximum delivery per handle data (bytes)</td>
		<td><input id='maxdeliveryperhandledata' name='maxdeliveryperhandledata' value='0' /></td>
	  </tr>
	  <tr>
	    <td class='formheader' colspan='2'>Decryption configuration:</td>
      </tr>
	  <tr>
	    <td class='formlabel'>Block size maximum (bytes)</td>
		<td><input id='blocksizemax' name='blocksizemax' value='4294967295' /></td>
	  </tr>
	  <tr>
	    <td class='formlabel'>Block size minimum (bytes)</td>
		<td><input id='blocksizemin' name='blocksizemin' value='4096' /></td>
	  </tr>
	  <tr>
	    <td class='formlabel'>Block size step (bytes)</td>
		<td><input id='blocksizestep' name='blocksizestep' value='572' /></td>
	  </tr>
	  <tr>
	    <td class='formlabel'>Block address alignment</td>
		<td><input id='blockaddressalignment' name='blockaddressalignment' value='0' /></td>
	  </tr>
	  <tr>
	    <td class='formheader' colspan='2'>Instantiation</td>
      </tr>
	  <tr>
		<td style='text-align: right' colspan='2'><input type='button' value='Create session' onclick='create_session();' /></td>
      </tr>
	</table>
  </li>
  <xsl:apply-templates select='session' />
</ul>
</xsl:template>

<xsl:template match='/response/sessionlist/session'> 
  <li id='{@name}' title='{@name}'>
    <table width='100%'>
	  <tr>
	    <td width='25%' valign='top'>
			<table width='100%'>
			  <tr>
				<td class='formheader' colspan='2'>Input configuration:</td>
			  </tr>
			  <tr>
				<td class='formlabel'>Source URL:</td>
				<td><input id='session_{@name}_url' name='sessionurl' value=''/></td>
			  </tr>
			  <tr>
				<td class='formheader' colspan='2'>Output configuration:</td>
			  </tr>
			  <tr>
				<td class='formlabel'>Output:</td>
				<td>
				  <input type='text' id='session_{@name}_output' onblur="set_output_location('{@name}')"/>
				</td>
			  </tr>
			  <tr>
				<td class='formheader' colspan='2'>Playback control:</td>
			  </tr>
			  <tr>
				<td colspan='2'>
				  Use the controls below to manage basic playback functionality of ABR:
				  <div style='text-align: center; margin: 10px 0 10px 0'>
					<img src='view/rewind.gif' alt='Rewind' class='playbackcontrol' onclick="control_rewind('{@name}');" />
					<img src='view/pause.gif' alt='Pause' class='playbackcontrol' onclick="control_pause('{@name}');" />
					<img src='view/stop.gif' alt='Stop' class='playbackcontrol' onclick="control_stop('{@name}');" />
					<img src='view/play.gif' alt='Play' class='playbackcontrol' onclick="control_play('{@name}');" />
					<img src='view/fastforward.gif' alt='Fast forward' class='playbackcontrol' onclick="control_fastforward('{@name}');" />
				  </div>
				</td>
			  </tr>
			</table>
		</td>
		<td width='20%' align='center' valign='top'>
		<span id='content_{@name}'>
			<embed type="application/x-vlc-plugin" name="VLC" autoplay="yes" loop="no" volume="100" width="240" height="180" target="query/content?sessionname={@name}"></embed>
		</span>
		</td>
		<td width='55%' valign='top'>
		  <table width='100%'>
		    <tr>
			  <td class='formheader' colspan='4'>Playback details:</td>
			</tr>
			<tr>
			  <td class='formlabel' width='30%'>Asset type:</td>
			  <td width='20%' id='session_{@name}_asset_type'>-</td>
			  <td class='formlabel' width='25%'>Asset duration:</td>
			  <td  width='25%' id='session_{@name}_asset_duration'>-</td>
			</tr>
			<tr>
			  <td class='formlabel'>Last status:</td>
			  <td id='session_{@name}_last_status'>-</td>
			  <td class='formlabel'>Observed bitrate:<img class='chartimg' src='view/chart.png' onclick="toggle_show_chart('{@name}', 'observed_bitrate');"/></td>
			  <td id='session_{@name}_observed_bitrate'>-</td>
			</tr>
			<tr>
			  <td class='formlabel'>Buffer level bytes:<img class='chartimg' src='view/chart.png' onclick="toggle_show_chart('{@name}', 'buffer_level_bytes');"/></td>
			  <td id='session_{@name}_buffer_level_bytes'>-</td>
			  <td class='formlabel'>Buffer duration:<img class='chartimg' src='view/chart.png' onclick="toggle_show_chart('{@name}', 'buffer_duration');"/></td>
			  <td id='session_{@name}_buffer_duration'>-</td>
			</tr>
			<tr>
			  <td class='formheader' colspan='2'>Download:</td>
			  <td class='formheader' colspan='2'>Decode:</td>
			</tr>
			<tr>
			  <td class='formlabel'>Chunk no:<img class='chartimg' src='view/chart.png' onclick="toggle_show_chart('{@name}', 'downloaded_chunk_no');"/></td>
			  <td id='session_{@name}_downloaded_chunk_no'>-</td>
			  <td class='formlabel'>Chunk no:<img class='chartimg' src='view/chart.png' onclick="toggle_show_chart('{@name}', 'decoder_chunk_no');"/></td>
			  <td id='session_{@name}_decoder_chunk_no'>-</td>
			</tr>
			<tr>
			  <td class='formlabel'>Chunk size:<img class='chartimg' src='view/chart.png' onclick="toggle_show_chart('{@name}', 'downloaded_chunk_size');"/></td>
			  <td id='session_{@name}_downloaded_chunk_size'>-</td>
			  <td class='formlabel'>Chunk size:<img class='chartimg' src='view/chart.png' onclick="toggle_show_chart('{@name}', 'decoder_chunk_size');"/></td>
			  <td id='session_{@name}_decoder_chunk_size'>-</td>
			</tr>
			<tr>
			  <td class='formlabel'>Chunk bitrate:<img class='chartimg' src='view/chart.png' onclick="toggle_show_chart('{@name}', 'downloaded_chunk_bitrate');"/></td>
			  <td id='session_{@name}_downloaded_chunk_bitrate'>-</td>
			  <td class='formlabel'>Chunk bitrate:<img class='chartimg' src='view/chart.png' onclick="toggle_show_chart('{@name}', 'decoder_chunk_bitrate');"/></td>
			  <td id='session_{@name}_decoder_chunk_bitrate'>-</td>
			</tr>
			<tr>
			  <td class='formlabel'>Chunk observed bitrate:<img class='chartimg' src='view/chart.png' onclick="toggle_show_chart('{@name}', 'downloaded_chunk_observed_bitrate');"/></td>
			  <td id='session_{@name}_downloaded_chunk_observed_bitrate'>-</td>
			  <td class='formlabel'>Chunk observed bitrate:<img class='chartimg' src='view/chart.png' onclick="toggle_show_chart('{@name}', 'decoder_chunk_observed_bitrate');"/></td>
			  <td id='session_{@name}_decoder_chunk_observed_bitrate'>-</td>
			</tr>
		    <tr>
			  <td class='formheader' colspan='4'>Query position:</td>
			</tr>
			<tr>
			  <td class='formlabel'>Query relative to:</td>
			  <td>
			    <select id="session_{@name}_position_query_relative_to">
				  <option value='0'>Start point</option>
				  <option value='1'>End point</option>
				  <option value='2'>Relative</option>
				  <option value='3'>Review buffer start</option>
				  <option value='4'>Restart</option>
				</select>
			  </td>
			  <td class='formlabel'>Frequency:</td>
			  <td>
			    <select id="session_{@name}_position_query_frequency" onchange="handle_position_query_frequency_change('{@name}');">
				  <option value='0'>Disable</option>
				  <option value='1'>Continual</option>
				  <option value='100'>100ms</option>
				  <option value='250'>250ms</option>
				  <option value='500'>500ms</option>
				  <option value='1000'>1000ms</option>
				  <option value='3000'>3000ms</option>
				  <option value='5000'>5000ms</option>
				  <option value='10000'>10000ms</option>
				</select>
			  </td>
			</tr>
			<tr>
			  <td class='formlabel'>Current position (ms):</td>
			  <td><span id="session_{@name}_current_position_value">-</span></td>
			  <td class='formlabel'>Formatted:</td>
			  <td><span id="session_{@name}_current_position_formatted">-</span></td>
			</tr>
			<tr>
			  <td class='formheader' colspan='4'>Set position</td>
			</tr>
			<tr>
			  <td class='formlabel'>Request position:</td>
			  <td colspan='3'>
			    <input id="session_{@name}_position_set_ms" value='0' style='width: 50px'/>ms relative to
			    <select id="session_{@name}_position_set_relative_to">
				  <option value='0'>Start point</option>
				  <option value='1'>End point</option>
				  <option value='2'>Relative</option>
				  <option value='3'>Review buffer start</option>
				  <option value='4'>Restart</option>
				</select>
				<input type='button' onclick="perform_seek('{@name}');" value='Set' />
			  </td>
			</tr>
		  </table>
		</td>
	  </tr>
	 </table>
  </li>
</xsl:template>

</xsl:stylesheet> 