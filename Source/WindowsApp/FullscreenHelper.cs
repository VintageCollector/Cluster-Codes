using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Runtime.InteropServices;
using System.Windows.Forms;
namespace F10AssistDesktop {
 // Changes only an already WINDOWED game window. It cannot exit exclusive mode.
 public sealed class FullscreenHelper:IDisposable {
  [StructLayout(LayoutKind.Sequential)]struct Rect{public int Left,Top,Right,Bottom;}
  sealed class Saved{public IntPtr Handle;public uint Pid;public int Style;public Rect Bounds;}
  readonly List<Saved> saved=new List<Saved>();
  [DllImport("user32.dll")]static extern bool GetWindowRect(IntPtr h,out Rect r);
  [DllImport("user32.dll")]static extern int GetWindowLong(IntPtr h,int index);
  [DllImport("user32.dll",SetLastError=true)]static extern int SetWindowLong(IntPtr h,int index,int value);
  [DllImport("user32.dll",SetLastError=true)]static extern bool SetWindowPos(IntPtr h,IntPtr after,int x,int y,int w,int height,uint flags);
  [DllImport("user32.dll")]static extern bool IsWindow(IntPtr h);
  [DllImport("user32.dll")]static extern uint GetWindowThreadProcessId(IntPtr h,out uint pid);
  public static bool IsWindowedStyle(int style){return (style&0x00C00000)!=0;}
  public string Apply(bool ats){
   string name=ats?"amtrucks":"eurotrucks2";
   foreach(var p in Process.GetProcessesByName(name))using(p){
    IntPtr h=p.MainWindowHandle;if(h==IntPtr.Zero)continue;
    foreach(var item in saved)if(item.Handle==h)return "Already using fullscreen overlay mode. Restore windows to undo it.";
    int style=GetWindowLong(h,-16);
    if(!IsWindowedStyle(style))throw new InvalidOperationException("Choose Windowed mode in the game's graphics settings first. This helper cannot switch a renderer out of exclusive fullscreen. Then click this button again.");
    Rect before;if(!GetWindowRect(h,out before))throw new InvalidOperationException("Cannot read the game window.");
    uint pid;GetWindowThreadProcessId(h,out pid);var screen=Screen.FromHandle(h).Bounds;
    var record=new Saved{Handle=h,Pid=pid,Style=style,Bounds=before};
    int borderless=style&~(0x00C00000|0x00040000|0x01000000);
    if(SetWindowLong(h,-16,borderless)==0)throw new InvalidOperationException("Windows refused the border change. Run the game and app at the same permission level.");
    if(!SetWindowPos(h,IntPtr.Zero,screen.X,screen.Y,screen.Width,screen.Height,0x0034)){
     SetWindowLong(h,-16,style);throw new InvalidOperationException("Windows did not resize the game. Try running the game and app at the same permission level.");
    }
    saved.Add(record);return "Game now fills its monitor without borders. Return to the game; show the overlay from the app or tray. Restore windows or exit F10 Assist to undo this temporary change.";
   }
   throw new InvalidOperationException("Start "+(ats?"ATS":"ETS2")+" in Windowed mode first.");
  }
  public void Restore(){foreach(var item in saved){uint pid;if(!IsWindow(item.Handle))continue;GetWindowThreadProcessId(item.Handle,out pid);if(pid!=item.Pid)continue;SetWindowLong(item.Handle,-16,item.Style);var b=item.Bounds;SetWindowPos(item.Handle,IntPtr.Zero,b.Left,b.Top,b.Right-b.Left,b.Bottom-b.Top,0x0034);}saved.Clear();}
  public void Dispose(){Restore();}
 }
}
