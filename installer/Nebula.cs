using System.Windows.Automation;
using System;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Drawing.Imaging;
using System.Windows.Forms;
using System.Threading.Tasks;
using System.IO;
using System.Diagnostics;

partial class Orbit {
 readonly Timer clock=new Timer{Interval=25};
 readonly Stopwatch time=Stopwatch.StartNew(),flight=new Stopwatch();
 readonly Image portal=Image.FromStream(Data("portal"));
 readonly Panel startPage=new Panel(),pathsPage=new Panel();
 CheckBox shortcut;
 Button back,exit,small;
 bool flying,changing;
 float zoom=1;
 Point drag;
 int lastFrame=-1;
 double Seconds {get{return time.Elapsed.TotalSeconds;}}
 void SetupSurface(){
  DoubleBuffered=true;Opacity=0;ClientSize=new Size(654,654);
  BackColor=Color.FromArgb(8,6,20);StartPosition=FormStartPosition.CenterScreen;
  FormBorderStyle=FormBorderStyle.None;AutoScaleMode=AutoScaleMode.None;
  mint=Color.FromArgb(205,183,255);surface=Color.FromArgb(37,26,65);
  exit=Btn("×",342,20,35,30,surface);exit.Click+=(s,e)=>Close();
  small=Btn("–",277,20,35,30,surface);small.Click+=(s,e)=>WindowState=FormWindowState.Minimized;
  foreach(var p in new[]{startPage,pathsPage}){
   p.BackColor=BackColor;p.Visible=false;Controls.Add(p);
  }
  startPage.SetBounds(77,326,500,218);
  var full=Btn("Full installation",8,4,236,53,mint);
  var lite=Btn("Lite installation",256,4,236,53,surface);
  var first=Txt("No Steam mod or changing languages",0,63,250,28,13,muted,false);
  var second=Txt("Already have Infinity Lite",250,63,250,28,13,muted,false);
  var language=Btn("Language   /   Default   ▾",119,112,262,42,surface);
  var options=new ContextMenuStrip{ShowImageMargin=false,BackColor=surface,ForeColor=Color.White,Font=language.Font};
  language.Click+=(s,e)=>options.Show(language,0,language.Height);
  FormClosed+=(s,e)=>options.Dispose();
  var reason=Txt("New textures require Full installation.",60,155,380,30,14,mint,false);
  foreach(var label in new[]{first,second,reason})label.TextAlign=ContentAlignment.MiddleCenter;
  startPage.Controls.AddRange(new Control[]{full,lite,first,second,language,reason});
  reason.Visible=false;
  Action<bool> languageMode=change=>{
   language.Text=change?"Language   /   English   ▾":"Language   /   Default   ▾";
   lite.Visible=second.Visible=!change;reason.Visible=change;
   full.Left=change?132:8;first.Left=change?125:0;first.Visible=!change;
  };
  options.Items.Add("Default",null,(s,e)=>languageMode(false));
  options.Items.Add("English",null,(s,e)=>languageMode(true));
  language.ContextMenuStrip=options;
  full.Click+=async(s,e)=>await Routes(false);
  lite.Click+=async(s,e)=>await Routes(true);
  pathsPage.SetBounds(78,165,498,386);
  back=Btn("‹  Back",16,0,96,34,surface);
  back.Click+=async(s,e)=>{if(!busy&&!changing)await Swap(false);};
  refresh=Btn("Auto-detect",336,0,146,34,surface);
  orig=Txt("",18,71,348,25,14,Color.White,false);
  dest=Txt("",18,132,348,25,14,Color.White,false);
  prior=Txt("",18,193,348,25,14,Color.White,false);
  chooseBase=Btn("Browse",378,56,104,36,surface);
  chooseDest=Btn("Browse",378,117,104,36,surface);
  chooseOld=Btn("Browse",378,178,104,36,surface);
  oldLabel=Txt("INFINITY LITE",18,171,280,21,12,mint,true);
  steam=Txt("",18,224,252,24,14,muted,false);
  state=Txt("",270,224,212,24,14,mint,false);state.TextAlign=ContentAlignment.MiddleRight;
  primary=Btn("Install Infinity",96,270,306,51,mint);
  remove=Btn("Uninstall",174,333,150,35,surface);
  shortcut=new CheckBox{Text="Desktop shortcut",Checked=true,ForeColor=muted,Location=new Point(176,331),Size=new Size(170,31),Font=new Font("Segoe UI",10)};
  pathsPage.Controls.AddRange(new Control[]{back,refresh,orig,dest,prior,chooseBase,chooseDest,chooseOld,steam,state,primary,remove,shortcut,oldLabel,
   Txt("RIVALS OF AETHER",18,49,280,21,12,mint,true),Txt("INSTALL TO",18,110,280,21,12,mint,true)});
  MouseDown+=(s,e)=>drag=e.Location;
  MouseMove+=(s,e)=>{if(e.Button==MouseButtons.Left)Location=new Point(Left+e.X-drag.X,Top+e.Y-drag.Y);};
  clock.Tick+=(s,e)=>Invalidate();
  FormClosed+=(s,e)=>{clock.Dispose();portal.Dispose();};
  KeyPreview=true;KeyDown+=(s,e)=>{if(e.KeyCode==Keys.Escape&&!busy&&!changing){if(pathsPage.Visible&&!Owned())back.PerformClick();else Close();}};
 }
 Label oldLabel;
 void Clip(float amount){

  using(var path=new GraphicsPath()){
   float r=Math.Max(1,327*amount);
   path.AddEllipse(327-r,327-r,2*r,2*r);Region=new Region(path);
  }
 }
 async Task Animate(int ms,Action<float> draw){
  var watch=Stopwatch.StartNew();
  while(!IsDisposed){
   float t=Math.Min(1,(float)watch.Elapsed.TotalMilliseconds/ms);
   draw(t*t*(3-2*t));Invalidate();
   if(t>=1)return;
   await Task.Delay(15);
  }
 }
 async Task OpenPortal(){
  changing=true;clock.Start();
  await Animate(750,t=>{Clip(t);Opacity=Math.Min(1,t*3);});
  if(IsDisposed)return;
  startPage.Visible=!Owned();changing=false;
 }
 async Task Swap(bool forward){
  changing=true;startPage.Hide();pathsPage.Hide();
  await Animate(530,t=>zoom=1+2.3f*(float)Math.Sin(Math.PI*t));
  if(IsDisposed)return;
  startPage.Visible=!forward;pathsPage.Visible=forward;changing=false;
 }
 async Task Routes(bool useLite){
  if(changing||busy)return;
  light=useLite;
  await Swap(true);
  if(IsDisposed)return;
  RestoreRoutes();await Run(false);
 }
 void RestoreRoutes(){
  flying=false;zoom=1;flight.Reset();pathsPage.Show();small.Show();exit.Show();
  prior.Visible=chooseOld.Visible=oldLabel.Visible=light;
  shortcut.Visible=!Owned();back.Visible=!Owned();
  int offset=light?0:52;
  state.Top=steam.Top=224-offset;primary.Top=270-offset;shortcut.Top=remove.Top=331-offset;
 }
 void BeginFlight(){
  flying=true;pathsPage.Hide();small.Hide();exit.Hide();flight.Restart();
 }
 async Task FinishFlight(){
  int wait=3000-(int)flight.ElapsedMilliseconds;
  if(wait>0)await Task.Delay(wait);
  await Animate(870,t=>{Clip(1-t);Opacity=Math.Min(1,(1-t)*4);});
 }
 static void Caption(Graphics g,string text,float y,float size,Color ink){
  using(var font=new Font("Segoe UI",size,FontStyle.Bold,GraphicsUnit.Pixel))
  using(var brush=new SolidBrush(ink))
  using(var fmt=new StringFormat{Alignment=StringAlignment.Center,LineAlignment=StringAlignment.Center})
   g.DrawString(text,font,brush,327,y,fmt);
 }
 protected override void OnPaint(PaintEventArgs e){
  base.OnPaint(e);var g=e.Graphics;g.SmoothingMode=SmoothingMode.AntiAlias;
  if(flying){Tunnel(g,flight.Elapsed.TotalSeconds);return;}
  var rng=new Random(51);
  for(int i=0;i<370;i++){
   double a=rng.NextDouble()*6.283+Seconds*.035,r=220+106*rng.NextDouble();
   float x=327+(float)(r*Math.Cos(a)),y=327+(float)(r*Math.Sin(a));
   using(var brush=new SolidBrush(Color.FromArgb(115+(int)(97*Math.Sin(i+Seconds*2)),183,146,255)))g.FillEllipse(brush,x,y,i%9==0?3:1.4f,1.5f);
  }
  int frame=(int)(Seconds*25)%64;
  if(frame!=lastFrame){portal.SelectActiveFrame(FrameDimension.Time,frame);lastFrame=frame;}
  float k=pathsPage.Visible?.40f:changing?zoom:1;
  float y0=pathsPage.Visible?104:changing?327:184;
  g.DrawImage(portal,327-244*k,y0-142*k,488*k,284*k);
  if(startPage.Visible)Caption(g,"O R B I T",287,23,Color.White);
  using(var pen=new Pen(Color.FromArgb(110,132,83,214),2))g.DrawEllipse(pen,2,2,650,650);
 }
 static void Tunnel(Graphics g,double t){
  double speed=Math.Min(1,t/1.4),distance=t<1.4?t*t/2.8:t-.7;
  var rng=new Random(782);
  g.TranslateTransform(327,327);
  using(var pool=new GraphicsPath()){
   pool.AddEllipse(-326,-326,652,652);
   using(var glow=new PathGradientBrush(pool)){
    glow.CenterColor=Color.FromArgb(87,35,154);glow.SurroundColors=new[]{Color.FromArgb(7,4,21)};
    g.FillEllipse(glow,-326,-326,652,652);
   }
  }
  Color[] palette={Color.FromArgb(139,94,255),Color.FromArgb(113,198,255),Color.FromArgb(255,205,158),Color.White};
  for(int i=0;i<690;i++){
   double z=1-(rng.NextDouble()+distance*(.61+.018*(i%9)))%1;
   double a=i*2.39996+t*.16+z*.16;
   float r=(float)(18/(z+.052)),dx=(float)Math.Cos(a),dy=(float)Math.Sin(a);
   float length=(float)(r*(.035+speed*(.13+r*.0016)));
   using(var pen=new Pen(Color.FromArgb(Math.Min(248,(int)(r*1.6)),palette[i%4]),.6f+r/200))
    g.DrawLine(pen,r*dx,r*dy,(r+length)*dx,(r+length)*dy);
  }
  for(int i=0;i<7;i++){
   float radius=36+(float)((distance*152+43*i)%300);
   using(var p=new Pen(Color.FromArgb(62,165,125,255),1))
    for(int j=0;j<8;j++)g.DrawArc(p,-radius,-radius,2*radius,2*radius,j*45+(float)t*(18+i*4)*(i%2==0?1:-1),26);
  }
  // Project successive infinity outlines past the viewer.
  for(int lane=0;lane<3;lane++){
   double depth=(distance*.7+lane/3.0)%1;
   float width=(float)(74/(1.05-depth));
   var trail=new PointF[121];
   for(int j=0;j<=120;j++){
    double a=Math.PI*j/60;
    trail[j]=new PointF(width*(float)Math.Cos(a),width*.43f*(float)Math.Sin(2*a)-13);
   }
   using(var pen=new Pen(Color.FromArgb((int)(65*Math.Sin(depth*Math.PI)),166,109,255),width/100))g.DrawLines(pen,trail);
  }
  var points=new PointF[241];
  float scale=(float)(117+9*Math.Sin(t*2)+Math.Max(0,1-t)*280);
  for(int i=0;i<points.Length;i++){
   double a=Math.PI*i/120;
   points[i]=new PointF(scale*(float)Math.Cos(a),scale*.42f*(float)Math.Sin(2*a)-13);
  }
  foreach(int width in new[]{30,16,8,3})
   using(var p=new Pen(width==3?Color.White:Color.FromArgb(470/width,174,114,255),width)){p.LineJoin=LineJoin.Round;g.DrawLines(p,points);}
  for(int i=0;i<72;i++){
   var pt=points[(int)((i*240/72+t*60)%240)];
   g.FillEllipse(i%3==0?Brushes.Gold:Brushes.White,pt.X-2,pt.Y-2,4,4);
  }
  g.ResetTransform();
  int alpha=(int)(255*Math.Min(1,Math.Max(0,(t-.6)*1.9)));
  Caption(g,"ENTERING TO THE INFINITY",419,21,Color.FromArgb(alpha,255,249,255));
 }
 // Only query the Windows desktop for the shortcut just created.
 static Point? DesktopIcon(){
  try{
   var desktop=System.Windows.Automation.AutomationElement.RootElement;
   var hosts=desktop.FindAll(TreeScope.Children,new OrCondition(
    new PropertyCondition(AutomationElement.ClassNameProperty,"Progman"),
    new PropertyCondition(AutomationElement.ClassNameProperty,"WorkerW")));
   foreach(AutomationElement host in hosts){
    var view=host.FindFirst(TreeScope.Descendants,new PropertyCondition(AutomationElement.ClassNameProperty,"SysListView32"));
    if(view==null)continue;
    var icon=view.FindFirst(TreeScope.Children,new OrCondition(
     new PropertyCondition(AutomationElement.NameProperty,"Rivals Infinity"),
     new PropertyCondition(AutomationElement.NameProperty,"Rivals Infinity.lnk")));
    if(icon==null)continue;
    var box=icon.Current.BoundingRectangle;
    if(!box.IsEmpty && !icon.Current.IsOffscreen)
     return new Point((int)(box.Left+box.Width/2),(int)(box.Top+box.Height*.38));
   }
  }catch(Exception){ /* Windows may hide desktop icons. */ }
  return null;
 }
 async Task CreateLink(){
  string desktop=Environment.GetFolderPath(Environment.SpecialFolder.DesktopDirectory);
  string link=Path.Combine(desktop,"Rivals Infinity.lnk");
  if(File.Exists(link))return;
  try{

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
       if(n==10){
        item.Save();
        var start=flash.Location;
        var lookup=Task.Run(()=>{for(int attempt=0;attempt<6;attempt++){
         var found=DesktopIcon();if(found.HasValue)return found;
         System.Threading.Thread.Sleep(90);
        }return (Point?)null;});
        if(await Task.WhenAny(lookup,Task.Delay(850))==lookup && lookup.Result.HasValue){
         Point target=lookup.Result.Value;
         await Animate(435,t=>{
          flash.Location=new Point((int)(start.X+t*(target.X-75-start.X)),(int)(start.Y+t*(target.Y-75-start.Y)));
          flash.Opacity=.88-.54*Math.Sin(t*Math.PI);
         });
        }
       }
       await Task.Delay(22);
      }
     }
    }
   }
   if(!File.Exists(link))throw new IOException("Windows did not save the link.");

  }catch(Exception err){MessageBox.Show("Installed. Could not create shortcut. "+err.Message,"Orbit");}
 }
}
