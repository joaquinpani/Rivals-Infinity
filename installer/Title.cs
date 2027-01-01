using System;
using System.Drawing;
using System.IO;
class Title {
 static double Clamp(double n,double lo,double hi){return Math.Max(lo,Math.Min(n,hi));}
 static void Main(string[] args){new Title().build(args[0],args[1]);}
 public Bitmap team(int frame,string root){

 var t=new Bitmap(352,112);int pos=0;
 foreach(string id in new[]{"1869814191","2108835464","2058032269","2003067816","2249417003","2934718204"}){
 string dir=Path.Combine(root,id,"sprites");
 if(!Directory.Exists(dir) ||
    (File.GetAttributes(Path.Combine(root,id))&FileAttributes.ReparsePoint)!=0 ||
    (File.GetAttributes(dir)&FileAttributes.ReparsePoint)!=0){pos++;continue;}
 string[] paths=Directory.GetFiles(dir,"idle_strip*.png");
 if(paths.Length==0){pos++;continue;}
 string path=paths[0];
 int count;
 if(!int.TryParse(Path.GetFileNameWithoutExtension(path).Substring("idle_strip".Length),out count) ||
    count<1 || count>4096 ||
    (File.GetAttributes(path)&FileAttributes.ReparsePoint)!=0){pos++;continue;}
 using(var input=File.OpenRead(path)){
  if(input.Length>16777216){pos++;continue;}
  byte[] header=new byte[24];
  if(input.Read(header,0,24)!=24 || BitConverter.ToString(header,0,16)!="89-50-4E-47-0D-0A-1A-0A-00-00-00-0D-49-48-44-52"){pos++;continue;}
  int widthPx=System.Net.IPAddress.NetworkToHostOrder(BitConverter.ToInt32(header,16));
  int heightPx=System.Net.IPAddress.NetworkToHostOrder(BitConverter.ToInt32(header,20));
  if(widthPx<count||heightPx<=0||widthPx>32768||heightPx>8192||(long)widthPx*heightPx>16777216){pos++;continue;}
 input.Position=0;
 using(var a=new Bitmap(input)){
 if(a.Width!=widthPx || a.Height!=heightPx){pos++;continue;}
 int w=a.Width/count,l=w,r=0,u=a.Height,v=0;
 for(int x=0;x<w;x++)for(int y=0;y<a.Height;y++)if(a.GetPixel(x,y).A>120){l=Math.Min(l,x);r=Math.Max(r,x);u=Math.Min(u,y);v=Math.Max(v,y);}
 int[] offsets={0,49,109,165,215,275,352};
 int width=offsets[pos+1]-offsets[pos];
 if(r<l||v<u){pos++;continue;}
 double scale=Math.Min((width-4.0)/(r-l+1),new double[]{58,90,67,94,79,92}[pos]/(v-u+1));
 double inhale=(1-Math.Cos(2*Math.PI*(frame*(pos%3+3)/192.0+pos*.37)))*.5;
 for(int xx=0;xx<width;xx++)for(int yy=0;yy<112;yy++){
 double h=111-yy;
 double lift=inhale*3.0*Clamp((h-14)/26,0,1);
 int x=(int)Math.Round((xx-(width-1)*.5)/scale+(l+r)*.5),y=v-(int)Math.Round((h-lift)/scale);
 if(x<l||x>r||y<u||y>v)continue;
 if(a.GetPixel(x,y).A>100)t.SetPixel(offsets[pos]+xx,yy,Color.Black);
 }}}
 pos++;
 }
 return t;
 }
 public Color sky(int x,int y){
 double height=122-y;
 double mist=Clamp(1-height/85,0,1)*Clamp(1-Math.Max(x-255,0)/55.0,0,1);
 double m=Math.Floor(18*mist)/18;
 return Color.FromArgb(4+(int)(18*m),28+(int)(106*m),56+(int)(115*m));
 }
 public void build(string root,string dest){
 using(var file=new BinaryWriter(File.Create(dest))){
 for(int i=0;i<192;i++){
 using(var t=team(i,root)){
 for(int y=0;y<112;y++)for(int x=0;x<352;x++){
 Color p=t.GetPixel(x,y).A==0?sky(104+x/2,66+y/2):Color.Black;
 file.Write(p.ToArgb());
 t.SetPixel(x,y,p);
 }
 
 }}}
 }

}

