namespace TestingGlee
{
    partial class FormNewNode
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
            System.ComponentModel.ComponentResourceManager resources = new System.ComponentModel.ComponentResourceManager(typeof(FormNewNode));
            this.buttonAcceptNodeName = new System.Windows.Forms.Button();
            this.buttonCancelNodeGraph = new System.Windows.Forms.Button();
            this.textBoxNodeName = new System.Windows.Forms.TextBox();
            this.comboBoxType = new System.Windows.Forms.ComboBox();
            this.label1 = new System.Windows.Forms.Label();
            this.label2 = new System.Windows.Forms.Label();
            this.SuspendLayout();
            // 
            // buttonAcceptNodeName
            // 
            this.buttonAcceptNodeName.Enabled = false;
            this.buttonAcceptNodeName.Location = new System.Drawing.Point(35, 151);
            this.buttonAcceptNodeName.Name = "buttonAcceptNodeName";
            this.buttonAcceptNodeName.Size = new System.Drawing.Size(75, 23);
            this.buttonAcceptNodeName.TabIndex = 2;
            this.buttonAcceptNodeName.Text = "Accept";
            this.buttonAcceptNodeName.UseVisualStyleBackColor = true;
            this.buttonAcceptNodeName.Click += new System.EventHandler(this.buttonAcceptNodeName_Click);
            // 
            // buttonCancelNodeGraph
            // 
            this.buttonCancelNodeGraph.Location = new System.Drawing.Point(168, 151);
            this.buttonCancelNodeGraph.Name = "buttonCancelNodeGraph";
            this.buttonCancelNodeGraph.Size = new System.Drawing.Size(75, 23);
            this.buttonCancelNodeGraph.TabIndex = 3;
            this.buttonCancelNodeGraph.Text = "Cancel";
            this.buttonCancelNodeGraph.UseVisualStyleBackColor = true;
            this.buttonCancelNodeGraph.Click += new System.EventHandler(this.buttonCancelNodeGraph_Click);
            // 
            // textBoxNodeName
            // 
            this.textBoxNodeName.Location = new System.Drawing.Point(12, 53);
            this.textBoxNodeName.Name = "textBoxNodeName";
            this.textBoxNodeName.Size = new System.Drawing.Size(268, 20);
            this.textBoxNodeName.TabIndex = 4;
            // 
            // comboBoxType
            // 
            this.comboBoxType.FormattingEnabled = true;
            this.comboBoxType.Items.AddRange(new object[] {
            "do",
            "undo",
            "do_and_undo"});
            this.comboBoxType.Location = new System.Drawing.Point(35, 104);
            this.comboBoxType.Name = "comboBoxType";
            this.comboBoxType.Size = new System.Drawing.Size(208, 21);
            this.comboBoxType.TabIndex = 5;
            this.comboBoxType.SelectedIndexChanged += new System.EventHandler(this.comboBoxType_SelectedIndexChanged);
            // 
            // label1
            // 
            this.label1.AutoSize = true;
            this.label1.Location = new System.Drawing.Point(74, 34);
            this.label1.Name = "label1";
            this.label1.Size = new System.Drawing.Size(125, 13);
            this.label1.TabIndex = 6;
            this.label1.Text = "The name of the new job";
            // 
            // label2
            // 
            this.label2.AutoSize = true;
            this.label2.Location = new System.Drawing.Point(74, 88);
            this.label2.Name = "label2";
            this.label2.Size = new System.Drawing.Size(129, 13);
            this.label2.TabIndex = 7;
            this.label2.Text = "The type of the new node";
            // 
            // FormNewNode
            // 
            this.AutoScaleDimensions = new System.Drawing.SizeF(6F, 13F);
            this.AutoScaleMode = System.Windows.Forms.AutoScaleMode.Font;
            this.ClientSize = new System.Drawing.Size(292, 266);
            this.Controls.Add(this.label2);
            this.Controls.Add(this.label1);
            this.Controls.Add(this.comboBoxType);
            this.Controls.Add(this.textBoxNodeName);
            this.Controls.Add(this.buttonCancelNodeGraph);
            this.Controls.Add(this.buttonAcceptNodeName);
            this.Icon = ((System.Drawing.Icon)(resources.GetObject("$this.Icon")));
            this.Name = "FormNewNode";
            this.Text = "Create New Node";
            this.ResumeLayout(false);
            this.PerformLayout();

        }

        #endregion

        private System.Windows.Forms.Button buttonAcceptNodeName;
        private System.Windows.Forms.Button buttonCancelNodeGraph;
        private System.Windows.Forms.TextBox textBoxNodeName;
        private System.Windows.Forms.ComboBox comboBoxType;
        private System.Windows.Forms.Label label1;
        private System.Windows.Forms.Label label2;
    }
}