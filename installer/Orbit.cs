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
[assembly: AssemblyVersion("2.0.2.0")]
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
 Button primary,remove,homeRemove,refresh;
 bool busy,ok;
 static Stream Data(string name){return Assembly.GetExecutingAssembly().GetManifestResourceStream(name);}
 bool Owned(){return Managed(game);}
 Label Txt(string s,int x,int y,int w,int h,int size,Color c,bool bold){
 var l=new Label{Text=s,Location=new Point(x,y),Size=new Size(w,h),ForeColor=c,Font=new Font("Segoe UI",size,bold?FontStyle.Bold:FontStyle.Regular,GraphicsUnit.Pixel),TextAlign=ContentAlignment.MiddleLeft,AutoEllipsis=true};Controls.Add(l);return l;}
 Button Btn(string s,int x,int y,int w,int h,Color c){
 var b=new OrbitButton{Accent=c==mint,Text=s,Location=new Point(x,y),Size=new Size(w,h),FlatStyle=FlatStyle.Flat,BackColor=c,ForeColor=c==mint?BackColor:Color.White,Font=new Font("Segoe UI",15,FontStyle.Bold,GraphicsUnit.Pixel),Cursor=Cursors.Hand};
 b.FlatAppearance.BorderSize=0;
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
  string next=Path.Combine(home,Guid.NewGuid().ToString("N")+".tmp");
  try{
   File.WriteAllLines(next,new[]{game,source,previous});
   if(File.Exists(config)){
    if((File.GetAttributes(config)&FileAttributes.ReparsePoint)!=0)
     throw new IOException("Cannot update linked Orbit settings.");
    File.Replace(next,config,null);
   }else File.Move(next,config);
  }finally{if(File.Exists(next))File.Delete(next);}
 }
 string Pick(string title,string path){
  try{return FolderPicker.Select(Handle,title,path);}
  catch(Exception error){MessageBox.Show(this,error.Message,"Choose a folder",MessageBoxButtons.OK,MessageBoxIcon.Warning);return null;}
 }
 Orbit(){
  if(File.Exists(config)&&(File.GetAttributes(config)&FileAttributes.ReparsePoint)==0&&new FileInfo(config).Length<=65536){
   var a=File.ReadAllLines(config);
   if(a.Length==3 && Array.TrueForAll(a,x=>x.Length==0||System.Text.RegularExpressions.Regex.IsMatch(x,@"^[A-Za-z]:[\\/]")) && Path.GetFileName(a[0])=="Rivals Infinity"){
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
  var existing=Btn("Already installed?",67,164,194,36,surface);
  startPage.Height=208;startPage.Controls.Add(existing);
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
 if(Owned()){
  if(File.Exists(exe) && (File.GetAttributes(exe)&FileAttributes.ReparsePoint)==0 &&
     (File.GetAttributes(Path.GetDirectoryName(exe))&FileAttributes.ReparsePoint)==0)
   Process.Start(new ProcessStartInfo(exe){WorkingDirectory=game,UseShellExecute=false});
  else MessageBox.Show("Missing or redirected launcher. Check the installation.","Orbit");
  return;
 }
 await BeginFlight();if(!IsDisposed)await Run(true);};
 repair.Click+=async(s,e)=>{
  if(!Owned()||!File.Exists(exe)||busy)return;
  busy=true;UpdateUI();
  try{await CreateLink();}finally{busy=false;UpdateUI();}
 };
 homeRemove.Click+=Uninstall;
 remove.Click+=Uninstall;
 }
 async void Uninstall(object sender,EventArgs e){
  if(busy||changing||Playing())return;
  string folder=game;
  if(!Managed(folder)){
   folder=Pick("Select the Rivals Infinity folder created by Orbit.",game);
   if(folder==null)return;
   if(!Managed(folder)){MessageBox.Show("This folder is not an Orbit installation. Nothing was removed.","Orbit");return;}
  }
  var choice=MessageBox.Show("Uninstall Infinity and recycle its desktop shortcut?\n\n"+folder+
   "\n\nYes — Keep the entire folder as a backup next to this location (same disk space)."+
   "\nNo — Move the entire folder to the Recycle Bin, including any personal files inside."+
   "\nCancel — Leave everything in place.","Uninstall Infinity",MessageBoxButtons.YesNoCancel,MessageBoxIcon.Question,MessageBoxDefaultButton.Button3);
  if(choice!=DialogResult.Yes && choice!=DialogResult.No)return;
  if(choice==DialogResult.No && MessageBox.Show("Recycle the entire folder, including personal files?\n\n"+folder,
     "Confirm removal",MessageBoxButtons.YesNo,MessageBoxIcon.Warning,MessageBoxDefaultButton.Button2)!=DialogResult.Yes)return;
  busy=true;remove.Enabled=homeRemove.Enabled=false;
  try{
   if(Playing())return;
   string backup=RemoveInstallation(folder,Environment.GetFolderPath(Environment.SpecialFolder.DesktopDirectory),choice==DialogResult.Yes);
   if(pathsPage.Visible&&String.Equals(folder,game,StringComparison.OrdinalIgnoreCase)){
    ok=false;await Swap(false);
   }
   MessageBox.Show(backup==null?"Infinity uninstalled.":"Infinity uninstalled. Your files are saved in:\n"+backup,"Orbit");
  }catch(OperationCanceledException){}catch(Exception error){MessageBox.Show(error.Message,"Orbit");}
  finally{busy=false;UpdateUI();}
 }
 static bool Managed(string folder){
  try{
   if(!System.Text.RegularExpressions.Regex.IsMatch(folder,@"^[A-Za-z]:[\\/]")||Path.GetFileName(folder)!="Rivals Infinity"||!Directory.Exists(folder))return false;
   for(var d=new DirectoryInfo(folder);d!=null;d=d.Parent)
    if((d.Attributes&FileAttributes.ReparsePoint)!=0||d.Name.Equals("steamapps",StringComparison.OrdinalIgnoreCase)||d.Name.Equals("RivalsofAether",StringComparison.OrdinalIgnoreCase))return false;
   string m=Path.Combine(folder,".orbit-v1");
   return File.Exists(m)&&(File.GetAttributes(m)&FileAttributes.ReparsePoint)==0&&new FileInfo(m).Length<=128&&File.ReadAllText(m)=="JM Studios / Infinity / local";
  }catch{return false;}
 }
 internal static string BackupInstallation(string folder){
  if(!Managed(folder))throw new IOException("Unrecognized installation. Nothing was moved.");
  string backup=folder+" - Backup "+DateTime.Now.ToString("yyyyMMdd-HHmmss");
  Directory.Move(folder,backup);
  return backup;
 }
 internal static void CheckRecycleTree(string folder){
  var pending=new System.Collections.Generic.Stack<string>();
  pending.Push(folder);
  while(pending.Count!=0){
   string current=pending.Pop();
   if((File.GetAttributes(current)&FileAttributes.ReparsePoint)!=0)
    throw new IOException("A linked folder was found. Keep the installation as a backup instead.");
   foreach(string entry in Directory.EnumerateFileSystemEntries(current)){
    var flags=File.GetAttributes(entry);
    if((flags&FileAttributes.ReparsePoint)!=0)
     throw new IOException("A linked item was found. Keep the installation as a backup instead.");
    if((flags&FileAttributes.Directory)!=0)pending.Push(entry);
   }
  }
 }
 static string RemoveInstallation(string folder,string desktop,bool keep){
  if(!Managed(folder))throw new IOException("Unrecognized installation. Nothing was removed.");
  string target=Path.Combine(folder,"build","Infinity.exe");
  var links=new System.Collections.Generic.List<string>();
  foreach(string name in new[]{"Rivals Infinity.lnk","Rivals Infinity (Orbit).lnk"}){
   string path=Path.Combine(desktop,name);
   if(!File.Exists(path)||(File.GetAttributes(path)&FileAttributes.ReparsePoint)!=0)continue;
   dynamic shell=Activator.CreateInstance(Type.GetTypeFromProgID("WScript.Shell"));
   dynamic link=shell.CreateShortcut(path);
   if(String.Equals((string)link.TargetPath,target,StringComparison.OrdinalIgnoreCase))links.Add(path);
  }
  if(!keep)CheckRecycleTree(folder);
  if(!Managed(folder))throw new IOException("Installation changed. Nothing was removed.");
  string backup=null;
  if(keep)backup=BackupInstallation(folder);
  else FileSystem.DeleteDirectory(folder,UIOption.OnlyErrorDialogs,RecycleOption.SendToRecycleBin,UICancelOption.ThrowException);
  if(Directory.Exists(folder))throw new IOException("Could not remove the installation.");
  foreach(string link in links)try{
   if(!File.Exists(link)||(File.GetAttributes(link)&FileAttributes.ReparsePoint)!=0)continue;
   dynamic shell=Activator.CreateInstance(Type.GetTypeFromProgID("WScript.Shell"));
   if(!String.Equals((string)shell.CreateShortcut(link).TargetPath,target,StringComparison.OrdinalIgnoreCase))continue;
   FileSystem.DeleteFile(link,UIOption.OnlyErrorDialogs,RecycleOption.SendToRecycleBin,UICancelOption.ThrowException);
  }catch(Exception e){MessageBox.Show("Could not recycle shortcut:\n"+link+"\n"+e.Message,"Orbit");}
  return backup;
 }
 bool Playing(){if(Process.GetProcessesByName("RivalsofAether").Length==0)return false;MessageBox.Show("Close Rivals before continuing.","Orbit");return true;}
 void UpdateUI(){
 bool installed=Owned(),conflict=Directory.Exists(game)&&!installed;
 primary.Text=installed?"Play":"Install Infinity";primary.Enabled=!busy&&ok&&!conflict&&(installed?File.Exists(exe):!light||Directory.Exists(previous));
 shortcut.Enabled=!busy&&!installed;back.Enabled=!busy;chooseDest.Enabled=chooseOld.Enabled=!busy&&!installed;chooseBase.Enabled=!busy;shortcut.Visible=!installed;back.Visible=!installed;remove.Visible=installed&&!flying;homeRemove.Enabled=remove.Enabled=!busy;refresh.Enabled=!busy;
 repair.Visible=installed&&!flying;repair.Enabled=!busy&&installed&&File.Exists(exe);
 state.Text=conflict?"Existing folder protected":installed?"Installed":ok?"Ready to install":"Waiting for checks";}
 string Python(string args){
 var start=RuntimeTrust.Python(temp,args);
 start.RedirectStandardOutput=start.RedirectStandardError=true;
 start.StandardOutputEncoding=start.StandardErrorEncoding=Encoding.UTF8;
 start.EnvironmentVariables["ORBIT_GAME"]=source;
 start.EnvironmentVariables["ORBIT_TARGET"]=game;
 start.EnvironmentVariables["ORBIT_PREVIOUS"]=oldForRun;
 using(var p=Process.Start(start)){var err=p.StandardError.ReadToEndAsync();var output=p.StandardOutput.ReadToEnd();p.WaitForExit();if(p.ExitCode!=0)throw new Exception(err.Result.Trim()+"\n"+output.Trim());if(args=="orbit.py check" && err.Result.Contains("Skipped Workshop item"))MessageBox.Show(err.Result.Trim(),"Workshop downloads");return output.Trim();}}
 string oldForRun="";
 internal static void ValidateBundle(ZipArchive archive){
  var expected=new System.Collections.Generic.HashSet<string>(StringComparer.Ordinal){
   "LICENSE","CREDITS.md","installer/setup.py","installer/recursos.json","installer/reuse.json",
   "orbit.py","prepare50.py","artwork50.ps1","paths50.py","steam_order.py","build/Infinity.exe",
   "build/RoAPad_50.dll","build/Atlas.exe","build/Title.exe","Infinity-recursos.zip"
  };
  long remaining=96L*1024*1024;
  foreach(var item in archive.Entries){
   if(!expected.Remove(item.FullName)||item.Length<=0||item.Length>remaining)
    throw new InvalidDataException("Unexpected, duplicate or oversized installer entry.");
   remaining-=item.Length;
  }
  if(expected.Count!=0)throw new InvalidDataException("Incomplete Orbit installer.");
 }
 static bool unpacked,createdTemp;
 static void Unpack(){
  if(unpacked)return;
  if(Directory.Exists(temp))throw new IOException("Incomplete setup folder. Restart Orbit.");
  using(var z=new ZipArchive(Data("pack"),ZipArchiveMode.Read)){
   ValidateBundle(z);
   Directory.CreateDirectory(temp);
   createdTemp=true;
   z.ExtractToDirectory(temp);
  }
  unpacked=true;
 }
 async Task Run(bool install){
 oldForRun=light?previous:"";
 if(busy)return;busy=true;ok=false;UpdateUI();state.Text=install?"Installing…":"Checking…";steam.Text=install?"Building roster…":"Looking for fighters…";
 try{var result=await Task.Run(()=>{
 Unpack();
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
  if(install){RestoreRoutes();StopTrack("galaxy");MenuMusic(Ambience);Cue("void");}
  steam.Text="Check paths and requirements";
  if(source.Length==0)steam.Text="Browse to your Steam game folder";
  MessageBox.Show(e.Message,"Orbit",MessageBoxButtons.OK,MessageBoxIcon.Warning);
 }
  if(install && ok){
   await FinishFlight();
   if(shortcut.Checked)await CreateLink();
   busy=false;Close();
  }else{Paths();busy=false;UpdateUI();}
 }
 [STAThread]static void Main(){
 bool first;using(var m=new System.Threading.Mutex(true,@"Local\JMStudiosOrbitSetup",out first)){
 if(!first)return;
 Application.EnableVisualStyles();Application.SetCompatibleTextRenderingDefault(false);
 try{Application.Run(new Orbit());}finally{
  if(createdTemp&&Directory.Exists(temp))try{
   CheckRecycleTree(temp);
   Directory.Delete(temp,true);
  }catch(IOException){}catch(UnauthorizedAccessException){}
 }}
 }
}
