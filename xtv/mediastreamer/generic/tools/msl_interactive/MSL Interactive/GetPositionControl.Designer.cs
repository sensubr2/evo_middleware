namespace MslInteractive
{
    partial class GetPositionControl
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

        #region Component Designer generated code

        /// <summary> 
        /// Required method for Designer support - do not modify 
        /// the contents of this method with the code editor.
        /// </summary>
        private void InitializeComponent()
        {
            this.m_playbackGetPositionButton = new System.Windows.Forms.Button();
            this.m_playbackGetPositionTB = new System.Windows.Forms.TextBox();
            this.m_playbackGetPositionUnit = new System.Windows.Forms.ComboBox();
            this.m_playbackGetPositionOrigin = new System.Windows.Forms.ComboBox();
            this.m_playbackStartPollPositionButton = new System.Windows.Forms.Button();
            this.m_playbackPollPositionIntervalTB = new System.Windows.Forms.TextBox();
            this.m_playbackStopPollPositionButton = new System.Windows.Forms.Button();
            this.label1 = new System.Windows.Forms.Label();
            this.label2 = new System.Windows.Forms.Label();
            this.label3 = new System.Windows.Forms.Label();
            this.label4 = new System.Windows.Forms.Label();
            this.label5 = new System.Windows.Forms.Label();
            this.SuspendLayout();
            // 
            // m_playbackGetPositionButton
            // 
            this.m_playbackGetPositionButton.Location = new System.Drawing.Point(87, 24);
            this.m_playbackGetPositionButton.Name = "m_playbackGetPositionButton";
            this.m_playbackGetPositionButton.Size = new System.Drawing.Size(75, 23);
            this.m_playbackGetPositionButton.TabIndex = 12;
            this.m_playbackGetPositionButton.Text = "Get Position";
            this.m_playbackGetPositionButton.UseVisualStyleBackColor = true;
            this.m_playbackGetPositionButton.Click += new System.EventHandler(this.m_playbackGetPositionButton_Click);
            // 
            // m_playbackGetPositionTB
            // 
            this.m_playbackGetPositionTB.BackColor = System.Drawing.Color.Linen;
            this.m_playbackGetPositionTB.Location = new System.Drawing.Point(359, 30);
            this.m_playbackGetPositionTB.Name = "m_playbackGetPositionTB";
            this.m_playbackGetPositionTB.ReadOnly = true;
            this.m_playbackGetPositionTB.Size = new System.Drawing.Size(64, 20);
            this.m_playbackGetPositionTB.TabIndex = 13;
            // 
            // m_playbackGetPositionUnit
            // 
            this.m_playbackGetPositionUnit.FormattingEnabled = true;
            this.m_playbackGetPositionUnit.Items.AddRange(new object[] {
            "Vfile",
            "Shrec",
            "UTC"});
            this.m_playbackGetPositionUnit.Location = new System.Drawing.Point(10, 23);
            this.m_playbackGetPositionUnit.Name = "m_playbackGetPositionUnit";
            this.m_playbackGetPositionUnit.Size = new System.Drawing.Size(56, 21);
            this.m_playbackGetPositionUnit.TabIndex = 14;
            this.m_playbackGetPositionUnit.Text = "Vfile";
            // 
            // m_playbackGetPositionOrigin
            // 
            this.m_playbackGetPositionOrigin.FormattingEnabled = true;
            this.m_playbackGetPositionOrigin.Items.AddRange(new object[] {
            "Begin",
            "Current",
            "End"});
            this.m_playbackGetPositionOrigin.Location = new System.Drawing.Point(10, 48);
            this.m_playbackGetPositionOrigin.Name = "m_playbackGetPositionOrigin";
            this.m_playbackGetPositionOrigin.Size = new System.Drawing.Size(56, 21);
            this.m_playbackGetPositionOrigin.TabIndex = 15;
            this.m_playbackGetPositionOrigin.Text = "Begin";
            // 
            // m_playbackStartPollPositionButton
            // 
            this.m_playbackStartPollPositionButton.Location = new System.Drawing.Point(259, 19);
            this.m_playbackStartPollPositionButton.Name = "m_playbackStartPollPositionButton";
            this.m_playbackStartPollPositionButton.Size = new System.Drawing.Size(75, 23);
            this.m_playbackStartPollPositionButton.TabIndex = 16;
            this.m_playbackStartPollPositionButton.Text = "Start Poll";
            this.m_playbackStartPollPositionButton.UseVisualStyleBackColor = true;
            this.m_playbackStartPollPositionButton.Click += new System.EventHandler(this.m_playbackStartPollPositionButton_Click);
            // 
            // m_playbackPollPositionIntervalTB
            // 
            this.m_playbackPollPositionIntervalTB.Location = new System.Drawing.Point(184, 26);
            this.m_playbackPollPositionIntervalTB.Name = "m_playbackPollPositionIntervalTB";
            this.m_playbackPollPositionIntervalTB.Size = new System.Drawing.Size(55, 20);
            this.m_playbackPollPositionIntervalTB.TabIndex = 17;
            this.m_playbackPollPositionIntervalTB.Text = "1000";
            // 
            // m_playbackStopPollPositionButton
            // 
            this.m_playbackStopPollPositionButton.Location = new System.Drawing.Point(260, 48);
            this.m_playbackStopPollPositionButton.Name = "m_playbackStopPollPositionButton";
            this.m_playbackStopPollPositionButton.Size = new System.Drawing.Size(75, 23);
            this.m_playbackStopPollPositionButton.TabIndex = 18;
            this.m_playbackStopPollPositionButton.Text = "Stop Poll";
            this.m_playbackStopPollPositionButton.UseVisualStyleBackColor = true;
            this.m_playbackStopPollPositionButton.Click += new System.EventHandler(this.m_playbackStopPollPositionButton_Click);
            // 
            // label1
            // 
            this.label1.AutoSize = true;
            this.label1.Location = new System.Drawing.Point(97, 4);
            this.label1.Name = "label1";
            this.label1.Size = new System.Drawing.Size(53, 13);
            this.label1.TabIndex = 19;
            this.label1.Text = "One-Time";
            // 
            // label2
            // 
            this.label2.AutoSize = true;
            this.label2.Location = new System.Drawing.Point(185, 6);
            this.label2.Name = "label2";
            this.label2.Size = new System.Drawing.Size(38, 13);
            this.label2.TabIndex = 20;
            this.label2.Text = "Polling";
            // 
            // label3
            // 
            this.label3.AutoSize = true;
            this.label3.Location = new System.Drawing.Point(185, 49);
            this.label3.Name = "label3";
            this.label3.Size = new System.Drawing.Size(67, 13);
            this.label3.TabIndex = 21;
            this.label3.Text = "Interval (milli)";
            // 
            // label4
            // 
            this.label4.AutoSize = true;
            this.label4.Location = new System.Drawing.Point(357, 10);
            this.label4.Name = "label4";
            this.label4.Size = new System.Drawing.Size(69, 13);
            this.label4.TabIndex = 22;
            this.label4.Text = "Position (milli)";
            // 
            // label5
            // 
            this.label5.AutoSize = true;
            this.label5.Location = new System.Drawing.Point(10, 4);
            this.label5.Name = "label5";
            this.label5.Size = new System.Drawing.Size(54, 13);
            this.label5.TabIndex = 23;
            this.label5.Text = "Properties";
            // 
            // GetPositionControl
            // 
            this.AutoScaleDimensions = new System.Drawing.SizeF(6F, 13F);
            this.AutoScaleMode = System.Windows.Forms.AutoScaleMode.Font;
            this.Controls.Add(this.label5);
            this.Controls.Add(this.label4);
            this.Controls.Add(this.label3);
            this.Controls.Add(this.label2);
            this.Controls.Add(this.label1);
            this.Controls.Add(this.m_playbackStopPollPositionButton);
            this.Controls.Add(this.m_playbackPollPositionIntervalTB);
            this.Controls.Add(this.m_playbackStartPollPositionButton);
            this.Controls.Add(this.m_playbackGetPositionOrigin);
            this.Controls.Add(this.m_playbackGetPositionUnit);
            this.Controls.Add(this.m_playbackGetPositionTB);
            this.Controls.Add(this.m_playbackGetPositionButton);
            this.Name = "GetPositionControl";
            this.Size = new System.Drawing.Size(437, 75);
            this.ResumeLayout(false);
            this.PerformLayout();

        }

        #endregion

        private System.Windows.Forms.Button m_playbackGetPositionButton;
        private System.Windows.Forms.TextBox m_playbackGetPositionTB;
        private System.Windows.Forms.ComboBox m_playbackGetPositionUnit;
        private System.Windows.Forms.ComboBox m_playbackGetPositionOrigin;
        private System.Windows.Forms.Button m_playbackStartPollPositionButton;
        private System.Windows.Forms.TextBox m_playbackPollPositionIntervalTB;
        private System.Windows.Forms.Button m_playbackStopPollPositionButton;
        private System.Windows.Forms.Label label1;
        private System.Windows.Forms.Label label2;
        private System.Windows.Forms.Label label3;
        private System.Windows.Forms.Label label4;
        private System.Windows.Forms.Label label5;
    }
}
