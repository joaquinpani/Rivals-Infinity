using System;
using System.Drawing;
using System.Drawing.Imaging;
using System.Drawing.Drawing2D;
using System.Drawing.Text;
using System.IO;

class Orbit {
    const double tau = Math.PI * 2;
    static Color c(int hex){return Color.FromArgb(hex>>16,hex>>8&255,hex&255);}
    static void dot(Bitmap b,int x,int y,int r,int color){
        for(int u=-r;u<=r;u++) for(int v=-r;v<=r;v++)
            if(u*u+v*v<=r*r&&x+u>=0&&x+u<b.Width&&y+v>=0&&y+v<b.Height)
                b.SetPixel(x+u,y+v,c(color));
    }
    static Bitmap loop(string state,double t) {
        var b=new Bitmap(40,32);
        double turn=state=="turn"?Math.Cos(t*.5):1;
        double y=14+2*Math.Sin(t);
        double tilt=(state=="run"?-.22:state=="wait"?.28*Math.Sin(t):state=="ledge"?.23:state=="taunt"?t:0);
        double scale=state=="taunt"?.78:1;
        for(int r=3;r>=0;r--) for(int i=0;i<165;i++){
            double f=i*tau/165, u=Math.Cos(f)*13*scale*turn, v=Math.Sin(2*f)*6*scale;
            int x=20+(int)Math.Round(u*Math.Cos(tilt)-v*Math.Sin(tilt));
            int yy=(int)Math.Round(y+v*Math.Cos(tilt)+u*Math.Sin(tilt));
            int color=r==3?0x100d31:r==2?0x362881:r==1?(i<82?0x6475f4:0xa559ff):i<82?0x79edff:0xf7beff;
            dot(b,x,yy,r,color);
        }
        for(int i=0;i<2;i++){
            double a=t+i*Math.PI;
            int x=20+(int)Math.Round(13*scale*turn*Math.Cos(a)*Math.Cos(tilt)-6*scale*Math.Sin(2*a)*Math.Sin(tilt));
            int yy=(int)Math.Round(y+6*scale*Math.Sin(2*a)*Math.Cos(tilt)+13*scale*turn*Math.Cos(a)*Math.Sin(tilt));
            dot(b,x,yy,2,0xff9b2d);dot(b,x,yy,1,0xfff69e);dot(b,x,yy,0,0xffffff);
        }
        for(int i=0;i<4;i++)dot(b,20+(int)(18*Math.Cos(t+i*1.57)),14+(int)(12*Math.Sin(t+i*1.57)),0,0xf7eeff);
        return b;
    }
    static void text(Graphics g,string s,int size,int x,int y,int col){
        using(var font=new Font("Segoe UI",size,FontStyle.Bold,GraphicsUnit.Pixel))
        using(var brush=new SolidBrush(c(col)))g.DrawString(s,font,brush,x,y);
    }
    static void Main(){
        string root="workshop/Infinity/";
        foreach(string state in new[]{"idle","run","taunt","turn","ledge","wait"}){
            using(var sheet=new Bitmap(40*24,32))
            using(var g=Graphics.FromImage(sheet)){
                for(int i=0;i<24;i++)using(var sprite=loop(state,i*tau/24))g.DrawImageUnscaled(sprite,i*40,0);
                sheet.Save(root+"sprites/"+state+"_strip24.png",ImageFormat.Png);
            }
        }
        using(var icon=new Bitmap(15,15)){
            for(int pass=1;pass>=0;pass--)for(int i=0;i<128;i++){
                double a=tau*i/128;
                dot(icon,7+(int)Math.Round(6*Math.Cos(a)),7+(int)Math.Round(3*Math.Sin(2*a)),pass,pass>0?0x271358:i<64?0x5dfaff:0xf0a9ff);
            }
            icon.Save(root+"icon.png",ImageFormat.Png);
        }
        using(var poster=new Bitmap(960,540))
        using(var g=Graphics.FromImage(poster)){
            using(var grad=new LinearGradientBrush(new Point(0,0),new Point(884,488),c(0x080c22),c(0x21154e)))g.FillRectangle(grad,0,0,960,540);
            Random rng=new Random(970);
            for(int i=0;i<1150;i++)dot(poster,rng.Next(960),rng.Next(540),i%25==0?1:0,i%3==0?0x7c71bb:0x323964);
            for(int i=0;i<5;i++)using(var pen=new Pen(c(0x3b317e),1))g.DrawEllipse(pen,508-i*42,76-i*42,388+i*84,388+i*84);
            g.TextRenderingHint=TextRenderingHint.AntiAliasGridFit;
            text(g,"J O A Q U I N   M A K E R",17,53,66,0x75ebff);
            text(g,"INFINITY",93,44,136,0xfafaff);
            text(g,"ORBIT",93,44,229,0x9b9aff);
            text(g,"B U D D Y    /    0 1",20,52,419,0xffcb78);
            g.InterpolationMode=InterpolationMode.NearestNeighbor;g.PixelOffsetMode=PixelOffsetMode.Half;
            using(var sprite=loop("idle",.33))g.DrawImage(sprite,461,88,480,384);
            poster.Save(root+"preview.png",ImageFormat.Png);
        }
    }
}
