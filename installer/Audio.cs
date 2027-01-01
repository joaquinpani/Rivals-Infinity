using System;
using System.Collections.Generic;
using System.IO;
using System.Windows.Forms;
using System.Windows.Media;

partial class Orbit {
 readonly Dictionary<string,MediaPlayer> sounds=new Dictionary<string,MediaPlayer>();
 readonly string soundFolder=Path.Combine(Path.GetTempPath(),"Orbit-audio-"+Guid.NewGuid().ToString("N"));
 bool soundMuted;
 Button audioToggle;
 void SetupSound(){
  audioToggle=Btn("Sound on",268,544,118,35,surface);
  audioToggle.Visible=false;
  audioToggle.Click+=(s,e)=>{
   soundMuted=!soundMuted;
   foreach(var player in sounds.Values)player.IsMuted=soundMuted;
   audioToggle.Text=soundMuted?"Sound off":"Sound on";
   if(!soundMuted)Cue("click");
  };
  FormClosed+=(s,e)=>{
   foreach(var player in sounds.Values)player.Close();
   sounds.Clear();
   foreach(string key in levels.Keys)try{File.Delete(Path.Combine(soundFolder,key+".mp3"));}catch(IOException){}catch(UnauthorizedAccessException){}
   try{Directory.Delete(soundFolder);}catch(IOException){}catch(UnauthorizedAccessException){}
  };
  try{
   Directory.CreateDirectory(soundFolder);
   foreach(var entry in levels){
    string key=entry.Key,path=Path.Combine(soundFolder,key+".mp3");
    using(var stream=Data(key)){
     if(stream==null)continue;
     using(var output=File.Open(path,FileMode.CreateNew))stream.CopyTo(output);
    }
    var player=new MediaPlayer{Volume=entry.Value};
    player.MediaFailed+=(s,e)=>System.Diagnostics.Debug.WriteLine(e.ErrorException);
    if(key=="galaxy")player.MediaEnded+=(s,e)=>{player.Position=TimeSpan.Zero;player.Play();};
    player.Open(new Uri(path));sounds[key]=player;
   }
  }catch(IOException){}catch(UnauthorizedAccessException){}catch(NotSupportedException){}
 }
 readonly Dictionary<string,double> levels=new Dictionary<string,double>{
  {"galaxy",.36},{"open",.33},{"shift",.24},{"flight",.62},{"ready",.36},{"hover",.085},{"click",.23}
 };
 void Cue(string key){
  MediaPlayer p;
  if(!sounds.TryGetValue(key,out p))return;
  p.Position=TimeSpan.Zero;p.Play();
 }
 void Music(double volume){
  MediaPlayer player;
  if(sounds.TryGetValue("galaxy",out player))player.Volume=volume;
 }
}
