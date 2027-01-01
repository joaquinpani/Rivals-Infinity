using System;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Drawing.Imaging;
using System.IO;
using System.Windows.Forms;
using System.Threading.Tasks;
using System.Text.RegularExpressions;

partial class Orbit {
 readonly Image logo=Image.FromStream(Data("logo"));
 float diskScale=1.76f,diskY=327,diskAlpha=1,logoAlpha,titleAlpha;
 Bitmap layer;
 Rectangle layerRect;
 float layerAlpha;
 static void FadeImage(Graphics g,Image image,Rectangle bounds,float alpha){
  if(alpha<=0)return;
  using(var attr=new ImageAttributes()){
   var m=new ColorMatrix();m.Matrix33=alpha;attr.SetColorMatrix(m);
   g.DrawImage(image,bounds,0,0,image.Width,image.Height,GraphicsUnit.Pixel,attr);
  }
 }
 async Task FadePage(Panel page,bool appear,int duration){
  if(IsDisposed)return;
  page.Visible=true;
  layer=new Bitmap(page.Width,page.Height);
  page.DrawToBitmap(layer,page.ClientRectangle);
  page.Hide();
  await Animate(duration,t=>{
   layerAlpha=appear?t:1-t;
   layerRect=page.Bounds;
   layerRect.Y+=(int)((1-layerAlpha)*(appear?27:-13));
  });
  layer.Dispose();layer=null;
  if(!IsDisposed)page.Visible=appear;
 }
 static GraphicsPath Pill(float x,float y,float w,float h){
  var path=new GraphicsPath();
  path.AddArc(x,y,h,h,90,180);path.AddArc(x+w-h,y,h,h,270,180);path.CloseFigure();
  return path;
 }
 class OrbitButton:Button {
  public bool Accent,Removal;
  public bool Checked;

  bool over,pressed;
  public OrbitButton(){DoubleBuffered=true;FlatStyle=FlatStyle.Flat;FlatAppearance.BorderSize=0;}
  protected override void OnSizeChanged(EventArgs e){
   base.OnSizeChanged(e);if(Height>0&&Width>=Height)using(var p=Pill(0,0,Width,Height))Region=new Region(p);
  }
  protected override void OnMouseEnter(EventArgs e){base.OnMouseEnter(e);over=true;Invalidate();}
  protected override void OnMouseLeave(EventArgs e){base.OnMouseLeave(e);over=pressed=false;Invalidate();}
  protected override void OnMouseDown(MouseEventArgs e){base.OnMouseDown(e);pressed=true;Invalidate();}
  protected override void OnMouseUp(MouseEventArgs e){base.OnMouseUp(e);pressed=false;Invalidate();}
  protected override void OnPaint(PaintEventArgs e){
   Graphics g=e.Graphics;g.SmoothingMode=SmoothingMode.AntiAlias;
   g.Clear(Parent.BackColor);
   using(var mask=Pill(0,0,Width,Height))g.SetClip(mask);
   var top=Accent?Color.FromArgb(230,205,255):Color.FromArgb(72,49,121);
   var end=Accent?Color.FromArgb(162,124,249):Color.FromArgb(28,18,60);
   if(Removal){top=Color.FromArgb(94,38,75);end=Color.FromArgb(46,19,49);}
   using(var bg=new LinearGradientBrush(ClientRectangle,top,end,72f))g.FillRectangle(bg,ClientRectangle);
   using(var line=new Pen(Color.FromArgb(23,255,255,255),1)){
    for(int i=0;i<9;i++)g.DrawBezier(line,-4,Height-i*2,Width*.36f,Height*.4f-i*2,Width*.64f,Height*1.5f-i*2,Width+5,Height*.2f-i*2);
   }
   var random=new Random(Width);
   using(var star=new SolidBrush(Color.FromArgb(125,255,248,255)))
    for(int i=0;i<Width/6;i++){int x=random.Next(Width),y=random.Next(Height);if(y<9||y>Height-10||x<21||x>Width-21)g.FillEllipse(star,x,y,1.6f,1.6f);}
   if(over||pressed)using(var tint=new SolidBrush(pressed?Color.FromArgb(48,0,0,0):Color.FromArgb(39,255,255,255)))g.FillRectangle(tint,ClientRectangle);
   using(var shape=Pill(1,1,Width-2,Height-2))
   using(var edge=new Pen(over||Focused?Color.White:Removal?Color.FromArgb(238,139,175):Color.FromArgb(145,208,179,255),1.3f))g.DrawPath(edge,shape);
   TextRenderer.DrawText(g,Text,Font,ClientRectangle,Enabled?(Accent?Color.FromArgb(26,10,54):Color.White):Color.Silver,TextFormatFlags.HorizontalCenter|TextFormatFlags.VerticalCenter);
  }
 }
 static string[] DetectFolders(){
  string root=Environment.GetEnvironmentVariable("INFINITY_STEAM")??(Microsoft.Win32.Registry.GetValue(@"HKEY_CURRENT_USER\Software\Valve\Steam","SteamPath",null) as string);
  if(String.IsNullOrEmpty(root))root=Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.ProgramFilesX86),"Steam");
  var libraries=new System.Collections.Generic.List<string>{root};
  var index=Path.Combine(root,"steamapps","libraryfolders.vdf");
  if(File.Exists(index))foreach(Match m in Regex.Matches(File.ReadAllText(index),"\"path\"\\s*\"([^\"]+)\""))libraries.Add(m.Groups[1].Value.Replace(@"\\",@"\"));
  string original="",stage="";
  foreach(string lib in libraries){
   var apps=Path.Combine(lib,"steamapps");
   var manifest=Path.Combine(apps,"appmanifest_383980.acf");
   string name="Rivals of Aether";
   if(File.Exists(manifest)){
    var match=Regex.Match(File.ReadAllText(manifest),"\"installdir\"\\s*\"([^\"]+)\"");
    if(match.Success&&Path.GetFileName(match.Groups[1].Value)==match.Groups[1].Value)name=match.Groups[1].Value;
   }
   var folder=Path.Combine(apps,"common",name);
   if(File.Exists(Path.Combine(folder,"RivalsofAether.exe"))&&File.Exists(Path.Combine(folder,"data.win")))original=Path.GetFullPath(folder);
   folder=Path.Combine(apps,"workshop","content","383980","3867554080");
   if(File.Exists(Path.Combine(folder,"config.ini")))stage=Path.GetFullPath(folder);
  }
  return new[]{original,stage};
 }
 async Task Detect(){
  if(busy||changing)return;
  busy=true;UpdateUI();state.Text="Searching Steam…";
  try{
   var folders=await Task.Run(()=>DetectFolders());
   if(folders[0]!="")source=folders[0];
   if(folders[1]!="")previous=folders[1];
   Paths();
  }catch(IOException){steam.Text="Steam library unavailable";}
   catch(UnauthorizedAccessException){steam.Text="Choose folders manually";}
  finally{busy=false;}
  await Run(false);
 }
}
