using System;
using System.Drawing;
using System.Diagnostics;
using System.Runtime.InteropServices;
using System.Windows.Forms;
using System.Web.Script.Serialization;
using System.Collections.Generic;
using F10Assist;
namespace F10AssistDesktop {
 // A non-activating desktop overlay. It never sends keyboard or mouse input.
 public sealed class TruckOverlay:Form {
  [DllImport("user32.dll")]static extern IntPtr GetForegroundWindow();
  [DllImport("user32.dll")]static extern uint GetWindowThreadProcessId(IntPtr h,out uint pid);
  [DllImport("user32.dll")]static extern bool SetForegroundWindow(IntPtr h);
  [DllImport("user32.dll")]static extern bool ReleaseCapture();
  bool interactionMode;bool connected;int pendingCommand=-1;long pendingUntil;bool pendingAts,pendingCancel;
  readonly Model model;readonly Action commit;readonly Timer timer=new Timer();
  Label telemetry,heading;SoftButton adas,lane,gapMinus,gapPlus,set,res,up,down,accMode,nativeLane;
  public sealed class ViewSettings{public double Zoom=1;public bool Compact=false,HasPosition=false;public int X=-1,Y=-1;}
  readonly Dictionary<Control,Rectangle> design=new Dictionary<Control,Rectangle>();
  readonly Dictionary<Control,Font> scaledFonts=new Dictionary<Control,Font>();
  readonly Dictionary<Control,float> fontSizes=new Dictionary<Control,float>();
  ViewSettings view=new ViewSettings();Label help,zoomLabel;SoftButton compactButton;Panel grip;
  readonly bool previewOnly;
  bool layingOut,resizing;Point resizeOrigin;double resizeZoom;
  string ViewPath{get{return System.IO.Path.Combine(Files.Root,"truck-overlay-view.json");}}
  bool live,active,nativeCruise;double speed,target;bool ats;Point drag;bool dragging;
  public TruckOverlay(Model owner,Action publish,bool preview=false){
   previewOnly=preview;interactionMode=!preview;AutoScaleMode=AutoScaleMode.None;
   model=owner;commit=publish;Text="F10 Assist · ETS2 / ATS";FormBorderStyle=interactionMode?FormBorderStyle.FixedSingle:FormBorderStyle.None;
   ClientSize=new Size(510,297);BackColor=Color.FromArgb(31,35,43);ForeColor=Color.WhiteSmoke;
   Font=new Font("Segoe UI",9);TopMost=true;ShowInTaskbar=interactionMode;StartPosition=FormStartPosition.Manual;
   var area=Screen.PrimaryScreen.WorkingArea;Location=new Point(area.Right-Width-24,area.Top+24);
   heading=LabelAt("Ctrl+Alt+F10 · drag",12,7,193,24);
   heading.MouseDown+=(s,e)=>{drag=e.Location;dragging=true;heading.Capture=true;};
   heading.MouseMove+=(s,e)=>{if(dragging)Location=new Point(Left+e.X-drag.X,Top+e.Y-drag.Y);};
   heading.MouseUp+=(s,e)=>{dragging=false;heading.Capture=false;SaveView();};
   ButtonAt("−",208,5,28,25,()=>SetZoom(view.Zoom-.1));
   ButtonAt("+",240,5,28,25,()=>SetZoom(view.Zoom+.1));
   zoomLabel=LabelAt("100%",274,9,48,20);
   compactButton=ButtonAt("Compact",325,5,75,25,()=>{view.Compact=!view.Compact;ApplyView();SaveView();});
   ButtonAt("Drive",405,5,54,25,()=>GoDriving());
   /*ButtonAt("Screen",405,5,54,25,()=>MessageBox.Show("Use borderless fullscreen for the overlay.\n\nIn the game choose Windowed mode first, then use the main F10 Assist app's Fullscreen helper to fill the monitor without borders.\n\nTrue exclusive fullscreen cannot display this desktop overlay. No graphics hook is installed.","Fullscreen overlay"));*/
   var close=ButtonAt("×",465,5,34,25,()=>Hide());
   adas=ButtonAt("ADAS display OFF",12,39,160,38,()=>{model.ToggleAdas();commit();});
   lane=ButtonAt("Lane display OFF",178,39,160,38,()=>{model.ToggleLane();commit();});
   gapMinus=ButtonAt("Gap −",344,39,73,38,()=>{model.SetBars(model.State.Bars-1);commit();});
   gapPlus=ButtonAt("Gap +",423,39,75,38,()=>{model.SetBars(model.State.Bars+1);commit();});
   accMode=ButtonAt("Game ACC mode ↻",12,84,239,33,()=>Send(4));
   nativeLane=ButtonAt("Game lane assist ↻",259,84,239,33,()=>Send(5));
   set=ButtonAt("SET / ON",12,127,117,40,()=>Send(0));
   res=ButtonAt("RESUME",135,127,117,40,()=>Send(1));
   down=ButtonAt("Speed −",258,127,117,40,()=>Send(3));
   up=ButtonAt("Speed +",381,127,117,40,()=>Send(2));
   var holdButton=ButtonAt("AUTO H · OFF",12,174,239,30,()=>{model.ToggleComfort(true);commit();});holdButton.Name="autoHold";
   var stopButton=ButtonAt("Ⓐ START/STOP · OFF",259,174,239,30,()=>{model.ToggleComfort(false);commit();});stopButton.Name="autoStop";
   telemetry=LabelAt("Waiting for ETS2 / ATS companion…",12,210,486,26);
   help=LabelAt("Gap = cluster bars. ACC mode cycles the game's native distance.\nGame toggle states are not reported by SCS telemetry.\nScience Trove © · v2.0.18 · drag bottom-right to resize",12,239,486,52);
   grip=new Panel{Size=new Size(15,15),BackColor=Color.FromArgb(92,102,123),Cursor=Cursors.SizeNWSE};Controls.Add(grip);
   grip.MouseDown+=(s,e)=>{if(e.Button==MouseButtons.Left){resizing=true;resizeOrigin=Cursor.Position;resizeZoom=view.Zoom;grip.Capture=true;}};
   grip.MouseMove+=(s,e)=>{if(resizing)SetZoom(resizeZoom+(Cursor.Position.X-resizeOrigin.X)/510.0);};
   grip.MouseUp+=(s,e)=>{resizing=false;grip.Capture=false;SaveView();};
   foreach(Control c in Controls){if(c!=grip){design[c]=c.Bounds;fontSizes[c]=c.Font.Size;}}
   try{if(!previewOnly){var loaded=new JavaScriptSerializer().Deserialize<ViewSettings>(Files.Read(ViewPath));if(loaded!=null)view=loaded;}}catch{}
   ApplyView();
   if(view.HasPosition||(view.X>=0&&view.Y>=0)){var saved=new Rectangle(view.X,view.Y,Width,Height);foreach(var screen in Screen.AllScreens)if(screen.WorkingArea.IntersectsWith(saved)){Location=new Point(view.X,view.Y);break;}}
   timer.Interval=150;timer.Tick+=(s,e)=>RefreshStatus();timer.Start();
   FormClosed+=(s,e)=>{SaveView();timer.Dispose();};RefreshStatus();
  }
  public static double ValidZoom(double z){return double.IsNaN(z)||double.IsInfinity(z)?1:Math.Max(.75,Math.Min(2,z));}
  public static Size ViewSize(double zoom,bool compact){zoom=ValidZoom(zoom);return new Size((int)Math.Round(510*zoom),(int)Math.Round((compact?239:297)*zoom));}
  void SetZoom(double z){view.Zoom=ValidZoom(z);ApplyView();if(!resizing)SaveView();}
  void ApplyView(){
   if(layingOut)return;layingOut=true;SuspendLayout();view.Zoom=ValidZoom(view.Zoom);
   foreach(var pair in design){var c=pair.Key;var b=pair.Value;c.SetBounds((int)Math.Round(b.X*view.Zoom),(int)Math.Round(b.Y*view.Zoom),(int)Math.Round(b.Width*view.Zoom),(int)Math.Round(b.Height*view.Zoom));var old=c.Font;c.Font=new Font(old.FontFamily,(float)(fontSizes[c]*view.Zoom),old.Style);Font previous;if(scaledFonts.TryGetValue(c,out previous))previous.Dispose();scaledFonts[c]=c.Font;}
   ClientSize=ViewSize(view.Zoom,view.Compact);help.Visible=!view.Compact;compactButton.Text=view.Compact?"Expand":"Compact";
   zoomLabel.Text=(view.Zoom*100).ToString("0")+"%";grip.Location=new Point(ClientSize.Width-grip.Width,ClientSize.Height-grip.Height);grip.BringToFront();
   ResumeLayout();layingOut=false;
  }
  void SaveView(){if(previewOnly)return;try{view.HasPosition=true;view.X=Left;view.Y=Top;Files.Atomic(ViewPath,new JavaScriptSerializer().Serialize(view));}catch{}}
  protected override bool ShowWithoutActivation{get{return !interactionMode;}}
  public void BeginInteraction(){pendingCommand=-1;if(!interactionMode){interactionMode=true;FormBorderStyle=FormBorderStyle.FixedSingle;ShowInTaskbar=true;RecreateHandle();}Show();Activate();RefreshStatus();}
  IntPtr GameHandle(){try{foreach(var p in Process.GetProcessesByName(ats?"amtrucks":"eurotrucks2"))using(p){if(p.MainWindowHandle!=IntPtr.Zero)return p.MainWindowHandle;}}catch{}return IntPtr.Zero;}
  public bool IsInteractive{get{return interactionMode;}}
  public void ReturnToGame(){GoDriving();}
  void GoDriving(){if(!previewOnly&&IsHandleCreated)BeginInvoke((Action)GoDrivingCore);}
  void GoDrivingCore(){ReleaseCapture();IntPtr game=GameHandle();if(game==IntPtr.Zero){pendingCommand=-1;telemetry.Text="Start the truck game first";return;}if(interactionMode){interactionMode=false;FormBorderStyle=FormBorderStyle.None;ShowInTaskbar=false;RecreateHandle();}SetForegroundWindow(game);}

  protected override CreateParams CreateParams{get{var p=base.CreateParams;if(interactionMode)p.ExStyle&=~(0x08000000|0x00000080);else p.ExStyle|=0x08000000|0x00000080;return p;}}
  protected override void WndProc(ref Message m){if(m.Msg==0x21&&!interactionMode){m.Result=(IntPtr)3;return;}base.WndProc(ref m);}
  Label LabelAt(string text,int x,int y,int w,int h){var l=new Label{Text=text,Location=new Point(x,y),Size=new Size(w,h),ForeColor=ForeColor,BackColor=BackColor};Controls.Add(l);return l;}
  SoftButton ButtonAt(string text,int x,int y,int w,int h,Action action){var b=new SoftButton{Text=text,Location=new Point(x,y),Size=new Size(w,h),Font=new Font("Segoe UI",9,FontStyle.Bold),Fill=Color.FromArgb(222,227,239),TabStop=false};b.Click+=(s,e)=>action();Controls.Add(b);return b;}
  static bool TruckForeground(){try{uint pid;GetWindowThreadProcessId(GetForegroundWindow(),out pid);using(var p=Process.GetProcessById((int)pid))return p.ProcessName=="eurotrucks2"||p.ProcessName=="amtrucks";}catch{return false;}}
  public static bool CommandAllowed(int command,bool isActive,double speedKmh){return command==0?(isActive||speedKmh>=30):command==1?(!isActive&&speedKmh>=30):command<4?isActive:command<=5;}
  void Send(int command){
   if(!connected||!CommandAllowed(command,active,speed)||(command<4&&!nativeCruise))return;
   pendingCommand=command;pendingUntil=Files.Now+3000;pendingAts=ats;pendingCancel=active;
   GoDriving();
  }
  void DeliverPending(){
   if(pendingCommand<0)return;
   if(Files.Now>pendingUntil||ats!=pendingAts||!connected){pendingCommand=-1;return;}
   if(!live||!TruckForeground())return;
   int command=pendingCommand;pendingCommand=-1;
   if(!CommandAllowed(command,active,speed)||(command==0&&active!=pendingCancel))return;
   if(command==0)model.State.ScsCruiseSet++;
   if(command==1)model.State.ScsCruiseResume++;
   if(command==2)model.State.ScsCruiseUp++;
   if(command==3)model.State.ScsCruiseDown++;
   if(command==4)model.State.ScsAccCommand++;
   if(command==5)model.State.ScsLaneCommand++;
   model.State.Revision++;commit();
  }
  void RefreshStatus(){
   foreach(Control c in Controls)if(c.Name=="autoHold"||c.Name=="autoStop"){c.Text=model.ComfortText(c.Name=="autoHold");}

   live=false;connected=false;active=false;
   try{var data=new JavaScriptSerializer().Deserialize<Dictionary<string,object>>(Files.Read(System.IO.Path.Combine(Files.Root,"scs-status.json")));
    long age=Files.Now-Convert.ToInt64(data["UpdatedUnixMs"]);ats=Convert.ToString(data["Game"])=="ATS";
    connected=age>=0&&age<1500&&Convert.ToBoolean(data["Connected"])&&Convert.ToBoolean(data["Input"])&&Convert.ToInt32(data["Electric"])!=0;
    live=connected&&Convert.ToBoolean(data["Fresh"]);
    nativeCruise=data.ContainsKey("NativeCruise")&&Convert.ToBoolean(data["NativeCruise"]);
    speed=Convert.ToDouble(data["SpeedKmh"]);target=Convert.ToDouble(data["CruiseKmh"]);active=connected&&target>0;
   }catch{}
   DeliverPending();
   bool foreground=TruckForeground();bool ready=connected&&(interactionMode||foreground);
   set.Enabled=ready&&nativeCruise&&(active||speed>=30);res.Enabled=ready&&nativeCruise&&!active&&speed>=30;up.Enabled=down.Enabled=ready&&nativeCruise&&active;
   accMode.Enabled=nativeLane.Enabled=ready;
   adas.Enabled=lane.Enabled=gapMinus.Enabled=gapPlus.Enabled=ready;
   adas.Text="ADAS display "+(model.State.Enabled?"ON":"OFF");lane.Text="Lane display "+(model.State.LaneEnabled?"ON":"OFF");
   adas.Fill=model.State.Enabled?Color.FromArgb(199,231,199):Color.FromArgb(222,227,239);lane.Fill=model.State.LaneEnabled?Color.FromArgb(199,231,199):Color.FromArgb(222,227,239);
   gapMinus.Enabled=ready&&model.State.Bars>0;gapPlus.Enabled=ready&&model.State.Bars<4;
   set.Text=active?"CRUISE OFF":"SET / ON";
   telemetry.Text=pendingCommand>=0?"Returning to game; waiting to send command…":!connected?"Waiting: ignition ON, SimHub + companion":!nativeCruise?"Update companion DLL using Setup.exe":(interactionMode?"Click controls · Drive to return":"Ctrl+Alt+F10 to click")+" · "+(ats?"ATS":"ETS2")+" · "+(active?(target/(ats?1.609344:1)).ToString("0")+(ats?" mph":" km/h"):"cruise OFF")+" · bars "+model.State.Bars;

   adas.Invalidate();lane.Invalidate();
  }
 }
}
