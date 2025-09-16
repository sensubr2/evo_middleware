namespace MslInteractive
{
    partial class MainForm
    {
        /// <summary>
        /// Required designer variable.
        /// </summary>
        private System.ComponentModel.IContainer components = null;

        /// <summary>
        /// Clean up any resources being used.
        /// </summary>
        /// <param name="disposing">true if managed resources should be disposed; otherwise, false.</param>
        protected override void Dispose(bool disposing)
        {
            if (disposing && (components != null))
            {
                components.Dispose();
            }
            base.Dispose(disposing);
        }

        #region Windows Form Designer generated code

        /// <summary>
        /// Required method for Designer support - do not modify
        /// the contents of this method with the code editor.
        /// </summary>
        private void InitializeComponent()
        {
            this.components = new System.ComponentModel.Container();
            System.Windows.Forms.TreeNode treeNode1 = new System.Windows.Forms.TreeNode("Lives");
            System.Windows.Forms.TreeNode treeNode2 = new System.Windows.Forms.TreeNode("Recordings");
            System.Windows.Forms.TreeNode treeNode3 = new System.Windows.Forms.TreeNode("Playbacks");
            System.Windows.Forms.TreeNode treeNode4 = new System.Windows.Forms.TreeNode("DynamicLive");
            System.Windows.Forms.TreeNode treeNode5 = new System.Windows.Forms.TreeNode("DynamicPlayback");
            this.panel1 = new System.Windows.Forms.Panel();
            this.m_connectionsTreeView = new System.Windows.Forms.TreeView();
            this.menuStrip1 = new System.Windows.Forms.MenuStrip();
            this.m_connectToolStripMenuItem = new System.Windows.Forms.ToolStripMenuItem();
            this.m_targetIPToolStripMenuItem = new System.Windows.Forms.ToolStripMenuItem();
            this.m_recentToolStripMenuItem = new System.Windows.Forms.ToolStripMenuItem();
            this.m_createConnectiontoolStripMenuItem = new System.Windows.Forms.ToolStripMenuItem();
            this.liveToolStripMenuItem = new System.Windows.Forms.ToolStripMenuItem();
            this.m_recordToolStripMenuItem = new System.Windows.Forms.ToolStripMenuItem();
            this.m_playbackToolStripMenuItem = new System.Windows.Forms.ToolStripMenuItem();
            this.dynamicLiveToolStripMenuItem = new System.Windows.Forms.ToolStripMenuItem();
            this.dynamicPlaybackToolStripMenuItem = new System.Windows.Forms.ToolStripMenuItem();
            this.goToToolStripMenuItem = new System.Windows.Forms.ToolStripMenuItem();
            this.connectionsTreeToolStripMenuItem = new System.Windows.Forms.ToolStripMenuItem();
            this.toolStripMenuItem1 = new System.Windows.Forms.ToolStripMenuItem();
            this.checkStorageToolStripMenuItem = new System.Windows.Forms.ToolStripMenuItem();
            this.cleanStorageToolStripMenuItem = new System.Windows.Forms.ToolStripMenuItem();
            this.panel2 = new System.Windows.Forms.Panel();
            this.m_liveGroupBox = new System.Windows.Forms.GroupBox();
            this.m_removeLiveConnection = new System.Windows.Forms.Button();
            this.m_liveChannelList = new System.Windows.Forms.ComboBox();
            this.m_liveStopButton = new System.Windows.Forms.Button();
            this.m_liveStartButton = new System.Windows.Forms.Button();
            this.label12 = new System.Windows.Forms.Label();
            this.panel3 = new System.Windows.Forms.Panel();
            this.m_disconnectedLabel = new System.Windows.Forms.Label();
            this.m_connectedLabel = new System.Windows.Forms.Label();
            this.m_targetIPLabel = new System.Windows.Forms.Label();
            this.label8 = new System.Windows.Forms.Label();
            this.m_recordGroupBox = new System.Windows.Forms.GroupBox();
            this.m_recordingForLabelms = new System.Windows.Forms.Label();
            this.m_recordingForLabel = new System.Windows.Forms.Label();
            this.m_recordingForTB = new System.Windows.Forms.TextBox();
            this.m_removeRecordConnection = new System.Windows.Forms.Button();
            this.m_recordAppendYes = new System.Windows.Forms.RadioButton();
            this.m_recordAppendNo = new System.Windows.Forms.RadioButton();
            this.label7 = new System.Windows.Forms.Label();
            this.m_recordChannelList = new System.Windows.Forms.ComboBox();
            this.m_recordStopButton = new System.Windows.Forms.Button();
            this.m_recordStartButton = new System.Windows.Forms.Button();
            this.label5 = new System.Windows.Forms.Label();
            this.m_recordFileNameTB = new System.Windows.Forms.TextBox();
            this.label4 = new System.Windows.Forms.Label();
            this.m_playbackGroupBox = new System.Windows.Forms.GroupBox();
            this.m_removePlaybackConnection = new System.Windows.Forms.Button();
            this.m_playbackFileNameDD = new System.Windows.Forms.ComboBox();
            this.m_playbackGetPositionUnit = new System.Windows.Forms.ComboBox();
            this.m_playbackGetPositionOrigin = new System.Windows.Forms.ComboBox();
            this.m_playbackSetPositionUnit = new System.Windows.Forms.ComboBox();
            this.m_playbackSetPositionOrigin = new System.Windows.Forms.ComboBox();
            this.m_playbackLastEventTB = new System.Windows.Forms.TextBox();
            this.label6 = new System.Windows.Forms.Label();
            this.m_playbackStopPollPositionButton = new System.Windows.Forms.Button();
            this.m_playbackPollPositionIntervalTB = new System.Windows.Forms.TextBox();
            this.m_playbackStartPollPositionButton = new System.Windows.Forms.Button();
            this.m_playbackGetPositionTB = new System.Windows.Forms.TextBox();
            this.m_playbackGetPositionButton = new System.Windows.Forms.Button();
            this.m_playbackGetSpeedTB = new System.Windows.Forms.TextBox();
            this.m_playbackGetSpeedButton = new System.Windows.Forms.Button();
            this.m_playbackStopButton = new System.Windows.Forms.Button();
            this.m_playbackStartButton = new System.Windows.Forms.Button();
            this.m_setPositionButton = new System.Windows.Forms.Button();
            this.m_setSpeedButton = new System.Windows.Forms.Button();
            this.m_playbackSetPositionTB = new System.Windows.Forms.TextBox();
            this.label3 = new System.Windows.Forms.Label();
            this.m_playbackSetSpeedTB = new System.Windows.Forms.TextBox();
            this.label2 = new System.Windows.Forms.Label();
            this.label1 = new System.Windows.Forms.Label();
            this.m_check_connection_timer = new System.Windows.Forms.Timer(this.components);
            this.PlaybackType = new System.Windows.Forms.ComboBox();
            this.label9 = new System.Windows.Forms.Label();
            this.label10 = new System.Windows.Forms.Label();
            this.txtURL = new System.Windows.Forms.TextBox();
            this.directorySearcher1 = new System.DirectoryServices.DirectorySearcher();
            this.panel1.SuspendLayout();
            this.menuStrip1.SuspendLayout();
            this.panel2.SuspendLayout();
            this.m_liveGroupBox.SuspendLayout();
            this.panel3.SuspendLayout();
            this.m_recordGroupBox.SuspendLayout();
            this.m_playbackGroupBox.SuspendLayout();
            this.SuspendLayout();
            // 
            // panel1
            // 
            this.panel1.BackColor = System.Drawing.SystemColors.InactiveCaptionText;
            this.panel1.BorderStyle = System.Windows.Forms.BorderStyle.FixedSingle;
            this.panel1.Controls.Add(this.m_connectionsTreeView);
            this.panel1.Dock = System.Windows.Forms.DockStyle.Left;
            this.panel1.Location = new System.Drawing.Point(0, 24);
            this.panel1.Name = "panel1";
            this.panel1.Size = new System.Drawing.Size(170, 523);
            this.panel1.TabIndex = 0;
            // 
            // m_connectionsTreeView
            // 
            this.m_connectionsTreeView.BackColor = System.Drawing.SystemColors.InactiveCaptionText;
            this.m_connectionsTreeView.Dock = System.Windows.Forms.DockStyle.Fill;
            this.m_connectionsTreeView.Location = new System.Drawing.Point(0, 0);
            this.m_connectionsTreeView.Name = "m_connectionsTreeView";
            treeNode1.Name = "Lives";
            treeNode1.NodeFont = new System.Drawing.Font("Microsoft Sans Serif", 9F, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point, ((byte)(0)));
            treeNode1.Text = "Lives";
            treeNode2.Name = "Recordings";
            treeNode2.NodeFont = new System.Drawing.Font("Microsoft Sans Serif", 9F, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point, ((byte)(0)));
            treeNode2.Text = "Recordings";
            treeNode3.Name = "Playbacks";
            treeNode3.NodeFont = new System.Drawing.Font("Microsoft Sans Serif", 9F, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point, ((byte)(0)));
            treeNode3.Text = "Playbacks";
            treeNode4.Name = "DynamicLive";
            treeNode4.Text = "DynamicLive";
            treeNode5.Name = "DynamicPlayback";
            treeNode5.Text = "DynamicPlayback";
            this.m_connectionsTreeView.Nodes.AddRange(new System.Windows.Forms.TreeNode[] {
            treeNode1,
            treeNode2,
            treeNode3,
            treeNode4,
            treeNode5});
            this.m_connectionsTreeView.Size = new System.Drawing.Size(168, 521);
            this.m_connectionsTreeView.TabIndex = 1;
            this.m_connectionsTreeView.AfterSelect += new System.Windows.Forms.TreeViewEventHandler(this.connectionsTreeView_AfterSelect);
            // 
            // menuStrip1
            // 
            this.menuStrip1.Items.AddRange(new System.Windows.Forms.ToolStripItem[] {
            this.m_connectToolStripMenuItem,
            this.m_createConnectiontoolStripMenuItem,
            this.goToToolStripMenuItem,
            this.toolStripMenuItem1});
            this.menuStrip1.Location = new System.Drawing.Point(0, 0);
            this.menuStrip1.Name = "menuStrip1";
            this.menuStrip1.Size = new System.Drawing.Size(675, 24);
            this.menuStrip1.TabIndex = 1;
            this.menuStrip1.Text = "Menu";
            // 
            // m_connectToolStripMenuItem
            // 
            this.m_connectToolStripMenuItem.DropDownItems.AddRange(new System.Windows.Forms.ToolStripItem[] {
            this.m_targetIPToolStripMenuItem,
            this.m_recentToolStripMenuItem});
            this.m_connectToolStripMenuItem.Name = "m_connectToolStripMenuItem";
            this.m_connectToolStripMenuItem.Size = new System.Drawing.Size(64, 20);
            this.m_connectToolStripMenuItem.Text = "Connect";
            // 
            // m_targetIPToolStripMenuItem
            // 
            this.m_targetIPToolStripMenuItem.Name = "m_targetIPToolStripMenuItem";
            this.m_targetIPToolStripMenuItem.ShortcutKeys = ((System.Windows.Forms.Keys)((System.Windows.Forms.Keys.Control | System.Windows.Forms.Keys.C)));
            this.m_targetIPToolStripMenuItem.Size = new System.Drawing.Size(156, 22);
            this.m_targetIPToolStripMenuItem.Text = "Enter IP";
            this.m_targetIPToolStripMenuItem.Click += new System.EventHandler(this.m_targetIPToolStripMenuItem_Click);
            // 
            // m_recentToolStripMenuItem
            // 
            this.m_recentToolStripMenuItem.Name = "m_recentToolStripMenuItem";
            this.m_recentToolStripMenuItem.Size = new System.Drawing.Size(156, 22);
            this.m_recentToolStripMenuItem.Text = "Recent";
            // 
            // m_createConnectiontoolStripMenuItem
            // 
            this.m_createConnectiontoolStripMenuItem.DropDownItems.AddRange(new System.Windows.Forms.ToolStripItem[] {
            this.liveToolStripMenuItem,
            this.m_recordToolStripMenuItem,
            this.m_playbackToolStripMenuItem,
            this.dynamicLiveToolStripMenuItem,
            this.dynamicPlaybackToolStripMenuItem});
            this.m_createConnectiontoolStripMenuItem.Name = "m_createConnectiontoolStripMenuItem";
            this.m_createConnectiontoolStripMenuItem.Size = new System.Drawing.Size(118, 20);
            this.m_createConnectiontoolStripMenuItem.Text = "Create Connection";
            // 
            // liveToolStripMenuItem
            // 
            this.liveToolStripMenuItem.Name = "liveToolStripMenuItem";
            this.liveToolStripMenuItem.ShortcutKeys = ((System.Windows.Forms.Keys)((System.Windows.Forms.Keys.Control | System.Windows.Forms.Keys.L)));
            this.liveToolStripMenuItem.Size = new System.Drawing.Size(162, 22);
            this.liveToolStripMenuItem.Size = new System.Drawing.Size(235, 22);
            this.liveToolStripMenuItem.Text = "Live";
            this.liveToolStripMenuItem.Click += new System.EventHandler(this.m_liveToolStripMenuItem_Click);
            // 
            // m_recordToolStripMenuItem
            // 
            this.m_recordToolStripMenuItem.Name = "m_recordToolStripMenuItem";
            this.m_recordToolStripMenuItem.ShortcutKeys = ((System.Windows.Forms.Keys)((System.Windows.Forms.Keys.Control | System.Windows.Forms.Keys.R)));
            this.m_recordToolStripMenuItem.Size = new System.Drawing.Size(162, 22);
            this.m_recordToolStripMenuItem.Size = new System.Drawing.Size(235, 22);
            this.m_recordToolStripMenuItem.Text = "Record";
            this.m_recordToolStripMenuItem.Click += new System.EventHandler(this.m_recordToolStripMenuItem_Click);
            // 
            // m_playbackToolStripMenuItem
            // 
            this.m_playbackToolStripMenuItem.Name = "m_playbackToolStripMenuItem";
            this.m_playbackToolStripMenuItem.ShortcutKeys = ((System.Windows.Forms.Keys)((System.Windows.Forms.Keys.Control | System.Windows.Forms.Keys.P)));
            this.m_playbackToolStripMenuItem.Size = new System.Drawing.Size(162, 22);
            this.m_playbackToolStripMenuItem.Size = new System.Drawing.Size(235, 22);
            this.m_playbackToolStripMenuItem.Text = "Playback";
            this.m_playbackToolStripMenuItem.Click += new System.EventHandler(this.m_playbackToolStripMenuItem_Click);
            // 
            // dynamicLiveToolStripMenuItem
            // 
            this.dynamicLiveToolStripMenuItem.Name = "dynamicLiveToolStripMenuItem";
            this.dynamicLiveToolStripMenuItem.ShortcutKeys = ((System.Windows.Forms.Keys)(((System.Windows.Forms.Keys.Control | System.Windows.Forms.Keys.Alt)
                        | System.Windows.Forms.Keys.L)));
            this.dynamicLiveToolStripMenuItem.Size = new System.Drawing.Size(235, 22);
            this.dynamicLiveToolStripMenuItem.Text = "Dynamic Live";
            this.dynamicLiveToolStripMenuItem.Click += new System.EventHandler(this.dynamicLiveToolStripMenuItem_Click);
            // 
            // dynamicPlaybackToolStripMenuItem
            // 
            this.dynamicPlaybackToolStripMenuItem.Name = "dynamicPlaybackToolStripMenuItem";
            this.dynamicPlaybackToolStripMenuItem.ShortcutKeys = ((System.Windows.Forms.Keys)(((System.Windows.Forms.Keys.Control | System.Windows.Forms.Keys.Alt)
                        | System.Windows.Forms.Keys.P)));
            this.dynamicPlaybackToolStripMenuItem.Size = new System.Drawing.Size(235, 22);
            this.dynamicPlaybackToolStripMenuItem.Text = "Dynamic Playback";
            this.dynamicPlaybackToolStripMenuItem.Click += new System.EventHandler(this.dynamicPlaybackToolStripMenuItem_Click);
            // 
            // goToToolStripMenuItem
            // 
            this.goToToolStripMenuItem.DropDownItems.AddRange(new System.Windows.Forms.ToolStripItem[] {
            this.connectionsTreeToolStripMenuItem});
            this.goToToolStripMenuItem.Name = "goToToolStripMenuItem";
            this.goToToolStripMenuItem.Size = new System.Drawing.Size(51, 20);
            this.goToToolStripMenuItem.Text = "Go To";
            // 
            // connectionsTreeToolStripMenuItem
            // 
            this.connectionsTreeToolStripMenuItem.Name = "connectionsTreeToolStripMenuItem";
            this.connectionsTreeToolStripMenuItem.ShortcutKeys = ((System.Windows.Forms.Keys)((System.Windows.Forms.Keys.Control | System.Windows.Forms.Keys.T)));
            this.connectionsTreeToolStripMenuItem.Size = new System.Drawing.Size(208, 22);
            this.connectionsTreeToolStripMenuItem.Text = "Connections Tree";
            this.connectionsTreeToolStripMenuItem.Click += new System.EventHandler(this.connectionsTreeToolStripMenuItem_Click);
            // 
            // toolStripMenuItem1
            // 
            this.toolStripMenuItem1.DropDownItems.AddRange(new System.Windows.Forms.ToolStripItem[] {
            this.checkStorageToolStripMenuItem,
            this.cleanStorageToolStripMenuItem});
            this.toolStripMenuItem1.Name = "toolStripMenuItem1";
            this.toolStripMenuItem1.Size = new System.Drawing.Size(58, 20);
            this.toolStripMenuItem1.Text = "Utilities";
            // 
            // checkStorageToolStripMenuItem
            // 
            this.checkStorageToolStripMenuItem.Name = "checkStorageToolStripMenuItem";
            this.checkStorageToolStripMenuItem.Size = new System.Drawing.Size(150, 22);
            this.checkStorageToolStripMenuItem.Text = "Check Storage";
            // 
            // cleanStorageToolStripMenuItem
            // 
            this.cleanStorageToolStripMenuItem.Name = "cleanStorageToolStripMenuItem";
            this.cleanStorageToolStripMenuItem.Size = new System.Drawing.Size(150, 22);
            this.cleanStorageToolStripMenuItem.Text = "Clean Storage";
            // 
            // panel2
            // 
            this.panel2.BackColor = System.Drawing.Color.Linen;
            this.panel2.BorderStyle = System.Windows.Forms.BorderStyle.FixedSingle;
            this.panel2.Controls.Add(this.m_liveGroupBox);
            this.panel2.Controls.Add(this.panel3);
            this.panel2.Controls.Add(this.m_recordGroupBox);
            this.panel2.Controls.Add(this.m_playbackGroupBox);
            this.panel2.Dock = System.Windows.Forms.DockStyle.Fill;
            this.panel2.Location = new System.Drawing.Point(170, 24);
            this.panel2.Name = "panel2";
            this.panel2.Size = new System.Drawing.Size(505, 523);
            this.panel2.TabIndex = 2;
            // 
            // m_liveGroupBox
            // 
            this.m_liveGroupBox.Controls.Add(this.m_removeLiveConnection);
            this.m_liveGroupBox.Controls.Add(this.m_liveChannelList);
            this.m_liveGroupBox.Controls.Add(this.m_liveStopButton);
            this.m_liveGroupBox.Controls.Add(this.m_liveStartButton);
            this.m_liveGroupBox.Controls.Add(this.label12);
            this.m_liveGroupBox.Dock = System.Windows.Forms.DockStyle.Top;
            this.m_liveGroupBox.Location = new System.Drawing.Point(0, 348);
            this.m_liveGroupBox.Name = "m_liveGroupBox";
            this.m_liveGroupBox.Size = new System.Drawing.Size(503, 82);
            this.m_liveGroupBox.TabIndex = 3;
            this.m_liveGroupBox.TabStop = false;
            this.m_liveGroupBox.Text = "Live Control";
            this.m_liveGroupBox.Visible = false;
            // 
            // m_removeLiveConnection
            // 
            this.m_removeLiveConnection.BackColor = System.Drawing.Color.FromArgb(((int)(((byte)(192)))), ((int)(((byte)(192)))), ((int)(((byte)(255)))));
            this.m_removeLiveConnection.Location = new System.Drawing.Point(383, 50);
            this.m_removeLiveConnection.Name = "m_removeLiveConnection";
            this.m_removeLiveConnection.Size = new System.Drawing.Size(113, 23);
            this.m_removeLiveConnection.TabIndex = 23;
            this.m_removeLiveConnection.Text = "Remove Connection";
            this.m_removeLiveConnection.UseVisualStyleBackColor = false;
            this.m_removeLiveConnection.Click += new System.EventHandler(this.m_removeLiveConnection_Click);
            // 
            // m_liveChannelList
            // 
            this.m_liveChannelList.FormattingEnabled = true;
            this.m_liveChannelList.Location = new System.Drawing.Point(63, 23);
            this.m_liveChannelList.Name = "m_liveChannelList";
            this.m_liveChannelList.Size = new System.Drawing.Size(209, 21);
            this.m_liveChannelList.TabIndex = 1;
            this.m_liveChannelList.SelectedIndexChanged += new System.EventHandler(this.m_liveChannelList_SelectedIndexChanged);
            // 
            // m_liveStopButton
            // 
            this.m_liveStopButton.BackColor = System.Drawing.Color.FromArgb(((int)(((byte)(255)))), ((int)(((byte)(192)))), ((int)(((byte)(192)))));
            this.m_liveStopButton.Location = new System.Drawing.Point(90, 50);
            this.m_liveStopButton.Name = "m_liveStopButton";
            this.m_liveStopButton.Size = new System.Drawing.Size(75, 23);
            this.m_liveStopButton.TabIndex = 5;
            this.m_liveStopButton.Text = "Stop";
            this.m_liveStopButton.UseVisualStyleBackColor = false;
            this.m_liveStopButton.Click += new System.EventHandler(this.m_liveStopButton_Click);
            // 
            // m_liveStartButton
            // 
            this.m_liveStartButton.BackColor = System.Drawing.Color.FromArgb(((int)(((byte)(192)))), ((int)(((byte)(255)))), ((int)(((byte)(192)))));
            this.m_liveStartButton.Location = new System.Drawing.Point(9, 50);
            this.m_liveStartButton.Name = "m_liveStartButton";
            this.m_liveStartButton.Size = new System.Drawing.Size(75, 23);
            this.m_liveStartButton.TabIndex = 4;
            this.m_liveStartButton.Text = "Start";
            this.m_liveStartButton.UseVisualStyleBackColor = false;
            this.m_liveStartButton.Click += new System.EventHandler(this.m_liveStartButton_Click);
            // 
            // label12
            // 
            this.label12.AutoSize = true;
            this.label12.Location = new System.Drawing.Point(6, 26);
            this.label12.Name = "label12";
            this.label12.Size = new System.Drawing.Size(46, 13);
            this.label12.TabIndex = 14;
            this.label12.Text = "Channel";
            // 
            // panel3
            // 
            this.panel3.BorderStyle = System.Windows.Forms.BorderStyle.FixedSingle;
            this.panel3.Controls.Add(this.m_disconnectedLabel);
            this.panel3.Controls.Add(this.m_connectedLabel);
            this.panel3.Controls.Add(this.m_targetIPLabel);
            this.panel3.Controls.Add(this.label8);
            this.panel3.Dock = System.Windows.Forms.DockStyle.Bottom;
            this.panel3.Location = new System.Drawing.Point(0, 495);
            this.panel3.Name = "panel3";
            this.panel3.Size = new System.Drawing.Size(503, 26);
            this.panel3.TabIndex = 2;
            // 
            // m_disconnectedLabel
            // 
            this.m_disconnectedLabel.AutoSize = true;
            this.m_disconnectedLabel.Font = new System.Drawing.Font("Microsoft Sans Serif", 8.25F, System.Drawing.FontStyle.Bold, System.Drawing.GraphicsUnit.Point, ((byte)(0)));
            this.m_disconnectedLabel.ForeColor = System.Drawing.Color.FromArgb(((int)(((byte)(192)))), ((int)(((byte)(0)))), ((int)(((byte)(0)))));
            this.m_disconnectedLabel.Location = new System.Drawing.Point(410, 4);
            this.m_disconnectedLabel.Name = "m_disconnectedLabel";
            this.m_disconnectedLabel.Size = new System.Drawing.Size(85, 13);
            this.m_disconnectedLabel.TabIndex = 3;
            this.m_disconnectedLabel.Text = "Disconnected";
            // 
            // m_connectedLabel
            // 
            this.m_connectedLabel.AutoSize = true;
            this.m_connectedLabel.Font = new System.Drawing.Font("Microsoft Sans Serif", 8.25F, System.Drawing.FontStyle.Bold, System.Drawing.GraphicsUnit.Point, ((byte)(0)));
            this.m_connectedLabel.ForeColor = System.Drawing.Color.Green;
            this.m_connectedLabel.Location = new System.Drawing.Point(430, 4);
            this.m_connectedLabel.Name = "m_connectedLabel";
            this.m_connectedLabel.Size = new System.Drawing.Size(68, 13);
            this.m_connectedLabel.TabIndex = 2;
            this.m_connectedLabel.Text = "Connected";
            // 
            // m_targetIPLabel
            // 
            this.m_targetIPLabel.AutoSize = true;
            this.m_targetIPLabel.Location = new System.Drawing.Point(66, 4);
            this.m_targetIPLabel.Name = "m_targetIPLabel";
            this.m_targetIPLabel.Size = new System.Drawing.Size(27, 13);
            this.m_targetIPLabel.TabIndex = 1;
            this.m_targetIPLabel.Text = "<ip>";
            // 
            // label8
            // 
            this.label8.AutoSize = true;
            this.label8.Location = new System.Drawing.Point(6, 4);
            this.label8.Name = "label8";
            this.label8.Size = new System.Drawing.Size(54, 13);
            this.label8.TabIndex = 0;
            this.label8.Text = "Target IP:";
            // 
            // m_recordGroupBox
            // 
            this.m_recordGroupBox.Controls.Add(this.m_recordingForLabelms);
            this.m_recordGroupBox.Controls.Add(this.m_recordingForLabel);
            this.m_recordGroupBox.Controls.Add(this.m_recordingForTB);
            this.m_recordGroupBox.Controls.Add(this.m_removeRecordConnection);
            this.m_recordGroupBox.Controls.Add(this.m_recordAppendYes);
            this.m_recordGroupBox.Controls.Add(this.m_recordAppendNo);
            this.m_recordGroupBox.Controls.Add(this.label7);
            this.m_recordGroupBox.Controls.Add(this.m_recordChannelList);
            this.m_recordGroupBox.Controls.Add(this.m_recordStopButton);
            this.m_recordGroupBox.Controls.Add(this.m_recordStartButton);
            this.m_recordGroupBox.Controls.Add(this.label5);
            this.m_recordGroupBox.Controls.Add(this.m_recordFileNameTB);
            this.m_recordGroupBox.Controls.Add(this.label4);
            this.m_recordGroupBox.Dock = System.Windows.Forms.DockStyle.Top;
            this.m_recordGroupBox.Location = new System.Drawing.Point(0, 224);
            this.m_recordGroupBox.Name = "m_recordGroupBox";
            this.m_recordGroupBox.Size = new System.Drawing.Size(503, 124);
            this.m_recordGroupBox.TabIndex = 1;
            this.m_recordGroupBox.TabStop = false;
            this.m_recordGroupBox.Text = "Record Control";
            this.m_recordGroupBox.Visible = false;
            // 
            // m_recordingForLabelms
            // 
            this.m_recordingForLabelms.AutoSize = true;
            this.m_recordingForLabelms.Location = new System.Drawing.Point(469, 23);
            this.m_recordingForLabelms.Name = "m_recordingForLabelms";
            this.m_recordingForLabelms.Size = new System.Drawing.Size(20, 13);
            this.m_recordingForLabelms.TabIndex = 28;
            this.m_recordingForLabelms.Text = "ms";
            // 
            // m_recordingForLabel
            // 
            this.m_recordingForLabel.AutoSize = true;
            this.m_recordingForLabel.Location = new System.Drawing.Point(327, 23);
            this.m_recordingForLabel.Name = "m_recordingForLabel";
            this.m_recordingForLabel.Size = new System.Drawing.Size(71, 13);
            this.m_recordingForLabel.TabIndex = 27;
            this.m_recordingForLabel.Text = "Recording for";
            // 
            // m_recordingForTB
            // 
            this.m_recordingForTB.BackColor = System.Drawing.Color.Linen;
            this.m_recordingForTB.Location = new System.Drawing.Point(404, 19);
            this.m_recordingForTB.Name = "m_recordingForTB";
            this.m_recordingForTB.Size = new System.Drawing.Size(60, 20);
            this.m_recordingForTB.TabIndex = 26;
            // 
            // m_removeRecordConnection
            // 
            this.m_removeRecordConnection.BackColor = System.Drawing.Color.FromArgb(((int)(((byte)(192)))), ((int)(((byte)(192)))), ((int)(((byte)(255)))));
            this.m_removeRecordConnection.Location = new System.Drawing.Point(383, 95);
            this.m_removeRecordConnection.Name = "m_removeRecordConnection";
            this.m_removeRecordConnection.Size = new System.Drawing.Size(113, 23);
            this.m_removeRecordConnection.TabIndex = 23;
            this.m_removeRecordConnection.Text = "Remove Connection";
            this.m_removeRecordConnection.UseVisualStyleBackColor = false;
            this.m_removeRecordConnection.Click += new System.EventHandler(this.m_removeRecordConnection_Click);
            // 
            // m_recordAppendYes
            // 
            this.m_recordAppendYes.AutoSize = true;
            this.m_recordAppendYes.Location = new System.Drawing.Point(108, 74);
            this.m_recordAppendYes.Name = "m_recordAppendYes";
            this.m_recordAppendYes.Size = new System.Drawing.Size(43, 17);
            this.m_recordAppendYes.TabIndex = 3;
            this.m_recordAppendYes.Text = "Yes";
            this.m_recordAppendYes.UseVisualStyleBackColor = true;
            this.m_recordAppendYes.CheckedChanged += new System.EventHandler(this.m_recordAppendYes_CheckedChanged);
            // 
            // m_recordAppendNo
            // 
            this.m_recordAppendNo.AutoSize = true;
            this.m_recordAppendNo.Checked = true;
            this.m_recordAppendNo.Location = new System.Drawing.Point(63, 74);
            this.m_recordAppendNo.Name = "m_recordAppendNo";
            this.m_recordAppendNo.Size = new System.Drawing.Size(39, 17);
            this.m_recordAppendNo.TabIndex = 2;
            this.m_recordAppendNo.TabStop = true;
            this.m_recordAppendNo.Text = "No";
            this.m_recordAppendNo.UseVisualStyleBackColor = true;
            this.m_recordAppendNo.CheckedChanged += new System.EventHandler(this.m_recordAppendNo_CheckedChanged);
            // 
            // label7
            // 
            this.label7.AutoSize = true;
            this.label7.Location = new System.Drawing.Point(6, 74);
            this.label7.Name = "label7";
            this.label7.Size = new System.Drawing.Size(55, 13);
            this.label7.TabIndex = 25;
            this.label7.Text = "Is Append";
            // 
            // m_recordChannelList
            // 
            this.m_recordChannelList.FormattingEnabled = true;
            this.m_recordChannelList.Location = new System.Drawing.Point(63, 47);
            this.m_recordChannelList.Name = "m_recordChannelList";
            this.m_recordChannelList.Size = new System.Drawing.Size(209, 21);
            this.m_recordChannelList.TabIndex = 1;
            this.m_recordChannelList.SelectedIndexChanged += new System.EventHandler(this.m_recordChannelList_SelectedIndexChanged);
            // 
            // m_recordStopButton
            // 
            this.m_recordStopButton.BackColor = System.Drawing.Color.FromArgb(((int)(((byte)(255)))), ((int)(((byte)(192)))), ((int)(((byte)(192)))));
            this.m_recordStopButton.Location = new System.Drawing.Point(89, 95);
            this.m_recordStopButton.Name = "m_recordStopButton";
            this.m_recordStopButton.Size = new System.Drawing.Size(75, 23);
            this.m_recordStopButton.TabIndex = 5;
            this.m_recordStopButton.Text = "Stop";
            this.m_recordStopButton.UseVisualStyleBackColor = false;
            this.m_recordStopButton.Click += new System.EventHandler(this.m_recordStopButton_Click);
            // 
            // m_recordStartButton
            // 
            this.m_recordStartButton.BackColor = System.Drawing.Color.FromArgb(((int)(((byte)(192)))), ((int)(((byte)(255)))), ((int)(((byte)(192)))));
            this.m_recordStartButton.Location = new System.Drawing.Point(8, 95);
            this.m_recordStartButton.Name = "m_recordStartButton";
            this.m_recordStartButton.Size = new System.Drawing.Size(75, 23);
            this.m_recordStartButton.TabIndex = 4;
            this.m_recordStartButton.Text = "Start";
            this.m_recordStartButton.UseVisualStyleBackColor = false;
            this.m_recordStartButton.Click += new System.EventHandler(this.m_recordStartButton_Click);
            // 
            // label5
            // 
            this.label5.AutoSize = true;
            this.label5.Location = new System.Drawing.Point(6, 50);
            this.label5.Name = "label5";
            this.label5.Size = new System.Drawing.Size(46, 13);
            this.label5.TabIndex = 14;
            this.label5.Text = "Channel";
            // 
            // m_recordFileNameTB
            // 
            this.m_recordFileNameTB.Location = new System.Drawing.Point(63, 23);
            this.m_recordFileNameTB.Name = "m_recordFileNameTB";
            this.m_recordFileNameTB.Size = new System.Drawing.Size(136, 20);
            this.m_recordFileNameTB.TabIndex = 0;
            this.m_recordFileNameTB.Click += new System.EventHandler(this.m_recordFileNameTB_Click);
            this.m_recordFileNameTB.TextChanged += new System.EventHandler(this.m_recordFileNameTB_TextChanged);
            // 
            // label4
            // 
            this.label4.AutoSize = true;
            this.label4.Location = new System.Drawing.Point(6, 26);
            this.label4.Name = "label4";
            this.label4.Size = new System.Drawing.Size(35, 13);
            this.label4.TabIndex = 2;
            this.label4.Text = "Name";
            // 
            // m_playbackGroupBox
            // 
            this.m_playbackGroupBox.Controls.Add(this.txtURL);
            this.m_playbackGroupBox.Controls.Add(this.label10);
            this.m_playbackGroupBox.Controls.Add(this.label9);
            this.m_playbackGroupBox.Controls.Add(this.PlaybackType);
            this.m_playbackGroupBox.Controls.Add(this.m_removePlaybackConnection);
            this.m_playbackGroupBox.Controls.Add(this.m_playbackFileNameDD);
            this.m_playbackGroupBox.Controls.Add(this.m_playbackGetPositionUnit);
            this.m_playbackGroupBox.Controls.Add(this.m_playbackGetPositionOrigin);
            this.m_playbackGroupBox.Controls.Add(this.m_playbackSetPositionUnit);
            this.m_playbackGroupBox.Controls.Add(this.m_playbackSetPositionOrigin);
            this.m_playbackGroupBox.Controls.Add(this.m_playbackLastEventTB);
            this.m_playbackGroupBox.Controls.Add(this.label6);
            this.m_playbackGroupBox.Controls.Add(this.m_playbackStopPollPositionButton);
            this.m_playbackGroupBox.Controls.Add(this.m_playbackPollPositionIntervalTB);
            this.m_playbackGroupBox.Controls.Add(this.m_playbackStartPollPositionButton);
            this.m_playbackGroupBox.Controls.Add(this.m_playbackGetPositionTB);
            this.m_playbackGroupBox.Controls.Add(this.m_playbackGetPositionButton);
            this.m_playbackGroupBox.Controls.Add(this.m_playbackGetSpeedTB);
            this.m_playbackGroupBox.Controls.Add(this.m_playbackGetSpeedButton);
            this.m_playbackGroupBox.Controls.Add(this.m_playbackStopButton);
            this.m_playbackGroupBox.Controls.Add(this.m_playbackStartButton);
            this.m_playbackGroupBox.Controls.Add(this.m_setPositionButton);
            this.m_playbackGroupBox.Controls.Add(this.m_setSpeedButton);
            this.m_playbackGroupBox.Controls.Add(this.m_playbackSetPositionTB);
            this.m_playbackGroupBox.Controls.Add(this.label3);
            this.m_playbackGroupBox.Controls.Add(this.m_playbackSetSpeedTB);
            this.m_playbackGroupBox.Controls.Add(this.label2);
            this.m_playbackGroupBox.Controls.Add(this.label1);
            this.m_playbackGroupBox.Dock = System.Windows.Forms.DockStyle.Top;
            this.m_playbackGroupBox.Location = new System.Drawing.Point(0, 0);
            this.m_playbackGroupBox.Name = "m_playbackGroupBox";
            this.m_playbackGroupBox.Size = new System.Drawing.Size(503, 224);
            this.m_playbackGroupBox.TabIndex = 0;
            this.m_playbackGroupBox.TabStop = false;
            this.m_playbackGroupBox.Text = "Playback Control";
            this.m_playbackGroupBox.Visible = false;
            // 
            // m_removePlaybackConnection
            // 
            this.m_removePlaybackConnection.BackColor = System.Drawing.Color.FromArgb(((int)(((byte)(192)))), ((int)(((byte)(192)))), ((int)(((byte)(255)))));
            this.m_removePlaybackConnection.Location = new System.Drawing.Point(383, 195);
            this.m_removePlaybackConnection.Name = "m_removePlaybackConnection";
            this.m_removePlaybackConnection.Size = new System.Drawing.Size(113, 23);
            this.m_removePlaybackConnection.TabIndex = 19;
            this.m_removePlaybackConnection.Text = "Remove Connection";
            this.m_removePlaybackConnection.UseVisualStyleBackColor = false;
            this.m_removePlaybackConnection.Click += new System.EventHandler(this.m_removePlaybackConnection_Click);
            // 
            // m_playbackFileNameDD
            // 
            this.m_playbackFileNameDD.FormattingEnabled = true;
            this.m_playbackFileNameDD.Location = new System.Drawing.Point(267, 15);
            this.m_playbackFileNameDD.Name = "m_playbackFileNameDD";
            this.m_playbackFileNameDD.Size = new System.Drawing.Size(174, 21);
            this.m_playbackFileNameDD.TabIndex = 0;
            this.m_playbackFileNameDD.SelectedIndexChanged += new System.EventHandler(this.m_playbackFileNameDD_SelectedIndexChanged);
            this.m_playbackFileNameDD.TextChanged += new System.EventHandler(this.m_playbackFileNameDD_TextChanged);
            // 
            // m_playbackGetPositionUnit
            // 
            this.m_playbackGetPositionUnit.FormattingEnabled = true;
            this.m_playbackGetPositionUnit.Items.AddRange(new object[] {
            "Vfile",
            "Shrec",
            "UTC"});
            this.m_playbackGetPositionUnit.Location = new System.Drawing.Point(160, 149);
            this.m_playbackGetPositionUnit.Name = "m_playbackGetPositionUnit";
            this.m_playbackGetPositionUnit.Size = new System.Drawing.Size(50, 21);
            this.m_playbackGetPositionUnit.TabIndex = 13;
            this.m_playbackGetPositionUnit.Text = "Vfile";
            this.m_playbackGetPositionUnit.SelectedIndexChanged += new System.EventHandler(this.m_playbackGetPositionUnit_SelectedIndexChanged);
            // 
            // m_playbackGetPositionOrigin
            // 
            this.m_playbackGetPositionOrigin.FormattingEnabled = true;
            this.m_playbackGetPositionOrigin.Items.AddRange(new object[] {
            "Begin",
            "Current",
            "End"});
            this.m_playbackGetPositionOrigin.Location = new System.Drawing.Point(216, 149);
            this.m_playbackGetPositionOrigin.Name = "m_playbackGetPositionOrigin";
            this.m_playbackGetPositionOrigin.Size = new System.Drawing.Size(56, 21);
            this.m_playbackGetPositionOrigin.TabIndex = 14;
            this.m_playbackGetPositionOrigin.Text = "Begin";
            this.m_playbackGetPositionOrigin.SelectedIndexChanged += new System.EventHandler(this.m_playbackGetPositionOrigin_SelectedIndexChanged);
            // 
            // m_playbackSetPositionUnit
            // 
            this.m_playbackSetPositionUnit.FormattingEnabled = true;
            this.m_playbackSetPositionUnit.Items.AddRange(new object[] {
            "Vfile",
            "Shrec",
            "UTC"});
            this.m_playbackSetPositionUnit.Location = new System.Drawing.Point(124, 66);
            this.m_playbackSetPositionUnit.Name = "m_playbackSetPositionUnit";
            this.m_playbackSetPositionUnit.Size = new System.Drawing.Size(50, 21);
            this.m_playbackSetPositionUnit.TabIndex = 4;
            this.m_playbackSetPositionUnit.Text = "Vfile";
            this.m_playbackSetPositionUnit.SelectedIndexChanged += new System.EventHandler(this.m_playbackSetPositionUnit_SelectedIndexChanged);
            // 
            // m_playbackSetPositionOrigin
            // 
            this.m_playbackSetPositionOrigin.FormattingEnabled = true;
            this.m_playbackSetPositionOrigin.Items.AddRange(new object[] {
            "Begin",
            "Current",
            "End"});
            this.m_playbackSetPositionOrigin.Location = new System.Drawing.Point(180, 66);
            this.m_playbackSetPositionOrigin.Name = "m_playbackSetPositionOrigin";
            this.m_playbackSetPositionOrigin.Size = new System.Drawing.Size(56, 21);
            this.m_playbackSetPositionOrigin.TabIndex = 5;
            this.m_playbackSetPositionOrigin.Text = "Begin";
            this.m_playbackSetPositionOrigin.SelectedIndexChanged += new System.EventHandler(this.m_playbackSetPositionOrigin_SelectedIndexChanged);
            // 
            // m_playbackLastEventTB
            // 
            this.m_playbackLastEventTB.BackColor = System.Drawing.Color.Linen;
            this.m_playbackLastEventTB.Location = new System.Drawing.Point(70, 175);
            this.m_playbackLastEventTB.Name = "m_playbackLastEventTB";
            this.m_playbackLastEventTB.ReadOnly = true;
            this.m_playbackLastEventTB.Size = new System.Drawing.Size(144, 20);
            this.m_playbackLastEventTB.TabIndex = 18;
            this.m_playbackLastEventTB.TextChanged += new System.EventHandler(this.m_playbackLastEventTB_TextChanged);
            // 
            // label6
            // 
            this.label6.AutoSize = true;
            this.label6.Location = new System.Drawing.Point(6, 178);
            this.label6.Name = "label6";
            this.label6.Size = new System.Drawing.Size(58, 13);
            this.label6.TabIndex = 20;
            this.label6.Text = "Last Event";
            // 
            // m_playbackStopPollPositionButton
            // 
            this.m_playbackStopPollPositionButton.Location = new System.Drawing.Point(414, 148);
            this.m_playbackStopPollPositionButton.Name = "m_playbackStopPollPositionButton";
            this.m_playbackStopPollPositionButton.Size = new System.Drawing.Size(75, 23);
            this.m_playbackStopPollPositionButton.TabIndex = 17;
            this.m_playbackStopPollPositionButton.Text = "Stop Poll";
            this.m_playbackStopPollPositionButton.UseVisualStyleBackColor = true;
            this.m_playbackStopPollPositionButton.Click += new System.EventHandler(this.m_playbackStopPollPositionButton_Click);
            // 
            // m_playbackPollPositionIntervalTB
            // 
            this.m_playbackPollPositionIntervalTB.Location = new System.Drawing.Point(354, 150);
            this.m_playbackPollPositionIntervalTB.Name = "m_playbackPollPositionIntervalTB";
            this.m_playbackPollPositionIntervalTB.Size = new System.Drawing.Size(55, 20);
            this.m_playbackPollPositionIntervalTB.TabIndex = 16;
            this.m_playbackPollPositionIntervalTB.Text = "1000";
            this.m_playbackPollPositionIntervalTB.TextChanged += new System.EventHandler(this.m_playbackPollPositionIntervalTB_TextChanged);
            // 
            // m_playbackStartPollPositionButton
            // 
            this.m_playbackStartPollPositionButton.Location = new System.Drawing.Point(276, 148);
            this.m_playbackStartPollPositionButton.Name = "m_playbackStartPollPositionButton";
            this.m_playbackStartPollPositionButton.Size = new System.Drawing.Size(75, 23);
            this.m_playbackStartPollPositionButton.TabIndex = 15;
            this.m_playbackStartPollPositionButton.Text = "Start Poll";
            this.m_playbackStartPollPositionButton.UseVisualStyleBackColor = true;
            this.m_playbackStartPollPositionButton.Click += new System.EventHandler(this.m_playbackStartPollPositionButton_Click);
            // 
            // m_playbackGetPositionTB
            // 
            this.m_playbackGetPositionTB.BackColor = System.Drawing.Color.Linen;
            this.m_playbackGetPositionTB.Location = new System.Drawing.Point(90, 149);
            this.m_playbackGetPositionTB.Name = "m_playbackGetPositionTB";
            this.m_playbackGetPositionTB.ReadOnly = true;
            this.m_playbackGetPositionTB.Size = new System.Drawing.Size(64, 20);
            this.m_playbackGetPositionTB.TabIndex = 12;
            this.m_playbackGetPositionTB.TextChanged += new System.EventHandler(this.m_playbackGetPositionTB_TextChanged);
            // 
            // m_playbackGetPositionButton
            // 
            this.m_playbackGetPositionButton.Location = new System.Drawing.Point(9, 147);
            this.m_playbackGetPositionButton.Name = "m_playbackGetPositionButton";
            this.m_playbackGetPositionButton.Size = new System.Drawing.Size(75, 23);
            this.m_playbackGetPositionButton.TabIndex = 11;
            this.m_playbackGetPositionButton.Text = "Get Position";
            this.m_playbackGetPositionButton.UseVisualStyleBackColor = true;
            this.m_playbackGetPositionButton.Click += new System.EventHandler(this.m_playbackGetPositionButton_Click);
            // 
            // m_playbackGetSpeedTB
            // 
            this.m_playbackGetSpeedTB.BackColor = System.Drawing.Color.Linen;
            this.m_playbackGetSpeedTB.Location = new System.Drawing.Point(90, 120);
            this.m_playbackGetSpeedTB.Name = "m_playbackGetSpeedTB";
            this.m_playbackGetSpeedTB.ReadOnly = true;
            this.m_playbackGetSpeedTB.Size = new System.Drawing.Size(64, 20);
            this.m_playbackGetSpeedTB.TabIndex = 10;
            this.m_playbackGetSpeedTB.TextChanged += new System.EventHandler(this.m_playbackGetSpeed_TextChanged);
            // 
            // m_playbackGetSpeedButton
            // 
            this.m_playbackGetSpeedButton.Location = new System.Drawing.Point(9, 118);
            this.m_playbackGetSpeedButton.Name = "m_playbackGetSpeedButton";
            this.m_playbackGetSpeedButton.RightToLeft = System.Windows.Forms.RightToLeft.Yes;
            this.m_playbackGetSpeedButton.Size = new System.Drawing.Size(75, 23);
            this.m_playbackGetSpeedButton.TabIndex = 9;
            this.m_playbackGetSpeedButton.Text = "Get Speed";
            this.m_playbackGetSpeedButton.UseVisualStyleBackColor = true;
            this.m_playbackGetSpeedButton.Click += new System.EventHandler(this.m_playbackGetSpeedButton_Click);
            // 
            // m_playbackStopButton
            // 
            this.m_playbackStopButton.BackColor = System.Drawing.Color.FromArgb(((int)(((byte)(255)))), ((int)(((byte)(192)))), ((int)(((byte)(192)))));
            this.m_playbackStopButton.Location = new System.Drawing.Point(90, 90);
            this.m_playbackStopButton.Name = "m_playbackStopButton";
            this.m_playbackStopButton.Size = new System.Drawing.Size(75, 23);
            this.m_playbackStopButton.TabIndex = 8;
            this.m_playbackStopButton.Text = "Stop";
            this.m_playbackStopButton.UseVisualStyleBackColor = false;
            this.m_playbackStopButton.Click += new System.EventHandler(this.m_playbackStopButton_Click);
            // 
            // m_playbackStartButton
            // 
            this.m_playbackStartButton.BackColor = System.Drawing.Color.FromArgb(((int)(((byte)(192)))), ((int)(((byte)(255)))), ((int)(((byte)(192)))));
            this.m_playbackStartButton.Location = new System.Drawing.Point(9, 90);
            this.m_playbackStartButton.Name = "m_playbackStartButton";
            this.m_playbackStartButton.Size = new System.Drawing.Size(75, 23);
            this.m_playbackStartButton.TabIndex = 7;
            this.m_playbackStartButton.Text = "Start";
            this.m_playbackStartButton.UseVisualStyleBackColor = false;
            this.m_playbackStartButton.Click += new System.EventHandler(this.m_playbackStartButton_Click);
            // 
            // m_setPositionButton
            // 
            this.m_setPositionButton.Location = new System.Drawing.Point(242, 65);
            this.m_setPositionButton.Name = "m_setPositionButton";
            this.m_setPositionButton.Size = new System.Drawing.Size(75, 23);
            this.m_setPositionButton.TabIndex = 6;
            this.m_setPositionButton.Text = "Set Position";
            this.m_setPositionButton.UseVisualStyleBackColor = true;
            this.m_setPositionButton.Click += new System.EventHandler(this.m_setPositionButton_Click);
            // 
            // m_setSpeedButton
            // 
            this.m_setSpeedButton.Location = new System.Drawing.Point(124, 42);
            this.m_setSpeedButton.Name = "m_setSpeedButton";
            this.m_setSpeedButton.Size = new System.Drawing.Size(75, 23);
            this.m_setSpeedButton.TabIndex = 2;
            this.m_setSpeedButton.Text = "Set Speed";
            this.m_setSpeedButton.UseVisualStyleBackColor = true;
            this.m_setSpeedButton.Click += new System.EventHandler(this.m_setSpeedButton_Click);
            // 
            // m_playbackSetPositionTB
            // 
            this.m_playbackSetPositionTB.Location = new System.Drawing.Point(55, 66);
            this.m_playbackSetPositionTB.Name = "m_playbackSetPositionTB";
            this.m_playbackSetPositionTB.Size = new System.Drawing.Size(64, 20);
            this.m_playbackSetPositionTB.TabIndex = 3;
            this.m_playbackSetPositionTB.Text = "0";
            this.m_playbackSetPositionTB.TextChanged += new System.EventHandler(this.m_playbackSetPositionTB_TextChanged);
            // 
            // label3
            // 
            this.label3.AutoSize = true;
            this.label3.Location = new System.Drawing.Point(6, 73);
            this.label3.Name = "label3";
            this.label3.Size = new System.Drawing.Size(44, 13);
            this.label3.TabIndex = 4;
            this.label3.Text = "Position";
            // 
            // m_playbackSetSpeedTB
            // 
            this.m_playbackSetSpeedTB.Location = new System.Drawing.Point(55, 42);
            this.m_playbackSetSpeedTB.Name = "m_playbackSetSpeedTB";
            this.m_playbackSetSpeedTB.Size = new System.Drawing.Size(64, 20);
            this.m_playbackSetSpeedTB.TabIndex = 1;
            this.m_playbackSetSpeedTB.Text = "1000";
            this.m_playbackSetSpeedTB.TextChanged += new System.EventHandler(this.m_playbackSetSpeedTB_TextChanged);
            // 
            // label2
            // 
            this.label2.AutoSize = true;
            this.label2.Location = new System.Drawing.Point(6, 49);
            this.label2.Name = "label2";
            this.label2.Size = new System.Drawing.Size(38, 13);
            this.label2.TabIndex = 2;
            this.label2.Text = "Speed";
            // 
            // label1
            // 
            this.label1.AutoSize = true;
            this.label1.Location = new System.Drawing.Point(226, 18);
            this.label1.Name = "label1";
            this.label1.Size = new System.Drawing.Size(35, 13);
            this.label1.TabIndex = 1;
            this.label1.Text = "Name";
            // 
            // m_check_connection_timer
            // 
            this.m_check_connection_timer.Interval = 1000;
            this.m_check_connection_timer.Tick += new System.EventHandler(this.m_timer_Tick);
            // 
            // PlaybackType
            // 
            this.PlaybackType.FormattingEnabled = true;
            this.PlaybackType.Items.AddRange(new object[] {
            "Normal Playback",
            "User Content"});
            this.PlaybackType.Location = new System.Drawing.Point(85, 15);
            this.PlaybackType.Name = "PlaybackType";
            this.PlaybackType.Size = new System.Drawing.Size(117, 21);
            this.PlaybackType.TabIndex = 21;
            // 
            // label9
            // 
            this.label9.AutoSize = true;
            this.label9.Location = new System.Drawing.Point(10, 18);
            this.label9.Name = "label9";
            this.label9.Size = new System.Drawing.Size(74, 13);
            this.label9.TabIndex = 22;
            this.label9.Text = "Playback type";
            // 
            // label10
            // 
            this.label10.AutoSize = true;
            this.label10.Location = new System.Drawing.Point(226, 42);
            this.label10.Name = "label10";
            this.label10.Size = new System.Drawing.Size(29, 13);
            this.label10.TabIndex = 23;
            this.label10.Text = "URL";
            // 
            // txtURL
            // 
            this.txtURL.Location = new System.Drawing.Point(267, 41);
            this.txtURL.Name = "txtURL";
            this.txtURL.Size = new System.Drawing.Size(174, 20);
            this.txtURL.TabIndex = 24;
            // 
            // directorySearcher1
            // 
            this.directorySearcher1.ClientTimeout = System.TimeSpan.Parse("-00:00:01");
            this.directorySearcher1.ServerPageTimeLimit = System.TimeSpan.Parse("-00:00:01");
            this.directorySearcher1.ServerTimeLimit = System.TimeSpan.Parse("-00:00:01");
            // 
            // MainForm
            // 
            this.AutoScaleDimensions = new System.Drawing.SizeF(6F, 13F);
            this.AutoScaleMode = System.Windows.Forms.AutoScaleMode.Font;
            this.BackColor = System.Drawing.SystemColors.Window;
            this.ClientSize = new System.Drawing.Size(675, 547);
            this.Controls.Add(this.panel2);
            this.Controls.Add(this.panel1);
            this.Controls.Add(this.menuStrip1);
            this.MainMenuStrip = this.menuStrip1;
            this.Name = "MainForm";
            this.Text = "MSL Interactive";
            this.panel1.ResumeLayout(false);
            this.menuStrip1.ResumeLayout(false);
            this.menuStrip1.PerformLayout();
            this.panel2.ResumeLayout(false);
            this.m_liveGroupBox.ResumeLayout(false);
            this.m_liveGroupBox.PerformLayout();
            this.panel3.ResumeLayout(false);
            this.panel3.PerformLayout();
            this.m_recordGroupBox.ResumeLayout(false);
            this.m_recordGroupBox.PerformLayout();
            this.m_playbackGroupBox.ResumeLayout(false);
            this.m_playbackGroupBox.PerformLayout();
            this.ResumeLayout(false);
            this.PerformLayout();

        }

        #endregion

        private System.Windows.Forms.Panel panel1;
        private System.Windows.Forms.TreeView m_connectionsTreeView;
        private System.Windows.Forms.MenuStrip menuStrip1;
        private System.Windows.Forms.ToolStripMenuItem m_createConnectiontoolStripMenuItem;
        private System.Windows.Forms.ToolStripMenuItem m_playbackToolStripMenuItem;
        private System.Windows.Forms.ToolStripMenuItem m_connectToolStripMenuItem;
        private System.Windows.Forms.ToolStripMenuItem m_targetIPToolStripMenuItem;
        private System.Windows.Forms.Panel panel2;
        private System.Windows.Forms.GroupBox m_playbackGroupBox;
        private System.Windows.Forms.Label label1;
        private System.Windows.Forms.TextBox m_playbackSetPositionTB;
        private System.Windows.Forms.Label label3;
        private System.Windows.Forms.TextBox m_playbackSetSpeedTB;
        private System.Windows.Forms.Label label2;
        private System.Windows.Forms.Button m_setPositionButton;
        private System.Windows.Forms.Button m_setSpeedButton;
        private System.Windows.Forms.GroupBox m_recordGroupBox;
        private System.Windows.Forms.Label label5;
        private System.Windows.Forms.TextBox m_recordFileNameTB;
        private System.Windows.Forms.Label label4;
        private System.Windows.Forms.Button m_playbackStopButton;
        private System.Windows.Forms.Button m_playbackStartButton;
        private System.Windows.Forms.Button m_playbackGetSpeedButton;
        private System.Windows.Forms.Label label6;
        private System.Windows.Forms.Button m_playbackStopPollPositionButton;
        private System.Windows.Forms.TextBox m_playbackPollPositionIntervalTB;
        private System.Windows.Forms.Button m_playbackStartPollPositionButton;
        private System.Windows.Forms.TextBox m_playbackGetPositionTB;
        private System.Windows.Forms.Button m_playbackGetPositionButton;
        private System.Windows.Forms.TextBox m_playbackGetSpeedTB;
        private System.Windows.Forms.Button m_recordStopButton;
        private System.Windows.Forms.Button m_recordStartButton;
        private System.Windows.Forms.TextBox m_playbackLastEventTB;
        private System.Windows.Forms.ToolStripMenuItem m_recentToolStripMenuItem;
        private System.Windows.Forms.ToolStripMenuItem m_recordToolStripMenuItem;
        private System.Windows.Forms.ComboBox m_recordChannelList;
        private System.Windows.Forms.ComboBox m_playbackGetPositionUnit;
        private System.Windows.Forms.ComboBox m_playbackGetPositionOrigin;
        private System.Windows.Forms.ComboBox m_playbackSetPositionUnit;
        private System.Windows.Forms.ComboBox m_playbackSetPositionOrigin;
        private System.Windows.Forms.RadioButton m_recordAppendYes;
        private System.Windows.Forms.RadioButton m_recordAppendNo;
        private System.Windows.Forms.Label label7;
        private System.Windows.Forms.ToolStripMenuItem toolStripMenuItem1;
        private System.Windows.Forms.ToolStripMenuItem checkStorageToolStripMenuItem;
        private System.Windows.Forms.ToolStripMenuItem cleanStorageToolStripMenuItem;
        private System.Windows.Forms.Panel panel3;
        private System.Windows.Forms.Label m_targetIPLabel;
        private System.Windows.Forms.Label label8;
        private System.Windows.Forms.ToolStripMenuItem goToToolStripMenuItem;
        private System.Windows.Forms.ToolStripMenuItem connectionsTreeToolStripMenuItem;
        private System.Windows.Forms.Label m_disconnectedLabel;
        private System.Windows.Forms.Label m_connectedLabel;
        private System.Windows.Forms.Timer m_check_connection_timer;
        private System.Windows.Forms.ComboBox m_playbackFileNameDD;
        private System.Windows.Forms.Button m_removeRecordConnection;
        private System.Windows.Forms.Button m_removePlaybackConnection;
        private System.Windows.Forms.Label m_recordingForLabelms;
        private System.Windows.Forms.Label m_recordingForLabel;
        private System.Windows.Forms.TextBox m_recordingForTB;
        private System.Windows.Forms.GroupBox m_liveGroupBox;
        private System.Windows.Forms.Button m_removeLiveConnection;
        private System.Windows.Forms.ComboBox m_liveChannelList;
        private System.Windows.Forms.Button m_liveStopButton;
        private System.Windows.Forms.Button m_liveStartButton;
        private System.Windows.Forms.Label label12;
        private System.Windows.Forms.ToolStripMenuItem liveToolStripMenuItem;
        private System.Windows.Forms.Label label9;
        private System.Windows.Forms.ComboBox PlaybackType;
        private System.Windows.Forms.TextBox txtURL;
        private System.Windows.Forms.Label label10;
        private System.Windows.Forms.ToolStripMenuItem dynamicLiveToolStripMenuItem;
        private System.Windows.Forms.ToolStripMenuItem dynamicPlaybackToolStripMenuItem;
        private System.DirectoryServices.DirectorySearcher directorySearcher1;
    }
}

