using System;
using System.IO;
using System.IO.Compression;
using System.Drawing;
using System.Diagnostics;
using System.Windows.Forms;
using System.Threading.Tasks;
using System.Reflection;
using System.Text;
using Microsoft.VisualBasic.FileIO;
[assembly: AssemblyVersion("2.0.0.0")]
partial class Orbit:Form {
 static readonly string home=Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData),"JM Studios","Orbit");
 static readonly string config=Path.Combine(home,"carpetas.txt");
 string game=Path.Combine(home,"Rivals Infinity"), source="", previous="";
 string marker {get{return Path.Combine(game,".orbit-v1");}}
 string exe {get{return Path.Combine(game,"build","Infinity.exe");}}
 Label orig,dest,prior;
 Button chooseBase,chooseDest,chooseOld;
 bool light;
 ToolTip tip=new ToolTip();
 static readonly string temp=Path.Combine(Path.GetTempPath(),"JMOrbit-"+Guid.NewGuid().ToString("N"));
 Color mint=Color.FromArgb(196,162,255), muted=Color.FromArgb(179,186,215), surface=Color.FromArgb(52,40,84);
 Label state,steam;
 Button primary,remove,refresh;
 bool busy,ok;
 static Stream Data(string name){return Assembly.GetExecutingAssembly().GetManifestResourceStream(name);}
 bool Owned(){try{return Path.GetFileName(game)=="Rivals Infinity" && Directory.Exists(game) && (File.GetAttributes(game)&FileAttributes.ReparsePoint)==0 && File.Exists(marker)&&File.ReadAllText(marker)=="JM Studios / Infinity / local";}catch{return false;}}
 Label Txt(string s,int x,int y,int w,int h,int size,Color c,bool bold){
 var l=new Label{Text=s,Location=new Point(x,y),Size=new Size(w,h),ForeColor=c,Font=new Font("Segoe UI",size,bold?FontStyle.Bold:FontStyle.Regular,GraphicsUnit.Pixel),TextAlign=ContentAlignment.MiddleLeft,AutoEllipsis=true};Controls.Add(l);return l;}
 Button Btn(string s,int x,int y,int w,int h,Color c){
 var b=new OrbitButton{Accent=c==mint,Text=s,Location=new Point(x,y),Size=new Size(w,h),FlatStyle=FlatStyle.Flat,BackColor=c,ForeColor=c==mint?BackColor:Color.White,Font=new Font("Segoe UI",15,FontStyle.Bold,GraphicsUnit.Pixel),Cursor=Cursors.Hand};
 b.FlatAppearance.BorderSize=0;
 b.MouseEnter+=(sender,e)=>{if(!changing&&!busy&&b.Enabled)Cue("hover");};
 b.Click+=(sender,e)=>{if(b!=audioToggle)Cue("click");};
 Controls.Add(b);return b;}
 void Paths(){
  orig.Text=source.Length==0?"Select the Rivals of Aether folder":ShortPath(source);
  dest.Text=ShortPath(game);
  prior.Text=previous.Length==0?"Select your Infinity Workshop mod":ShortPath(previous);
  tip.SetToolTip(orig,source);tip.SetToolTip(dest,game);tip.SetToolTip(prior,previous);
 }
 static string ShortPath(string path){
  if(path.Length<=42)return path;
  return Path.GetPathRoot(path)+"…"+path.Substring(path.Length-35);
 }
 void Save(){
  Directory.CreateDirectory(home);
  File.WriteAllLines(config,new[]{game,source,previous});
 }
 string Pick(string title,string path){
  using(var dlg=new FolderBrowserDialog{Description=title,SelectedPath=Directory.Exists(path)?path:"",ShowNewFolderButton=title.StartsWith("Destination")}){
   return dlg.ShowDialog(this)==DialogResult.OK?Path.GetFullPath(dlg.SelectedPath):null;
  }
 }
 Orbit(){
  if(File.Exists(config)){
   var a=File.ReadAllLines(config);
   if(a.Length==3 && Path.IsPathRooted(a[0]) && Path.GetFileName(a[0])=="Rivals Infinity"){
    game=a[0];source=a[1];previous=a[2];
   }
  }
  if(!Directory.Exists(previous)){
   string local=Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData);
   foreach(string name in new[]{"Rivals Infinity Candidata 05","Rivals Infinity Beta 04","Rivals Infinity Beta 02"}){
    string d=Path.Combine(local,"Joaquin Maker",name);
    if(File.Exists(Path.Combine(d,"Versus50","Nebula.bank"))){previous=d;break;}
   }
  }
  Text="Orbit  ·  Rivals Infinity"; Icon=Icon.ExtractAssociatedIcon(Application.ExecutablePath);
  SetupSurface();
  SetupSound();
  var existing=Btn("Already installed?",151,161,198,34,surface);
  startPage.Height=205;startPage.Controls.Add(existing);
  existing.Click+=async(sender,e)=>{
   if(busy||changing)return;
   using(var dlg=new OpenFileDialog{Title="Select your existing Infinity launcher",Filter="Infinity launcher|Infinity.exe;Rivals of Aether Infinity.exe",CheckFileExists=true}){
    if(dlg.ShowDialog(this)!=DialogResult.OK)return;
    string name=Path.GetFileName(dlg.FileName);
    if(!String.Equals(name,"Infinity.exe",StringComparison.OrdinalIgnoreCase)&&!String.Equals(name,"Rivals of Aether Infinity.exe",StringComparison.OrdinalIgnoreCase))return;
    busy=true;startPage.Enabled=false;
    try{await CreateLink(dlg.FileName);}finally{startPage.Enabled=true;busy=false;}
   }
  };
  Paths();
  chooseBase.Click+=async(s,e)=>{
   string d=Pick("Select the original Steam folder containing RivalsofAether.exe",source);
   if(d==null)return;
   source=d;Paths();await Run(false);
  };
  chooseDest.Click+=(s,e)=>{
   string d=Pick("Destination folder. Orbit will create a Rivals Infinity subfolder.",Path.GetDirectoryName(game));
   if(d==null)return;
   string next=Path.GetFileName(d)=="Rivals Infinity"?d:Path.Combine(d,"Rivals Infinity");
   if(Directory.Exists(next)||File.Exists(next)){MessageBox.Show("Destination already exists. Choose another folder.","Orbit");return;}
   game=next;Paths();UpdateUI();
  };
  chooseOld.Click+=(s,e)=>{
   string d=Pick("Choose Infinity Lite or an earlier Infinity folder.",previous);
   if(d==null)return;
   previous=d;Paths();UpdateUI();
  };
  dest.Cursor=Cursors.Hand;dest.Click+=(s,e)=>{if(Owned())Process.Start("explorer.exe","\""+game+"\"");};
 Shown+=async(s,e)=>{await OpenPortal();if(!IsDisposed && Owned())await Routes(false);};
 refresh.Click+=async(s,e)=>await Detect();
 FormClosing+=(s,e)=>{if(busy||changing)e.Cancel=true;};
 primary.Click+=async(s,e)=>{
 if(Playing())return;
 if(Owned()){if(File.Exists(exe))Process.Start(new ProcessStartInfo(exe){WorkingDirectory=game});return;}
 await BeginFlight();if(!IsDisposed)await Run(true);};
 repair.Click+=async(s,e)=>{
  if(!Owned()||!File.Exists(exe)||busy)return;
  busy=true;UpdateUI();
  try{await CreateLink();}finally{busy=false;UpdateUI();}
 };
 remove.Click+=(s,e)=>{
 if(Playing()||!Owned())return;
 if(MessageBox.Show("Only this folder and its contents will move to the Recycle Bin:\n\n"+game+"\n\nUninstall Infinity?","Orbit",MessageBoxButtons.YesNo,MessageBoxIcon.Question,MessageBoxDefaultButton.Button2)!=DialogResult.Yes)return;
 try{if(Owned())FileSystem.DeleteDirectory(game,UIOption.OnlyErrorDialogs,RecycleOption.SendToRecycleBin,UICancelOption.ThrowException);}catch(OperationCanceledException){}catch(Exception err){MessageBox.Show(err.Message);}UpdateUI();};
 }
 bool Playing(){if(Process.GetProcessesByName("RivalsofAether").Length==0)return false;MessageBox.Show("Close Rivals before continuing.","Orbit");return true;}
 void UpdateUI(){
 bool installed=Owned(),conflict=Directory.Exists(game)&&!installed;
 primary.Text=installed?"Play":"Install Infinity";primary.Enabled=!busy&&ok&&!conflict&&(installed?File.Exists(exe):!light||Directory.Exists(previous));
 shortcut.Enabled=!busy&&!installed;back.Enabled=!busy;chooseDest.Enabled=chooseOld.Enabled=!busy&&!installed;chooseBase.Enabled=!busy;shortcut.Visible=!installed;back.Visible=!installed;remove.Visible=installed&&!flying;remove.Enabled=!busy&&installed;refresh.Enabled=!busy;
 repair.Visible=installed&&!flying;repair.Enabled=!busy&&installed&&File.Exists(exe);
 state.Text=conflict?"Existing folder protected":installed?"Installed":ok?"Ready to install":"Waiting for checks";}
 string Python(string args){
 var start=new ProcessStartInfo("python.exe","-X utf8 "+args){WorkingDirectory=temp,UseShellExecute=false,CreateNoWindow=true,RedirectStandardOutput=true,RedirectStandardError=true,StandardOutputEncoding=Encoding.UTF8,StandardErrorEncoding=Encoding.UTF8};
 start.EnvironmentVariables["ORBIT_GAME"]=source;
 start.EnvironmentVariables["ORBIT_TARGET"]=game;
 start.EnvironmentVariables["ORBIT_PREVIOUS"]=oldForRun;
 using(var p=Process.Start(start)){var err=p.StandardError.ReadToEndAsync();var output=p.StandardOutput.ReadToEnd();p.WaitForExit();if(p.ExitCode!=0)throw new Exception(err.Result.Trim()+"\n"+output.Trim());if(args=="orbit.py check" && err.Result.Contains("Skipped Workshop item"))MessageBox.Show(err.Result.Trim(),"Workshop downloads");return output.Trim();}}
 string oldForRun="";
 async Task Run(bool install){
 oldForRun=light?previous:"";
 if(busy)return;busy=true;ok=false;UpdateUI();state.Text=install?"Installing…":"Checking…";steam.Text=install?"Building roster…":"Looking for fighters…";
 try{var result=await Task.Run(()=>{
 if(!Directory.Exists(temp)){Directory.CreateDirectory(temp);using(var z=new ZipArchive(Data("pack"),ZipArchiveMode.Read))z.ExtractToDirectory(temp);}
 if(source.Length==0||!Directory.Exists(source))source=Python("orbit.py find");
 return Python(install?"orbit.py install":"orbit.py check");});
 if(!install){
  foreach(string line in result.Split('\n'))
    if(line.StartsWith("Workshop=") && (!Directory.Exists(previous) || previous.IndexOf("steamapps",StringComparison.OrdinalIgnoreCase)>=0)) previous=line.Substring(9).Trim();
 }

 steam.Text=result.Split('\n')[0].Trim();Save();ok=true;
 if(install && oldForRun.Length>0){
  foreach(string line in result.Split('\n'))if(line.StartsWith("Reused:")||line.StartsWith("Textures:"))steam.Text+="  ·  "+line.Trim();
 }
 }
 catch(Exception e){
  if(install){RestoreRoutes();Music(.36);audioToggle.Show();}
  steam.Text="Check paths and requirements";
  if(source.Length==0)steam.Text="Browse to your Steam game folder";
  MessageBox.Show(e.Message,"Orbit",MessageBoxButtons.OK,MessageBoxIcon.Warning);
 }
  if(install && ok){
   await FinishFlight();
   if(shortcut.Checked)await CreateLink();else Cue("ready");
   busy=false;Close();
  }else{Paths();busy=false;UpdateUI();}
 }
 [STAThread]static void Main(){
 bool first;using(var m=new System.Threading.Mutex(true,@"Local\JMStudiosOrbitSetup",out first)){
 if(!first)return;
 string pw=Path.Combine(home,"tools","PowerShell-7.7.1");
 if(File.Exists(Path.Combine(pw,"pwsh.exe")))Environment.SetEnvironmentVariable("PATH",pw+";"+Environment.GetEnvironmentVariable("PATH"));
 Application.EnableVisualStyles();Application.SetCompatibleTextRenderingDefault(false);
 try{Application.Run(new Orbit());}finally{if(Directory.Exists(temp))try{Directory.Delete(temp,true);}catch(IOException){}}}}
}
