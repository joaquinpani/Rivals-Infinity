using System;
using System.IO;
using System.Runtime.InteropServices;

// Windows Common Item Dialog, restricted to existing filesystem folders.
internal static class FolderPicker {
 const uint PickFolders=0x20, ForceFileSystem=0x40, PathMustExist=0x800, NoChangeDir=8;
 const int Cancelled=unchecked((int)0x800704C7);
 [ComImport, Guid("DC1C5A9C-E88A-4DDE-A5A1-60F82A20AEF7")]
 class FileOpenDialog {}
 [ComImport, Guid("43826D1E-E718-42EE-BC55-A1E261C37BFE"),InterfaceType(ComInterfaceType.InterfaceIsIUnknown)]
 interface IShellItem {
  void BindToHandler(IntPtr context,ref Guid handler,ref Guid iid,out IntPtr result);
  void GetParent(out IShellItem parent);
  void GetDisplayName(uint kind,[MarshalAs(UnmanagedType.LPWStr)]out string name);
 }
 [ComImport, Guid("D57C7288-D4AD-4768-BE02-9D969532D960"),InterfaceType(ComInterfaceType.InterfaceIsIUnknown)]
 interface IFileOpenDialog {
  [PreserveSig] int Show(IntPtr owner);
  void SetFileTypes(uint count,IntPtr types);
  void SetFileTypeIndex(uint index);
  void GetFileTypeIndex(out uint index);
  void Advise(IntPtr events,out uint cookie);
  void Unadvise(uint cookie);
  void SetOptions(uint options);
  void GetOptions(out uint options);
  void SetDefaultFolder(IShellItem folder);
  void SetFolder(IShellItem folder);
  void GetFolder(out IShellItem folder);
  void GetCurrentSelection(out IShellItem item);
  void SetFileName([MarshalAs(UnmanagedType.LPWStr)]string name);
  void GetFileName([MarshalAs(UnmanagedType.LPWStr)]out string name);
  void SetTitle([MarshalAs(UnmanagedType.LPWStr)]string title);
  void SetOkButtonLabel([MarshalAs(UnmanagedType.LPWStr)]string label);
  void SetFileNameLabel([MarshalAs(UnmanagedType.LPWStr)]string label);
  void GetResult(out IShellItem item);
 }
 [DllImport("shell32.dll",CharSet=CharSet.Unicode,ExactSpelling=true)]
 static extern int SHCreateItemFromParsingName(string path,IntPtr context,ref Guid iid,out IShellItem item);

 internal static string Select(IntPtr owner,string title,string initial){
  var dialog=(IFileOpenDialog)new FileOpenDialog();
  IShellItem start=null,result=null;
  try {
   uint options;
   dialog.GetOptions(out options);
   dialog.SetOptions(options|PickFolders|ForceFileSystem|PathMustExist|NoChangeDir);
   dialog.SetTitle(title);
   dialog.SetOkButtonLabel("Select folder");
   if(Directory.Exists(initial)){
    Guid id=typeof(IShellItem).GUID;
    if(SHCreateItemFromParsingName(initial,IntPtr.Zero,ref id,out start)==0)dialog.SetFolder(start);
   }
   int hr=dialog.Show(owner);
   if(hr==Cancelled)return null;
   Marshal.ThrowExceptionForHR(hr);
   dialog.GetResult(out result);
   string path;
   result.GetDisplayName(0x80058000,out path);
   if(!Directory.Exists(path))throw new DirectoryNotFoundException("Select an existing folder.");
   return Path.GetFullPath(path);
  }finally{
   if(result!=null)Marshal.ReleaseComObject(result);
   if(start!=null)Marshal.ReleaseComObject(start);
   Marshal.ReleaseComObject(dialog);
  }
 }
}
