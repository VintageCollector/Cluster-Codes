using System.Collections.Generic;
using System;
using System.IO;
using System.Text;
using System.Web.Script.Serialization;
namespace F10Assist {
 public sealed class Request {
  public int Schema=1;public string Session=Guid.NewGuid().ToString("N");public long Revision;
  public int BeamVehicleId=-1;public string BeamAction="";public uint BeamActionSerial;
  public bool ScsAutoHold,ScsStartStop;public uint ScsAccCommand,ScsLaneCommand,ScsCruiseSet,ScsCruiseResume,ScsCruiseUp,ScsCruiseDown;
  public bool Enabled,LaneEnabled,ControlSteering;public int Bars;public int Brightness=-1;
  public long UpdatedUnixMs;public bool LaneAvailable;public int LaneDirection;public double LaneConfidence;
 }
 public static class Files {
  public static readonly string Root=Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData),"BMWF10Assist");
  public static string Controls{get{return Path.Combine(Root,"controls.json");}}
  public static long Now{get{return (DateTime.UtcNow.Ticks-621355968000000000L)/10000;}}
  public static string DefaultBeamRoot{get{return Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData),@"BeamNG\BeamNG.drive\current");}}
  public static void Atomic(string path,string text){
   Directory.CreateDirectory(Path.GetDirectoryName(path));string temp=path+".tmp";
   File.WriteAllText(temp,text,new UTF8Encoding(false));
   if(File.Exists(path))File.Replace(temp,path,null);else File.Move(temp,path);
  }
  public static string Read(string path){using(var f=new FileStream(path,FileMode.Open,FileAccess.Read,FileShare.ReadWrite|FileShare.Delete))using(var r=new StreamReader(f))return r.ReadToEnd();}
 }
 public sealed class Snapshot {
  public readonly bool Available,Enabled,LaneEnabled,ControlSteering,LaneAvailable;
  public readonly bool ScsAutoHold,ScsStartStop;public readonly uint ScsAccCommand,ScsLaneCommand,ScsCruiseSet,ScsCruiseResume,ScsCruiseUp,ScsCruiseDown,Session;
  public readonly int Brightness;public readonly int Bars,LaneDirection;public readonly double Confidence;
  public Snapshot(Request r,long now){
   bool valid=r!=null&&r.Schema==1&&r.Bars>=0&&r.Bars<=4&&r.LaneDirection>=0&&r.LaneDirection<=2&&r.UpdatedUnixMs>0;
   long age=valid?now-r.UpdatedUnixMs:long.MaxValue;
   Available=valid&&age>=-1000&&age<=3000;
   ScsAutoHold=Available&&r.ScsAutoHold;ScsStartStop=Available&&r.ScsStartStop;ScsAccCommand=Available?r.ScsAccCommand:0;ScsLaneCommand=Available?r.ScsLaneCommand:0;
   ScsCruiseSet=Available?r.ScsCruiseSet:0;ScsCruiseResume=Available?r.ScsCruiseResume:0;ScsCruiseUp=Available?r.ScsCruiseUp:0;ScsCruiseDown=Available?r.ScsCruiseDown:0;
   uint hash=2166136261;foreach(char c in (Available?r.Session??"":""))hash=unchecked((hash^c)*16777619);Session=hash;
   Enabled=Available&&r.Enabled;LaneEnabled=Available&&r.LaneEnabled;ControlSteering=Available&&r.ControlSteering;
   Brightness=Available&&r.Brightness>=0&&r.Brightness<=100?r.Brightness:-1;
   Bars=Available?r.Bars:0;Confidence=Available?r.LaneConfidence:0;
   LaneAvailable=LaneEnabled&&r.LaneAvailable&&Confidence>=0.7&&Confidence<=1;
   LaneDirection=LaneAvailable?r.LaneDirection:0;
  }
 }
 public sealed class Reader {
  readonly string path;volatile Request latest;
  public Reader(string path){this.path=path;}
  public void Reload(){try{var r=new JavaScriptSerializer().Deserialize<Request>(Files.Read(path));latest=r;}catch{latest=null;}}
  public Snapshot Read(){return new Snapshot(latest,Files.Now);}
 }
 // BeamNG HUD owns BeamNG only while its lease and vehicle telemetry are fresh.
 public static class ControlPolicy {
  public static Snapshot Select(Snapshot desktop,Snapshot overlay,bool beamFresh){return beamFresh&&overlay!=null&&overlay.Available?overlay:desktop;}
 }
 public sealed class AutoHighBeamSetting { public int Schema=1;public bool Enabled=true;public long UpdatedUnixMs; }
 public static class AutoHighBeamPreference {
  public static string PathFor(string beamRoot){return Path.Combine(string.IsNullOrEmpty(beamRoot)?Files.DefaultBeamRoot:beamRoot,"settings","F10AutoHighBeam.json");}
  public static bool Read(string beamRoot,bool fallback){try{var r=new JavaScriptSerializer().Deserialize<System.Collections.Generic.Dictionary<string,object>>(Files.Read(PathFor(beamRoot)));return r!=null&&r.ContainsKey("Schema")&&Convert.ToInt32(r["Schema"])==1&&r.ContainsKey("Enabled")&&r["Enabled"] is bool?(bool)r["Enabled"]:fallback;}catch{return fallback;}}
  public static void Write(string beamRoot,bool enabled){Files.Atomic(PathFor(beamRoot),new JavaScriptSerializer().Serialize(new AutoHighBeamSetting{Enabled=enabled,UpdatedUnixMs=Files.Now}));}
 }
 public sealed class LaneSteeringLive {public int Schema=1;public bool Enabled;public int Mode;public string Reason;public double SpeedCapKmh;public long UpdatedUnixMs;}
 public static class LaneSteeringPreference {
  public static string PathFor(string beamRoot){return Path.Combine(string.IsNullOrEmpty(beamRoot)?Files.DefaultBeamRoot:beamRoot,"settings","F10LaneSteering.json");}
  public static bool Read(string beamRoot,bool fallback){try{var r=new JavaScriptSerializer().Deserialize<System.Collections.Generic.Dictionary<string,object>>(Files.Read(PathFor(beamRoot)));return r!=null&&r.ContainsKey("Schema")&&Convert.ToInt32(r["Schema"])==1&&r.ContainsKey("Enabled")&&r["Enabled"] is bool?(bool)r["Enabled"]:fallback;}catch{return fallback;}}
  public static void Write(string beamRoot,bool enabled){Files.Atomic(PathFor(beamRoot),new JavaScriptSerializer().Serialize(new AutoHighBeamSetting{Enabled=enabled,UpdatedUnixMs=Files.Now}));}
 }
 public sealed class LimLive {public int Schema=1;public bool Connected,Enabled;public int Mode;public double TargetKmh=30;public string Reason="OFF";public long UpdatedUnixMs;}
 public sealed class Model {
  public LimLive Lim=new LimLive();
  readonly List<Dictionary<string,object>> limCommands=new List<Dictionary<string,object>>();
  public void RefreshLim(){try{var r=new JavaScriptSerializer().Deserialize<LimLive>(Files.Read(Path.Combine(BeamRoot,"settings","BMWSpeedLimiterState.json")));long age=Files.Now-r.UpdatedUnixMs;if(r.Schema==1&&r.TargetKmh>=30&&r.TargetKmh<=300&&age>=-2000&&age<2500){Lim=r;return;}}catch{}Lim.Connected=false;Lim.Mode=0;Lim.Reason="Waiting for BeamNG Speed Limiter";}
  public void LimCommand(string action){if(action!="toggle"&&action!="plus"&&action!="minus")return;long now=Files.Now;limCommands.RemoveAll(c=>now-Convert.ToInt64(c["Time"])>2000);limCommands.Add(new Dictionary<string,object>{{"Id",Guid.NewGuid().ToString("N")},{"Time",now},{"Action",action}});Files.Atomic(Path.Combine(BeamRoot,"settings","BMWSpeedLimiterCommands.json"),new JavaScriptSerializer().Serialize(new {Commands=limCommands}));}

  public bool SteeringRequested;public int SteeringMode;public string SteeringReason="OFF";
  public void ToggleLaneSteering(){bool next=!LaneSteeringPreference.Read(BeamRoot,SteeringRequested);LaneSteeringPreference.Write(BeamRoot,next);SteeringRequested=next;RefreshLaneSteering();}
  public void RefreshLaneSteering(){SteeringRequested=LaneSteeringPreference.Read(BeamRoot,SteeringRequested);SteeringMode=SteeringRequested?1:0;SteeringReason=SteeringRequested?"Waiting for BeamNG lane steering":"OFF";try{var r=new JavaScriptSerializer().Deserialize<LaneSteeringLive>(Files.Read(Path.Combine(BeamRoot,"settings","F10LaneSteeringState.json")));long age=Files.Now-r.UpdatedUnixMs;if(r.Schema==1&&r.Mode>=0&&r.Mode<=4&&age>=-2000&&age<2500&&r.Enabled==SteeringRequested){SteeringMode=r.Mode;SteeringReason=r.Reason??"";}}catch{}}
  public sealed class ComfortSettings{public int Schema=1;public bool AutoHold,AutoStop;}
  public void RefreshComfort(){try{var r=new JavaScriptSerializer().Deserialize<ComfortSettings>(Files.Read(Path.Combine(BeamRoot,"settings","F10ComfortControls.json")));if(r!=null&&r.Schema==1){State.ScsAutoHold=r.AutoHold;State.ScsStartStop=r.AutoStop;}}catch{}}
  public void ToggleComfort(bool hold){RefreshComfort();if(hold)State.ScsAutoHold=!State.ScsAutoHold;else State.ScsStartStop=!State.ScsStartStop;SaveComfort();}
  void SaveComfort(){Files.Atomic(Path.Combine(BeamRoot,"settings","F10ComfortControls.json"),new JavaScriptSerializer().Serialize(new ComfortSettings{AutoHold=State.ScsAutoHold,AutoStop=State.ScsStartStop}));State.Revision++;}
  public string ComfortText(bool hold){RefreshComfort();bool enabled=hold?State.ScsAutoHold:State.ScsStartStop;string name=hold?"AUTO H":"Ⓐ START/STOP";if(!enabled)return name+" · OFF";try{
   var paths=new[]{Path.Combine(BeamRoot,"settings","F10LaneState.json"),Path.Combine(Files.Root,"scs-status.json")};
   foreach(var path in paths){try{var d=new JavaScriptSerializer().Deserialize<Dictionary<string,object>>(Files.Read(path));long age=Files.Now-Convert.ToInt64(d["UpdatedUnixMs"]);if(age< -2000||age>2500)continue;string key=hold?"HoldState":"StopState";if(d.ContainsKey(key)){if(!hold&&d.ContainsKey("StopSupported")&&!Convert.ToBoolean(d["StopSupported"]))return name+" · N/A";return name+(Convert.ToInt32(d[key])==2?(hold?" · HOLDING":" · STOPPED"):Convert.ToInt32(d[key])==1?" · READY":" · WAITING");}}catch{}}
  }catch{}return name+" · ENABLED";}
  public bool AutoHighBeamEnabled=true;
  public void RefreshAutoHighBeam(){AutoHighBeamEnabled=AutoHighBeamPreference.Read(BeamRoot,AutoHighBeamEnabled);}
  public void ToggleAutoHighBeam(){RefreshAutoHighBeam();bool next=!AutoHighBeamEnabled;AutoHighBeamPreference.Write(BeamRoot,next);AutoHighBeamEnabled=next;}
  public readonly Request State=new Request();public string BeamRoot=Files.DefaultBeamRoot;public string LastStatus="Ready";
  public void SetBrightness(int value){State.Brightness=value<0?-1:Math.Max(0,Math.Min(100,value));State.Revision++;}
  public void SetBars(int value){State.Bars=Math.Max(0,Math.Min(4,value));State.Revision++;}
  public void ToggleAdas(){State.Enabled=!State.Enabled;State.Revision++;}
  public void ToggleLane(){State.LaneEnabled=!State.LaneEnabled;State.Revision++;}
  public void Publish(){
   State.UpdatedUnixMs=Files.Now;string json=new JavaScriptSerializer().Serialize(State);
   Files.Atomic(Files.Controls,json);
   if(!string.IsNullOrEmpty(BeamRoot)&&Directory.Exists(BeamRoot)){
    try{Files.Atomic(Path.Combine(BeamRoot,"settings","F10AssistControl.json"),json);LastStatus="BeamNG controls linked";}catch(Exception e){LastStatus="BeamNG file: "+e.Message;}
   }else LastStatus="Select BeamNG user folder to link ADAS+";
  }
  public void Off(){State.Brightness=-1;State.ScsAutoHold=State.ScsStartStop=false;SaveComfort();State.Enabled=State.LaneEnabled=State.ControlSteering=false;State.LaneAvailable=false;State.Revision++;Publish();}
 }
}
