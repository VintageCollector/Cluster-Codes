using System;
using System.IO.MemoryMappedFiles;
using System.Runtime.InteropServices;
using System.Threading;
namespace F10Assist {
 public sealed class ScsState {
  public bool Fresh,Connected,Input,Paused,NativeCruise;public float Speed,Rpm,Cruise,Oil;public int Electric,Engine,Low,High,Parking,Hold,Stop;public uint Known;
 }
 public sealed class ScsBridge:IDisposable {
  [DllImport("kernel32.dll")]static extern ulong GetTickCount64();
  public static ulong Tick{get{return GetTickCount64();}}
  string mapName;readonly bool automatic;
  public ScsBridge(string name=null){automatic=name==null;mapName=name??@"Local\ScienceTroveF10Scs14_ets2";}
  MemoryMappedFile file;MemoryMappedViewAccessor view;uint serial;public ScsState State=new ScsState();
  public void Update(Snapshot r,bool truck,bool ats=false){
   try{
    if(automatic){string desired=ats?@"Local\ScienceTroveF10Scs14_ats":@"Local\ScienceTroveF10Scs14_ets2";if(desired!=mapName){Dispose();mapName=desired;}}
    if(view==null){file=MemoryMappedFile.OpenExisting(mapName,MemoryMappedFileRights.ReadWrite);view=file.CreateViewAccessor(0,512,MemoryMappedFileAccess.ReadWrite);}
    uint first=view.ReadUInt32(8);Thread.MemoryBarrier();var s=new ScsState();ulong now=GetTickCount64(),stamp=view.ReadUInt64(16);
    s.Fresh=view.ReadUInt32(0)==0x46313053&&view.ReadUInt32(4)==14&&stamp>0&&stamp<=now&&now-stamp<1000;
    s.Speed=view.ReadSingle(24)*3.6f;s.Rpm=view.ReadSingle(28);s.Cruise=view.ReadSingle(40)*3.6f;s.Oil=view.ReadSingle(44);
    s.Electric=view.ReadInt32(52);s.Engine=view.ReadInt32(56);s.Low=view.ReadInt32(60);s.High=view.ReadInt32(64);
    s.NativeCruise=(view.ReadUInt32(104)&1)!=0;s.Parking=view.ReadInt32(100);s.Paused=view.ReadInt32(76)!=0;s.Input=view.ReadInt32(80)!=0;s.Hold=view.ReadInt32(84);s.Stop=view.ReadInt32(88);s.Known=view.ReadUInt32(92);
    Thread.MemoryBarrier();if((first&1)!=0||first!=view.ReadUInt32(8))s.Fresh=false;
    s.Connected=s.Fresh&&truck;s.Fresh=s.Fresh&&truck&&!s.Paused&&view.ReadInt32(96)==1;State=s;
    view.Write(264,++serial);Thread.MemoryBarrier();view.Write(256,0x46313043u);view.Write(260,14u);
    view.Write(272,r.Available&&truck?now:0UL);view.Write(280,(r.ScsAutoHold?1u:0u)|(r.ScsStartStop?2u:0u));
    view.Write(284,r.Session);view.Write(288,r.ScsAccCommand);view.Write(292,r.ScsLaneCommand);
    view.Write(296,r.ScsCruiseSet);view.Write(300,r.ScsCruiseResume);view.Write(304,r.ScsCruiseUp);view.Write(308,r.ScsCruiseDown);
    Thread.MemoryBarrier();view.Write(264,++serial);
   }catch{State=new ScsState();Dispose();}
  }
  public void Dispose(){if(view!=null){view.Dispose();view=null;}if(file!=null){file.Dispose();file=null;}}
 }
}
