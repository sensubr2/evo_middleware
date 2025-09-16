namespace SharePointUpdaterForm
{
    partial class Form1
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
            this.m_updateButton = new System.Windows.Forms.Button();
            this.m_getVersionButton = new System.Windows.Forms.Button();
            this.SuspendLayout();
            // 
            // m_updateButton
            // 
            this.m_updateButton.Location = new System.Drawing.Point(30, 60);
            this.m_updateButton.Name = "m_updateButton";
            this.m_updateButton.Size = new System.Drawing.Size(75, 23);
            this.m_updateButton.TabIndex = 0;
            this.m_updateButton.Text = "Update";
            this.m_updateButton.UseVisualStyleBackColor = true;
            this.m_updateButton.Click += new System.EventHandler(this.m_updateButton_Click);
            // 
            // m_getVersionButton
            // 
            this.m_getVersionButton.Location = new System.Drawing.Point(30, 31);
            this.m_getVersionButton.Name = "m_getVersionButton";
            this.m_getVersionButton.Size = new System.Drawing.Size(75, 23);
            this.m_getVersionButton.TabIndex = 1;
            this.m_getVersionButton.Text = "Get Version";
            this.m_getVersionButton.UseVisualStyleBackColor = true;
            this.m_getVersionButton.Click += new System.EventHandler(this.m_getVersionButton_Click);
            // 
            // Form1
            // 
            this.AutoScaleDimensions = new System.Drawing.SizeF(6F, 13F);
            this.AutoScaleMode = System.Windows.Forms.AutoScaleMode.Font;
            this.ClientSize = new System.Drawing.Size(132, 95);
            this.Controls.Add(this.m_getVersionButton);
            this.Controls.Add(this.m_updateButton);
            this.Name = "Form1";
            this.Text = "Form1";
            this.ResumeLayout(false);

        }

        #endregion

        private System.Windows.Forms.Button m_updateButton;
        private System.Windows.Forms.Button m_getVersionButton;
    }
}

