namespace MslInteractive
{
    partial class SetPositionControl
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
            this.label3 = new System.Windows.Forms.Label();
            this.m_playbackSetPositionUnit = new System.Windows.Forms.ComboBox();
            this.m_playbackSetPositionOrigin = new System.Windows.Forms.ComboBox();
            this.m_playbackSetPositionTB = new System.Windows.Forms.TextBox();
            this.label1 = new System.Windows.Forms.Label();
            this.m_setPositionButton = new System.Windows.Forms.Button();
            this.SuspendLayout();
            // 
            // label3
            // 
            this.label3.AutoSize = true;
            this.label3.Location = new System.Drawing.Point(4, 25);
            this.label3.Name = "label3";
            this.label3.Size = new System.Drawing.Size(44, 13);
            this.label3.TabIndex = 5;
            this.label3.Text = "Position";
            // 
            // m_playbackSetPositionUnit
            // 
            this.m_playbackSetPositionUnit.FormattingEnabled = true;
            this.m_playbackSetPositionUnit.Items.AddRange(new object[] {
            "Vfile",
            "Shrec",
            "UTC"});
            this.m_playbackSetPositionUnit.Location = new System.Drawing.Point(54, 49);
            this.m_playbackSetPositionUnit.Name = "m_playbackSetPositionUnit";
            this.m_playbackSetPositionUnit.Size = new System.Drawing.Size(64, 21);
            this.m_playbackSetPositionUnit.TabIndex = 6;
            this.m_playbackSetPositionUnit.Text = "Vfile";
            // 
            // m_playbackSetPositionOrigin
            // 
            this.m_playbackSetPositionOrigin.FormattingEnabled = true;
            this.m_playbackSetPositionOrigin.Items.AddRange(new object[] {
            "Begin",
            "Current",
            "End"});
            this.m_playbackSetPositionOrigin.Location = new System.Drawing.Point(54, 75);
            this.m_playbackSetPositionOrigin.Name = "m_playbackSetPositionOrigin";
            this.m_playbackSetPositionOrigin.Size = new System.Drawing.Size(64, 21);
            this.m_playbackSetPositionOrigin.TabIndex = 7;
            this.m_playbackSetPositionOrigin.Text = "Begin";
            // 
            // m_playbackSetPositionTB
            // 
            this.m_playbackSetPositionTB.Location = new System.Drawing.Point(54, 23);
            this.m_playbackSetPositionTB.Name = "m_playbackSetPositionTB";
            this.m_playbackSetPositionTB.Size = new System.Drawing.Size(64, 20);
            this.m_playbackSetPositionTB.TabIndex = 8;
            this.m_playbackSetPositionTB.Text = "0";
            // 
            // label1
            // 
            this.label1.AutoSize = true;
            this.label1.Location = new System.Drawing.Point(7, 7);
            this.label1.Name = "label1";
            this.label1.Size = new System.Drawing.Size(111, 13);
            this.label1.TabIndex = 9;
            this.label1.Text = "Configure Set Position";
            // 
            // m_setPositionButton
            // 
            this.m_setPositionButton.Location = new System.Drawing.Point(129, 44);
            this.m_setPositionButton.Name = "m_setPositionButton";
            this.m_setPositionButton.Size = new System.Drawing.Size(75, 23);
            this.m_setPositionButton.TabIndex = 10;
            this.m_setPositionButton.Text = "Set Position";
            this.m_setPositionButton.UseVisualStyleBackColor = true;
            this.m_setPositionButton.Click += new System.EventHandler(this.m_setPositionButton_Click);
            // 
            // SetPositionControl
            // 
            this.AutoScaleDimensions = new System.Drawing.SizeF(6F, 13F);
            this.AutoScaleMode = System.Windows.Forms.AutoScaleMode.Font;
            this.Controls.Add(this.m_setPositionButton);
            this.Controls.Add(this.label1);
            this.Controls.Add(this.m_playbackSetPositionTB);
            this.Controls.Add(this.m_playbackSetPositionOrigin);
            this.Controls.Add(this.m_playbackSetPositionUnit);
            this.Controls.Add(this.label3);
            this.Name = "SetPositionControl";
            this.Size = new System.Drawing.Size(208, 108);
            this.ResumeLayout(false);
            this.PerformLayout();

        }

        #endregion

        private System.Windows.Forms.Label label3;
        private System.Windows.Forms.ComboBox m_playbackSetPositionUnit;
        private System.Windows.Forms.ComboBox m_playbackSetPositionOrigin;
        private System.Windows.Forms.TextBox m_playbackSetPositionTB;
        private System.Windows.Forms.Label label1;
        private System.Windows.Forms.Button m_setPositionButton;

    }
}
