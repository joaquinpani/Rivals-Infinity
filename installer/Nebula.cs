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
 OrbitButton shortcut;
 Button back,repair;
 bool flying,changing;

 Point drag;
 int lastFrame=-1;
 double Seconds {get{return time.Elapsed.TotalSeconds;}}
 void SetupSurface(){
  DoubleBuffered=true;Opacity=0;ClientSize=new Size(654,654);
  BackColor=Color.FromArgb(8,6,20);StartPosition=FormStartPosition.CenterScreen;
  FormBorderStyle=FormBorderStyle.None;AutoScaleMode=AutoScaleMode.None;
  mint=Color.FromArgb(205,183,255);surface=Color.FromArgb(37,26,65);
  MinimizeBox=false;MaximizeBox=false;ControlBox=false;
  foreach(var p in new[]{startPage,pathsPage}){
   p.BackColor=BackColor;p.Visible=false;Controls.Add(p);
  }
  startPage.SetBounds(77,326,500,174);
  var full=Btn("Full installation",8,4,236,53,mint);
  var lite=Btn("Lite installation",256,4,236,53,surface);
  var first=Txt("Without the Workshop mod",0,63,250,28,13,muted,false);
  var second=Txt("Already have the Infinity Workshop mod",250,63,250,28,12,muted,false);
  var language=Btn("Language   /   Default   ⇄",119,112,262,42,surface);
  bool english=false;
  language.Click+=(s,e)=>{
   english=!english;
   language.Text=english?"Language   /   English   ⇄":"Language   /   Default   ⇄";
  };
  first.TextAlign=second.TextAlign=ContentAlignment.MiddleCenter;
  startPage.Controls.AddRange(new Control[]{full,lite,first,second,language});
  full.Click+=async(s,e)=>await Routes(false);
  lite.Click+=async(s,e)=>await Routes(true);
  pathsPage.SetBounds(78,165,498,366);
  back=Btn("‹  Back",16,0,96,34,surface);
  back.Click+=async(s,e)=>{if(!busy&&!changing)await Swap(false);};
  refresh=Btn("Auto-detect",336,0,146,34,surface);
  orig=Txt("",18,71,348,25,14,Color.White,false);
  dest=Txt("",18,132,348,25,14,Color.White,false);
  prior=Txt("",18,193,348,25,14,Color.White,false);
  chooseBase=Btn("Browse",378,56,104,36,surface);
  chooseDest=Btn("Browse",378,117,104,36,surface);
  chooseOld=Btn("Browse",378,178,104,36,surface);
  oldLabel=Txt("INFINITY WORKSHOP MOD",18,171,280,21,12,mint,true);
  steam=Txt("",18,224,252,24,14,muted,false);
  state=Txt("",270,224,212,24,14,mint,false);state.TextAlign=ContentAlignment.MiddleRight;
  primary=Btn("Install Infinity",96,270,306,51,mint);
  homeRemove=Btn("Uninstall",273,164,160,36,surface);
  startPage.Controls.Add(homeRemove);
  remove=Btn("Uninstall",272,273,144,35,surface);
  pathsPage.Controls.Add(remove);
  remove.Hide();
  ((OrbitButton)homeRemove).Removal=((OrbitButton)remove).Removal=true;
  repair=Btn("Restore shortcut",82,328,178,35,surface);
  repair.Visible=false;
  shortcut=(OrbitButton)Btn("✓   Desktop shortcut",157,331,184,34,surface);
  shortcut.Checked=true;
  shortcut.Click+=(s,e)=>{
   shortcut.Checked=!shortcut.Checked;
   shortcut.Text=shortcut.Checked?"✓   Desktop shortcut":"○   Desktop shortcut";
   shortcut.Invalidate();
  };
  pathsPage.Controls.AddRange(new Control[]{back,refresh,orig,dest,prior,chooseBase,chooseDest,chooseOld,steam,state,primary,repair,shortcut,oldLabel,
   Txt("RIVALS OF AETHER",18,49,280,21,12,mint,true),Txt("INSTALL TO",18,110,280,21,12,mint,true)});
  MouseDown+=(s,e)=>drag=e.Location;
  MouseMove+=(s,e)=>{if(e.Button==MouseButtons.Left)Location=new Point(Left+e.X-drag.X,Top+e.Y-drag.Y);};
  clock.Tick+=(s,e)=>Invalidate();
  FormClosed+=(s,e)=>{clock.Dispose();portal.Dispose();logo.Dispose();};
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
 float launch,gathering=-1;
 struct Grain {public float x,y,angle,radius,delay; public int tone;}
 Grain[] grains;
 void Gather(Graphics g){
  if(gathering<0||gathering>=1)return;
  if(grains==null){
   var list=new System.Collections.Generic.List<Grain>();
   var rnd=new Random(301);
   using(var map=new Bitmap(logo,504,504*logo.Height/logo.Width)){
    for(int y=1;y<map.Height;y+=4)for(int x=1;x<504;x+=4){
     Color c=map.GetPixel(x,y);
     if(c.A<110)continue;
     list.Add(new Grain{x=x-252,y=y-map.Height/2,angle=(float)(rnd.NextDouble()*6.283),
      radius=70+rnd.Next(295),delay=(float)rnd.NextDouble()*.26f,
      tone=c.R>c.B?2:c.B>c.R+30?1:0});
    }
   }
   grains=list.ToArray();
  }
  int opacity=(int)(225*Math.Min(1,(1-gathering)*8));
  using(var white=new SolidBrush(Color.FromArgb(opacity,240,234,255)))
  using(var purple=new SolidBrush(Color.FromArgb(opacity,161,127,255)))
  using(var gold=new SolidBrush(Color.FromArgb(opacity,255,199,106))){
   foreach(var star in grains){
    float t=Math.Min(1,Math.Max(0,(gathering-star.delay)*1.55f));
    t=t*t*(3-2*t);
    float r=(1-t)*star.radius;
    double a=star.angle+t*1.65;
    float x=327+t*star.x+r*(float)Math.Cos(a),y=327+t*star.y+r*(float)Math.Sin(a);
    float size=1+1.9f*t;
    g.FillRectangle(star.tone==2?gold:star.tone==1?purple:white,x,y,size,size);
   }
  }
 }
 static void Flare(Graphics g,float x,float y,float power){
  if(power<.005f)return;
  var state=g.Save();g.TranslateTransform(x,y);
  for(int i=0;i<3;i++){
   float w=(i==0?235:i==1?63:14)*power,h=(i==0?6:i==1?63:14)*power;
   using(var p=new GraphicsPath()){
    p.AddEllipse(-w,-h,2*w,2*h);
    using(var b=new PathGradientBrush(p)){
     b.CenterColor=Color.FromArgb((int)(power*245),i==1?151:255,i==1?95:239,255);
     b.SurroundColors=new[]{Color.FromArgb(0,105,71,255)};
     g.FillPath(b,p);
    }
   }
  }
  g.Restore(state);
 }
 async Task OpenPortal(){
  changing=true;diskAlpha=0;gathering=0;clock.Start();Cue("void");
  Clip(1);
  await Animate(1850,t=>{Opacity=Math.Min(1,5*t);gathering=t;logoAlpha=Math.Max(0,(t-.80f)*5);});
  gathering=-1;logoAlpha=1;
  await Task.Delay(850);
  await Animate(780,t=>logoAlpha=1-t);
  diskScale=1;diskY=184;
  await Animate(700,t=>{diskAlpha=t;titleAlpha=t;});
  if(!IsDisposed&&!Owned())await FadePage(startPage,true,420);
  changing=false;
 }
 async Task Swap(bool forward){

  changing=true;
  if(startPage.Visible||pathsPage.Visible)await FadePage(forward?startPage:pathsPage,false,310);
  await Animate(620,t=>{
   float f=forward?t:1-t;
   diskScale=1-.54f*f;diskY=184-85*f;titleAlpha=1-f;
  });
  if(IsDisposed)return;
  if(forward){RestoreRoutes();UpdateUI();}
  await FadePage(forward?pathsPage:startPage,true,380);
  changing=false;
 }
 async Task Routes(bool useLite){
  if(changing||busy)return;
  light=useLite;
  await Swap(true);
  if(IsDisposed)return;
  if(source.Length==0||(light&&previous.Length==0))await Detect();else await Run(false);
 }
 void RestoreRoutes(){
  flying=false;diskScale=.46f;diskY=99;diskAlpha=1;flight.Reset();pathsPage.Show();
  prior.Visible=chooseOld.Visible=oldLabel.Visible=light;
  shortcut.Visible=!Owned();back.Visible=!Owned();
  int offset=light?0:52;
  state.Top=steam.Top=224-offset;primary.Top=270-offset;shortcut.Top=repair.Top=remove.Top=325-offset;
 }
 async Task BeginFlight(){
  changing=true;
  Music(0);Cue("galaxy");
  await FadePage(pathsPage,false,460);
  Cue("flight");flight.Restart();
  await Animate(710,t=>{diskY=99+228*t;diskScale=.46f+.77f*t;MenuMusic(Ambience*(1-t));Music((Ambience+.17)*t);});
  StopTrack("void");
  await Animate(1120,t=>{diskScale=1.23f+9*t*t*t;diskAlpha=1-t*t;launch=t;});
  flying=true;changing=false;launch=0;
 }
 async Task FinishFlight(){
  int wait=5000-(int)flight.ElapsedMilliseconds;
  if(wait>0)await Task.Delay(wait);
  await Animate(870,t=>{Clip(1-t);Opacity=Math.Min(1,(1-t)*4);Music((Ambience+.17)*(1-t));});
 }
 static void Caption(Graphics g,string text,float y,float size,Color ink){
  using(var font=new Font("Segoe UI",size,FontStyle.Bold,GraphicsUnit.Pixel))
  using(var brush=new SolidBrush(ink))
  using(var fmt=new StringFormat{Alignment=StringAlignment.Center,LineAlignment=StringAlignment.Center})
   g.DrawString(text,font,brush,327,y,fmt);
 }
 protected override void OnPaint(PaintEventArgs e){
  base.OnPaint(e);var g=e.Graphics;g.SmoothingMode=SmoothingMode.AntiAlias;
  if(flying||launch>0){
   double t=Math.Max(0,flight.Elapsed.TotalSeconds-.71);
   Tunnel(g,t);
   if(flying)return;
   using(var veil=new SolidBrush(Color.FromArgb((int)(255*(1-launch)),BackColor)))g.FillRectangle(veil,ClientRectangle);
  }
  var rng=new Random(51);
  for(int i=0;i<370;i++){
   double a=rng.NextDouble()*6.283+Seconds*.035,r=220+106*rng.NextDouble();
   float x=327+(float)(r*Math.Cos(a)),y=327+(float)(r*Math.Sin(a));
   using(var brush=new SolidBrush(Color.FromArgb(115+(int)(97*Math.Sin(i+Seconds*2)),183,146,255)))g.FillEllipse(brush,x,y,i%9==0?3:1.4f,1.5f);
  }
  int frame=(int)(Seconds*25)%64;
  if(frame!=lastFrame){portal.SelectActiveFrame(FrameDimension.Time,frame);lastFrame=frame;}
  int w=(int)(488*diskScale),h=(int)(284*diskScale);
  FadeImage(g,portal,new Rectangle(327-w/2,(int)diskY-h/2,w,h),diskAlpha);
  if(launch>0)Flare(g,327,327,(float)Math.Sin(launch*Math.PI));
  Gather(g);
  int lh=504*logo.Height/logo.Width;
  FadeImage(g,logo,new Rectangle(75,327-lh/2,504,lh),logoAlpha);
  if(gathering>.72f && gathering<1)Flare(g,327,324,(float)Math.Sin(Math.PI*(gathering-.72)/.28));
  if(titleAlpha>0)Caption(g,"O R B I T",287,23,Color.FromArgb((int)(255*titleAlpha),Color.White));
  if(layer!=null)FadeImage(g,layer,layerRect,layerAlpha);
  using(var pen=new Pen(Color.FromArgb(110,132,83,214),2))g.DrawEllipse(pen,2,2,650,650);
 }
 static int DotCount(double elapsed){
  return 1+(int)(Math.Max(0,elapsed-1.51)/.42)%3;
 }
 static void Tunnel(Graphics g,double t){
  double speed=Math.Min(1,t/1.05),distance=t<1.05?t*t/2.1:t-.525;
  double burst=Math.Exp(-Math.Pow((t-1.18)/.54,2));
  double beat=.5+.5*Math.Cos(2*Math.PI*(t-1.18)/1.2);
  var rng=new Random(782);
  g.TranslateTransform(327+24*(float)(Math.Sin(t*1.38)*speed),327+13*(float)(Math.Sin(t*2.1)*speed));
  using(var pool=new GraphicsPath()){
   pool.AddEllipse(-385,-385,770,770);
   using(var glow=new PathGradientBrush(pool)){
    glow.CenterColor=Color.FromArgb((int)(67+100*burst+16*beat),(int)(28+81*burst),(int)(137+90*burst));glow.SurroundColors=new[]{Color.FromArgb(7,4,21)};
    g.FillEllipse(glow,-385,-385,770,770);
   }
  }
  Color[] palette={Color.FromArgb(139,94,255),Color.FromArgb(113,198,255),Color.FromArgb(255,205,158),Color.White};
  for(int i=0;i<960;i++){
   double z=1-(rng.NextDouble()+distance*(.61+.018*(i%9)))%1;
   double a=i*2.39996+t*.18+z*.42;
   float r=(float)(18/(z+.052)),dx=(float)Math.Cos(a),dy=(float)Math.Sin(a);
   float length=(float)(r*(.04+speed*(.14+r*.0015+.74*burst)));
   using(var pen=new Pen(Color.FromArgb(Math.Min(248,(int)(r*1.6)),palette[i%4]),.6f+r/200))
    g.DrawLine(pen,r*dx,r*dy,(r+length)*dx,(r+length)*dy);
  }
  for(int i=0;i<7;i++){
   float radius=36+(float)((distance*152+43*i)%300);
   using(var p=new Pen(Color.FromArgb(62,165,125,255),1))
    for(int j=0;j<8;j++)g.DrawArc(p,-radius,-radius,2*radius,2*radius,j*45+(float)t*(18+i*4)*(i%2==0?1:-1),26);
  }
  Flare(g,0,0,(float)burst);
  // Keep the emblem in screen space while the starfield moves behind it.
  g.ResetTransform();
  g.TranslateTransform(327,327);
  const float scale=130;
  var points=new PointF[241];
  float reveal=(float)Math.Min(1,Math.Max(0,(t-.82)*1.65));
  for(int i=0;i<points.Length;i++){
   double a=Math.PI*i/120;
   points[i]=new PointF(scale*(float)Math.Cos(a),scale*.42f*(float)Math.Sin(2*a));
  }
  foreach(int width in new[]{30,16,8,3})
   using(var p=new Pen(width==3?Color.FromArgb((int)(255*reveal),Color.White):Color.FromArgb((int)(470*reveal/width),174,114,255),width)){
    p.LineJoin=LineJoin.Round;g.DrawLines(p,points);
   }
  g.ResetTransform();
  int alpha=(int)(255*Math.Min(1,Math.Max(0,(t-1.51)*1.8)));
  Caption(g,"ENTERING INFINITY",440,21,Color.FromArgb(alpha,255,249,255));
  using(var ink=new SolidBrush(Color.FromArgb(alpha,255,249,255)))
   for(int i=0;i<DotCount(t);i++)g.FillEllipse(ink,432+8*i,444,4,4);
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
 // Estimate the next free cell on the primary desktop. Explorer makes the final choice.
 static Point FreeCell(){
  Rectangle area=Screen.PrimaryScreen.WorkingArea;
  Size step=SystemInformation.IconSpacingSize;
  Point fallback=new Point(area.Left+step.Width/2,area.Top+step.Height/2);
  try{
   var hosts=AutomationElement.RootElement.FindAll(TreeScope.Children,new OrCondition(
    new PropertyCondition(AutomationElement.ClassNameProperty,"Progman"),
    new PropertyCondition(AutomationElement.ClassNameProperty,"WorkerW")));
   foreach(AutomationElement host in hosts){
    var view=host.FindFirst(TreeScope.Descendants,new PropertyCondition(AutomationElement.ClassNameProperty,"SysListView32"));
    if(view==null)continue;
    var items=view.FindAll(TreeScope.Children,new PropertyCondition(AutomationElement.ControlTypeProperty,ControlType.ListItem));
    var occupied=new System.Collections.Generic.List<Rectangle>();
    foreach(AutomationElement item in items){
     var b=item.Current.BoundingRectangle;
     if(!b.IsEmpty)occupied.Add(new Rectangle((int)b.Left,(int)b.Top,(int)b.Width,(int)b.Height));
    }
    for(int x=fallback.X;x<area.Right;x+=Math.Max(50,step.Width))
     for(int y=fallback.Y;y<area.Bottom;y+=Math.Max(50,step.Height))
      if(!occupied.Exists(r=>r.Contains(x,y)))return new Point(x,y);
   }
  }catch(Exception){}
  return fallback;
 }
 async Task Spark(Action create){
  var find=Task.Run(()=>FreeCell());
  var area=Screen.PrimaryScreen.WorkingArea;
  Point location=new Point(area.Left+48,area.Top+48);
  if(await Task.WhenAny(find,Task.Delay(850))==find)location=find.Result;
  using(var flash=new Form{ShowInTaskbar=false,StartPosition=FormStartPosition.Manual,FormBorderStyle=FormBorderStyle.None,BackColor=Color.Black,TransparencyKey=Color.Black,Size=new Size(194,194),TopMost=true,Opacity=0}){
   flash.Location=new Point(location.X-97,location.Y-97);
   float progress=0;
   flash.Paint+=(s,e)=>{
    var g=e.Graphics;g.SmoothingMode=SmoothingMode.AntiAlias;g.TranslateTransform(97,97);
    float r=10+84*progress;
    using(var path=new GraphicsPath()){
     path.AddEllipse(-r,-r,r*2,r*2);
     using(var halo=new PathGradientBrush(path)){
      halo.CenterColor=Color.White;halo.SurroundColors=new[]{Color.Black};
      halo.InterpolationColors=new ColorBlend{Colors=new[]{Color.Black,Color.FromArgb(67,24,150),Color.FromArgb(195,150,255),Color.White},Positions=new[]{0f,.45f,.78f,1f}};
      g.FillPath(halo,path);
     }
    }
    for(int i=0;i<27;i++){
     double a=i*2.4+progress;float d=r*(.6f+(i%6)*.08f);
     float x=(float)Math.Cos(a)*d,y=(float)Math.Sin(a)*d;
     g.DrawLine(Pens.Lavender,x*.78f,y*.78f,x,y);
    }
    if(create==null && progress>=.47f)g.DrawIcon(Icon,new Rectangle(-21,-21,42,42));
   };
   flash.Show(this);
   await Animate(570,t=>{progress=t*.47f;flash.Opacity=t;flash.Refresh();});
   Cue("ready");
   if(create!=null){
    create();
    var lookup=Task.Run(()=>{for(int i=0;i<8;i++){
     var p=DesktopIcon();if(p.HasValue)return p;
     System.Threading.Thread.Sleep(65);
    }return (Point?)null;});
    if(await Task.WhenAny(lookup,Task.Delay(760))==lookup&&lookup.Result.HasValue){
     Point result=lookup.Result.Value;flash.Location=new Point(result.X-97,result.Y-97);
    }
   }
   await Animate(1050,t=>{progress=.47f+t*.53f;flash.Opacity=1-t*t;flash.Refresh();});
  }
 }
 async Task CreateLink(string selected=null){
  string launcher=selected??exe;
  if(!File.Exists(launcher)){MessageBox.Show("Launcher missing.","Orbit");return;}
  string desktop=Environment.GetFolderPath(Environment.SpecialFolder.DesktopDirectory);
  string link=Path.Combine(desktop,"Rivals Infinity.lnk");

  try{

   if(IsDisposed)return;
   dynamic shell=Activator.CreateInstance(Type.GetTypeFromProgID("WScript.Shell"));
   dynamic item=shell.CreateShortcut(link);
   if(File.Exists(link)){
    string target=item.TargetPath;
    if(!String.Equals(target,launcher,StringComparison.OrdinalIgnoreCase) &&
       !String.Equals((string)item.Description,"Rivals Infinity",StringComparison.Ordinal)){
     link=Path.Combine(desktop,"Rivals Infinity (Orbit).lnk");
     item=shell.CreateShortcut(link);
     if(File.Exists(link)&&!String.Equals((string)item.TargetPath,launcher,StringComparison.OrdinalIgnoreCase))
      throw new IOException("A different shortcut already uses this name.");
    }else if(!String.Equals(target,launcher,StringComparison.OrdinalIgnoreCase)&&File.Exists(target)){
     if(MessageBox.Show("Point your existing shortcut at this installation?","Orbit",MessageBoxButtons.YesNo)!=DialogResult.Yes)return;
    }
   }
   item.Arguments="";
   item.TargetPath=launcher;item.WorkingDirectory=selected==null?game:Path.GetDirectoryName(launcher);item.IconLocation=launcher+",0";
   item.Description="Rivals Infinity";
   await Spark(()=>item.Save());
   if(!File.Exists(link)||!String.Equals((string)shell.CreateShortcut(link).TargetPath,launcher,StringComparison.OrdinalIgnoreCase))throw new IOException("Windows did not save the link.");

  }catch(Exception err){MessageBox.Show("Installed. Could not create shortcut. "+err.Message,"Orbit");}
 }
}
