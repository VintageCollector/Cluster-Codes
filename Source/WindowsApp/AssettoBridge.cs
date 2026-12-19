using System;
using System.IO.MemoryMappedFiles;
namespace F10Assist {
 public sealed class AssettoState {public bool Fresh,Headlights,Low,Flash,Left,Right,Hazards;public int EngineWarning=-1;}
 // Reads the installed SimHub CSP v1 connector; no game-control writes.
 public sealed class AssettoBridge:IDisposable {
  readonly string mapName;public AssettoBridge(string name="SimHub.AssettoCorsa.CSP.v1"){mapName=name;}
  MemoryMappedFile map;MemoryMappedViewAccessor view;float sequence=-1;ulong changed;bool advanced,healthyEngine;string identity;
  public AssettoState State=new AssettoState();
  public void Update(bool enabled,string car){
   if(!enabled){Dispose();return;}
   try{
    if(car!=identity){Dispose();identity=car;}
    if(view==null){map=MemoryMappedFile.OpenExisting(mapName,MemoryMappedFileRights.Read);view=map.CreateViewAccessor(0,1696,MemoryMappedFileAccess.Read);}
    float seq=view.ReadSingle(8);if(seq%2!=0||float.IsNaN(seq))return;
    if(view.ReadSingle(0)!=7213||view.ReadSingle(4)!=1)return;
    var s=new AssettoState();bool valid=((int)view.ReadSingle(12)&8)!=0&&view.ReadSingle(24)==1&&view.ReadSingle(322*4)==0&&view.ReadSingle(364*4)==1;
    s.Headlights=view.ReadSingle(368*4)==1;s.Low=view.ReadSingle(375*4)==1;s.Flash=view.ReadSingle(370*4)==1;s.Hazards=view.ReadSingle(372*4)==1;s.Left=view.ReadSingle(373*4)==1;s.Right=view.ReadSingle(374*4)==1;
    float life=view.ReadSingle(388*4);System.Threading.Thread.MemoryBarrier();
    if(seq!=view.ReadSingle(8)||seq!=view.ReadSingle(423*4))return;
    ulong now=ScsBridge.Tick;if(sequence!=seq){if(sequence>=0)advanced=true;sequence=seq;changed=now;}
    s.Fresh=advanced&&valid&&now-changed<750;
    if(s.Fresh&&life>0&&life<10000000)healthyEngine=true;
    s.EngineWarning=s.Fresh&&healthyEngine&&life>=0?(life<=0?1:0):-1;
    State=s;
   }catch{Dispose();}
  }
  public bool Fresh{get{return State.Fresh&&ScsBridge.Tick-changed<750;}}
  public void Dispose(){if(view!=null)view.Dispose();if(map!=null)map.Dispose();view=null;map=null;sequence=-1;changed=0;advanced=healthyEngine=false;State=new AssettoState();}
 }
}
