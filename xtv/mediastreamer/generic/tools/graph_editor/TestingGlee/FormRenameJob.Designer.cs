namespace TestingGlee
{
    partial class FormRenameJob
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
            System.ComponentModel.ComponentResourceManager resources = new System.ComponentModel.ComponentResourceManager(typeof(FormRenameJob));
            this.label2 = new System.Windows.Forms.Label();
            this.label1 = new System.Windows.Forms.Label();
            this.comboBoxType = new System.Windows.Forms.ComboBox();
            this.textBoxNodeName = new System.Windows.Forms.TextBox();
            this.buttonCancelNodeGraph = new System.Windows.Forms.Button();
            this.buttonAcceptNodeName = new System.Windows.Forms.Button();
            this.label3 = new System.Windows.Forms.Label();
            this.comboBoxJobToRename = new System.Windows.Forms.ComboBox();
            this.SuspendLayout();
            // 
            // label2
            // 
            this.label2.AutoSize = true;
            this.label2.Location = new System.Drawing.Point(76, 115);
            this.label2.Name = "label2";
            this.label2.Size = new System.Drawing.Size(97, 13);
            this.label2.TabIndex = 13;
            this.label2.Text = "new type of the job";
            // 
            // label1
            // 
            this.label1.AutoSize = true;
            this.label1.Location = new System.Drawing.Point(70, 61);
            this.label1.Name = "label1";
            this.label1.Size = new System.Drawing.Size(103, 13);
            this.label1.TabIndex = 12;
            this.label1.Text = "new name of the job";
            // 
            // comboBoxType
            // 
            this.comboBoxType.FormattingEnabled = true;
            this.comboBoxType.Items.AddRange(new object[] {
            "do",
            "undo",
            "do_and_undo"});
            this.comboBoxType.Location = new System.Drawing.Point(31, 131);
            this.comboBoxType.Name = "comboBoxType";
            this.comboBoxType.Size = new System.Drawing.Size(208, 21);
            this.comboBoxType.TabIndex = 11;
            // 
            // textBoxNodeName
            // 
            this.textBoxNodeName.Location = new System.Drawing.Point(8, 80);
            this.textBoxNodeName.Name = "textBoxNodeName";
            this.textBoxNodeName.Size = new System.Drawing.Size(268, 20);
            this.textBoxNodeName.TabIndex = 10;
            // 
            // buttonCancelNodeGraph
            // 
            this.buttonCancelNodeGraph.Location = new System.Drawing.Point(164, 178);
            this.buttonCancelNodeGraph.Name = "buttonCancelNodeGraph";
            this.buttonCancelNodeGraph.Size = new System.Drawing.Size(75, 23);
            this.buttonCancelNodeGraph.TabIndex = 9;
            this.buttonCancelNodeGraph.Text = "Cancel";
            this.buttonCancelNodeGraph.UseVisualStyleBackColor = true;
            this.buttonCancelNodeGraph.Click += new System.EventHandler(this.buttonCancelNodeGraph_Click);
            // 
            // buttonAcceptNodeName
            // 
            this.buttonAcceptNodeName.Enabled = false;
            this.buttonAcceptNodeName.Location = new System.Drawing.Point(31, 178);
            this.buttonAcceptNodeName.Name = "buttonAcceptNodeName";
            this.buttonAcceptNodeName.Size = new System.Drawing.Size(75, 23);
            this.buttonAcceptNodeName.TabIndex = 8;
            this.buttonAcceptNodeName.Text = "Accept";
            this.buttonAcceptNodeName.UseVisualStyleBackColor = true;
            this.buttonAcceptNodeName.Click += new System.EventHandler(this.buttonAcceptNodeName_Click);
            // 
            // label3
            // 
            this.label3.AutoSize = true;
            this.label3.Location = new System.Drawing.Point(73, 13);
            this.label3.Name = "label3";
            this.label3.Size = new System.Drawing.Size(128, 13);
            this.label3.TabIndex = 14;
            this.label3.Text = "Choose the job to rename";
            // 
            // comboBoxJobToRename
            // 
            this.comboBoxJobToRename.FormattingEnabled = true;
            this.comboBoxJobToRename.Location = new System.Drawing.Point(12, 30);
            this.comboBoxJobToRename.Name = "comboBoxJobToRename";
            this.comboBoxJobToRename.Size = new System.Drawing.Size(260, 21);
            this.comboBoxJobToRename.TabIndex = 15;
            this.comboBoxJobToRename.SelectedIndexChanged += new System.EventHandler(this.comboBoxJobToRename_SelectedIndexChanged);
            // 
            // FormRenameJob
            // 
            this.AutoScaleDimensions = new System.Drawing.SizeF(6F, 13F);
            this.AutoScaleMode = System.Windows.Forms.AutoScaleMode.Font;
            this.ClientSize = new System.Drawing.Size(284, 262);
            this.Controls.Add(this.comboBoxJobToRename);
            this.Controls.Add(this.label3);
            this.Controls.Add(this.label2);
            this.Controls.Add(this.label1);
            this.Controls.Add(this.comboBoxType);
            this.Controls.Add(this.textBoxNodeName);
            this.Controls.Add(this.buttonCancelNodeGraph);
            this.Controls.Add(this.buttonAcceptNodeName);
            this.Icon = ((System.Drawing.Icon)(resources.GetObject("$this.Icon")));
            this.Name = "FormRenameJob";
            this.Text = "Rename node";
            this.ResumeLayout(false);
            this.PerformLayout();

        }

        #endregion

        private System.Windows.Forms.Label label2;
        private System.Windows.Forms.Label label1;
        private System.Windows.Forms.ComboBox comboBoxType;
        private System.Windows.Forms.TextBox textBoxNodeName;
        private System.Windows.Forms.Button buttonCancelNodeGraph;
        private System.Windows.Forms.Button buttonAcceptNodeName;
        private System.Windows.Forms.Label label3;
        private System.Windows.Forms.ComboBox comboBoxJobToRename;
    }
}