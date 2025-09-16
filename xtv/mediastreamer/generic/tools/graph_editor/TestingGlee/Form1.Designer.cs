namespace TestingGlee
{
    partial class FormMain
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
            System.ComponentModel.ComponentResourceManager resources = new System.ComponentModel.ComponentResourceManager(typeof(FormMain));
            this.gViewer = new Microsoft.Msagl.GraphViewerGdi.GViewer();
            this.menuStripMain = new System.Windows.Forms.MenuStrip();
            this.fileToolStripMenuItem = new System.Windows.Forms.ToolStripMenuItem();
            this.openToolStripMenuItem = new System.Windows.Forms.ToolStripMenuItem();
            this.openCurrentViewToolStripMenuItem = new System.Windows.Forms.ToolStripMenuItem();
            this.checkOutCurrentToolStripMenuItem = new System.Windows.Forms.ToolStripMenuItem();
            this.saveToolStripMenuItem = new System.Windows.Forms.ToolStripMenuItem();
            this.generateCodeToolStripMenuItem = new System.Windows.Forms.ToolStripMenuItem();
            this.exitToolStripMenuItem = new System.Windows.Forms.ToolStripMenuItem();
            this.graphToolStripMenuItem = new System.Windows.Forms.ToolStripMenuItem();
            this.addNodeToolStripMenuItem = new System.Windows.Forms.ToolStripMenuItem();
            this.removeNodeToolStripMenuItem = new System.Windows.Forms.ToolStripMenuItem();
            this.renameJobToolStripMenuItem = new System.Windows.Forms.ToolStripMenuItem();
            this.addEdgeToolStripMenuItem = new System.Windows.Forms.ToolStripMenuItem();
            this.removeEdgeToolStripMenuItem = new System.Windows.Forms.ToolStripMenuItem();
            this.newGraphToolStripMenuItem = new System.Windows.Forms.ToolStripMenuItem();
            this.removeGraphToolStripMenuItem = new System.Windows.Forms.ToolStripMenuItem();
            this.renameGraphToolStripMenuItem = new System.Windows.Forms.ToolStripMenuItem();
            this.findGraphJobToolStripMenuItem = new System.Windows.Forms.ToolStripMenuItem();
            this.displayToolStripMenuItem = new System.Windows.Forms.ToolStripMenuItem();
            this.higherGraphToolStripMenuItem = new System.Windows.Forms.ToolStripMenuItem();
            this.lowerGraphToolStripMenuItem = new System.Windows.Forms.ToolStripMenuItem();
            this.widerGraphToolStripMenuItem = new System.Windows.Forms.ToolStripMenuItem();
            this.narrowerGraphToolStripMenuItem = new System.Windows.Forms.ToolStripMenuItem();
            this.smallDisplayToolStripMenuItem = new System.Windows.Forms.ToolStripMenuItem();
            this.listBoxGraphs = new System.Windows.Forms.ListBox();
            this.buttonClearSearchResults = new System.Windows.Forms.Button();
            this.menuStripMain.SuspendLayout();
            this.SuspendLayout();
            // 
            // gViewer
            // 
            this.gViewer.Anchor = ((System.Windows.Forms.AnchorStyles)((((System.Windows.Forms.AnchorStyles.Top | System.Windows.Forms.AnchorStyles.Bottom)
                        | System.Windows.Forms.AnchorStyles.Left)
                        | System.Windows.Forms.AnchorStyles.Right)));
            this.gViewer.AsyncLayout = false;
            this.gViewer.AutoScroll = true;
            this.gViewer.BackwardEnabled = false;
            this.gViewer.BuildHitTree = true;
            this.gViewer.CurrentLayoutMethod = Microsoft.Msagl.GraphViewerGdi.LayoutMethod.SugiyamaScheme;
            this.gViewer.Enabled = false;
            this.gViewer.ForwardEnabled = false;
            this.gViewer.Graph = null;
            this.gViewer.LayoutAlgorithmSettingsButtonVisible = true;
            this.gViewer.LayoutEditingEnabled = true;
            this.gViewer.Location = new System.Drawing.Point(269, 28);
            this.gViewer.MouseHitDistance = 0.05D;
            this.gViewer.Name = "gViewer";
            this.gViewer.NavigationVisible = true;
            this.gViewer.NeedToCalculateLayout = true;
            this.gViewer.PanButtonPressed = false;
            this.gViewer.SaveAsImageEnabled = true;
            this.gViewer.SaveAsMsaglEnabled = true;
            this.gViewer.SaveButtonVisible = true;
            this.gViewer.SaveGraphButtonVisible = true;
            this.gViewer.SaveInVectorFormatEnabled = true;
            this.gViewer.Size = new System.Drawing.Size(903, 666);
            this.gViewer.TabIndex = 0;
            this.gViewer.ToolBarIsVisible = true;
            this.gViewer.ZoomF = 1D;
            this.gViewer.ZoomFraction = 0.5D;
            this.gViewer.ZoomWindowThreshold = 0.05D;
            this.gViewer.Click += new System.EventHandler(this.gViewer_Click);
            this.gViewer.KeyDown += new System.Windows.Forms.KeyEventHandler(this.gViewer_KeyDown);
            this.gViewer.KeyUp += new System.Windows.Forms.KeyEventHandler(this.gViewer_KeyUp);
            // 
            // menuStripMain
            // 
            this.menuStripMain.Items.AddRange(new System.Windows.Forms.ToolStripItem[] {
            this.fileToolStripMenuItem,
            this.graphToolStripMenuItem,
            this.displayToolStripMenuItem});
            this.menuStripMain.Location = new System.Drawing.Point(0, 0);
            this.menuStripMain.Name = "menuStripMain";
            this.menuStripMain.Size = new System.Drawing.Size(1184, 24);
            this.menuStripMain.TabIndex = 1;
            this.menuStripMain.Text = "Menu";
            // 
            // fileToolStripMenuItem
            // 
            this.fileToolStripMenuItem.DropDownItems.AddRange(new System.Windows.Forms.ToolStripItem[] {
            this.openToolStripMenuItem,
            this.openCurrentViewToolStripMenuItem,
            this.checkOutCurrentToolStripMenuItem,
            this.saveToolStripMenuItem,
            this.generateCodeToolStripMenuItem,
            this.exitToolStripMenuItem});
            this.fileToolStripMenuItem.Name = "fileToolStripMenuItem";
            this.fileToolStripMenuItem.Size = new System.Drawing.Size(37, 20);
            this.fileToolStripMenuItem.Text = "File";
            // 
            // openToolStripMenuItem
            // 
            this.openToolStripMenuItem.Name = "openToolStripMenuItem";
            this.openToolStripMenuItem.Size = new System.Drawing.Size(239, 22);
            this.openToolStripMenuItem.Text = "Open";
            this.openToolStripMenuItem.Click += new System.EventHandler(this.openToolStripMenuItem_Click);
            // 
            // openCurrentViewToolStripMenuItem
            // 
            this.openCurrentViewToolStripMenuItem.Name = "openCurrentViewToolStripMenuItem";
            this.openCurrentViewToolStripMenuItem.ShortcutKeys = ((System.Windows.Forms.Keys)((System.Windows.Forms.Keys.Control | System.Windows.Forms.Keys.O)));
            this.openCurrentViewToolStripMenuItem.Size = new System.Drawing.Size(239, 22);
            this.openCurrentViewToolStripMenuItem.Text = "Open Current View";
            this.openCurrentViewToolStripMenuItem.Click += new System.EventHandler(this.openCurrentViewToolStripMenuItem_Click);
            // 
            // checkOutCurrentToolStripMenuItem
            // 
            this.checkOutCurrentToolStripMenuItem.Enabled = false;
            this.checkOutCurrentToolStripMenuItem.Name = "checkOutCurrentToolStripMenuItem";
            this.checkOutCurrentToolStripMenuItem.ShortcutKeys = ((System.Windows.Forms.Keys)(((System.Windows.Forms.Keys.Control | System.Windows.Forms.Keys.Alt)
                        | System.Windows.Forms.Keys.O)));
            this.checkOutCurrentToolStripMenuItem.Size = new System.Drawing.Size(239, 22);
            this.checkOutCurrentToolStripMenuItem.Text = "Check Out Current";
            this.checkOutCurrentToolStripMenuItem.Click += new System.EventHandler(this.checkOutCurrentToolStripMenuItem_Click);
            // 
            // saveToolStripMenuItem
            // 
            this.saveToolStripMenuItem.Enabled = false;
            this.saveToolStripMenuItem.Name = "saveToolStripMenuItem";
            this.saveToolStripMenuItem.ShortcutKeys = ((System.Windows.Forms.Keys)((System.Windows.Forms.Keys.Control | System.Windows.Forms.Keys.S)));
            this.saveToolStripMenuItem.Size = new System.Drawing.Size(239, 22);
            this.saveToolStripMenuItem.Text = "Save";
            this.saveToolStripMenuItem.Click += new System.EventHandler(this.saveToolStripMenuItem_Click);
            // 
            // generateCodeToolStripMenuItem
            // 
            this.generateCodeToolStripMenuItem.Enabled = false;
            this.generateCodeToolStripMenuItem.Name = "generateCodeToolStripMenuItem";
            this.generateCodeToolStripMenuItem.ShortcutKeys = ((System.Windows.Forms.Keys)((System.Windows.Forms.Keys.Control | System.Windows.Forms.Keys.G)));
            this.generateCodeToolStripMenuItem.Size = new System.Drawing.Size(239, 22);
            this.generateCodeToolStripMenuItem.Text = "Generate Code";
            this.generateCodeToolStripMenuItem.Click += new System.EventHandler(this.generateCodeToolStripMenuItem_Click);
            // 
            // exitToolStripMenuItem
            // 
            this.exitToolStripMenuItem.Name = "exitToolStripMenuItem";
            this.exitToolStripMenuItem.ShortcutKeys = ((System.Windows.Forms.Keys)((System.Windows.Forms.Keys.Control | System.Windows.Forms.Keys.X)));
            this.exitToolStripMenuItem.Size = new System.Drawing.Size(239, 22);
            this.exitToolStripMenuItem.Text = "Exit";
            this.exitToolStripMenuItem.Click += new System.EventHandler(this.exitToolStripMenuItem_Click);
            // 
            // graphToolStripMenuItem
            // 
            this.graphToolStripMenuItem.DropDownItems.AddRange(new System.Windows.Forms.ToolStripItem[] {
            this.addNodeToolStripMenuItem,
            this.removeNodeToolStripMenuItem,
            this.renameJobToolStripMenuItem,
            this.addEdgeToolStripMenuItem,
            this.removeEdgeToolStripMenuItem,
            this.newGraphToolStripMenuItem,
            this.removeGraphToolStripMenuItem,
            this.renameGraphToolStripMenuItem,
            this.findGraphJobToolStripMenuItem});
            this.graphToolStripMenuItem.Enabled = false;
            this.graphToolStripMenuItem.Name = "graphToolStripMenuItem";
            this.graphToolStripMenuItem.Size = new System.Drawing.Size(51, 20);
            this.graphToolStripMenuItem.Text = "Graph";
            // 
            // addNodeToolStripMenuItem
            // 
            this.addNodeToolStripMenuItem.Name = "addNodeToolStripMenuItem";
            this.addNodeToolStripMenuItem.Size = new System.Drawing.Size(231, 22);
            this.addNodeToolStripMenuItem.Text = "Add Job";
            this.addNodeToolStripMenuItem.Click += new System.EventHandler(this.addNodeToolStripMenuItem_Click);
            // 
            // removeNodeToolStripMenuItem
            // 
            this.removeNodeToolStripMenuItem.Name = "removeNodeToolStripMenuItem";
            this.removeNodeToolStripMenuItem.Size = new System.Drawing.Size(231, 22);
            this.removeNodeToolStripMenuItem.Text = "Remove Job";
            this.removeNodeToolStripMenuItem.Click += new System.EventHandler(this.removeNodeToolStripMenuItem_Click);
            // 
            // renameJobToolStripMenuItem
            // 
            this.renameJobToolStripMenuItem.Name = "renameJobToolStripMenuItem";
            this.renameJobToolStripMenuItem.Size = new System.Drawing.Size(231, 22);
            this.renameJobToolStripMenuItem.Text = "Rename Job";
            this.renameJobToolStripMenuItem.Click += new System.EventHandler(this.renameJobToolStripMenuItem_Click);
            // 
            // addEdgeToolStripMenuItem
            // 
            this.addEdgeToolStripMenuItem.Name = "addEdgeToolStripMenuItem";
            this.addEdgeToolStripMenuItem.Size = new System.Drawing.Size(231, 22);
            this.addEdgeToolStripMenuItem.Text = "Add Edge";
            this.addEdgeToolStripMenuItem.Click += new System.EventHandler(this.addEdgeToolStripMenuItem_Click);
            // 
            // removeEdgeToolStripMenuItem
            // 
            this.removeEdgeToolStripMenuItem.Enabled = false;
            this.removeEdgeToolStripMenuItem.Name = "removeEdgeToolStripMenuItem";
            this.removeEdgeToolStripMenuItem.Size = new System.Drawing.Size(231, 22);
            this.removeEdgeToolStripMenuItem.Text = "Remove Edge - only on graph";
            this.removeEdgeToolStripMenuItem.Click += new System.EventHandler(this.removeEdgeToolStripMenuItem_Click);
            // 
            // newGraphToolStripMenuItem
            // 
            this.newGraphToolStripMenuItem.Name = "newGraphToolStripMenuItem";
            this.newGraphToolStripMenuItem.Size = new System.Drawing.Size(231, 22);
            this.newGraphToolStripMenuItem.Text = "New Graph";
            this.newGraphToolStripMenuItem.Click += new System.EventHandler(this.newGraphToolStripMenuItem_Click);
            // 
            // removeGraphToolStripMenuItem
            // 
            this.removeGraphToolStripMenuItem.Name = "removeGraphToolStripMenuItem";
            this.removeGraphToolStripMenuItem.Size = new System.Drawing.Size(231, 22);
            this.removeGraphToolStripMenuItem.Text = "Remove Graph";
            this.removeGraphToolStripMenuItem.Click += new System.EventHandler(this.removeGraphToolStripMenuItem_Click);
            // 
            // renameGraphToolStripMenuItem
            // 
            this.renameGraphToolStripMenuItem.Name = "renameGraphToolStripMenuItem";
            this.renameGraphToolStripMenuItem.Size = new System.Drawing.Size(231, 22);
            this.renameGraphToolStripMenuItem.Text = "Rename Graph";
            this.renameGraphToolStripMenuItem.Click += new System.EventHandler(this.renameGraphToolStripMenuItem_Click);
            // 
            // findGraphJobToolStripMenuItem
            // 
            this.findGraphJobToolStripMenuItem.Name = "findGraphJobToolStripMenuItem";
            this.findGraphJobToolStripMenuItem.ShortcutKeys = ((System.Windows.Forms.Keys)((System.Windows.Forms.Keys.Control | System.Windows.Forms.Keys.F)));
            this.findGraphJobToolStripMenuItem.Size = new System.Drawing.Size(231, 22);
            this.findGraphJobToolStripMenuItem.Text = "Find Graph/Job";
            this.findGraphJobToolStripMenuItem.Click += new System.EventHandler(this.findGraphJobToolStripMenuItem_Click);
            // 
            // displayToolStripMenuItem
            // 
            this.displayToolStripMenuItem.DropDownItems.AddRange(new System.Windows.Forms.ToolStripItem[] {
            this.higherGraphToolStripMenuItem,
            this.lowerGraphToolStripMenuItem,
            this.widerGraphToolStripMenuItem,
            this.narrowerGraphToolStripMenuItem,
            this.smallDisplayToolStripMenuItem});
            this.displayToolStripMenuItem.Name = "displayToolStripMenuItem";
            this.displayToolStripMenuItem.Size = new System.Drawing.Size(57, 20);
            this.displayToolStripMenuItem.Text = "Display";
            // 
            // higherGraphToolStripMenuItem
            // 
            this.higherGraphToolStripMenuItem.Name = "higherGraphToolStripMenuItem";
            this.higherGraphToolStripMenuItem.ShortcutKeys = ((System.Windows.Forms.Keys)((System.Windows.Forms.Keys.Control | System.Windows.Forms.Keys.H)));
            this.higherGraphToolStripMenuItem.Size = new System.Drawing.Size(201, 22);
            this.higherGraphToolStripMenuItem.Text = "Higher Graph";
            this.higherGraphToolStripMenuItem.Click += new System.EventHandler(this.higherGraphToolStripMenuItem_Click);
            // 
            // lowerGraphToolStripMenuItem
            // 
            this.lowerGraphToolStripMenuItem.Name = "lowerGraphToolStripMenuItem";
            this.lowerGraphToolStripMenuItem.ShortcutKeys = ((System.Windows.Forms.Keys)((System.Windows.Forms.Keys.Control | System.Windows.Forms.Keys.L)));
            this.lowerGraphToolStripMenuItem.Size = new System.Drawing.Size(201, 22);
            this.lowerGraphToolStripMenuItem.Text = "Lower Graph";
            this.lowerGraphToolStripMenuItem.Click += new System.EventHandler(this.lowerGraphToolStripMenuItem_Click);
            // 
            // widerGraphToolStripMenuItem
            // 
            this.widerGraphToolStripMenuItem.Name = "widerGraphToolStripMenuItem";
            this.widerGraphToolStripMenuItem.ShortcutKeys = ((System.Windows.Forms.Keys)((System.Windows.Forms.Keys.Control | System.Windows.Forms.Keys.W)));
            this.widerGraphToolStripMenuItem.Size = new System.Drawing.Size(201, 22);
            this.widerGraphToolStripMenuItem.Text = "Wider Graph";
            this.widerGraphToolStripMenuItem.Click += new System.EventHandler(this.widerGraphToolStripMenuItem_Click);
            // 
            // narrowerGraphToolStripMenuItem
            // 
            this.narrowerGraphToolStripMenuItem.Name = "narrowerGraphToolStripMenuItem";
            this.narrowerGraphToolStripMenuItem.ShortcutKeys = ((System.Windows.Forms.Keys)((System.Windows.Forms.Keys.Control | System.Windows.Forms.Keys.N)));
            this.narrowerGraphToolStripMenuItem.Size = new System.Drawing.Size(201, 22);
            this.narrowerGraphToolStripMenuItem.Text = "Narrower Graph";
            this.narrowerGraphToolStripMenuItem.Click += new System.EventHandler(this.narrowerGraphToolStripMenuItem_Click);
            // 
            // smallDisplayToolStripMenuItem
            // 
            this.smallDisplayToolStripMenuItem.Name = "smallDisplayToolStripMenuItem";
            this.smallDisplayToolStripMenuItem.Size = new System.Drawing.Size(201, 22);
            this.smallDisplayToolStripMenuItem.Text = "Small Display";
            this.smallDisplayToolStripMenuItem.Click += new System.EventHandler(this.smallDisplayToolStripMenuItem_Click);
            // 
            // listBoxGraphs
            // 
            this.listBoxGraphs.Anchor = ((System.Windows.Forms.AnchorStyles)(((System.Windows.Forms.AnchorStyles.Top | System.Windows.Forms.AnchorStyles.Bottom)
                        | System.Windows.Forms.AnchorStyles.Left)));
            this.listBoxGraphs.FormattingEnabled = true;
            this.listBoxGraphs.Location = new System.Drawing.Point(12, 53);
            this.listBoxGraphs.Name = "listBoxGraphs";
            this.listBoxGraphs.Size = new System.Drawing.Size(251, 641);
            this.listBoxGraphs.TabIndex = 2;
            this.listBoxGraphs.SelectedIndexChanged += new System.EventHandler(this.listBoxGraphs_SelectedIndexChanged);
            // 
            // buttonClearSearchResults
            // 
            this.buttonClearSearchResults.Enabled = false;
            this.buttonClearSearchResults.Location = new System.Drawing.Point(13, 28);
            this.buttonClearSearchResults.Name = "buttonClearSearchResults";
            this.buttonClearSearchResults.Size = new System.Drawing.Size(250, 23);
            this.buttonClearSearchResults.TabIndex = 3;
            this.buttonClearSearchResults.Text = "Clear Find results";
            this.buttonClearSearchResults.UseVisualStyleBackColor = true;
            this.buttonClearSearchResults.Click += new System.EventHandler(this.buttonClearSearchResults_Click);
            // 
            // FormMain
            // 
            this.AutoScaleDimensions = new System.Drawing.SizeF(6F, 13F);
            this.AutoScaleMode = System.Windows.Forms.AutoScaleMode.Font;
            this.ClientSize = new System.Drawing.Size(1184, 699);
            this.Controls.Add(this.buttonClearSearchResults);
            this.Controls.Add(this.listBoxGraphs);
            this.Controls.Add(this.gViewer);
            this.Controls.Add(this.menuStripMain);
            this.Icon = ((System.Drawing.Icon)(resources.GetObject("$this.Icon")));
            this.MainMenuStrip = this.menuStripMain;
            this.Name = "FormMain";
            this.Text = "MS Graph Editor";
            this.menuStripMain.ResumeLayout(false);
            this.menuStripMain.PerformLayout();
            this.ResumeLayout(false);
            this.PerformLayout();

        }

        #endregion

        private Microsoft.Msagl.GraphViewerGdi.GViewer gViewer;
        private System.Windows.Forms.MenuStrip menuStripMain;
        private System.Windows.Forms.ToolStripMenuItem fileToolStripMenuItem;
        private System.Windows.Forms.ToolStripMenuItem openToolStripMenuItem;
        private System.Windows.Forms.ToolStripMenuItem saveToolStripMenuItem;
        private System.Windows.Forms.ToolStripMenuItem exitToolStripMenuItem;
        private System.Windows.Forms.ListBox listBoxGraphs;
        private System.Windows.Forms.ToolStripMenuItem graphToolStripMenuItem;
        private System.Windows.Forms.ToolStripMenuItem addNodeToolStripMenuItem;
        private System.Windows.Forms.ToolStripMenuItem removeNodeToolStripMenuItem;
        private System.Windows.Forms.ToolStripMenuItem addEdgeToolStripMenuItem;
        private System.Windows.Forms.ToolStripMenuItem newGraphToolStripMenuItem;
        private System.Windows.Forms.ToolStripMenuItem removeGraphToolStripMenuItem;
        private System.Windows.Forms.ToolStripMenuItem openCurrentViewToolStripMenuItem;
        private System.Windows.Forms.ToolStripMenuItem generateCodeToolStripMenuItem;
        private System.Windows.Forms.ToolStripMenuItem removeEdgeToolStripMenuItem;
        private System.Windows.Forms.ToolStripMenuItem renameJobToolStripMenuItem;
        private System.Windows.Forms.ToolStripMenuItem renameGraphToolStripMenuItem;
        private System.Windows.Forms.ToolStripMenuItem findGraphJobToolStripMenuItem;
        private System.Windows.Forms.Button buttonClearSearchResults;
        private System.Windows.Forms.ToolStripMenuItem displayToolStripMenuItem;
        private System.Windows.Forms.ToolStripMenuItem higherGraphToolStripMenuItem;
        private System.Windows.Forms.ToolStripMenuItem lowerGraphToolStripMenuItem;
        private System.Windows.Forms.ToolStripMenuItem widerGraphToolStripMenuItem;
        private System.Windows.Forms.ToolStripMenuItem narrowerGraphToolStripMenuItem;
        private System.Windows.Forms.ToolStripMenuItem smallDisplayToolStripMenuItem;
        private System.Windows.Forms.ToolStripMenuItem checkOutCurrentToolStripMenuItem;
    }
}

