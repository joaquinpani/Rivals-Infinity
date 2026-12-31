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
[assembly: AssemblyVersion("1.2.0.0")]
class Orbit:Form {
 static readonly string home=Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData),"JM Studios","Orbit");
 static readonly string config=Path.Combine(home,"carpetas.txt");
 string game=Path.Combine(home,"Rivals Infinity"), source="", previous="";
 string marker {get{return Path.Combine(game,".orbit-v1");}}
 string exe {get{return Path.Combine(game,"build","Infinity.exe");}}
 Label orig,dest,prior;
 Button chooseBase,chooseDest,chooseOld;
 RadioButton full,lite;
 ToolTip tip=new ToolTip();
 static readonly string temp=Path.Combine(Path.GetTempPath(),"JMOrbit-"+Guid.NewGuid().ToString("N"));
 Color mint=Color.FromArgb(104,236,212), muted=Color.FromArgb(179,186,215), surface=Color.FromArgb(40,43,69);
 Label state,steam;
 Button primary,remove,refresh;
 bool busy,ok;
 static Stream Data(string name){return Assembly.GetExecutingAssembly().GetManifestResourceStream(name);}
 bool Owned(){try{return Path.GetFileName(game)=="Rivals Infinity" && Directory.Exists(game) && (File.GetAttributes(game)&FileAttributes.ReparsePoint)==0 && File.Exists(marker)&&File.ReadAllText(marker)=="JM Studios / Infinity / local";}catch{return false;}}
 Label Txt(string s,int x,int y,int w,int h,int size,Color c,bool bold){
 var l=new Label{Text=s,Location=new Point(x,y),Size=new Size(w,h),ForeColor=c,Font=new Font("Segoe UI",size,bold?FontStyle.Bold:FontStyle.Regular,GraphicsUnit.Pixel),TextAlign=ContentAlignment.MiddleLeft,AutoEllipsis=true};Controls.Add(l);return l;}
 Button Btn(string s,int x,int y,int w,int h,Color c){
 var b=new Button{Text=s,Location=new Point(x,y),Size=new Size(w,h),FlatStyle=FlatStyle.Flat,BackColor=c,ForeColor=c==mint?BackColor:Color.White,Font=new Font("Segoe UI",15,FontStyle.Bold,GraphicsUnit.Pixel),Cursor=Cursors.Hand};
 b.FlatAppearance.BorderSize=0;Controls.Add(b);return b;}
 RadioButton Mode(string text,int x) {
  var b=new RadioButton{Text=text,Location=new Point(x,211),Size=new Size(280,31),ForeColor=Color.White,Font=new Font("Segoe UI",16,FontStyle.Bold,GraphicsUnit.Pixel),Cursor=Cursors.Hand};Controls.Add(b);return b;
 }
 void Paths(){
  orig.Text=source.Length==0?"Selecciona la carpeta de Rivals of Aether":source;
  dest.Text=game;
  prior.Text=previous.Length==0?"Elige Infinity Lite o una copia de Infinity":previous;
  foreach(var l in new[]{orig,dest,prior})tip.SetToolTip(l,l.Text);
 }
 void Save(){
  Directory.CreateDirectory(home);
  File.WriteAllLines(config,new[]{game,source,previous});
 }
 string Pick(string title,string path){
  using(var dlg=new FolderBrowserDialog{Description=title,SelectedPath=Directory.Exists(path)?path:"",ShowNewFolderButton=title.StartsWith("Destino")}){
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
  ClientSize=new Size(666,590);BackColor=Color.FromArgb(16,18,34);StartPosition=FormStartPosition.CenterScreen;MaximizeBox=false;FormBorderStyle=FormBorderStyle.FixedSingle;AutoScaleMode=AutoScaleMode.None;
  Txt("Instalador  v1.2.0",473,16,161,32,15,muted,true).TextAlign=ContentAlignment.MiddleRight;
  Controls.Add(new PictureBox{Image=Image.FromStream(Data("logo")),SizeMode=PictureBoxSizeMode.Zoom,Location=new Point(28,56),Size=new Size(245,134)});
  Txt("Rivals Infinity",302,57,330,44,35,Color.White,true);
  state=Txt("Comprobando instalación…",304,104,335,30,17,mint,true);
  Txt("Crea una copia independiente. El juego de Steam y tus partidas se conservan.",304,136,323,50,15,muted,false);
  full=Mode("Instalación completa",32);lite=Mode("Instalación ligera",350);full.Checked=true;
  Txt("Utiliza todos los recursos incluidos.",32,241,300,27,14,muted,false);
  Txt("Reutiliza los archivos compatibles.",350,241,290,27,14,muted,false);
  Txt("JUEGO ORIGINAL",32,282,210,21,13,muted,true);
  orig=Txt("",32,303,465,26,14,Color.White,false);chooseBase=Btn("Localizar",510,288,124,36,surface);
  Txt("DESTINO DE INFINITY",32,341,300,21,13,muted,true);
  dest=Txt("",32,362,465,26,14,Color.White,false);chooseDest=Btn("Cambiar",510,347,124,36,surface);
  var label=Txt("INFINITY LITE  /  COPIA ANTERIOR",32,400,300,21,13,muted,true);
  prior=Txt("",32,421,465,26,14,Color.White,false);chooseOld=Btn("Buscar",510,406,124,36,surface);
  var heading=Txt("STEAM WORKSHOP",32,408,220,23,13,muted,true);
  steam=Txt("Buscando luchadores…",32,430,462,33,18,Color.White,true);
  refresh=Btn("Comprobar",510,415,124,40,surface);
  primary=Btn("Instalar Infinity",32,483,381,50,mint);remove=Btn("Desinstalar",425,483,209,50,surface);
  var note=Txt("Necesitas el juego de Steam, Python 3.10 o superior y PowerShell 7.",32,544,607,27,14,muted,false);
  Action layout=()=>{
   int dy=lite.Checked?60:0;
   label.Visible=prior.Visible=chooseOld.Visible=lite.Checked;
   heading.Top=408+dy;steam.Top=430+dy;refresh.Top=415+dy;primary.Top=remove.Top=483+dy;note.Top=544+dy;
   ClientSize=new Size(666,590+dy);
  };
  lite.CheckedChanged+=(s,e)=>{layout();UpdateUI();};
  layout();Paths();
  chooseBase.Click+=async(s,e)=>{
   string d=Pick("Elige la carpeta original de Steam que contiene RivalsofAether.exe",source);
   if(d==null)return;
   source=d;Paths();await Run(false);
  };
  chooseDest.Click+=(s,e)=>{
   string d=Pick("Destino de instalación. Orbit creará una subcarpeta Rivals Infinity.",Path.GetDirectoryName(game));
   if(d==null)return;
   string next=Path.GetFileName(d)=="Rivals Infinity"?d:Path.Combine(d,"Rivals Infinity");
   if(Directory.Exists(next)||File.Exists(next)){MessageBox.Show("La carpeta de destino ya existe. Elige otra ubicación.","Orbit");return;}
   game=next;Paths();UpdateUI();
  };
  chooseOld.Click+=(s,e)=>{
   string d=Pick("Elige Infinity Lite de Workshop o la carpeta de Infinity anterior.",previous);
   if(d==null)return;
   previous=d;Paths();UpdateUI();
  };
  dest.Cursor=Cursors.Hand;dest.Click+=(s,e)=>{if(Owned())Process.Start("explorer.exe","\""+game+"\"");};
 Shown+=async(s,e)=>await Run(false);
 refresh.Click+=async(s,e)=>await Run(false);
 FormClosing+=(s,e)=>{if(busy)e.Cancel=true;};
 primary.Click+=async(s,e)=>{
 if(Playing())return;
 if(Owned()){if(File.Exists(exe))Process.Start(new ProcessStartInfo(exe){WorkingDirectory=game});return;}
 await Run(true);};
 remove.Click+=(s,e)=>{
 if(Playing()||!Owned())return;
 if(MessageBox.Show("Se enviará a la Papelera únicamente esta carpeta y todo su contenido:\n\n"+game+"\n\n¿Desinstalar Infinity?","Orbit",MessageBoxButtons.YesNo,MessageBoxIcon.Question,MessageBoxDefaultButton.Button2)!=DialogResult.Yes)return;
 try{if(Owned())FileSystem.DeleteDirectory(game,UIOption.OnlyErrorDialogs,RecycleOption.SendToRecycleBin,UICancelOption.ThrowException);}catch(OperationCanceledException){}catch(Exception err){MessageBox.Show(err.Message);}UpdateUI();};
 }
 bool Playing(){if(Process.GetProcessesByName("RivalsofAether").Length==0)return false;MessageBox.Show("Cierra Rivals antes de continuar.","Orbit");return true;}
 void UpdateUI(){
 bool installed=Owned(),conflict=Directory.Exists(game)&&!installed;
 primary.Text=installed?"Jugar":"Instalar Infinity";primary.Enabled=!busy&&ok&&!conflict&&(installed?File.Exists(exe):!lite.Checked||Directory.Exists(previous));
 full.Enabled=lite.Enabled=chooseDest.Enabled=chooseOld.Enabled=!busy&&!installed;chooseBase.Enabled=!busy;remove.Enabled=!busy&&installed;refresh.Enabled=!busy;
 state.Text=conflict?"Carpeta existente protegida":installed?"Instalado":ok?"Listo para instalar":"Pendiente de comprobación";}
 string Python(string args){
 var start=new ProcessStartInfo("python.exe","-X utf8 "+args){WorkingDirectory=temp,UseShellExecute=false,CreateNoWindow=true,RedirectStandardOutput=true,RedirectStandardError=true,StandardOutputEncoding=Encoding.UTF8,StandardErrorEncoding=Encoding.UTF8};
 start.EnvironmentVariables["ORBIT_GAME"]=source;
 start.EnvironmentVariables["ORBIT_TARGET"]=game;
 start.EnvironmentVariables["ORBIT_PREVIOUS"]=oldForRun;
 using(var p=Process.Start(start)){var err=p.StandardError.ReadToEndAsync();var output=p.StandardOutput.ReadToEnd();p.WaitForExit();if(p.ExitCode!=0)throw new Exception(err.Result.Trim()+"\n"+output.Trim());return output.Trim();}}
 string oldForRun="";
 async Task Run(bool install){
 oldForRun=lite.Checked?previous:"";
 if(busy)return;busy=true;ok=false;UpdateUI();state.Text=install?"Instalando…":"Comprobando…";steam.Text=install?"Preparando el catálogo…":"Buscando luchadores…";
 try{var result=await Task.Run(()=>{
 if(!Directory.Exists(temp)){Directory.CreateDirectory(temp);using(var z=new ZipArchive(Data("pack"),ZipArchiveMode.Read))z.ExtractToDirectory(temp);}
 if(source.Length==0||!Directory.Exists(source))source=Python("orbit.py find");
 return Python(install?"orbit.py install":"orbit.py check");});
 if(!install){
  foreach(string line in result.Split('\n'))
    if(line.StartsWith("Workshop=") && (!Directory.Exists(previous) || previous.IndexOf("steamapps",StringComparison.OrdinalIgnoreCase)>=0)) previous=line.Substring(9).Trim();
 }
 steam.Text=result.Split('\n')[0].Trim();ok=true;Save();
 if(install && oldForRun.Length>0){
  foreach(string line in result.Split('\n'))if(line.StartsWith("Reutilizados:")||line.StartsWith("Texturas:"))steam.Text+="  ·  "+line.Trim();
 }
 }
 catch(Exception e){
  steam.Text="Comprueba las rutas y los requisitos";
  if(source.Length==0)steam.Text="Usa Localizar para indicar el juego original";
  else MessageBox.Show(e.Message,"Orbit",MessageBoxButtons.OK,MessageBoxIcon.Warning);
 }
 finally{Paths();busy=false;UpdateUI();}}
 [STAThread]static void Main(){
 bool first;using(var m=new System.Threading.Mutex(true,@"Local\JMStudiosOrbitSetup",out first)){
 if(!first)return;
 string pw=Path.Combine(home,"tools","PowerShell-7.7.1");
 if(File.Exists(Path.Combine(pw,"pwsh.exe")))Environment.SetEnvironmentVariable("PATH",pw+";"+Environment.GetEnvironmentVariable("PATH"));
 Application.EnableVisualStyles();Application.SetCompatibleTextRenderingDefault(false);
 try{Application.Run(new Orbit());}finally{if(Directory.Exists(temp))try{Directory.Delete(temp,true);}catch(IOException){}}}}
}
