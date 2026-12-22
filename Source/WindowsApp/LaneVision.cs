using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Drawing;
using System.Runtime.InteropServices;
namespace F10Assist {
 public sealed class LaneResult {public bool Valid;public double Offset,Confidence;public string Status="ETS2 not active";}
 public static class LaneVision {
  [StructLayout(LayoutKind.Sequential)]struct Rect{public int L,T,R,B;}
  [StructLayout(LayoutKind.Sequential)]struct PointI{public int X,Y;}
  [DllImport("user32.dll")]static extern IntPtr GetForegroundWindow();
  [DllImport("user32.dll")]static extern bool GetClientRect(IntPtr h,out Rect r);
  [DllImport("user32.dll")]static extern bool ClientToScreen(IntPtr h,ref PointI p);
  static bool Paint(Color c){return(c.R>165&&c.G>165&&c.B>155&&Math.Max(c.R,Math.Max(c.G,c.B))-Math.Min(c.R,Math.Min(c.G,c.B))<65)||(c.R>170&&c.G>135&&c.B<130);}
  static double[] Fit(List<PointF> pts){
   if(pts.Count<9)return null;double sy=0,sx=0,syy=0,syx=0;
   foreach(var p in pts){sy+=p.Y;sx+=p.X;syy+=p.Y*p.Y;syx+=p.Y*p.X;}
   double n=pts.Count,den=n*syy-sy*sy;if(den<1)return null;double a=(n*syx-sy*sx)/den,b=(sx-a*sy)/n,r=0;
   foreach(var p in pts)r+=Math.Pow(p.X-a*p.Y-b,2);
   return new[]{a,b,Math.Sqrt(r/n),n};
  }
  public static LaneResult Analyze(Bitmap bmp){
   var left=new List<PointF>();var right=new List<PointF>();int w=bmp.Width,h=bmp.Height;
   for(int y=(int)(h*.53);y<h*.84;y+=2){
    double t=(y-h*.4)/(h*.44);for(int side=-1;side<=1;side+=2){
     double expected=w*(.5+side*.27*t);int best=-1;double score=double.MaxValue;
     for(int x=Math.Max(2,(int)(expected-w*.12));x<Math.Min(w-2,expected+w*.12);x++){
      if((side<0&&x>=w*.48)||(side>0&&x<=w*.52)||!Paint(bmp.GetPixel(x,y)))continue;
      // A narrow painted feature,not a broad pale vehicle/bodywork region.
      int run=0;for(int k=Math.Max(0,x-8);k<=Math.Min(w-1,x+8);k++)if(Paint(bmp.GetPixel(k,y)))run++;
      if(run>13)continue;double e=Math.Abs(x-expected);if(e<score){score=e;best=x;}
     }
     if(best>=0)(side<0?left:right).Add(new PointF(best,y));
    }
   }
   double[] l=Fit(left),r=Fit(right);var result=new LaneResult{Status="Painted lane boundaries unavailable"};
   if(l==null||r==null||l[0]>-.12||r[0]<.12||l[2]>7||r[2]>7)return result;
   double yb=h*.82,xl=l[0]*yb+l[1],xr=r[0]*yb+r[1],width=xr-xl;
   if(width<w*.18||width>w*.95)return result;
   double coverage=Math.Min(l[3],r[3])/((h*.31)/2);
   result.Confidence=Math.Min(1,coverage)*Math.Max(0,1-Math.Max(l[2],r[2])/16);
   result.Valid=result.Confidence>=.7;result.Offset=(w*.5-(xl+xr)*.5)/(width*.5);
   result.Status=result.Valid?"Painted lanes detected (experimental)":"Low lane confidence";return result;
  }
  public static LaneResult Capture(){
   foreach(string name in new[]{"eurotrucks2","amtrucks"})foreach(var p in Process.GetProcessesByName(name)){
    IntPtr h=p.MainWindowHandle;if(h==IntPtr.Zero||GetForegroundWindow()!=h)continue;
    Rect r;PointI origin=new PointI();if(!GetClientRect(h,out r)||!ClientToScreen(h,ref origin)||r.R<320||r.B<180)continue;
    try{using(var full=new Bitmap(r.R,r.B)){using(var g=Graphics.FromImage(full))g.CopyFromScreen(origin.X,origin.Y,0,0,full.Size);using(var small=new Bitmap(full,new Size(320,180)))return Analyze(small);}}catch{return new LaneResult{Status="Screen capture unavailable"};}
   }
   return new LaneResult{Status="ETS2/ATS must be foreground,road view visible"};
  }
 }
}
