using System;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.IO;
using System.Threading;
using System.Threading.Tasks;
using System.Windows.Forms;
using System.Runtime.InteropServices;
using F10Assist;
[assembly:System.Reflection.AssemblyVersion("3.1.3.0")]
[assembly:System.Reflection.AssemblyCopyright("Science Trove ©")]
namespace F10AssistDesktop {
 public sealed class SoftButton:Button{
  public void InvokeCommand(){if(Enabled)OnClick(EventArgs.Empty);}
  public int AssistIcon;public bool DscIcon;public bool DeferMouseClick;public Color Fill=Color.FromArgb(232,225,248);public SoftButton(){FlatStyle=FlatStyle.Flat;FlatAppearance.BorderSize=0;Cursor=Cursors.Hand;Font=new Font("Segoe UI",12,FontStyle.Bold);ForeColor=Color.FromArgb(51,49,65);}
  public static GraphicsPath Shape(Rectangle r,int radius){var p=new GraphicsPath();int d=radius*2;p.AddArc(r.X,r.Y,d,d,180,90);p.AddArc(r.Right-d,r.Y,d,d,270,90);p.AddArc(r.Right-d,r.Bottom-d,d,d,0,90);p.AddArc(r.X,r.Bottom-d,d,d,90,90);p.CloseFigure();return p;}
  // Dispatch on mouse-down: game capture/focus transitions can swallow mouse-up.
  // Suppress the base mouse-up click to guarantee one command per press.
  protected override void OnMouseDown(MouseEventArgs e){if(DeferMouseClick){base.OnMouseDown(e);return;}if(e.Button==MouseButtons.Left){if(Enabled){Focus();OnClick(EventArgs.Empty);}return;}base.OnMouseDown(e);}
  protected override void OnMouseUp(MouseEventArgs e){if(DeferMouseClick){base.OnMouseUp(e);return;}if(e.Button!=MouseButtons.Left)base.OnMouseUp(e);}
  protected override void OnPaint(PaintEventArgs e){e.Graphics.SmoothingMode=SmoothingMode.AntiAlias;using(var p=Shape(new Rectangle(0,0,Width-1,Height-1),14))using(var b=new SolidBrush(Enabled?Fill:Color.FromArgb(233,233,233)))e.Graphics.FillPath(b,p);if(DscIcon){
   var g=e.Graphics;var color=Enabled?ForeColor:Color.Gray;float x=Width/2f-31,y=5;
   using(var pen=new Pen(color,1.8f)){pen.StartCap=pen.EndCap=LineCap.Round;
    g.DrawPolygon(pen,new PointF[]{new PointF(x+8,y+3),new PointF(x+21,y+3),new PointF(x+25,y+11),new PointF(x+25,y+20),new PointF(x+4,y+20),new PointF(x+4,y+11)});
    g.DrawLine(pen,x+8,y+10,x+21,y+10);g.DrawLine(pen,x+4,y+15,x+9,y+15);g.DrawLine(pen,x+20,y+15,x+25,y+15);
    g.DrawBezier(pen,x+8,y+23,x-1,y+26,x+16,y+27,x+6,y+30);g.DrawBezier(pen,x+22,y+23,x+13,y+26,x+30,y+27,x+20,y+30);
   }
   using(var f=new Font("Segoe UI",10,FontStyle.Bold))TextRenderer.DrawText(g,"OFF",f,new Rectangle((int)x+32,7,40,22),color,TextFormatFlags.VerticalCenter);
   using(var f=new Font("Segoe UI",8,FontStyle.Bold))TextRenderer.DrawText(g,Text,f,new Rectangle(0,34,Width,14),color,TextFormatFlags.HorizontalCenter|TextFormatFlags.VerticalCenter);
  }else if(AssistIcon>0){
   var g=e.Graphics;using(var pen=new Pen(Enabled?Color.FromArgb(120,112,130):Color.FromArgb(172,174,184),2)){pen.StartCap=pen.EndCap=LineCap.Round;
    if(AssistIcon==1){g.DrawRectangle(pen,20,19,22,15);g.DrawLines(pen,new Point[]{new Point(22,19),new Point(26,13),new Point(36,13),new Point(40,19)});g.DrawLine(pen,25,39,37,39);g.DrawLine(pen,23,44,39,44);}
    else{pen.DashStyle=DashStyle.Dash;g.DrawLine(pen,20,40,27,15);g.DrawLine(pen,42,40,35,15);}
   }
   TextRenderer.DrawText(g,Text,Font,new Rectangle(57,0,Width-76,Height),Enabled?ForeColor:Color.FromArgb(155,157,168),TextFormatFlags.Left|TextFormatFlags.VerticalCenter);
   using(var dot=new SolidBrush(Enabled&&Text.EndsWith("ON")?Color.FromArgb(88,159,113):Color.FromArgb(172,174,184)))g.FillEllipse(dot,Width-18,9,6,6);
  }else TextRenderer.DrawText(e.Graphics,Text,Font,ClientRectangle,Enabled?ForeColor:Color.FromArgb(155,157,168),TextFormatFlags.HorizontalCenter|TextFormatFlags.VerticalCenter);if(Focused&&ShowFocusCues){using(var focus=Shape(new Rectangle(2,2,Width-5,Height-5),12))using(var pen=new Pen(Color.FromArgb(132,112,180),2))e.Graphics.DrawPath(pen,focus);}}
 }
 public sealed class Preview:Control{
  public Request State;public Preview(){DoubleBuffered=true;BackColor=Color.FromArgb(236,242,248);}
  public static void Road(Graphics g,Rectangle r,int bars,bool on,bool lane){
   g.SmoothingMode=SmoothingMode.AntiAlias;float cx=r.Left+r.Width/2f,top=r.Top+18,scale=r.Height/155f;
   using(var amber=new Pen(on?Color.FromArgb(219,158,66):Color.FromArgb(190,195,205),3*scale)){
    if(lane){g.DrawLine(amber,cx-25*scale,top+54*scale,cx-66*scale,top+128*scale);g.DrawLine(amber,cx+25*scale,top+54*scale,cx+66*scale,top+128*scale);}
    g.DrawRectangle(amber,cx-21*scale,top+5*scale,42*scale,29*scale);g.DrawLine(amber,cx-16*scale,top+5*scale,cx-10*scale,top-5*scale);g.DrawLine(amber,cx-10*scale,top-5*scale,cx+10*scale,top-5*scale);g.DrawLine(amber,cx+10*scale,top-5*scale,cx+16*scale,top+5*scale);
    for(int i=0;i<4;i++){float y=top+57*scale+i*19*scale,w=(28+i*9)*scale;using(var b=new SolidBrush(on&&i<bars?Color.FromArgb(230,172,80):Color.FromArgb(213,222,231)))g.FillRectangle(b,cx-w/2,y,w,7*scale);}
   }
  }
  protected override void OnPaint(PaintEventArgs e){base.OnPaint(e);Road(e.Graphics,ClientRectangle,State.Bars,State.Enabled,State.LaneEnabled);}
 }
 public sealed class MainForm:Form{
  [StructLayout(LayoutKind.Sequential)]struct Margins{public int Left,Right,Top,Bottom;}
  [DllImport("dwmapi.dll")]static extern int DwmSetWindowAttribute(IntPtr hwnd,int attribute,ref int value,int size);
  [DllImport("dwmapi.dll")]static extern int DwmExtendFrameIntoClientArea(IntPtr hwnd,ref Margins margins);
  bool glass;public bool DesignGlass;
  public Action ShowSurface;public Action OverlayOpened;
  readonly System.Collections.Generic.Dictionary<string,Control> surface=new System.Collections.Generic.Dictionary<string,Control>();
  public Control Surface(string id){return surface[id];}
  bool hudOwnsSurface;Request activeHudState;
  public int LaneSteeringMode{get{return model.SteeringMode;}}
  public bool AutoHighBeamEnabled{get{return model.AutoHighBeamEnabled;}}
  public Request SurfaceState{get{return hudOwnsSurface&&activeHudState!=null?activeHudState:model.State;}}
  public void SurfaceDscDown(){BeginBeamPress();}
  public void SurfaceDscUp(){EndBeamPress();}
  public void SurfaceDscCancel(){CancelBeamPress();}
  public void SurfaceOverlay(){OpenOverlay();}
  void ApplyGlass(){glass=false;}
  protected override void OnPaintBackground(PaintEventArgs e){if(glass)e.Graphics.Clear(Color.Black);else{using(var brush=new LinearGradientBrush(ClientRectangle,Color.FromArgb(246,241,251),Color.FromArgb(232,241,244),40f))e.Graphics.FillRectangle(brush,ClientRectangle);}}
  protected override void OnPaint(PaintEventArgs e){base.OnPaint(e);e.Graphics.SmoothingMode=SmoothingMode.AntiAlias;e.Graphics.ScaleTransform(ClientSize.Width/900f,ClientSize.Height/620f);foreach(var rect in new[]{new Rectangle(24,88,520,268),new Rectangle(24,372,520,154),new Rectangle(560,88,316,206),new Rectangle(560,310,316,216),new Rectangle(24,538,852,48)}){using(var path=SoftButton.Shape(rect,18))using(var brush=new SolidBrush(Color.FromArgb(253,252,255)))using(var pen=new Pen(Color.FromArgb(225,224,234))){e.Graphics.FillPath(brush,path);e.Graphics.DrawPath(pen,path);}}}
  protected override void OnShown(EventArgs e){base.OnShown(e);var area=Screen.FromControl(this).WorkingArea;if(Width>area.Width-24||Height>area.Height-24){float factor=Math.Min((area.Width-24f)/Width,(area.Height-24f)/Height);Scale(new SizeF(factor,factor));}Location=new Point(area.Left+(area.Width-Width)/2,area.Top+(area.Height-Height)/2);}
  [DllImport("user32.dll")]static extern bool RegisterHotKey(IntPtr h,int id,uint modifiers,uint key);
  [DllImport("user32.dll")]static extern bool UnregisterHotKey(IntPtr h,int id);
  protected override void OnHandleCreated(EventArgs e){base.OnHandleCreated(e);ApplyGlass();if(!rendering){bool ok=RegisterHotKey(Handle,408,0x4003,0x79);try{Files.Atomic(Path.Combine(Files.Root,"overlay-hotkey.txt"),ok?"Ctrl+Alt+F10 registered":"Ctrl+Alt+F10 registration failed");}catch{}}}
  protected override void OnHandleDestroyed(EventArgs e){UnregisterHotKey(Handle,408);base.OnHandleDestroyed(e);}
  protected override void WndProc(ref Message m){if(m.Msg==0x312&&m.WParam.ToInt32()==408){if(truckOverlay!=null&&!truckOverlay.IsDisposed&&truckOverlay.IsInteractive)truckOverlay.ReturnToGame();else OpenOverlay();return;}base.WndProc(ref m);}
  void OpenOverlay(){if(OverlayOpened!=null)OverlayOpened();if(truckOverlay==null||truckOverlay.IsDisposed)truckOverlay=new TruckOverlay(model,Commit);WindowState=FormWindowState.Minimized;truckOverlay.BeginInteraction();}

  readonly Model model=new Model();readonly System.Windows.Forms.Timer timer=new System.Windows.Forms.Timer();
  SoftButton laneSteeringButton,autoHighBeam,dimMinus,dimPlus,dimDefault;Label dimLabel;
  SoftButton adas,lane,minus,plus;Label count,status,visionStatus;Preview preview;CheckBox vision;
  readonly FullscreenHelper fullscreenHelper=new FullscreenHelper();
  TruckOverlay truckOverlay;
  SoftButton beamDsc,beamUp,beamDown;Label beamDriveLabel,beamDriveNotice;
  int beamVehicleId=-1;
  bool beamDriveFresh,beamDscSupported,beamModeSupported,beamPressing,beamLongSent;
  readonly System.Windows.Forms.Timer beamPressTimer=new System.Windows.Forms.Timer{Interval=2500};

  bool rendering,visionBusy,calibrateRequested;double calibration;bool calibrated;long calibrateAfter,lastVision,lastCapture;int side;NotifyIcon tray;
  public MainForm(bool render){
   rendering=render;Text="F10 Assist · Science Trove";ClientSize=new Size(900,620);AutoScaleMode=AutoScaleMode.Dpi;AutoScroll=false;FormBorderStyle=FormBorderStyle.FixedSingle;MaximizeBox=false;BackColor=Color.FromArgb(244,242,249);Font=new Font("Segoe UI",10);ForeColor=Color.FromArgb(44,48,66);StartPosition=FormStartPosition.CenterScreen;DoubleBuffered=true;
   try{Icon=Icon.ExtractAssociatedIcon(Application.ExecutablePath);}catch{}
   LabelAt("F10 Assist",24,17,470,39,27,ForeColor);
   LabelAt("A little closer to your BMW.",26,60,500,20,10,Color.FromArgb(112,117,137));
   var release=LabelAt("NON-CAS  ·  v3.1 UI",652,25,224,27,9,Color.FromArgb(117,111,143));release.TextAlign=ContentAlignment.MiddleRight;
   adas=ButtonAt("ADAS  OFF",40,105,236,55,Color.FromArgb(249,229,204));adas.AssistIcon=1;
   lane=ButtonAt("LANE ASSIST  OFF",292,105,236,55,Color.FromArgb(222,239,228));lane.AssistIcon=2;
   adas.Click+=(sender,e)=>{model.ToggleAdas();Commit();};lane.Click+=(sender,e)=>{model.ToggleLane();Commit();};
   LabelAt("FOLLOWING DISTANCE",42,185,270,22,9,Color.FromArgb(121,119,140));
   count=LabelAt("0 / 4",40,214,274,46,25,ForeColor);
   LabelAt("Your selected gap · also controls ADAS+",42,263,270,21,9,Color.FromArgb(120,122,141));
   preview=new Preview{State=model.State,Location=new Point(324,178),Size=new Size(194,158),BackColor=Color.FromArgb(253,252,255)};Controls.Add(preview);
   minus=ButtonAt("−",40,298,123,40,Color.FromArgb(235,229,250));plus=ButtonAt("+",175,298,123,40,Color.FromArgb(235,229,250));
   minus.Click+=(sender,e)=>{model.SetBars(model.State.Bars-1);Commit();};plus.Click+=(sender,e)=>{model.SetBars(model.State.Bars+1);Commit();};
   LabelAt("DRIVING DYNAMICS",42,389,480,19,9,Color.FromArgb(121,119,140));
   beamDriveLabel=LabelAt("BeamNG · waiting for vehicle",42,412,480,27,12,ForeColor);
   beamDsc=ButtonAt("DSC / TRACTION",40,449,216,49,Color.FromArgb(249,229,204));beamDsc.DeferMouseClick=true;beamDsc.DscIcon=true;beamDsc.AccessibleName="DSC OFF";
   beamDown=ButtonAt("Comfort ▼",268,449,124,49,Color.FromArgb(235,229,250));beamUp=ButtonAt("Sport ▲",404,449,124,49,Color.FromArgb(235,229,250));
   beamUp.Font=beamDown.Font=new Font("Segoe UI",10,FontStyle.Bold);
   beamDriveNotice=LabelAt("DSC: tap for Traction · hold 2.5 s for OFF",42,503,480,17,8,Color.FromArgb(117,120,138));beamDriveNotice.AutoEllipsis=true;
   LabelAt("GAME TOOLS",578,106,280,21,9,Color.FromArgb(121,119,140));
   var overlayButton=ButtonAt("Open ETS2 / ATS overlay",576,140,284,44,Color.FromArgb(222,239,228));overlayButton.Font=new Font("Segoe UI",11,FontStyle.Bold);overlayButton.Click+=(sender,e)=>OpenOverlay();
   var nativeAcc=ButtonAt("ETS2 fullscreen",576,198,136,34,Color.FromArgb(249,229,204));var nativeLane=ButtonAt("ATS fullscreen",724,198,136,34,Color.FromArgb(225,236,250));nativeAcc.Font=nativeLane.Font=new Font("Segoe UI",9,FontStyle.Bold);
   nativeAcc.Click+=(sender,e)=>Fullscreen(false);nativeLane.Click+=(sender,e)=>Fullscreen(true);
   var folder=ButtonAt("Choose BeamNG folder",576,244,284,33,Color.FromArgb(239,235,245));folder.Font=new Font("Segoe UI",9,FontStyle.Bold);
   folder.Click+=(sender,e)=>{using(var dialog=new FolderBrowserDialog{Description="Select BeamNG user folder (contains mods and settings)",SelectedPath=model.BeamRoot})if(dialog.ShowDialog()==DialogResult.OK){model.BeamRoot=dialog.SelectedPath;Files.Atomic(Path.Combine(Files.Root,"beamng-path.txt"),model.BeamRoot);Commit();}};
   LabelAt("LANE SETTINGS",578,329,280,21,9,Color.FromArgb(121,119,140));
   vision=new CheckBox{Text="Painted-line detector · ETS2 / ATS",Checked=true,Location=new Point(578,398),Size=new Size(280,24),BackColor=Color.FromArgb(253,252,255),Font=new Font("Segoe UI",9)};Controls.Add(vision);
   var calibrate=ButtonAt("Calibrate lane centre",576,437,284,35,Color.FromArgb(225,236,250));calibrate.Font=new Font("Segoe UI",10,FontStyle.Bold);
   calibrate.Click+=(sender,e)=>{calibrateAfter=Files.Now+3000;calibrateRequested=true;calibrated=false;visionStatus.Text="Return to game · hold the lane centre";};
   visionStatus=LabelAt("Painted-line detector needs calibration",578,484,278,31,8,Color.FromArgb(117,120,138));
   status=LabelAt("SimHub bridge · waiting",42,551,594,24,9,ForeColor);status.AutoEllipsis=true;
   var copy=ButtonAt("Copy SimHub formula",650,547,210,30,Color.FromArgb(235,229,250));copy.Font=new Font("Segoe UI",9,FontStyle.Bold);
   copy.Click+=(sender,e)=>{using(var stream=typeof(Program).Assembly.GetManifestResourceStream("F10Assist.Formula.js"))using(var reader=new StreamReader(stream))Clipboard.SetText(reader.ReadToEnd());MessageBox.Show("Formula copied. Paste it into SimHub Custom Protocol with JavaScript enabled.","F10 Assist Control");};
   LabelAt("Science Trove ©",26,597,360,17,8,Color.FromArgb(125,127,145));
   var hint=LabelAt("Ignition ON to drive · minimize to keep running",440,597,436,17,8,Color.FromArgb(125,127,145));hint.TextAlign=ContentAlignment.MiddleRight;
   beamDsc.MouseDown+=(s,e)=>{if(e.Button==MouseButtons.Left)BeginBeamPress();};beamDsc.MouseUp+=(s,e)=>{if(e.Button==MouseButtons.Left)EndBeamPress();};beamDsc.MouseLeave+=(s,e)=>CancelBeamPress();
   beamDsc.KeyDown+=(s,e)=>{if(e.KeyCode==Keys.Space||e.KeyCode==Keys.Enter){e.SuppressKeyPress=true;BeginBeamPress();}};beamDsc.KeyUp+=(s,e)=>{if(e.KeyCode==Keys.Space||e.KeyCode==Keys.Enter){e.SuppressKeyPress=true;EndBeamPress();}};
   beamPressTimer.Tick+=(s,e)=>{beamPressTimer.Stop();if(beamPressing){beamLongSent=true;SendBeam("dscLong");}};
   Deactivate+=(s,e)=>CancelBeamPress();beamUp.Click+=(s,e)=>SendBeam("modeUp");beamDown.Click+=(s,e)=>SendBeam("modeDown");
   dimMinus=ButtonAt("−",0,0,30,30,BackColor);dimPlus=ButtonAt("+",0,0,30,30,BackColor);dimDefault=ButtonAt("Default",0,0,50,30,BackColor);dimLabel=LabelAt("Default",0,0,60,25,9,ForeColor);
   dimMinus.Click+=(sender,e)=>{model.SetBrightness((model.State.Brightness>=0?model.State.Brightness:100)-10);Commit();};
   dimPlus.Click+=(sender,e)=>{model.SetBrightness((model.State.Brightness>=0?model.State.Brightness:100)+10);Commit();};dimDefault.Click+=(sender,e)=>{model.SetBrightness(-1);Commit();};
   foreach(string action in new[]{"toggle","minus","plus"}){string command=action;var limButton=ButtonAt(action=="toggle"?"LIM":action=="plus"?"+":"−",0,0,40,28,BackColor);limButton.Click+=(sender,e)=>{try{if(rendering){if(command=="toggle"){model.Lim.Enabled=!model.Lim.Enabled;model.Lim.Mode=model.Lim.Enabled?2:0;}else model.Lim.TargetKmh=Math.Max(30,Math.Min(300,model.Lim.TargetKmh+(command=="plus"?1:-1)));model.Lim.Connected=true;}else model.LimCommand(command);RefreshUi();}catch(Exception ex){MessageBox.Show(ex.Message,"Speed Limiter");}};surface["lim"+action]=limButton;}
   surface["limStatus"]=LabelAt("30 km/h · OFF",0,0,200,24,10,ForeColor);
   laneSteeringButton=ButtonAt("Lane steering · BeamNG ADAS+ OFF",0,0,30,30,BackColor);
   laneSteeringButton.Click+=(sender,e)=>{try{if(rendering){model.SteeringRequested=!model.SteeringRequested;model.SteeringMode=model.SteeringRequested?2:0;model.SteeringReason=model.SteeringRequested?"ADAS+ lane steering active":"OFF";}else model.ToggleLaneSteering();Commit();}catch(Exception ex){MessageBox.Show(ex.Message,"Lane steering");}};
   surface["laneSteering"]=laneSteeringButton;var steerStatus=LabelAt("OFF",0,0,200,25,9,ForeColor);surface["steeringStatus"]=steerStatus;
   foreach(bool isHold in new[]{true,false}){bool h=isHold;var button=ButtonAt(h?"AUTO H · OFF":"Ⓐ START/STOP · OFF",0,0,180,30,BackColor);button.Click+=(sender,e)=>{try{model.ToggleComfort(h);Commit();}catch(Exception ex){MessageBox.Show(ex.Message,"Comfort controls");}};surface[h?"autoHold":"autoStop"]=button;}
   autoHighBeam=ButtonAt("Auto High Beam ON",0,0,30,30,BackColor);
   autoHighBeam.Click+=(sender,e)=>{try{if(rendering)model.AutoHighBeamEnabled=!model.AutoHighBeamEnabled;else model.ToggleAutoHighBeam();Commit();}catch(Exception ex){MessageBox.Show(ex.Message,"Auto High Beam");}};
   surface["autoHighBeam"]=autoHighBeam;
   surface["dimMinus"]=dimMinus;surface["dimPlus"]=dimPlus;surface["dimDefault"]=dimDefault;surface["dimLabel"]=dimLabel;
   surface["adas"]=adas;surface["lane"]=lane;surface["minus"]=minus;surface["plus"]=plus;surface["count"]=count;surface["drive"]=beamDriveLabel;surface["driveNotice"]=beamDriveNotice;surface["dsc"]=beamDsc;surface["comfort"]=beamDown;surface["sport"]=beamUp;surface["overlay"]=overlayButton;surface["ets"]=nativeAcc;surface["ats"]=nativeLane;surface["folder"]=folder;surface["vision"]=vision;surface["calibrate"]=calibrate;surface["visionStatus"]=visionStatus;surface["status"]=status;surface["copy"]=copy;
   try{var path=Path.Combine(Files.Root,"beamng-path.txt");if(File.Exists(path))model.BeamRoot=Files.Read(path).Trim();}catch{}
   if(!render){model.RefreshComfort();model.RefreshAutoHighBeam();model.RefreshLaneSteering();model.RefreshLim();}
   if(render){model.State.Enabled=model.State.LaneEnabled=true;model.State.Bars=2;status.Text="SimHub bridge connected · ignition gated";RefreshUi();return;}
   tray=new NotifyIcon{Icon=Icon,Text="F10 Assist Control",Visible=true};var menu=new ContextMenuStrip();menu.Items.Add("Open",null,(s,e)=>{if(ShowSurface!=null)ShowSurface();else{Show();WindowState=FormWindowState.Normal;Activate();}});menu.Items.Add("ETS2 / ATS overlay",null,(s,e)=>{OpenOverlay();});menu.Items.Add("Restore game windows",null,(s,e)=>fullscreenHelper.Restore());menu.Items.Add("All off",null,(s,e)=>{model.State.ScsAutoHold=model.State.ScsStartStop=false;model.State.Enabled=model.State.LaneEnabled=false;model.State.Revision++;Commit();});menu.Items.Add("Exit",null,(s,e)=>Close());tray.ContextMenuStrip=menu;tray.DoubleClick+=(s,e)=>{if(ShowSurface!=null)ShowSurface();else{Show();WindowState=FormWindowState.Normal;}};
   timer.Interval=250;timer.Tick+=(s,e)=>Tick();timer.Start();Commit();
   FormClosing+=(s,e)=>{beamPressTimer.Dispose();if(truckOverlay!=null)truckOverlay.Close();fullscreenHelper.Dispose();timer.Stop();if(!rendering)try{model.Off();}catch{}if(tray!=null)tray.Dispose();};
  }
  void BeginBeamPress(){if(beamPressing||!beamDriveFresh||!beamDscSupported)return;beamPressing=true;beamLongSent=false;beamPressTimer.Start();}
  void EndBeamPress(){if(!beamPressing)return;beamPressTimer.Stop();beamPressing=false;if(!beamLongSent)SendBeam("dscShort");}
  void CancelBeamPress(){beamPressTimer.Stop();beamPressing=false;}
  void SendBeam(string action){if(!beamDriveFresh)return;model.State.BeamVehicleId=beamVehicleId;model.State.BeamAction=action;model.State.BeamActionSerial++;model.State.Revision++;Commit();}
  void RefreshBeamDriving(){
   if(beamDsc==null)return;beamVehicleId=-1;beamDriveFresh=beamDscSupported=beamModeSupported=false;
   try{var d=new System.Web.Script.Serialization.JavaScriptSerializer().Deserialize<System.Collections.Generic.Dictionary<string,object>>(Files.Read(Path.Combine(model.BeamRoot,"settings","F10LaneState.json")));long age=Files.Now-Convert.ToInt64(d["UpdatedUnixMs"]);beamDriveFresh=age>=-2000&&age<1500&&Convert.ToInt32(d["Ignition"])>=2;
    if(d.ContainsKey("VehicleId"))beamVehicleId=Convert.ToInt32(d["VehicleId"]);
    beamDscSupported=d.ContainsKey("DscSupported")&&Convert.ToBoolean(d["DscSupported"]);beamModeSupported=d.ContainsKey("DriveSupported")&&Convert.ToBoolean(d["DriveSupported"]);
    if(d.ContainsKey("DriveLabel"))beamDriveLabel.Text="BeamNG · "+Convert.ToString(d["DriveLabel"]);
    if(d.ContainsKey("DriveNotice"))beamDriveNotice.Text=Convert.ToString(d["DriveNotice"])+" · DSC hold: 2.5 s";
    int state=d.ContainsKey("DscState")?Convert.ToInt32(d["DscState"]):-1;beamDsc.Text=state==2?"DSC / TC OFF":state==1?"TRACTION":state==0?"DSC / TC ON":"DSC · GAME";
   }catch{}
   if(!beamDriveFresh){beamDriveLabel.Text="BeamNG · waiting for ignition";beamDriveNotice.Text="Controls become available with a supported vehicle";}
   beamDsc.Enabled=beamDriveFresh&&beamDscSupported;beamUp.Enabled=beamDown.Enabled=beamDriveFresh&&beamModeSupported;
  }
  void Fullscreen(bool ats){try{MessageBox.Show(fullscreenHelper.Apply(ats),"Fullscreen overlay mode");}catch(Exception ex){MessageBox.Show(ex.Message,"Fullscreen helper");}}
  Label LabelAt(string text,int x,int y,int w,int h,int size,Color color){var l=new Label{Text=text,Location=new Point(x,y),Size=new Size(w,h),Font=new Font("Segoe UI",size,size>=20?FontStyle.Bold:FontStyle.Regular),ForeColor=color,BackColor=Color.Transparent};Controls.Add(l);return l;}
  SoftButton ButtonAt(string text,int x,int y,int w,int h,Color fill){var b=new SoftButton{Text=text,Location=new Point(x,y),Size=new Size(w,h),Fill=fill};Controls.Add(b);return b;}
  public int LimMode{get{return model.Lim.Mode;}}
  void RefreshUi(){surface["autoHold"].Text=model.ComfortText(true);surface["autoStop"].Text=model.ComfortText(false);if(surface.ContainsKey("limStatus")){surface["limStatus"].Text=model.Lim.TargetKmh.ToString("0")+" km/h · "+(model.Lim.Mode==2?"ACTIVE":model.Lim.Enabled?"STANDBY":"OFF");surface["limStatus"].AccessibleDescription=model.Lim.Reason;foreach(string name in new[]{"limtoggle","limplus","limminus"})surface[name].Enabled=rendering||model.Lim.Connected;}
if(laneSteeringButton!=null){laneSteeringButton.Text="Lane steering · BeamNG ADAS+ "+(model.SteeringMode==2?"ACTIVE":model.SteeringMode==3?"TAKE OVER":model.SteeringMode==4?"INACTIVE":model.SteeringRequested?"ARMED":"OFF");surface["steeringStatus"].Text=model.SteeringReason;}if(autoHighBeam!=null)autoHighBeam.Text="Auto High Beam "+(model.AutoHighBeamEnabled?"ON":"OFF");if(dimLabel!=null){dimLabel.Text=model.State.Brightness<0?"Default":model.State.Brightness+"%";dimMinus.Enabled=model.State.Brightness!=0;dimPlus.Enabled=model.State.Brightness<100;dimDefault.Enabled=model.State.Brightness>=0;}adas.Text="ADAS  "+(model.State.Enabled?"ON":"OFF");lane.Text="LANE ASSIST  "+(model.State.LaneEnabled?"ON":"OFF");count.Text=model.State.Bars+" / 4   ·   "+(.5+.5*model.State.Bars).ToString("0.0")+" s";plus.Enabled=model.State.Bars<4;minus.Enabled=model.State.Bars>0;adas.Fill=model.State.Enabled?Color.FromArgb(249,218,171):Color.FromArgb(245,235,221);lane.Fill=model.State.LaneEnabled?Color.FromArgb(202,233,213):Color.FromArgb(232,240,235);adas.Invalidate();lane.Invalidate();preview.Invalidate();}
  void Commit(){RefreshUi();if(rendering)return;try{model.Publish();}catch(Exception ex){status.Text="Control file: "+ex.Message;}}
  void Tick(){
   model.RefreshComfort();model.RefreshAutoHighBeam();model.RefreshLaneSteering();model.RefreshLim();
   RefreshBeamDriving();
   bool beamFresh=false;string beamStatus=null;
   try{var data=new System.Web.Script.Serialization.JavaScriptSerializer().Deserialize<System.Collections.Generic.Dictionary<string,object>>(Files.Read(Path.Combine(model.BeamRoot,"settings","F10LaneState.json")));long age=Files.Now-Convert.ToInt64(data["UpdatedUnixMs"]);beamFresh=Convert.ToInt32(data["Schema"])==1&&age>=-2000&&age<3500;if(beamFresh){bool valid=Convert.ToBoolean(data["Available"]);int dir=Convert.ToInt32(data["Direction"]);beamStatus="BeamNG · "+Convert.ToString(data["Source"])+" · "+(!valid?"lane unavailable":dir==1?"LEFT departure":dir==2?"RIGHT departure":dir==3?"both sides":"centred");}}catch{}
   long now=Files.Now;if(now-lastVision>750){model.State.LaneAvailable=false;model.State.LaneDirection=0;}
   if(!beamFresh&&vision.Checked&&model.State.LaneEnabled&&!visionBusy&&now-lastCapture>=200){visionBusy=true;lastCapture=now;
    Task.Run(()=>{var result=LaneVision.Capture();try{BeginInvoke((Action)(()=>{
     visionBusy=false;visionStatus.Text=result.Status;
     if(result.Valid){lastVision=Files.Now;if(calibrateRequested&&lastVision>=calibrateAfter){calibration=result.Offset;calibrated=true;calibrateRequested=false;side=0;}
      double n=result.Offset-calibration;
      if(Math.Abs(n)>=.8)side=n<0?1:2;else if(Math.Abs(n)<=.65)side=0;
      model.State.LaneAvailable=calibrated;model.State.LaneDirection=calibrated?side:0;model.State.LaneConfidence=result.Confidence;
      visionStatus.Text=calibrated?"ETS2 lane data · "+result.Confidence.ToString("P0")+" confidence":"Painted lanes found · calibrate centre";
     }else {model.State.LaneAvailable=false;model.State.LaneDirection=0;}
    }));}catch{visionBusy=false;}});
   }
   try{long stamp;bool connected=long.TryParse(Files.Read(Path.Combine(Files.Root,"plugin-heartbeat.txt")),out stamp)&&now-stamp<3500;status.Text=(connected?"SimHub connected":"SimHub bridge: waiting")+" · ignition gated";}catch{status.Text="SimHub bridge: waiting";}
   if(beamFresh)visionStatus.Text=beamStatus;
   else try{var data=new System.Web.Script.Serialization.JavaScriptSerializer().Deserialize<System.Collections.Generic.Dictionary<string,object>>(Files.Read(Path.Combine(Files.Root,"scs-status.json")));long age=Files.Now-Convert.ToInt64(data["UpdatedUnixMs"]);if(age>=0&&age<2500&&Convert.ToBoolean(data["Connected"]))status.Text=Convert.ToString(data["Game"])+(Convert.ToBoolean(data["Paused"])?" companion connected · game paused":Convert.ToBoolean(data["Input"])?" companion connected · native inputs available":" telemetry connected · native input inactive");}catch{}

   bool hudActive=false;Request hudState=null;
   try{var r=new System.Web.Script.Serialization.JavaScriptSerializer().Deserialize<Request>(Files.Read(Path.Combine(model.BeamRoot,"settings","F10OverlayControl.json")));hudActive=beamFresh&&new Snapshot(r,Files.Now).Available;if(hudActive)hudState=r;}catch{}
   hudOwnsSurface=hudActive;activeHudState=hudState;
   adas.Enabled=lane.Enabled=!hudActive;
   if(hudActive){plus.Enabled=minus.Enabled=false;status.Text="BeamNG overlay owns controls · use in-game buttons";}
   Commit();
   if(hudActive){plus.Enabled=minus.Enabled=false;dimMinus.Enabled=dimPlus.Enabled=dimDefault.Enabled=false;adas.Text="ADAS  "+(hudState.Enabled?"ON":"OFF");lane.Text="LANE ASSIST  "+(hudState.LaneEnabled?"ON":"OFF");count.Text=hudState.Bars+" / 4   ·   "+(.5+.5*hudState.Bars).ToString("0.0")+" s";dimLabel.Text=hudState.Brightness<0?"Default":hudState.Brightness+"%";}
  }
 }
 static class Program{
  [STAThread]static void Main(string[] args){Application.EnableVisualStyles();Application.SetCompatibleTextRenderingDefault(false);
   bool design=Path.GetFileName(Application.ExecutablePath).IndexOf("Preview",StringComparison.OrdinalIgnoreCase)>=0;
   if(design){var designApp=new System.Windows.Application();designApp.Run(new FluentWindow(true));return;}
   if(args.Length==2&&args[0]=="--fluent-preview"){var previewApp=new System.Windows.Application();var window=new FluentWindow(true);window.Loaded+=(sender,e)=>{window.SavePreview(args[1]);window.Close();};previewApp.Run(window);return;}
   bool created;using(var mutex=new Mutex(true,@"Local\BMWF10AssistControl",out created)){if(!created){MessageBox.Show("F10 Assist Control is already running. Open it from the tray.");return;}var app=new System.Windows.Application();app.Run(new FluentWindow(false));}
  }
 }
}
