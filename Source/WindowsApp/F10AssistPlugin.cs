using System;
using System.IO;
using System.Threading;
using SimHub.Plugins;
using GameReaderCommon;
using F10Assist;
[assembly:System.Reflection.AssemblyVersion("3.1.6.0")]
[PluginName("F10 Assist Control")]
[PluginAuthor("Science Trove ©")]
[PluginDescription("Local Windows ADAS and lane display controls. Ignition gating is enforced by formula and Arduino.")]
public sealed class F10AssistPlugin:IPlugin,IDataPlugin {
 public sealed class BeamLane {public int Brightness{get;set;}public string Gear{get;set;}public int DscState{get;set;}public int DriveMode{get;set;}public int HoldState{get;set;}public int StopState{get;set;}public int NoOvertake{get;set;}public int DisplayMetric{get;set;}public int SeatOccupied{get;set;}public int SeatbeltFastened{get;set;}public int CruiseState{get;set;}public double CruiseTargetKmh{get;set;}public double SpeedLimitKmh{get;set;}public double LeadDistanceM{get;set;}public int AccActive{get;set;}public BeamLane(){Brightness=-1;DscState=DriveMode=HoldState=StopState=-1;NoOvertake=-1;DisplayMetric=-1;SeatOccupied=-1;SeatbeltFastened=-1;CruiseState=-1;CruiseTargetKmh=-1;SpeedLimitKmh=-1;LeadDistanceM=-1;AccActive=-1;}public int Schema{get;set;}public long UpdatedUnixMs{get;set;}public int Direction{get;set;}public bool Available{get;set;}public int Ignition{get;set;}public bool Left{get;set;}public bool Right{get;set;}public string Source{get;set;}public int CollisionWarning{get;set;}public bool VehicleAhead{get;set;}}
 public sealed class CheckState {public int Schema;public bool Dct;public string Session;public double Meters,Throttle;public int ParkRejectCounter;public long UpdatedUnixMs;}
 readonly ServiceDistance serviceDistance=new ServiceDistance(Path.Combine(Files.Root,"service-distance.json"));
 public sealed class AirbagState {public int Schema;public bool Deployed;public long UpdatedUnixMs;}
 volatile AirbagState airbagState;
 void ReadAirbag(string folder){try{airbagState=new System.Web.Script.Serialization.JavaScriptSerializer().Deserialize<AirbagState>(Files.Read(Path.Combine(folder,"settings","BMWAirbagState.json")));}catch{}}
 bool AirbagDeployed{get{var a=airbagState;return a!=null&&a.Schema==1&&Files.Now-a.UpdatedUnixMs>=-2000&&Files.Now-a.UpdatedUnixMs<3500&&a.Deployed;}}
 volatile CheckState checkState;volatile LimLive limState;
 void ReadCheckControl(string folder){try{limState=new System.Web.Script.Serialization.JavaScriptSerializer().Deserialize<LimLive>(Files.Read(Path.Combine(folder,"settings","BMWSpeedLimiterState.json")));}catch{}try{var r=new System.Web.Script.Serialization.JavaScriptSerializer().Deserialize<CheckState>(Files.Read(Path.Combine(folder,"settings","F10CheckControlState.json")));long age=Files.Now-r.UpdatedUnixMs;if(r.Schema==1&&age>=-2000&&age<3500){checkState=r;serviceDistance.Update(r.Session,r.Meters);}}catch{}}
 bool CheckFresh{get{var r=checkState;return r!=null&&Files.Now-r.UpdatedUnixMs>=-2000&&Files.Now-r.UpdatedUnixMs<3500;}}
 volatile BeamLane beamLane;volatile bool autoHighBeamEnabled=true;
 Reader overlayReader;string overlayPath;
 Snapshot Controls(){var local=reader.Read();var hud=overlayReader;return ControlPolicy.Select(local,hud==null?null:hud.Read(),!truckGame&&BeamFresh);}
 bool BeamFresh{get{var b=beamLane;return b!=null&&Files.Now-b.UpdatedUnixMs>=-2000&&Files.Now-b.UpdatedUnixMs<3500;}}
 void ReadBeamLane(){try{string path=Path.Combine(Files.Root,"beamng-path.txt");string folder=File.Exists(path)?Files.Read(path).Trim():"";if(string.IsNullOrEmpty(folder))folder=Files.DefaultBeamRoot;ReadAirbag(folder);ReadCheckControl(folder);autoHighBeamEnabled=AutoHighBeamPreference.Read(folder,autoHighBeamEnabled);string hudPath=Path.Combine(folder,"settings","F10OverlayControl.json");if(overlayReader==null||overlayPath!=hudPath){overlayPath=hudPath;overlayReader=new Reader(hudPath);}overlayReader.Reload();var b=new System.Web.Script.Serialization.JavaScriptSerializer().Deserialize<BeamLane>(Files.Read(Path.Combine(folder,"settings","F10LaneState.json")));if(b!=null&&b.Schema==1&&b.Direction>=0&&b.Direction<=3&&b.Ignition>=-1&&b.Ignition<=3)beamLane=b;}catch{}}
 AssettoBridge assetto=new AssettoBridge();volatile bool assettoGame;volatile string assettoCar="";
 ScsBridge scs=new ScsBridge();volatile bool truckGame=false,atsGame=false;
 Reader reader;Timer timer;long lastAck,lastSample;
 public PluginManager PluginManager{get;set;}
 public void Init(PluginManager manager){
  this.AttachDelegate("BeamDct",()=>CheckFresh&&checkState.Dct);
  this.AttachDelegate("BeamLimActive",()=>limState!=null&&Files.Now-limState.UpdatedUnixMs>=-2000&&Files.Now-limState.UpdatedUnixMs<2500&&limState.Enabled&&limState.Mode==2);
  this.AttachDelegate("BeamLimTargetKmh",()=>limState!=null?limState.TargetKmh:30);
  this.AttachDelegate("BeamAirbagDeployed",()=>AirbagDeployed);
  this.AttachDelegate("CheckServiceDue",()=>serviceDistance.Due);
  this.AttachDelegate("CheckServiceDistanceMiles",()=>serviceDistance.Meters/1609.344);
  this.AttachDelegate("BeamParkRejectCounter",()=>CheckFresh?checkState.ParkRejectCounter:-1);
  PluginManager=manager;reader=new Reader(Files.Controls);reader.Reload();
  this.AttachDelegate("AssettoFresh",()=>assettoGame&&assetto.Fresh);
  this.AttachDelegate("AssettoHeadlights",()=>assetto.State.Headlights);
  this.AttachDelegate("AssettoLow",()=>assetto.State.Low);
  this.AttachDelegate("AssettoFlash",()=>assetto.State.Flash);
  this.AttachDelegate("AssettoLeft",()=>assetto.State.Left||assetto.State.Hazards);
  this.AttachDelegate("AssettoRight",()=>assetto.State.Right||assetto.State.Hazards);
  this.AttachDelegate("AssettoEngineWarning",()=>assetto.State.EngineWarning);
  this.AttachDelegate("AutoHighBeam",()=>autoHighBeamEnabled);
  this.AttachDelegate("Available",()=>Controls().Available);
  this.AttachDelegate("Enabled",()=>Controls().Enabled);
  this.AttachDelegate("LaneEnabled",()=>Controls().LaneEnabled);
  this.AttachDelegate("ControlSteering",()=>Controls().ControlSteering);
  this.AttachDelegate("Brightness",()=>Controls().Brightness);
  this.AttachDelegate("Bars",()=>Controls().Bars);
  this.AttachDelegate("LaneAvailable",()=>Controls().LaneAvailable);
  this.AttachDelegate("LaneDirection",()=>Controls().LaneDirection);
  this.AttachDelegate("LaneConfidence",()=>Controls().Confidence);
  this.AttachDelegate("BeamLaneFresh",()=>BeamFresh);
  this.AttachDelegate("BeamDscState",()=>BeamFresh?beamLane.DscState:-1);
  this.AttachDelegate("BeamDriveMode",()=>BeamFresh?beamLane.DriveMode:-1);
  this.AttachDelegate("BeamHoldState",()=>BeamFresh?beamLane.HoldState:-1);
  this.AttachDelegate("BeamStopState",()=>BeamFresh?beamLane.StopState:-1);
  this.AttachDelegate("BeamNoOvertake",()=>BeamFresh?beamLane.NoOvertake:-1);
  this.AttachDelegate("BeamDisplayMetric",()=>BeamFresh?beamLane.DisplayMetric:-1);
  this.AttachDelegate("BeamLaneAvailable",()=>BeamFresh&&beamLane.Available);
  this.AttachDelegate("BeamLaneDirection",()=>BeamFresh?beamLane.Direction:0);
  this.AttachDelegate("BeamBrightness",()=>BeamFresh?beamLane.Brightness:-1);
  this.AttachDelegate("BeamGear",()=>BeamFresh?(beamLane.Gear??""):"");
  this.AttachDelegate("BeamIgnition",()=>BeamFresh?beamLane.Ignition:-1);
  this.AttachDelegate("BeamSignalLeft",()=>BeamFresh&&beamLane.Left);
  this.AttachDelegate("BeamSignalRight",()=>BeamFresh&&beamLane.Right);
  this.AttachDelegate("BeamLaneSource",()=>BeamFresh?beamLane.Source:"Unavailable");
  this.AttachDelegate("BeamCollisionWarning",()=>BeamFresh?Math.Max(0,Math.Min(2,beamLane.CollisionWarning)):0);
  this.AttachDelegate("BeamVehicleAhead",()=>BeamFresh&&beamLane.VehicleAhead);
  this.AttachDelegate("BeamLeadDistanceM",()=>BeamFresh&&beamLane.VehicleAhead&&beamLane.LeadDistanceM>=0&&!double.IsNaN(beamLane.LeadDistanceM)&&!double.IsInfinity(beamLane.LeadDistanceM)?beamLane.LeadDistanceM:-1);
  this.AttachDelegate("BeamCruiseState",()=>BeamFresh?beamLane.CruiseState:-1);
  this.AttachDelegate("BeamCruiseTargetKmh",()=>BeamFresh?beamLane.CruiseTargetKmh:-1);
  this.AttachDelegate("BeamSpeedLimitKmh",()=>BeamFresh?beamLane.SpeedLimitKmh:-1);
  this.AttachDelegate("BeamAccActive",()=>BeamFresh?beamLane.AccActive:-1);
  this.AttachDelegate("BeamSeatOccupied",()=>BeamFresh?beamLane.SeatOccupied:-1);
  this.AttachDelegate("BeamSeatbeltFastened",()=>BeamFresh?beamLane.SeatbeltFastened:-1);
  this.AttachDelegate("ScsFresh",()=>scs.State.Fresh);
  this.AttachDelegate("ScsInputReady",()=>scs.State.Fresh&&scs.State.Input);
  this.AttachDelegate("ScsRpm",()=>scs.State.Rpm);
  this.AttachDelegate("ScsSpeedKmh",()=>scs.State.Speed);
  this.AttachDelegate("ScsCruiseKmh",()=>scs.State.Cruise);
  this.AttachDelegate("ScsElectric",()=>scs.State.Electric);
  this.AttachDelegate("ScsEngine",()=>scs.State.Engine);
  this.AttachDelegate("ScsLow",()=>scs.State.Low);
  this.AttachDelegate("ScsHigh",()=>scs.State.High);
  this.AttachDelegate("ScsParking",()=>scs.State.Parking);
  this.AttachDelegate("ScsParkingKnown",()=>(scs.State.Known&8192)!=0);
  this.AttachDelegate("ScsLightsKnown",()=>(scs.State.Known&1536)==1536);
  this.AttachDelegate("ScsOilC",()=>(scs.State.Known&32)!=0?scs.State.Oil:-1000);
  this.AttachDelegate("ScsHold",()=>scs.State.Hold);
  this.AttachDelegate("ScsStartStop",()=>scs.State.Stop);
  timer=new Timer(delegate{reader.Reload();ReadBeamLane();assetto.Update(assettoGame,assettoCar);scs.Update(reader.Read(),truckGame,atsGame);try{long n=Files.Now;if(n-lastAck>=1000){lastAck=n;Files.Atomic(Path.Combine(Files.Root,"plugin-heartbeat.txt"),n.ToString());Files.Atomic(Path.Combine(Files.Root,"scs-status.json"),new System.Web.Script.Serialization.JavaScriptSerializer().Serialize(new{UpdatedUnixMs=n,HoldState=scs.State.Hold,StopState=scs.State.Stop,StopSupported=scs.State.Input&&(scs.State.Known&0x1DF)==0x1DF,Fresh=scs.State.Fresh,Connected=scs.State.Connected,Paused=scs.State.Paused,Input=scs.State.Input,NativeCruise=scs.State.NativeCruise,Electric=scs.State.Electric,SpeedKmh=scs.State.Speed,CruiseKmh=scs.State.Cruise,Game=atsGame?"ATS":"ETS2"}));}}catch{}},null,0,100);
 }
 public void DataUpdate(PluginManager manager,ref GameData data){
  string game=Convert.ToString(manager.GetPropertyValue("DataCorePlugin.CurrentGame")).ToLowerInvariant();
  assettoGame=game=="assettocorsa"||game=="ac";assettoCar=Convert.ToString(manager.GetPropertyValue("DataCorePlugin.GameData.NewData.CarModel"));
  truckGame=game.Contains("ets2")||game.Contains("eurotruck")||game.Contains("americantruck")||game=="ats";
  atsGame=game.Contains("americantruck")||game=="ats";
  long now=Files.Now;if(now-lastSample<500)return;lastSample=now;
  try{
   var p=new System.Collections.Generic.Dictionary<string,object>();
   string[] keys={"DataCorePlugin.GameRunning","DataCorePlugin.CurrentGame","DataCorePlugin.GameData.NewData.Rpms","DataCorePlugin.GameData.NewData.SpeedKmh","DataCorePlugin.GameData.NewData.Gear","DataCorePlugin.GameRawData.reserved_2","DataCorePlugin.GameRawData.reserved_3","DataCorePlugin.GameRawData.reserved_4","DataCorePlugin.GameRawData.light_Signal_L","DataCorePlugin.GameRawData.light_Signal_R"};
   foreach(string key in keys)p[key]=manager.GetPropertyValue(key);
   var r=Controls();p["F10AssistPlugin.Available"]=r.Available;p["F10AssistPlugin.Enabled"]=r.Enabled;p["F10AssistPlugin.LaneEnabled"]=r.LaneEnabled;p["F10AssistPlugin.Bars"]=r.Bars;p["UpdatedUnixMs"]=now;
   Files.Atomic(Path.Combine(Files.Root,"lane-telemetry.json"),new System.Web.Script.Serialization.JavaScriptSerializer().Serialize(p));
  }catch{}
 }
 public void End(PluginManager manager){try{serviceDistance.Save();}catch{}if(timer!=null)timer.Dispose();scs.Dispose();assetto.Dispose();}
}
