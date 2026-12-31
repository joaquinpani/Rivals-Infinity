using System;
using System.Drawing;
using System.Drawing.Imaging;
using System.IO;
using System.Runtime.InteropServices;

class Atlas {
    static byte[] Pixels(Bitmap map, int width, int height) {
        if (width<map.Width || height<map.Height || width>4096 || height>4096)
            throw new InvalidDataException("Invalid atlas size");
        var data = new byte[width * height * 4];
        var bits = map.LockBits(new Rectangle(0,0,map.Width,map.Height),
                                ImageLockMode.ReadOnly, PixelFormat.Format32bppArgb);
        for (int y=0;y<map.Height;y++)
            Marshal.Copy(IntPtr.Add(bits.Scan0,y*bits.Stride),data,y*width*4,map.Width*4);
        map.UnlockBits(bits);
        return data;
    }
    static void Main(string[] args) {
        if (args[0]=="stage-logo") {
            using(var b=new Bitmap(Path.Combine(args[1],"logo.png"))) {
                if (b.Width!=345 || b.Height!=187) throw new InvalidDataException("Logo");
                File.WriteAllBytes(Path.Combine(args[1],"logo.bgra"),Pixels(b,345,187));
            }
            return;
        }
        // One batch keeps the bitmap codec in the same process for all pages.
        foreach(string original in Directory.GetFiles(args[1],"*.base.png")){
            string key=original.Substring(0,original.Length-9);
            using (var a=new Bitmap(original)) {
                if(args[0]=="build"){
                    using(var b=new Bitmap(key+".target.png")){
                        int w=b.Width,h=b.Height;
                        var first=Pixels(a,w,h);
                        var second=Pixels(b,w,h);
                        if(File.Exists(key+".skip")){
                            foreach(var line in File.ReadAllLines(key+".skip")){
                                int[] t=Array.ConvertAll(line.Split(','),int.Parse);
                                for(int y=t[1];y<t[1]+t[3];y++)
                                    Array.Copy(first,(y*w+t[0])*4,second,(y*w+t[0])*4,t[2]*4);
                            }
                        }
                        using(var f=new BinaryWriter(File.Create(key+".delta"))){
                            f.Write(w); f.Write(h);
                            for(int i=0;i<first.Length;i++)first[i]^=second[i];
                            f.Write(first);
                        }
                        File.WriteAllBytes(key+".expected",second);
                    }
                } else {
                    using(var f=new BinaryReader(File.OpenRead(key+".delta"))){
                        int w=f.ReadInt32(),h=f.ReadInt32();
                        var data=Pixels(a,w,h);
                        var delta=f.ReadBytes(data.Length);
                        if(delta.Length!=data.Length)throw new InvalidDataException("Short delta");
                        for(int i=0;i<data.Length;i++)data[i]^=delta[i];
                        using(var b=new Bitmap(w,h,PixelFormat.Format32bppArgb)){
                            var bits=b.LockBits(new Rectangle(0,0,w,h),ImageLockMode.WriteOnly,PixelFormat.Format32bppArgb);
                            Marshal.Copy(data,0,bits.Scan0,data.Length);
                            b.UnlockBits(bits);
                            b.Save(key+".png",ImageFormat.Png);
                        }
                        if(File.Exists(key+".expected")){
                            var expected=File.ReadAllBytes(key+".expected");
                            using(var test=new Bitmap(key+".png")){
                                var actual=Pixels(test,w,h);
                                for(int i=0;i<actual.Length;i++)
                                    if(actual[i]!=expected[i] && (i%4==3 || expected[i/4*4+3]!=0))
                                        throw new InvalidDataException("Pixel comparison failed");
                            }
                        }
                    }
                }
            }
        }
    }
}
