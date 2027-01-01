using System;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Windows.Forms;
using System.Threading.Tasks;
using System.IO;
using System.Diagnostics;

partial class Orbit {
 CheckBox shortcut;
 Timer clock=new Timer{Interval=32};
 double phase;
 bool transition=true, choosing;
 async Task ChooseMode(){
  choosing=true;
  var done=new TaskCompletionSource<bool>();
  var list=new System.Collections.Generic.List<Control>();
  foreach(Control c in Controls)if(c.Visible){list.Add(c);c.Hide();}
  int x=Width/2,y=Height/2;
  using(var p=new GraphicsPath()){
   p.AddEllipse(x-245,y-245,490,490);
   Region=new Region(p);
  }
  var name=Txt("O R B I T    /    2.0",x-120,y-25,240,38,22,Color.White,true);
  name.TextAlign=ContentAlignment.MiddleCenter;
  var lang=new ComboBox{DropDownStyle=ComboBoxStyle.DropDownList,Location=new Point(x-90,y+23),Size=new Size(180,30),AccessibleName="Installation language",Font=new Font("Segoe UI",11)};
  lang.Items.Add("English");lang.SelectedIndex=0;Controls.Add(lang);
  var a=Btn("Full install",x-164,y+74,158,46,mint);
  var b=Btn("Light install",x+6,y+74,158,46,surface);
  var quit=Btn("Close",x-54,y+145,108,32,surface);
  quit.Click+=(sender,args)=>Close();
  a.Click+=(sender,args)=>done.TrySetResult(false);
  b.Click+=(sender,args)=>done.TrySetResult(true);
  Invalidate();
  bool light=await done.Task;
  foreach(Control c in new Control[]{a,b,quit,lang,name})c.Dispose();
  choosing=false;ClipWindow(1);
  foreach(Control c in list)c.Show();
  lite.Checked=light;Invalidate();
 }

 Point drag;
 void SetupSurface(){
  DoubleBuffered=true;
  Opacity=0;
  shortcut=new CheckBox{Text="Create desktop shortcut",Checked=true,ForeColor=mint,Location=new Point(394,544),Size=new Size(250,27),Font=new Font("Segoe UI",10)};
  Controls.Add(shortcut);
  Btn("×",610,16,36,32,surface).Click+=(s,e)=>Close();
  Btn("–",568,16,36,32,surface).Click+=(s,e)=>WindowState=FormWindowState.Minimized;
  MouseDown+=(s,e)=>drag=e.Location;
  MouseMove+=(s,e)=>{if(e.Button==MouseButtons.Left&&!transition)Location=new Point(Left+e.X-drag.X,Top+e.Y-drag.Y);};
  clock.Tick+=(s,e)=>{phase+=0.025;if(choosing)Invalidate();else Invalidate(new Rectangle(12,0,270,207));};
  FormClosed+=(s,e)=>clock.Dispose();
  SizeChanged+=(s,e)=>{if(!transition&&!choosing)ClipWindow(1);};
 }
 void ClipWindow(double t){
  using(var p=new GraphicsPath()){
   if(t<1){
    float r=(float)Math.Max(1,Math.Min(188,t*440)+Math.Max(0,t-.7)*1000);
    p.AddEllipse(Width/2-r,Height/2-r,r*2,r*2);
   }else{
    p.AddArc(0,0,44,44,180,90);p.AddArc(Width-44,0,44,44,270,90);
    p.AddArc(Width-44,Height-44,44,44,0,90);p.AddArc(0,Height-44,44,44,90,90);p.CloseFigure();
   }
   Region=new Region(p);
  }
 }
 async Task Reveal(bool collapse){
  clock.Stop();
  transition=true;
  var visible=new System.Collections.Generic.List<Control>();
  foreach(Control c in Controls)if(c.Visible){visible.Add(c);c.Hide();}
  var watch=Stopwatch.StartNew();
  do{
   double t=Math.Min(1,watch.Elapsed.TotalMilliseconds/(collapse?740:1450));
   phase=t*4;double progress=collapse?1-t:t;
   ClipWindow(progress);Opacity=Math.Min(1,progress*5);Refresh();
   if(t>=1)break;
   await Task.Delay(16);
  }while(!IsDisposed);
  if(IsDisposed)return;
  transition=false;ClipWindow(1);
  foreach(Control c in visible)c.Show();
  Opacity=1;clock.Start();Invalidate();
 }
 protected override void OnPaint(PaintEventArgs e){
  base.OnPaint(e);
  var g=e.Graphics;
  g.SmoothingMode=SmoothingMode.AntiAlias;
  g.TranslateTransform(transition||choosing?Width/2:145,transition?Height/2:choosing?Height/2-122:103);
  float scale=transition?1.48f:.79f;
  g.ScaleTransform(scale,scale);
  var rand=new Random(407);
  for(int i=0;i<210;i++){
   double a=rand.NextDouble()*6.283+phase*(.24+rand.NextDouble());
   double r=50+rand.NextDouble()*(transition?175:78);
   float x=(float)(Math.Cos(a)*r),y=(float)(Math.Sin(a)*r);
   float size=i%11==0?2.2f:1.1f;
   using(var b=new SolidBrush(Color.FromArgb(80+(int)(74*(1+Math.Sin(phase*3+i))),195,145,255)))g.FillEllipse(b,x,y,size,size);
  }
  g.RotateTransform(-16);
  for(int i=32;i>=1;i--){
   using(var pen=new Pen(Color.FromArgb(7,153,50,255),i*1.4f))g.DrawEllipse(pen,-61,-61,122,122);
  }
  g.FillEllipse(Brushes.Black,-59,-59,118,118);
  for(int i=0;i<14;i++){
   using(var pen=new Pen(Color.FromArgb(75+i*12,144+i*8,60+i*13,255),1.6f))
    g.DrawArc(pen,-68+i,-68+i,136-i*2,136-i*2,(float)(phase*65+i*11),245);
  }
  for(int i=0;i<10;i++){
   using(var pen=new Pen(Color.FromArgb(75+i*17,171+i*9,75+i*17,255),1.3f))
    g.DrawArc(pen,-119+i*2,-20+i,238-i*4,40-i*2,-38,253);
  }
  g.RotateTransform(16);
  if(transition)using(var font=new Font("Segoe UI",13,FontStyle.Bold,GraphicsUnit.Pixel))
   using(var fmt=new StringFormat{Alignment=StringAlignment.Center,LineAlignment=StringAlignment.Center})
    g.DrawString("O R B I T",font,Brushes.White,0,0,fmt);
 }
 async Task CreateLink(){
  string desktop=Environment.GetFolderPath(Environment.SpecialFolder.DesktopDirectory);
  string link=Path.Combine(desktop,"Rivals Infinity.lnk");
  if(File.Exists(link))return;
  try{
   await Reveal(true);
   if(IsDisposed)return;
   dynamic shell=Activator.CreateInstance(Type.GetTypeFromProgID("WScript.Shell"));
   dynamic item=shell.CreateShortcut(link);
   item.TargetPath=exe;item.WorkingDirectory=game;item.IconLocation=exe+",0";
   item.Description="Rivals Infinity";
   using(var flash=new Form{StartPosition=FormStartPosition.CenterScreen,FormBorderStyle=FormBorderStyle.None,ShowInTaskbar=false,BackColor=Color.MediumPurple,Size=new Size(150,150),Opacity=0}){
    using(var path=new GraphicsPath()){
     path.AddEllipse(0,0,150,150);flash.Region=new Region(path);
     using(var halo=new PathGradientBrush(path)){
      halo.CenterColor=Color.White;halo.SurroundColors=new[]{Color.Indigo};
      flash.Paint+=(s,e)=>e.Graphics.FillEllipse(halo,0,0,150,150);
      flash.Show(this);
      for(int n=0;n<=20;n++){
       flash.Opacity=Math.Sin(n*Math.PI/20)*.88;
       if(n==10)item.Save();
       await Task.Delay(22);
      }
     }
    }
   }
   if(!File.Exists(link))throw new IOException("Windows did not save the link.");
   MessageBox.Show(this,"Rivals Infinity is ready on your desktop.","Orbit");
  }catch(Exception err){MessageBox.Show("Installed. Could not create shortcut. "+err.Message,"Orbit");}
 }
}
