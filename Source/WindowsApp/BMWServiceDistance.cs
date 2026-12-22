using System;using System.IO;using System.Web.Script.Serialization;
namespace F10Assist {
 public sealed class ServiceDistance {
  public sealed class Store {public int Schema=1;public double Meters,LastMeters;public string Session="";}
  readonly object gate=new object();readonly string path;Store data=new Store();double saved;
  public ServiceDistance(string file){path=file;try{var r=new JavaScriptSerializer().Deserialize<Store>(Files.Read(file));if(r.Schema==1&&Valid(r.Meters)&&Valid(r.LastMeters)){data=r;saved=r.Meters;}}catch{}}
  static bool Valid(double v){return !double.IsNaN(v)&&!double.IsInfinity(v)&&v>=0;}
  public bool Due{get{return data.Meters>=9656064;}}
  public double Meters{get{return data.Meters;}}
  public void Update(string session,double meters){lock(gate){if(string.IsNullOrEmpty(session)||!Valid(meters))return;bool before=Due;double delta=data.Session==session?Math.Max(0,meters-data.LastMeters):meters;data.Meters+=delta;data.Session=session;data.LastMeters=meters;if(data.Meters-saved>=1000||Due!=before)Save();}}
  public void Save(){lock(gate){Files.Atomic(path,new JavaScriptSerializer().Serialize(data));saved=data.Meters;}}
 }
}
