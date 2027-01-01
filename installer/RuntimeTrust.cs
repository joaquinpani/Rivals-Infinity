using System;
using System.Diagnostics;
using System.IO;
using System.Runtime.InteropServices;
using System.Security.Cryptography;
using System.Security.Cryptography.X509Certificates;

// Resolve local executables explicitly. Never search the game or current directory.
internal static class RuntimeTrust {
 [StructLayout(LayoutKind.Sequential,CharSet=CharSet.Unicode)]
 struct FileInfoW {
  public uint size;
  [MarshalAs(UnmanagedType.LPWStr)] public string path;
  public IntPtr handle,subject;
 }
 [StructLayout(LayoutKind.Sequential)]
 struct TrustData {
  public uint size;
  public IntPtr policy,client;
  public uint ui,revocation,choice;
  public IntPtr file;
  public uint action;
  public IntPtr state,url;
  public uint flags,context;
  public IntPtr settings;
 }
 [DllImport("wintrust.dll",ExactSpelling=true)]
 [DefaultDllImportSearchPaths(DllImportSearchPath.System32)]
 static extern int WinVerifyTrust(IntPtr window,ref Guid action,ref TrustData data);

 internal static bool Verified(string path,string publisher){
  if(!File.Exists(path))return false;
  var file=new FileInfoW{size=(uint)Marshal.SizeOf(typeof(FileInfoW)),path=path};
  var data=new TrustData{size=(uint)Marshal.SizeOf(typeof(TrustData)),ui=2,choice=1};
  var policy=new Guid("00AAC56B-CD44-11d0-8CC2-00C04FC295EE");
  data.file=Marshal.AllocHGlobal((int)file.size);
  Marshal.StructureToPtr(file,data.file,false);
  try{
   using(var held=File.Open(path,FileMode.Open,FileAccess.Read,FileShare.Read)){
    if(WinVerifyTrust(new IntPtr(-1),ref policy,ref data)!=0)return false;
    using(var cert=new X509Certificate2(X509Certificate.CreateFromSignedFile(path)))
     return String.Equals(cert.GetNameInfo(X509NameType.SimpleName,false),publisher,StringComparison.OrdinalIgnoreCase);
   }
  }catch(CryptographicException){return false;}
   catch(IOException){return false;}
   catch(UnauthorizedAccessException){return false;}
  finally{Marshal.DestroyStructure(data.file,typeof(FileInfoW));Marshal.FreeHGlobal(data.file);}
 }
 internal static string Find(string name,string publisher){
  string folders=Environment.GetEnvironmentVariable("PATH")??"";
  if(name=="pwsh.exe"){
   string local=Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData);
   folders=Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.ProgramFiles),"PowerShell","7")+";"+folders+";"+Path.Combine(local,"JM Studios","Orbit","tools","PowerShell-7.7.1");
  }
  foreach(string part in folders.Split(';')){
   string folder=part.Trim().Trim('"');
   if(folder.Length<3 || folder[1]!=':' || (folder[2]!='\\' && folder[2]!='/'))continue;
   try{
    string path=Path.GetFullPath(Path.Combine(folder,name));
    if(Verified(path,publisher))return path;
   }catch(ArgumentException){}catch(NotSupportedException){}catch(PathTooLongException){}
  }
  throw new FileNotFoundException("Install a signed copy of "+name+" from "+publisher+" and add it to PATH.");
 }
 internal static ProcessStartInfo Python(string folder,string args){
  var p=new ProcessStartInfo(Find("python.exe","Python Software Foundation"),"-I -S -B -X utf8 "+args);
  p.WorkingDirectory=folder;p.UseShellExecute=false;p.CreateNoWindow=true;
  p.EnvironmentVariables["INFINITY_PWSH"]=Find("pwsh.exe","Microsoft Corporation");
  return p;
 }
}
