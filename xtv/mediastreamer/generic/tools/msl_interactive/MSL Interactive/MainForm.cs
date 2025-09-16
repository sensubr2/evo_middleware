using System;
using System.Collections;
using System.Collections.Generic;
using System.Collections.Specialized;
using System.ComponentModel;
using System.Data;
using System.Drawing;
using System.Text;
using System.Windows.Forms;

namespace MslInteractive
{
    public partial class MainForm : Form
    {

        public delegate void ConnectionStatusChangedEventDelegate(object sender, bool is_connected, bool id_changed);
        public event ConnectionStatusChangedEventDelegate ConnectionStatusChangedEvent;

        private string m_targetIP;
        private string m_targetPort;
        private readonly string LIVES_NODE_NAME = "Lives";
        private readonly string RECORDINGS_NODE_NAME = "Recordings";
        private readonly string PLAYBACK_NODE_NAME = "Playbacks";
        private readonly string DYNAMIC_LIVE_NAME = "DynamicLive";
        private readonly string DYNAMIC_PLAYBACK_NAME = "DynamicPlayback"; 

        private readonly string CURRENT_IP_FILE = "current_ip.cfg";

        private readonly int MAX_LIVES = 4;
        private readonly int MAX_RECORDINGS = 4;
        private readonly int MAX_PLAYBACKS = 2;
        private readonly int MAX_DYNAMIC_LIVE = 1;
        private readonly int MAX_DYNAMIC_PLAYBACK = 1; 

        private MslInteractive.WebReference.msl m_msl;
        private long m_session_id;
        private bool m_is_first_connection_check;
        private int m_num_failed_connection_checks;
        private readonly int MAX_CHECKS_BEFORE_DISCONNECTING = 3;

        private StringCollection m_catalogEntries;

        #region Data Members - controls
        private DynamicLiveControl m_dynamicLiveControlOnMain;
        private DynamicPlaybackControl m_dynamicPlaybackControlOnMain;
        #endregion


        public MainForm()
        {
            InitializeComponent();
            AddAllControlsToPanel(panel2); 
            panel2.Refresh();

            m_catalogEntries = new StringCollection();
            this.SetStyle(ControlStyles.AllPaintingInWmPaint | ControlStyles.UserPaint | ControlStyles.DoubleBuffer, true);
            this.UpdateStyles();
            m_targetIPLabel.Text = m_targetIP + ":" + m_targetPort;

            bool file_exists = System.IO.File.Exists(CURRENT_IP_FILE);

            if (file_exists)
            {
                System.IO.StreamReader reader = System.IO.File.OpenText(CURRENT_IP_FILE);
                m_targetIP = reader.ReadLine();
                m_targetPort = reader.ReadLine();
                reader.Close();
            }

            if (!file_exists || m_targetIP == null)            
            {
                m_targetIP = "127.0.0.1";
                m_targetPort = "80";
            }
            Connect();

            m_check_connection_timer.Start();
        }

        private void AddAllControlsToPanel(Panel in_panel)
        {
            m_dynamicLiveControlOnMain = new DynamicLiveControl();
            in_panel.Controls.Add(m_dynamicLiveControlOnMain);
            m_dynamicLiveControlOnMain.Visible = false;
            m_dynamicLiveControlOnMain.Dock = DockStyle.Top;
            m_dynamicLiveControlOnMain.Location = new System.Drawing.Point(0, 348);
            m_dynamicLiveControlOnMain.Name = "m_dynamicLiveControlOnMain";
            m_dynamicLiveControlOnMain.Size = new System.Drawing.Size(505, 135);
            m_dynamicLiveControlOnMain.TabIndex = 3;
            m_dynamicLiveControlOnMain.TabStop = false;
            m_dynamicLiveControlOnMain.Text = "Dynamic Live Control";
            m_dynamicLiveControlOnMain.Visible = false;

            m_dynamicPlaybackControlOnMain = new DynamicPlaybackControl();
            in_panel.Controls.Add(m_dynamicPlaybackControlOnMain);
            m_dynamicPlaybackControlOnMain.Visible = false;
            m_dynamicPlaybackControlOnMain.Dock = DockStyle.Top;
            m_dynamicPlaybackControlOnMain.Location = new System.Drawing.Point(0, 348);
            m_dynamicPlaybackControlOnMain.Name = "m_dynamicPlaybackControlOnMain";
            m_dynamicPlaybackControlOnMain.Size = new System.Drawing.Size(504, 399);
            m_dynamicPlaybackControlOnMain.TabIndex = 3;
            m_dynamicPlaybackControlOnMain.TabStop = false;
            m_dynamicPlaybackControlOnMain.Text = "Dynamic Playback Control";
            m_dynamicPlaybackControlOnMain.Visible = false;
        }

        private void Connect()
        {
            /* connect to the current ip */
            System.IO.StreamWriter writer = System.IO.File.CreateText(CURRENT_IP_FILE);
            writer.WriteLine(m_targetIP);
            writer.WriteLine(m_targetPort);
            writer.Close();

            m_msl = new MslInteractive.WebReference.msl();
            m_msl.Url = "http://" + m_targetIP + ":" + m_targetPort + "/msl_server";
            m_msl.Timeout = 25000;

            m_msl.GetSessionIDCompleted +=
                    new MslInteractive.WebReference.GetSessionIDCompletedEventHandler(GetSessionIDCompleted);
            m_is_first_connection_check = true;

            m_targetIPLabel.Text = m_targetIP + ":" + m_targetPort;
            CheckConnection();            
        }

        private void CheckConnection()
        {
            long session_id = 0;
            long result;
            bool is_connected = true;
            try
            {
                m_msl.GetSessionID(out session_id, out result);
            }
            catch (System.Net.WebException)
            {
                is_connected = false;;
            }
            CompleteConnectionCheck(is_connected, session_id);
        }

        private void CompleteConnectionCheck(bool is_connected, long session_id)
        {
            if (!is_connected || m_session_id != session_id)
            {
                if (ConnectionStatusChangedEvent != null)
                {
                    ConnectionStatusChangedEvent(this, is_connected, m_session_id != session_id);
                }
                foreach (TreeNode node in m_connectionsTreeView.Nodes[LIVES_NODE_NAME].Nodes)
                {
                    ((LiveData)node.Tag).IsStarted = false;
                } 
                foreach (TreeNode node in m_connectionsTreeView.Nodes[RECORDINGS_NODE_NAME].Nodes)
                {
                    ((RecordData)node.Tag).IsStarted = false;
                }
                foreach (TreeNode node in m_connectionsTreeView.Nodes[PLAYBACK_NODE_NAME].Nodes)
                {
                    ((PlaybackData)node.Tag).IsStarted = false;
                }
                if (is_connected)
                {
                    m_session_id = session_id;
                    UpdateChannelList();
                }
                UpdateRecordControl();
                UpdatePlaybackControl();

            }
            m_connectedLabel.Visible = is_connected;
            m_disconnectedLabel.Visible = !is_connected;
            if (m_is_first_connection_check)
            {
                m_is_first_connection_check = false;
                if (!is_connected)
                {
                    MessageBox.Show(
                    "Cannot connect to MSL Interactive. Please run image or change target IP",
                    "Cannot connect to MSL",
                    MessageBoxButtons.OK,
                    MessageBoxIcon.Exclamation);
                }
            }
        }

        private void CheckConnectionAsync()
        {                        
            m_msl.GetSessionIDAsync();
        }


        private void GetSessionIDCompleted(
            object o,
            MslInteractive.WebReference.GetSessionIDCompletedEventArgs args)
        {
            bool is_connected = (args.Error == null);            
            if (is_connected)
            {                
                m_num_failed_connection_checks = 0;
                CompleteConnectionCheck(is_connected, args.id);
            }
            else
            {
                if (m_num_failed_connection_checks == MAX_CHECKS_BEFORE_DISCONNECTING)
                {
                    CompleteConnectionCheck(is_connected, 0);
                }
                else
                {
                    ++m_num_failed_connection_checks;
                }
            }            
            m_check_connection_timer.Start();
        }

        private void UpdateChannelList()
        {
            try
            {
                string channelsList;
                long result;
                long res = m_msl.GetServices(out channelsList, out result);
                string[] channels = channelsList.Split(new char[] { ';' }, StringSplitOptions.RemoveEmptyEntries);

                m_recordChannelList.Items.Clear();
                m_recordChannelList.Items.Add("<Select>");
                m_recordChannelList.Items.AddRange(channels);

                m_liveChannelList.Items.Clear();
                m_liveChannelList.Items.Add("<Select>");
                m_liveChannelList.Items.AddRange(channels);

                string entriesList;
                res = m_msl.GetEntries(out entriesList, out result);
                string[] entries = entriesList.Split(new char[] { ';' }, StringSplitOptions.RemoveEmptyEntries);
            
                m_playbackFileNameDD.Items.Clear();
                m_playbackFileNameDD.Items.Add("<Select>");
                m_playbackFileNameDD.Items.AddRange(entries);            
            }
                catch (System.Net.WebException)
            {
                MessageBox.Show(
                    "Cannot connect to MSL Interactive. Please run image or change target IP",
                    "Cannot connect to MSL",
                    MessageBoxButtons.OK,
                    MessageBoxIcon.Exclamation);
            }
        }

        private string ConvertToString(sbyte[] bytes_array)
        {
            StringBuilder builder = new StringBuilder();
            int i = 0;
            while (bytes_array[i] != 0)
            {
                builder.Append(Convert.ToChar(bytes_array[i]));
                i++;
            }
            return builder.ToString();
        }

        private void connectionsTreeView_AfterSelect(object sender, TreeViewEventArgs e)
        {
            m_playbackGroupBox.Visible = false;
            m_recordGroupBox.Visible = false;
            m_liveGroupBox.Visible = false;
            m_dynamicLiveControlOnMain.Visible = false;
            m_dynamicPlaybackControlOnMain.Visible = false;

            if (m_connectionsTreeView.SelectedNode.Parent == m_connectionsTreeView.Nodes[PLAYBACK_NODE_NAME])
            {
                UpdatePlaybackControl();
                m_playbackGroupBox.Visible = true;
            }
            else if (m_connectionsTreeView.SelectedNode.Parent == m_connectionsTreeView.Nodes[RECORDINGS_NODE_NAME])
            {
                UpdateRecordControl();
                m_recordGroupBox.Visible = true;
            }
            else if (m_connectionsTreeView.SelectedNode.Parent == m_connectionsTreeView.Nodes[LIVES_NODE_NAME])
            {
                UpdateLiveControl();
                m_liveGroupBox.Visible = true;
            }
            else if (m_connectionsTreeView.SelectedNode.Parent == m_connectionsTreeView.Nodes[DYNAMIC_LIVE_NAME])
            {
                m_dynamicLiveControlOnMain.AttachModel((DynamicLiveData)m_connectionsTreeView.SelectedNode.Tag); 
                m_dynamicLiveControlOnMain.Visible = true;
                ConnectionStatusChangedEvent += new ConnectionStatusChangedEventDelegate(((DynamicLiveData)m_connectionsTreeView.SelectedNode.Tag).ConnectionStatusChanged); 
            }
            else if (m_connectionsTreeView.SelectedNode.Parent == m_connectionsTreeView.Nodes[DYNAMIC_PLAYBACK_NAME])
            {
                m_dynamicPlaybackControlOnMain.AttachModel((DynamicPlaybackData)m_connectionsTreeView.SelectedNode.Tag); 
                m_dynamicPlaybackControlOnMain.Visible = true;
                ConnectionStatusChangedEvent += new ConnectionStatusChangedEventDelegate (((DynamicPlaybackData)m_connectionsTreeView.SelectedNode.Tag).ConnectionStatusChanged); 

            }
        }

        private void m_liveToolStripMenuItem_Click(object sender, EventArgs e)
        {
            if (m_connectionsTreeView.Nodes[LIVES_NODE_NAME].Nodes.Count == MAX_LIVES)
            {
                MessageBox.Show("Only " + MAX_LIVES.ToString() + " live(s) allowed at a time");
            }
            else
            {
                LiveData liveData = new LiveData();
                TreeNode node = m_connectionsTreeView.Nodes[LIVES_NODE_NAME].Nodes.Add("");
                node.Tag = liveData;
                node.Expand();
                m_connectionsTreeView.SelectedNode = node;
                UpdateLiveControl();
            }
        }

        private void m_recordToolStripMenuItem_Click(object sender, EventArgs e)
        {
            if (m_connectionsTreeView.Nodes[RECORDINGS_NODE_NAME].Nodes.Count == MAX_RECORDINGS)
            {
                MessageBox.Show("Only " + MAX_RECORDINGS.ToString() + " recording(s) allowed at a time");
            }
            else
            {
                RecordData recordData = new RecordData();
                TreeNode node = m_connectionsTreeView.Nodes[RECORDINGS_NODE_NAME].Nodes.Add("");
                node.Tag = recordData;
                node.Expand();
                m_connectionsTreeView.SelectedNode = node;
                UpdateRecordControl();
            }
        }

        private void m_playbackToolStripMenuItem_Click(object sender, EventArgs e)
        {
            PlaybackData playbackData = new PlaybackData();
            if (m_connectionsTreeView.Nodes[PLAYBACK_NODE_NAME].Nodes.Count == MAX_PLAYBACKS)
            {
                MessageBox.Show("Only " + MAX_PLAYBACKS.ToString() + " playback(s) allowed at a time");
            }
            else
            {
                TreeNode node = m_connectionsTreeView.Nodes[PLAYBACK_NODE_NAME].Nodes.Add("");
                node.Tag = playbackData;
                node.Expand();
                m_connectionsTreeView.SelectedNode = node;
                UpdatePlaybackControl();
            }
        }

        private void m_playbackGetSpeed_TextChanged(object sender, EventArgs e)
        {
            GetPlaybackData().LastGetSpeed = m_playbackGetSpeedTB.Text;
        }

        private void m_playbackStartButton_Click(object sender, EventArgs e)
        {
            try
            {     
                long res = 0;
                if("User Content".Equals(PlaybackType.SelectedItem.ToString()))
                {
                    res = m_msl.UserContentPlaybackStart(txtURL.Text); 
                }
                else
                {
                     res = m_msl.PlaybackStart(m_playbackFileNameDD.Text);
                }
                if (res == 0)
                {
                    GetPlaybackData().IsStarted = true;
                    UpdatePlaybackControl();
                }
                else
                {
                    MessageBox.Show("Failed to start playback on STB", "Failure", MessageBoxButtons.OK, MessageBoxIcon.Information);
                }
            }
            catch (System.Net.WebException webException)
            {
                MessageBox.Show(
                    "Error sending request - " + webException.Message,
                    "Error",
                    MessageBoxButtons.OK,
                    MessageBoxIcon.Error);
            }
        }

        private void m_playbackStopButton_Click(object sender, EventArgs e)
        {
            try
            {
                long res = 0;
                if("User Content".Equals(PlaybackType.SelectedItem.ToString()))
                {
                    res = m_msl.UserContentPlaybackStop(txtURL.Text); 
                }
                else
                {
                     res = m_msl.PlaybackStop(m_playbackFileNameDD.Text);                               
                }
                GetPlaybackData().IsStarted = false;
                UpdatePlaybackControl();
            }
            catch (System.Net.WebException webException)
            {
                MessageBox.Show(
                    "Error sending request - " + webException.Message,
                    "Error",
                    MessageBoxButtons.OK,
                    MessageBoxIcon.Error);
            }
        }
        
        private void m_targetIPToolStripMenuItem_Click(object sender, EventArgs e)
        {
            EnterIPForm form = new EnterIPForm(m_targetIP, m_targetPort);
            form.StartPosition = FormStartPosition.CenterParent;
            if (form.ShowDialog() == DialogResult.OK)
            {
                m_targetIP = form.IP;
                m_targetPort = form.Port;
            }
            m_targetIPLabel.Text = m_targetIP + ":" + m_targetPort;
            Connect();
        }

        private void m_playbackFileNameDD_SelectedIndexChanged(object sender, EventArgs e)
        {
            GetPlaybackData().Name = m_playbackFileNameDD.Text;
            UpdatePlaybackControl();
        }

        private void m_playbackFileNameDD_TextChanged(object sender, EventArgs e)
        {
            GetPlaybackData().Name = m_playbackFileNameDD.Text;
            UpdatePlaybackControl();
        }     

        void m_playbackSetSpeedTB_TextChanged(object sender, EventArgs e)
        {
            GetPlaybackData().SetSpeed = m_playbackSetSpeedTB.Text;
            UpdatePlaybackControl();
        }

        private void m_playbackSetPositionTB_TextChanged(object sender, EventArgs e)
        {
            GetPlaybackData().SetPositionOffset = m_playbackSetPositionTB.Text;
            UpdatePlaybackControl();
        }

        private void m_playbackSetPositionUnit_SelectedIndexChanged(object sender, EventArgs e)
        {
            GetPlaybackData().SetPositionUnit = m_playbackSetPositionUnit.SelectedItem.ToString();
            UpdatePlaybackControl();
        }

        private void m_playbackSetPositionOrigin_SelectedIndexChanged(object sender, EventArgs e)
        {
            GetPlaybackData().SetPositionOrigin = m_playbackSetPositionOrigin.SelectedItem.ToString();
            UpdatePlaybackControl();
        }

        private void m_playbackGetPositionTB_TextChanged(object sender, EventArgs e)
        {
            GetPlaybackData().LastGetPosition = m_playbackGetPositionTB.Text;
            UpdatePlaybackControl();
        }

        private void m_playbackGetPositionUnit_SelectedIndexChanged(object sender, EventArgs e)
        {
            GetPlaybackData().LastGetPositionUnit = m_playbackGetPositionUnit.SelectedItem.ToString();
            UpdatePlaybackControl();
        }

        private void m_playbackGetPositionOrigin_SelectedIndexChanged(object sender, EventArgs e)
        {
            GetPlaybackData().LastGetPositionOrigin = m_playbackGetPositionOrigin.SelectedItem.ToString();
            UpdatePlaybackControl();
        }

        private void m_playbackPollPositionIntervalTB_TextChanged(object sender, EventArgs e)
        {
            GetPlaybackData().PollInterval = m_playbackPollPositionIntervalTB.Text;
            UpdatePlaybackControl();
        }

        private void m_playbackLastEventTB_TextChanged(object sender, EventArgs e)
        {
            GetPlaybackData().LastEvent = m_playbackLastEventTB.Text;
            UpdatePlaybackControl();
        }

        private bool IsPlaybackNodeSelected()
        {
            return (m_connectionsTreeView.SelectedNode != null &&
                    m_connectionsTreeView.SelectedNode.Parent != null &&
                    m_connectionsTreeView.SelectedNode.Parent.Name == PLAYBACK_NODE_NAME);
        }

        private PlaybackData GetPlaybackData()
        {
            System.Diagnostics.Debug.Assert(m_connectionsTreeView.SelectedNode.Parent.Name == PLAYBACK_NODE_NAME); 
            return (PlaybackData)m_connectionsTreeView.SelectedNode.Tag;
        }
        
        private void UpdatePlaybackControl()
        {
            if (IsPlaybackNodeSelected())
            {
                PlaybackData playbackData = GetPlaybackData();
                m_connectionsTreeView.SelectedNode.Text = playbackData.Name;
                m_playbackFileNameDD.Text = playbackData.Name;
                m_playbackFileNameDD.Enabled = !playbackData.IsStarted;
                m_playbackSetSpeedTB.Text = playbackData.SetSpeed;
                m_playbackSetPositionTB.Text = playbackData.SetPositionOffset;
                m_playbackSetPositionUnit.SelectedItem = playbackData.SetPositionUnit;
                m_playbackSetPositionOrigin.SelectedItem = playbackData.SetPositionOrigin;
                m_playbackStartButton.Enabled = !playbackData.IsStarted;
                m_playbackStopButton.Enabled = playbackData.IsStarted;
                m_playbackGetSpeedTB.Text = playbackData.LastGetSpeed;
                m_playbackGetPositionTB.Text = playbackData.LastGetPosition;
                m_playbackGetPositionUnit.SelectedItem = playbackData.LastGetPositionUnit;
                m_playbackGetPositionOrigin.SelectedItem = playbackData.LastGetPositionOrigin;
                m_playbackPollPositionIntervalTB.Enabled = !playbackData.IsPolling; 
                m_playbackStartPollPositionButton.Enabled = !playbackData.IsPolling;
                m_playbackStopPollPositionButton.Enabled = playbackData.IsPolling;
                m_playbackPollPositionIntervalTB.Text = playbackData.PollInterval;
                m_playbackLastEventTB.Text = playbackData.LastEvent;             
            }
        }        

        private bool IsRecordingNodeSelected()
        {
            return (m_connectionsTreeView.SelectedNode != null &&
                    m_connectionsTreeView.SelectedNode.Parent != null &&
                    m_connectionsTreeView.SelectedNode.Parent.Name == RECORDINGS_NODE_NAME);
        }

        private RecordData GetRecordData()
        {
            System.Diagnostics.Debug.Assert(m_connectionsTreeView.SelectedNode.Parent.Name == RECORDINGS_NODE_NAME);
            return (RecordData)m_connectionsTreeView.SelectedNode.Tag;
        }
        
        private void UpdateRecordControl()
        {
            if (IsRecordingNodeSelected())
            {
                RecordData recordData = GetRecordData();
                m_connectionsTreeView.SelectedNode.Text = recordData.Name;
                m_recordFileNameTB.Text = recordData.Name;
                m_recordAppendYes.Checked = recordData.IsAppend;
                m_recordAppendNo.Checked = !recordData.IsAppend;
                m_recordChannelList.SelectedItem = recordData.ChannelName;
                m_recordStartButton.Enabled = !recordData.IsStarted;
                m_recordStopButton.Enabled = recordData.IsStarted;
                m_recordFileNameTB.Enabled = !recordData.IsStarted;
                m_recordChannelList.Enabled = !recordData.IsStarted;
                m_recordAppendNo.Enabled = !recordData.IsStarted;
                m_recordAppendYes.Enabled = !recordData.IsStarted;
                m_recordingForLabel.Visible = recordData.IsStarted;
                m_recordingForTB.Visible = recordData.IsStarted;
                m_recordingForLabelms.Visible = recordData.IsStarted;
            }
        }

        private void m_recordFileNameTB_TextChanged(object sender, EventArgs e)
        {
            GetRecordData().Name = m_recordFileNameTB.Text;
            UpdateRecordControl();
        }

        private void m_recordChannelList_SelectedIndexChanged(object sender, EventArgs e)
        {
            GetRecordData().ChannelName = m_recordChannelList.SelectedItem.ToString();
            UpdateRecordControl();
        }

        private void m_recordAppendNo_CheckedChanged(object sender, EventArgs e)
        {
            GetRecordData().IsAppend = m_recordAppendYes.Checked;
            UpdateRecordControl();
        }

        private void m_recordAppendYes_CheckedChanged(object sender, EventArgs e)
        {
            GetRecordData().IsAppend = m_recordAppendYes.Checked;
            UpdateRecordControl();
        }

        private void m_recordStartButton_Click(object sender, EventArgs e)
        {
            try
            {
                if (m_recordFileNameTB.Text.IndexOf(' ') != -1)
                {
                    MessageBox.Show("Invalid recording file name");
                    return;
                }
                if (m_recordChannelList.SelectedItem == null ||
                    m_recordChannelList.SelectedIndex == 0)
                {
                    MessageBox.Show("Please select channel");
                    return;
                }

                long res = m_msl.RecordStart(m_recordChannelList.SelectedItem.ToString(),
                                m_recordFileNameTB.Text);

                if (res == 0)
                {
                    GetRecordData().IsStarted = true;
                    UpdateRecordControl();

                    /* optimization - instead of getting entries list repeatedly, get it once,
                    * and add entry on each successful start of record */
                    m_playbackFileNameDD.Items.Add(m_recordFileNameTB.Text);
                }
                else
                {
                    MessageBox.Show("Failed to start record on STB", "Failure", MessageBoxButtons.OK, MessageBoxIcon.Information);
                }
            }
            catch (System.Net.WebException webException)
            {
                MessageBox.Show(
                    "Error sending request - " + webException.Message,
                    "Error",
                    MessageBoxButtons.OK,
                    MessageBoxIcon.Error);
            }
        }

        private void m_recordStopButton_Click(object sender, EventArgs e)
        {
            try
            {
                long res = m_msl.RecordStop(m_recordFileNameTB.Text);            

                GetRecordData().IsStarted = false;
                UpdateRecordControl();
            }
            catch (System.Net.WebException webException)
            {
                MessageBox.Show(
                    "Error sending request - " + webException.Message,
                    "Error",
                    MessageBoxButtons.OK,
                    MessageBoxIcon.Error);
            }
        }

        private bool IsLiveNodeSelected()
        {
            return (m_connectionsTreeView.SelectedNode != null &&
                    m_connectionsTreeView.SelectedNode.Parent != null &&
                    m_connectionsTreeView.SelectedNode.Parent.Name == LIVES_NODE_NAME);
        }

        private LiveData GetLiveData()
        {
            System.Diagnostics.Debug.Assert(m_connectionsTreeView.SelectedNode.Parent.Name == LIVES_NODE_NAME);
            return (LiveData)m_connectionsTreeView.SelectedNode.Tag;
        }

        private void UpdateLiveControl()
        {
            if (IsLiveNodeSelected())
            {
                LiveData liveData = GetLiveData();
                m_connectionsTreeView.SelectedNode.Text = liveData.ChannelName;
                m_liveChannelList.SelectedItem = liveData.ChannelName;
                m_liveStartButton.Enabled = !liveData.IsStarted;
                m_liveStopButton.Enabled = liveData.IsStarted;
                m_liveChannelList.Enabled = !liveData.IsStarted;
            }
        }
        
        private void m_liveChannelList_SelectedIndexChanged(object sender, EventArgs e)
        {
            GetLiveData().ChannelName = m_liveChannelList.SelectedItem.ToString();
            UpdateLiveControl();
        }
        
        private void m_liveStartButton_Click(object sender, EventArgs e)
        {
            try
            {              
                if (m_liveChannelList.SelectedItem == null ||
                    m_liveChannelList.SelectedIndex == 0)
                {
                    MessageBox.Show("Please select channel");
                    return;
                }

                long res = m_msl.LiveStart(m_liveChannelList.SelectedItem.ToString());

                if (res == 0)
                {
                    GetLiveData().IsStarted = true;
                    UpdateLiveControl();
                }
                else
                {
                    MessageBox.Show("Failed to start live on STB", "Failure", MessageBoxButtons.OK, MessageBoxIcon.Information);
                }
            }
            catch (System.Net.WebException webException)
            {
                MessageBox.Show(
                    "Error sending request - " + webException.Message,
                    "Error",
                    MessageBoxButtons.OK,
                    MessageBoxIcon.Error);
            }
        }

        private void m_liveStopButton_Click(object sender, EventArgs e)
        {
            try
            {
                long res = m_msl.LiveStop(m_liveChannelList.SelectedItem.ToString());

                GetLiveData().IsStarted = false;
                UpdateLiveControl();
            }
            catch (System.Net.WebException webException)
            {
                MessageBox.Show(
                    "Error sending request - " + webException.Message,
                    "Error",
                    MessageBoxButtons.OK,
                    MessageBoxIcon.Error);
            }
        }

        private void connectionsTreeToolStripMenuItem_Click(object sender, EventArgs e)
        {
            m_connectionsTreeView.Select();
        }

        private void m_timer_Tick(object sender, EventArgs e)
        {
            m_check_connection_timer.Stop();
            CheckConnectionAsync();
        }

        private void m_setSpeedButton_Click(object sender, EventArgs e)
        {
            try
            {
                int speed;

                if (int.TryParse(m_playbackSetSpeedTB.Text, out speed))
                {
                   
                    if("User Content".Equals(PlaybackType.SelectedItem.ToString()))
                    {
                        m_msl.UserContentPlaybackSetSpeed(speed); 
                    }
                    else
                    {
                        m_msl.PlaybackSetSpeed(m_playbackFileNameDD.Text, (long)speed);
                    }
                }
                else
                {
                    MessageBox.Show(
                        "Speed " + m_playbackSetSpeedTB.Text + " is invalid.",
                        "Invalid speed",
                        MessageBoxButtons.OK,
                        MessageBoxIcon.Exclamation);
                }
            } 
            catch (System.Net.WebException)
            {
                MessageBox.Show(
                    "Cannot connect to MSL Interactive. Please run image or change target IP",
                    "Cannot connect to MSL",
                    MessageBoxButtons.OK,
                    MessageBoxIcon.Exclamation);
            }
        }

        private void m_setPositionButton_Click(object sender, EventArgs e)
        {
            try
            {
                int position;

                if (int.TryParse(m_playbackSetPositionTB.Text, out position))
                {
                    if("User Content".Equals(PlaybackType.SelectedItem.ToString()))
                    {
                        m_msl.UserContentPlaybackSetPosition(position); 
                    }
                    else
                    {
                        /* default origin is beginning */
                        MslInteractive.WebReference.POSITIONREF refPoint = 
                            MslInteractive.WebReference.POSITIONREF.EPOSITIONREFBEGIN;                        
                        if (m_playbackSetPositionOrigin.Text.Equals("Current"))
                            refPoint = MslInteractive.WebReference.POSITIONREF.EPOSITIONREFCURRENT;
                        if (m_playbackSetPositionOrigin.Text.Equals("End"))
                            refPoint = MslInteractive.WebReference.POSITIONREF.EPOSITIONREFEND;

                        /* set the position */
                        m_msl.PlaybackSetPosition(m_playbackFileNameDD.Text, (long)position, refPoint);
                    }
                }
                else
                {
                    MessageBox.Show(
                        "Position " + m_playbackSetPositionTB.Text + " is invalid.",
                        "Invalid Position",
                        MessageBoxButtons.OK,
                        MessageBoxIcon.Exclamation);
                }
            }
            catch (System.Net.WebException)
            {
                MessageBox.Show(
                    "Cannot connect to MSL Interactive. Please run image or change target IP",
                    "Cannot connect to MSL",
                    MessageBoxButtons.OK,
                    MessageBoxIcon.Exclamation);
            }
        }

        private void m_playbackGetSpeedButton_Click(object sender, EventArgs e)
        {
            try
            {
                long speed;
                long result;

                m_msl.PlaybackGetSpeed(m_playbackFileNameDD.Text, out speed, out result);

                m_playbackGetSpeedTB.Text = speed.ToString();                
            }
            catch (System.Net.WebException)
            {
                MessageBox.Show(
                    "Cannot connect to MSL Interactive. Please run image or change target IP",
                    "Cannot connect to MSL",
                    MessageBoxButtons.OK,
                    MessageBoxIcon.Exclamation);
            }
        }

        private void GetPosition(PlaybackData playbackData, bool showError)
        {
            try
            {
                long position;
                long result;

                m_msl.PlaybackGetPosition(playbackData.Name, out position, out result);
                playbackData.LastGetPosition = position.ToString();
                UpdatePlaybackControl();
            }
            catch (System.Net.WebException)
            {
                if (showError)
                {
                    MessageBox.Show(
                        "Cannot connect to MSL Interactive. Please run image or change target IP",
                        "Cannot connect to MSL",
                        MessageBoxButtons.OK,
                        MessageBoxIcon.Exclamation);
                }
            }
        }

        private void m_playbackGetPositionButton_Click(object sender, EventArgs e)
        {
            GetPosition(GetPlaybackData(), true);
        }        

        private void m_playbackStartPollPositionButton_Click(object sender, EventArgs e)
        {
            int poll_interval;

            if (GetPlaybackData().IsStarted == false)
            {
                MessageBox.Show(
                    "Please first start playback before polling position",
                    "Poll Position",
                    MessageBoxButtons.OK,
                    MessageBoxIcon.Exclamation);                
            }
            else if (!int.TryParse(m_playbackPollPositionIntervalTB.Text, out poll_interval))
            {
                MessageBox.Show(
                    "Poll interval " + m_playbackPollPositionIntervalTB.Text + " is invalid.",
                    "Poll Position",
                    MessageBoxButtons.OK,
                    MessageBoxIcon.Exclamation); 
            }
            else
            {
                PlaybackData playbackData = GetPlaybackData();
                playbackData.PollInterval = poll_interval.ToString();
                playbackData.IsPolling = true;

                UpdatePlaybackControl();
                GetPosition(playbackData, true);

                playbackData.Timer.Interval = poll_interval;
                playbackData.Timer.Tag = playbackData;
                playbackData.Timer.Tick += PollTimerTickEvent;
                playbackData.Timer.Start();
            }
        }

        private void PollTimerTickEvent(object sender, EventArgs e)
        {
            Timer poll_position_timer = (Timer)sender;
            GetPosition((PlaybackData)poll_position_timer.Tag, false);
        }

        private void m_playbackStopPollPositionButton_Click(object sender, EventArgs e)
        {            
            PlaybackData playbackData = GetPlaybackData();            
            playbackData.IsPolling = false;
            playbackData.Timer.Stop();
            playbackData.Timer.Tick -= PollTimerTickEvent;
            UpdatePlaybackControl();                        
        }

        private void m_removePlaybackConnection_Click(object sender, EventArgs e)
        {
            if (GetPlaybackData().IsStarted)
            {
                MessageBox.Show(
                    "Please first stop playback before removing the connection",
                    "Remove Connection",
                    MessageBoxButtons.OK,
                    MessageBoxIcon.Exclamation);
            }
            else
            {
                TreeNode playback_node = m_connectionsTreeView.SelectedNode;
                m_connectionsTreeView.SelectedNode = m_connectionsTreeView.Nodes[PLAYBACK_NODE_NAME];
                m_connectionsTreeView.Nodes[PLAYBACK_NODE_NAME].Nodes.Remove(playback_node);
            }
        }

        private void m_removeRecordConnection_Click(object sender, EventArgs e)
        {
            if (GetRecordData().IsStarted)
            {
                MessageBox.Show(
                    "Please first stop the recording before removing the connection",
                    "Remove Connection",
                    MessageBoxButtons.OK,
                    MessageBoxIcon.Exclamation);
            }
            else
            {
                TreeNode record_node = m_connectionsTreeView.SelectedNode;
                m_connectionsTreeView.SelectedNode = m_connectionsTreeView.Nodes[RECORDINGS_NODE_NAME];
                m_connectionsTreeView.Nodes[RECORDINGS_NODE_NAME].Nodes.Remove(record_node);
            }
        }

        private void m_removeLiveConnection_Click(object sender, EventArgs e)
        {
            if (GetLiveData().IsStarted)
            {
                MessageBox.Show(
                    "Please first stop the live before removing the connection",
                    "Remove Connection",
                    MessageBoxButtons.OK,
                    MessageBoxIcon.Exclamation);
            }
            else
            {
                TreeNode live_node = m_connectionsTreeView.SelectedNode;
                m_connectionsTreeView.SelectedNode = m_connectionsTreeView.Nodes[LIVES_NODE_NAME];
                m_connectionsTreeView.Nodes[LIVES_NODE_NAME].Nodes.Remove(live_node);
            }
        }

        private void m_recordFileNameTB_Click(object sender, EventArgs e)
        {
            m_recordFileNameTB.SelectAll();
        }


        private void dynamicLiveToolStripMenuItem_Click(object sender, EventArgs e)
        {
            if (m_connectionsTreeView.Nodes[DYNAMIC_LIVE_NAME].Nodes.Count == MAX_DYNAMIC_LIVE)
            {
                MessageBox.Show("Only " + MAX_DYNAMIC_LIVE.ToString() + " dynamic live(s) allowed at a time");
            }
            else
            {
                //DynamicLiveData dynamicliveData = new DynamicLiveData();
                TreeNode node = m_connectionsTreeView.Nodes[DYNAMIC_LIVE_NAME].Nodes.Add("Dynamic Live");
                node.Tag = new DynamicLiveData(m_msl);
                node.Expand();
                m_connectionsTreeView.SelectedNode = node;
                // give the model to the view -> view will update its fields
            }
        }

        private void dynamicPlaybackToolStripMenuItem_Click(object sender, EventArgs e)
        {
            if (m_connectionsTreeView.Nodes[DYNAMIC_PLAYBACK_NAME].Nodes.Count == MAX_DYNAMIC_PLAYBACK)
            {
                MessageBox.Show("Only " + MAX_DYNAMIC_PLAYBACK.ToString() + " dynamic playback(s) allowed at a time");
            }
            else
            {
                //DynamicPlaybackData dynamicPlaybackData = new DynamicPlaybackData();
                TreeNode node = m_connectionsTreeView.Nodes[DYNAMIC_PLAYBACK_NAME].Nodes.Add("Dynamic Playback");
                node.Tag = new DynamicPlaybackData(m_msl);
                node.Expand();
                m_connectionsTreeView.SelectedNode = node;
                // give the model to the view  view will update its fields
            }

        }
    } // end of class
} // end of namespace

