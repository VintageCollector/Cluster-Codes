// SimHub Arduino Custom Protocol, JavaScript enabled, Multiple USB mode.

// Do not add a newline or a binary AA header. 69 fields for existing games; original AC adds two fields (71 total).

// Full driving formula. Preserve reported Neutral; never infer Park from gearIndex.

// Optional: set diagnosticMode=true temporarily to inspect game, ESC and cruise telemetry.

// Diagnostic mode returns readable text instead of driving the cluster.

var diagnosticMode = false;

var autoHighBeamFallbackToActual = false; // Optional approximation, not native automatic-mode telemetry.

var simulateAutoHoldIndicator = true;

var simulateLimWithIgnition = false; // Display only, not a game speed-limiter control. // Bench display only; never applies game brakes.

// Outside temperature fixed at24C by user request, independent of game telemetry.

// 1 preserves actual truck volts; 0.5 optionally represents a 24 V truck on a 12 V gauge.

var truckBatteryVoltageScale = 0.5;

// Bench policy: SCS does not expose ESC enable. Explicit extra.escOff still takes priority.

var truckLaunchAssumeEscEnabledWhenUnavailable = true;

var truckEngineDamageWarningFraction = 0.50; // User-selected 50% damage threshold.

// Extra inputs are exact property names; blank leaves the feature unavailable.

var extra = {speedLimitEnded:"",noOvertake:"",accActive:"",vehicleAhead:"",accGap:"",collisionWarning:"",laneDepartureDirection:"",autoStartStopActive:"",autoStartStopEnabled:"",coolantTempC:"",autoHighBeamActive:"",oilTempC:"",oilPressureBar:"",seatbelt:"",airbag:"",hold:"",brakeWarning:"",

 trunk:"",hood:"",sport:"",suspension:"",menu:"",speedLimitKmh:"",altitudeM:"",tpmsCode:"",psmMode:"",escOff:"",brakeTempC:"",brakeOverheat:"",auxiliaryLamp:"",tireIssue:"",batteryVoltage:"",headingDegrees:"",outsideTempC:"",clockSeconds:"",doorFL:"",doorFR:"",doorRL:"",doorRR:"",fuelPercent:"",engineOverheat:"",driveMode:"",laneAssist:"",engineDamageFraction:"",averageConsumptionL100km:"",fuelRateLph:"",recuperationKw:"",ecoNavSymbolCode:"",nextManeuverDistanceM:"",shiftRingMaxRpm:""};

// Exact names from Insert property override game adapters, then common fallbacks.

var override = {key:"",parking:"",low:"",fog:"",high:"",left:"",right:"",

    checkEngine:"",handbrake:"",cruise:"",cruiseSetSpeedKmh:"",abs:"",

    tcActive:"",tcOff:"",vdcOff:"",turbo:"",gear:"",tpms:"",oilWarning:""};

function get(name) {

    if (!name) return null;

    try { var v=$prop(name); return v===undefined || v===null || v==="" ? null : v; }

    catch(e) { return null; }

}

function numeric(v) {

    if (v===null || v===undefined || v==="" || typeof v==="boolean") return null;

    var n=Number(v); return isFinite(n) ? n : null;

}

function booleanValue(v) {

    if (v===true || v===false) return v ? 1 : 0;

    if (typeof v==="string") {

        var s=v.toLowerCase().replace(/^\s+|\s+$/g,"");

        if(s==="true" || s==="on") return 1;

        if(s==="false" || s==="off") return 0;

    }

    var n=numeric(v); return n===null ? null : (n>0 ? 1 : 0);

}

function first(names,convert,fallback) {

    for(var i=0;i<names.length;i++) {

        var v=convert(get(names[i])); if(v!==null) return v;

    }

    return fallback;

}

function clamp(v,lo,hi) { return Math.max(lo,Math.min(hi,Math.round(v))); }

var prefix="DataCorePlugin.GameData.NewData.";

var running=first(["DataCorePlugin.GameRunning"],booleanValue,0);

var game=String(get("DataCorePlugin.CurrentGame") || "").toLowerCase().replace(/[^a-z0-9]/g,"");

// Original Assetto Corsa only; ACC/EVO/Rally need their own adapters.
var acMinimumTyrePsi=12; // Near-flat warning, not a road-car target pressure.
var acDisplayMetric=false; // Cluster signs/cruise remain mph by default.
function acFlag(names,fallback){return first(names,function(v){var n=numeric(v);if(v===true)return 1;if(v===false)return 0;return n===0||n===1?n:null;},fallback);}
var assetto=game==="assettocorsa" || game==="ac";

var brakeOverheatThresholdC = 180; // User-selected ETS2/ATS threshold: 180 C / 356 F.

var truck=game==="ets2" || game==="ats" || game.indexOf("eurotrucksimulator2")>=0 || game.indexOf("americantrucksimulator")>=0;

var ats=game==="ats" || game.indexOf("americantrucksimulator")>=0;
var beam=game.indexOf("beamng")>=0;
var directBeamFresh=beam&&booleanValue(get("F10AssistPlugin.BeamLaneFresh"))===1;
// BeamNG stops OutGauge during pause; its real-time bridge still confirms the vehicle and ignition.
// Retain telemetry only while that bridge heartbeat is fresh, including explicit ignition OFF.
if(beam&&directBeamFresh&&numeric(get("F10AssistPlugin.BeamIgnition"))>=0)running=1;

var raw="DataCorePlugin.GameRawData.";
var acCspFresh=assetto&&running&&acFlag(["F10AssistPlugin.AssettoFresh"],0)===1;

// Installed SimHub BeamNG Extra exports a flat struct, not electrics.values.

var beamFlat={high:["light_HighBeam"],low:["light_LowBeam","light_LowHighBeam"],

    fog:["light_Fog"],left:["light_Signal_L"],right:["light_Signal_R"],

    handbrake:["input_parkingBrake","light_Parkingbrake"],abs:["light_Abs"],tcActive:["light_TC"]};

// Optional companion uses existing reserved fields, preserving the UDP layout.

var companionTag=beam ? numeric(get(raw+"reserved_4")) : null;

var companionVersion=companionTag!==null && companionTag>=1024 ? companionTag%1024 : companionTag;

// Newer companion markers retain the same packed key/drive-mode layout.
var proximityBridge984=companionVersion===984;
var f02Bridge983=companionVersion===983||proximityBridge984;
var originalBridge982=companionVersion===982||f02Bridge983;
var assistCode=f02Bridge983 ? Math.floor(companionTag/1024)%2048 : 0;
function assistBit(n){return Math.floor(assistCode/Math.pow(2,n))%2;}
if(companionVersion===981||companionVersion===982||f02Bridge983)companionVersion=980;
var packedCompanion=companionVersion===209 || companionVersion===210 || (companionVersion===971 || (companionVersion===972 || (companionVersion===973 || (companionVersion===974 || (companionVersion===975 || (companionVersion===976 || (companionVersion===977 || (companionVersion===978 || (companionVersion===979 || companionVersion===980)))))))));

var companion=companionVersion===203 || companionVersion===207 || packedCompanion;

// v209 packs activity + cruise + target tenths km/h into the existing reserved_3.

var rawPackedStatus=packedCompanion ? numeric(get(raw+"reserved_3")) : null;

var packedStatus=(companionVersion===971 || (companionVersion===972 || (companionVersion===973 || (companionVersion===974 || (companionVersion===975 || (companionVersion===976 || (companionVersion===977 || (companionVersion===978 || (companionVersion===979 || companionVersion===980))))))))) && rawPackedStatus!==null ? rawPackedStatus%65536 : rawPackedStatus;

if(packedStatus!==null && (packedStatus<0 || packedStatus>40810 || packedStatus!==Math.floor(packedStatus))) packedStatus=null;

var companionEsc=packedStatus===null ? null : packedStatus%4;

var companionCruise=packedStatus===null ? null : Math.floor(packedStatus/4)%4;

// v973 packs environment data into the existing reserved_1 float as an exact integer.

var environmentPacked=(companionVersion===973 || (companionVersion===974 || (companionVersion===975 || (companionVersion===976 || (companionVersion===977 || (companionVersion===978 || (companionVersion===979 || companionVersion===980))))))) ? numeric(get(raw+"reserved_1")) : null;

// reserved_4 packs minute-of-day above the low 10-bit marker in companion 974.

function disabledValue(){return environmentPacked!==null ? environmentPacked%8-1 : numeric(get(raw+"reserved_1"));}

var lights=String(get(prefix+"Light") || get(prefix+"DashLights") || (beam ? get(raw+"ShowLights") : "") || "").split(/[^A-Za-z0-9_]+/);

function token(name) { for(var i=0;i<lights.length;i++) if(lights[i]===name) return 1; return 0; }

function lamp(name,truckPath,beamPath,common,lightToken) {

    var names=[override[name]];

    if(truck && truckPath) names.push(raw+truckPath);

    if(beam && beamFlat[name]) {

        for(var b=0;b<beamFlat[name].length;b++) names.push(raw+beamFlat[name][b]);

    }

    if(beam && beamPath) names.push(raw+"electrics."+beamPath);

    if(common) names.push(common);

    return running ? first(names,booleanValue,lightToken ? token(lightToken) : 0) : 0;

}

var scsFresh=truck&&running&&booleanValue(get("F10AssistPlugin.ScsFresh"))===1;
var rpm=running ? clamp(first([prefix+"Rpms","TelemetryData.Rpms"],numeric,0),0,10000) : 0;

var speed=running ? clamp(first([prefix+"SpeedKmh"],numeric,0),0,340) : 0;

// Serial key:0off,1accessory,2ignition on,3starter/engine running terminal profile.

var key=running ? clamp(first([override.key],numeric,2),0,3) : 0;

var ignitionLevel=null;

var engineState=null;

if(running && !override.key && beam){

 ignitionLevel=first([raw+"electrics.ignitionLevel"],numeric,null);

 if((companionVersion===978 || (companionVersion===979 || companionVersion===980)) && rawPackedStatus!==null){var packedKey=Math.floor(rawPackedStatus/524288)%8;if(packedKey>=1&&packedKey<=4)ignitionLevel=packedKey-1;}

 if(directBeamFresh){var directIgnition=numeric(get("F10AssistPlugin.BeamIgnition"));if(directIgnition!==null&&directIgnition>=0&&directIgnition<=3)ignitionLevel=directIgnition;}
 engineState=first([raw+"light_EngineRunning",raw+"electrics.engineRunning","TelemetryData.EngineRunning"],booleanValue,null);

 if(ignitionLevel!==null && ignitionLevel>=0 && ignitionLevel<=3)key=ignitionLevel;

 else {var ignitionBool=first([raw+"ignitionOn"],booleanValue,null);if(ignitionBool!==null)key=ignitionBool?2:0;}

 if(key>=2 && engineState===1)key=3;

}

if(running && !override.key && truck){

 var electricState=first([raw+"TruckValues.CurrentValues.ElectricEnabled",raw+"Drivetrain.ElectricEnabled",prefix+"EngineIgnitionOn","EngineIgnitionOn"],booleanValue,null);

 engineState=first([raw+"TruckValues.CurrentValues.EngineEnabled",raw+"Drivetrain.EngineEnabled","TelemetryData.EngineRunning"],booleanValue,null);

 if(electricState===0)key=0;

 else if(engineState===1)key=3;

 else if(electricState===1)key=2;

}

if(scsFresh){
 var sr=numeric(get("F10AssistPlugin.ScsRpm")),ss=numeric(get("F10AssistPlugin.ScsSpeedKmh"));
 if(sr!==null)rpm=clamp(sr,0,10000);if(ss!==null)speed=clamp(Math.abs(ss),0,340);
 key=booleanValue(get("F10AssistPlugin.ScsElectric"))===1?(booleanValue(get("F10AssistPlugin.ScsEngine"))===1?3:2):0;
}
if(assetto&&running&&!override.key){var acIgn=acFlag([prefix+"EngineIgnitionOn"],null);var acEngine=acFlag([prefix+"EngineStarted"],null);if(numeric(get(raw+"Graphics.Status"))===0||acIgn===0)key=0;else key=acEngine===1||rpm>0?3:2;}
root.bmwIgnitionLevel=ignitionLevel;root.bmwTerminalState=key;

var parking=lamp("parking","Lights.ParkingLights","parking","","DL_SIDELIGHTS");

var low=lamp("low","Lights.LowBeams","lowbeam","TelemetryData.HeadlightsOn","DL_LOWBEAM");

var high=lamp("high","Lights.HighBeams","highbeam","TelemetryData.HighBeamsOn","DL_FULLBEAM");

// User requests both headlight indicators together while high beam is on.

if(truck){

 if(!override.low)low=running ? first([raw+"TruckValues.CurrentValues.LightsValues.BeamLow"],booleanValue,low) : 0;

 if(!override.high)high=running ? first([raw+"TruckValues.CurrentValues.LightsValues.BeamHigh"],booleanValue,high) : 0;

 if(!override.parking)parking=running ? first([raw+"TruckValues.CurrentValues.LightsValues.Parking"],booleanValue,parking) : 0;

}

// Actual parking/headlight state controls cluster night design. DRL/ignition alone does not.

// Do not force parking=1 from ignition: automatic light mods update real lamp telemetry.

if(scsFresh&&booleanValue(get("F10AssistPlugin.ScsLightsKnown"))===1){if(!override.low)low=booleanValue(get("F10AssistPlugin.ScsLow"))===1?1:0;if(!override.high)high=booleanValue(get("F10AssistPlugin.ScsHigh"))===1?1:0;}
if(scsFresh&&!override.parking&&booleanValue(get("F10AssistPlugin.ScsParkingKnown"))===1)parking=booleanValue(get("F10AssistPlugin.ScsParking"))===1?1:0;
if(high) low=1;

var fog=lamp("fog","Lights.FogFront","fog","","DL_FOG");

// Auxiliary lamps operate the fog indicator as requested. An explicit fog override wins.

if(running && truck && !override.fog) {

 var auxiliary=first([extra.auxiliaryLamp],booleanValue,0);

 if(truck) {

  auxiliary=auxiliary || first([raw+"TruckValues.CurrentValues.LightsValues.AuxFront",raw+"Lights.FrontAux",raw+"lightsAuxFront"],booleanValue,0);

  auxiliary=auxiliary || first([raw+"TruckValues.CurrentValues.LightsValues.AuxRoof",raw+"Lights.RoofAux",raw+"lightsAuxRoof"],booleanValue,0);

 }

 fog=fog || auxiliary;

}

if(assetto&&running){
 if(!override.low)low=acCspFresh?(acFlag(["F10AssistPlugin.AssettoHeadlights"],0)&&acFlag(["F10AssistPlugin.AssettoLow"],0)?1:0):acFlag([prefix+"LowBeamActive",prefix+"HeadlightsActive"],low);
 if(!override.high)high=acCspFresh?((acFlag(["F10AssistPlugin.AssettoHeadlights"],0)&&!acFlag(["F10AssistPlugin.AssettoLow"],0))||acFlag(["F10AssistPlugin.AssettoFlash"],0)?1:0):acFlag([prefix+"HighBeamActive",prefix+"HeadlightFlashActive"],high);
 if(!override.parking)parking=acFlag([prefix+"PositionLightsActive"],parking);
}
// Fog remains independent: actual fog/auxiliary telemetry only, never inferred from low beams.

// Simulator convenience: light the documented parking/backlight with headlights.

var backlightWithHeadlights=true;

if(backlightWithHeadlights && (low || high)) parking=1; // Fog/AHB standby alone cannot request night design.

var left=lamp("left","Lights.BlinkerLeftOn","signal_L",prefix+"TurnIndicatorLeft","DL_SIGNAL_L");

var right=lamp("right","Lights.BlinkerRightOn","signal_R",prefix+"TurnIndicatorRight","DL_SIGNAL_R");
if(directBeamFresh){if(!override.left)left=booleanValue(get("F10AssistPlugin.BeamSignalLeft"))===1?1:0;if(!override.right)right=booleanValue(get("F10AssistPlugin.BeamSignalRight"))===1?1:0;}

if(truck){

 if(!override.left)left=running ? first([raw+"TruckValues.CurrentValues.LightsValues.BlinkerLeftOn"],booleanValue,left) : 0;

 if(!override.right)right=running ? first([raw+"TruckValues.CurrentValues.LightsValues.BlinkerRightOn"],booleanValue,right) : 0;

}

if(assetto&&running){if(!override.left)left=acCspFresh?acFlag(["F10AssistPlugin.AssettoLeft"],0):acFlag([prefix+"TurnIndicatorLeft"],left);if(!override.right)right=acCspFresh?acFlag(["F10AssistPlugin.AssettoRight"],0):acFlag([prefix+"TurnIndicatorRight"],right);}
var handbrake=lamp("handbrake","","parkingbrake",prefix+"Handbrake","DL_HANDBRAKE");

if(assetto&&running&&!override.handbrake)handbrake=acFlag([prefix+"ParkingBrakeActive"],handbrake);
var abs=lamp("abs","","absActive",prefix+"ABSActive","DL_ABS");

var tc=lamp("tcActive","","tcsActive",prefix+"TCActive","DL_TC");

if(companion && !override.abs && numeric(get(raw+"reserved_2"))>=0)

    abs=running ? ((companionVersion===972 || (companionVersion===973 || (companionVersion===974 || (companionVersion===975 || (companionVersion===976 || (companionVersion===977 || (companionVersion===978 || (companionVersion===979 || companionVersion===980)))))))) ? Math.max(0,Math.floor(numeric(get(raw+"reserved_2")) || 0))%2 : first([raw+"reserved_2"],booleanValue,0)) : 0;

if(companion && !packedCompanion && !override.tcActive && numeric(get(raw+"reserved_3"))>=0)

    tc=running ? first([raw+"reserved_3"],booleanValue,0) : 0;

if(packedCompanion && !override.tcActive && (companionEsc===1 || companionEsc===2))

    tc=running && companionEsc===2 ? 1 : 0;

// Older GameData aliases are tried only when the standardized property is absent.

if(!beam && !assetto && !override.handbrake && get(prefix+"Handbrake")===null) handbrake=lamp("handbrake","","","GameData.Handbrake","DL_HANDBRAKE");

// SCS exposes ParkingBrake in raw motor/drivetrain data. A known false value

// wins over stale aliases; missing properties retain the common fallback above.

if(truck && !override.handbrake)

    handbrake=running ? first([raw+"TruckValues.CurrentValues.MotorValues.BrakeValues.ParkingBrake",

        raw+"Drivetrain.ParkingBrake"],booleanValue,handbrake) : 0;

if(!beam && !override.abs && get(prefix+"ABSActive")===null) abs=lamp("abs","","","GameData.ABSActive","DL_ABS");

if(!beam && !override.tcActive && get(prefix+"TCActive")===null) tc=lamp("tcActive","","","GameData.TCActive","DL_TC");

if(beam && !override.tcActive && !(companion && !packedCompanion && numeric(get(raw+"reserved_3"))>=0)

    && !(packedCompanion && (companionEsc===1 || companionEsc===2))) {

    var escActivity=first([raw+"electrics.escActive"],booleanValue,null);

    var tractionActivity=first([raw+"electrics.tcsActive"],booleanValue,null);

    if(escActivity!==null || tractionActivity!==null)

        tc=running && (escActivity===1 || tractionActivity===1) ? 1 : 0;

}

// TC inactive is NOT TC disabled. Off states need explicit properties/overrides.

var tcOff=lamp("tcOff","","","","");

var vdcOff=lamp("vdcOff","","","","");

// v207 exports explicit disabled-state selector in the unused Park slot.

// -1 unknown, 0 enabled, 2 TC disabled, 3 ESC/VDC disabled.

if(running && (companionVersion===207 || packedCompanion)) {

    var disabledSelector=disabledValue();

    if(!override.tcOff) tcOff=disabledSelector===2 ? 1 : 0;

    if(!override.vdcOff) vdcOff=disabledSelector===3 ? 1 : 0;

}

// Priority for contradictory telemetry: activity, then TC disabled, then VDC off.

var tcState=tc ? 1 : (tcOff ? 2 : (vdcOff ? 3 : 0));

// Positive turbo telemetry activates the documented indicator; zero/missing does not.

// No pressure scale, gauge sweep, or turbo-equipped detection is inferred.

var turbo=running && first([override.turbo,"GameData.Turbo",prefix+"Turbo"],numeric,0)>0 ? 1 : 0;

var cruise=lamp("cruise","Control.CruiseControl","cruiseControlState","TelemetryData.CruiseControlOn","") ? 2 : 0;

var directCruiseActive=cruise===2;

// Verified installed ETS2Reader legacy and current SCS SDK object paths.

var truckDash=raw+"TruckValues.CurrentValues.DashboardValues.";

if(running && truck && !override.cruise)

    cruise=first([truckDash+"CruiseControl",raw+"Drivetrain.CruiseControl",

        raw+"Control.CruiseControl","TelemetryData.CruiseControlOn"],booleanValue,0) ? 2 : 0;

if(running && !override.cruise && packedCompanion && (companionCruise===1 || companionCruise===2))

    cruise=companionCruise===2 ? 2 : 0; // Explicit live OFF overrides a stale generic active flag.

// Positive direct/companion reports select cruise; an explicit override still wins.

if(running&&beam&&!packedCompanion&&!override.cruise&&/(^|[^A-Za-z0-9_])CC([^A-Za-z0-9_]|$)/.test(String(get(raw+"Display2")||"")))cruise=2;

if(override.cruise) cruise=running ? clamp(first([override.cruise],numeric,0),0,3) : 0;

// User requests km/h directly for cruise target; no mph conversion.

// No assumed raw-game m/s conversions. Configure the set-speed property above.

var setSpeed=running && cruise ? clamp(first([override.cruiseSetSpeedKmh],numeric,0),0,500) : 0;

if(running && cruise && truck && !override.cruiseSetSpeedKmh)

    setSpeed=clamp(first([truckDash+"CruiseControlSpeed.Kph",raw+"Drivetrain.CruiseControlSpeedKmh"],numeric,0),0,500);

if(running && cruise && !override.cruiseSetSpeedKmh && packedStatus!==null)

    setSpeed=clamp(Math.floor(packedStatus/16)/10,0,500);

if(assetto&&running){if(!override.cruise)cruise=acFlag([prefix+"CruiseControlActive"],0)?2:0;if(!override.cruiseSetSpeedKmh)setSpeed=cruise?clamp(first([prefix+"CruiseControlSpeedKmh"],numeric,0),0,500):0;}
var check=lamp("checkEngine","Lights.EngineWaterTemperatureWarning","checkengine","","DL_ENGINE");

if(assetto&&acCspFresh&&!override.checkEngine){var acWarning=numeric(get("F10AssistPlugin.AssettoEngineWarning"));if(acWarning===0||acWarning===1)check=acWarning;}
if(running && truck && !override.checkEngine) {

 check=check || first([truckDash+"WarningValues.WaterTemperature",raw+"Lights.EngineWaterTemperatureWarning"],booleanValue,0)

             || first([truckDash+"WarningValues.OilPressure",raw+"Lights.EngineOilPressureWarning"],booleanValue,0);

}

// Companion extension bit 18 carries BeamNG's actual check-engine flag.

if(running && beam && !override.checkEngine && (companionVersion===971 || (companionVersion===972 || (companionVersion===973 || (companionVersion===974 || (companionVersion===975 || (companionVersion===976 || (companionVersion===977 || (companionVersion===978 || (companionVersion===979 || companionVersion===980))))))))) && rawPackedStatus!==null)

 check=check || (Math.floor(rawPackedStatus/262144)%2===1 ? 1 : 0);

if(running && truck && !override.checkEngine){

 var engineDamage=first([extra.engineDamageFraction,raw+"TruckValues.CurrentValues.DamageValues.Engine",raw+"Damage.WearEngine"],numeric,null);

 if(engineDamage!==null&&engineDamage>=0&&engineDamage<=1&&engineDamage>=truckEngineDamageWarningFraction)check=1;

}

var engine=first(["TelemetryData.EngineRunning"],booleanValue,null);

// Bulb test needs electronics ON and known stopped engine, never absent RPM alone.

var rpmKnown=first([prefix+"Rpms","TelemetryData.Rpms"],numeric,null);

if(!override.checkEngine && running && key>=2 && (engine===0 || (engine===null && rpmKnown===0))) check=1;

if(override.checkEngine) check=clamp(first([override.checkEngine],numeric,booleanValue(get(override.checkEngine)) || 0),0,2);

if(!running) check=0;

function gearToken(value) {

    if(value===null || value===undefined) return null;

    var s=String(value).toUpperCase().replace(/^\s+|\s+$/g,"");

    if(s==="PARK") s="P";

    if(s==="NEUTRAL") s="N";

    if(s==="REVERSE") s="R";

    if(s==="DRIVE") s="D";

    if(truck){
      if(s==="P"||s==="N"||s==="R")return s;
      if(s==="D"||s==="L"||/^[MASD][1-9][0-9]*$/.test(s))return "D";
      var g=numeric(s);if(g!==null)return g<0?"R":(g===0?"N":"D");
      return null;
    }
    return /^(P|N|R|D|L|0|-1|[1-9]|[MASD][1-9])$/.test(s) ? s : null;

}

var gearNames=[override.gear];

if(beam&&directBeamFresh)gearNames.push("F10AssistPlugin.BeamGear");
if(beam) gearNames.push(raw+"electrics.gear");

gearNames.push(prefix+"Gear");

var gear=first(gearNames,gearToken,"N");

// BeamNG can report N for Park. Keep that N rather than invent a selector.

// Only an actual textual P or explicit gear override is allowed to request P.

// Preserve only known legacy gear tokens; prevent delimiter/newline injection.

if(!/^(P|N|R|D|L|0|-1|[1-9]|[MASD][1-9])$/.test(gear)) gear="N";

// SCS commonly reports neutral during a forward shift. Debounce only D -> N;
// P/R and explicit overrides are immediate. Sustained N is still displayed.
if(truck){
 var gearTick=Date.now(),gearContext=game+":"+(running&&key>=2?"on":"off");
 if(root.bmwTruckGearContext!==gearContext||!root.bmwTruckGearTick||gearTick<root.bmwTruckGearTick||gearTick-root.bmwTruckGearTick>1500){root.bmwTruckGearLast="N";root.bmwTruckNeutralSince=null;}
 root.bmwTruckGearContext=gearContext;root.bmwTruckGearTick=gearTick;
 if(!override.gear&&running&&key>=2&&gear==="N"&&root.bmwTruckGearLast==="D"){
  if(root.bmwTruckNeutralSince===null||root.bmwTruckNeutralSince===undefined)root.bmwTruckNeutralSince=gearTick;
  if(gearTick-root.bmwTruckNeutralSince<600)gear="D";
 }else root.bmwTruckNeutralSince=null;
 root.bmwTruckGearLast=gear;
}else{root.bmwTruckGearContext=null;root.bmwTruckGearLast="N";root.bmwTruckNeutralSince=null;}
if(!running) gear="N";

// User-confirmed TPMS warning mapping. Flat-tyre status, not guessed PSI.

var tpms=0;

if(running) {

    var explicitTpms=first([override.tpms],booleanValue,null);

    if(explicitTpms!==null) tpms=explicitTpms;

    else if(extra.tireIssue) tpms=first([extra.tireIssue],booleanValue,0);

    else if(beam) {

        var lowPressure=first([raw+"electrics.lowpressure"],booleanValue,null);

        var wheels=["fl","fr","rl","rr"], anyKnown=false, anyFlat=0;

        for(var w=0;w<wheels.length;w++) {

            var deflated=first([raw+"wheel_isDeflated_"+wheels[w]],booleanValue,null);

            if(deflated!==null) { anyKnown=true; if(deflated) anyFlat=1; }

        }

        tpms=anyFlat || (lowPressure===1 ? 1 : 0);

    }

}

if(assetto&&running&&!override.tpms&&!extra.tireIssue){
 var acUnit=String(get(prefix+"TyrePressureUnit")||"").toLowerCase(),acPressures=[],acPressureKnown=true,acPositive=false;
 for(var ap=0;ap<4;ap++){var pressureValue=numeric(get(prefix+"TyrePressure"+["FrontLeft","FrontRight","RearLeft","RearRight"][ap]));if(pressureValue===null||pressureValue<0){acPressureKnown=false;break;}if(acUnit==="bar")pressureValue*=14.5037738;else if(acUnit==="kpa")pressureValue*=.145037738;else if(acUnit!=="psi"){acPressureKnown=false;break;}acPressures.push(pressureValue);if(pressureValue>0)acPositive=true;}
 if(acPressureKnown&&acPositive)for(var ap2=0;ap2<4;ap2++)if(acPressures[ap2]<acMinimumTyrePsi)tpms=1;
}
var oilWarning=0;

if(running) {

    var explicitOil=first([override.oilWarning],booleanValue,null);

    if(explicitOil!==null) oilWarning=explicitOil;

    else if(beam) oilWarning=first([raw+"light_Oil",raw+"electrics.oil"],booleanValue,0);

    else if(truck) oilWarning=first([raw+"Lights.EngineOilPressureWarning",raw+"oilPressureWarning"],booleanValue,0);

}

root.bmwHeartbeat=((Number(root.bmwHeartbeat)||0)+1)%1000000;

function extraNum(name,fallback) { return first([extra[name]],numeric,fallback); }

function extraFlag(name) { return running ? first([extra[name]],booleanValue,0) : 0; }

var oilTemp=running ? first([extra.oilTempC,beam ? raw+"oilTemp" : "",truck ? truckDash+"OilTemperature" : "",truck ? raw+"Drivetrain.OilTemperature" : ""],numeric,-1000) : -1000;
if(scsFresh&&!extra.oilTempC){var nativeOil=numeric(get("F10AssistPlugin.ScsOilC"));if(nativeOil!==null&&nativeOil>-1000)oilTemp=nativeOil;}

// Only explicitly bar-valued telemetry is consumed automatically by this field.

// Truck pressure conversion can be configured using override/extra property sources.

var pressure=running ? extraNum("oilPressureBar",-1) : -1;

if(running && pressure<0 && truck) {

 var pressurePsi=first([truckDash+"OilPressure",raw+"Drivetrain.OilPressure"],numeric,null);

 if(pressurePsi!==null) pressure=pressurePsi/14.5037738;

}

// User-authorized display estimate when a real pressure source is unavailable.

// 0 RPM=0 bar, running idle through 1000=1 bar, then linear to 5 bar at 6500.

var pressureEstimated=false;

if(running && pressure<0) {

 var modelRpm=first([prefix+"Rpms","TelemetryData.Rpms"],numeric,null);

 if(modelRpm!==null) {

  pressure=modelRpm<=0 ? 0 : (modelRpm<=1000 ? 1 : Math.min(5,1+(modelRpm-1000)*4/5500));

  pressureEstimated=true;

 }

}

root.bmwPressureSource=pressure<0 ? "unavailable" : (pressureEstimated ? "RPM estimate" : "telemetry");

// Known SDK oil warning paths; BeamNG light_Oil is a temperature warning.

if(running && truck && !override.oilWarning)

 oilWarning=first([truckDash+"WarningValues.OilPressure",raw+"Lights.EngineOilPressureWarning",raw+"oilPressureWarning"],booleanValue,0);

var brakeTemp=running ? first([extra.brakeTempC,truck ? raw+"Drivetrain.BrakeTemperature" : "",truck ? raw+"brakeTemperature" : ""],numeric,-1000) : -1000;

if(running && beam && !extra.brakeTempC) {

 for(var bt=0;bt<4;bt++) brakeTemp=Math.max(brakeTemp,first([raw+"brake_surfaceTemperature_"+["fl","fr","rl","rr"][bt]],numeric,-1000));

}

if(running && assetto && !extra.brakeTempC) {

 for(var at=0;at<4;at++) brakeTemp=Math.max(brakeTemp,first([raw+"Physics.BrakeTemp"+at,raw+"Physics.BrakeTemp["+at+"]"],numeric,-1000));

}

var brakeOverheat=extraFlag("brakeOverheat");

if(running && !extra.brakeOverheat && (companionVersion===971 || (companionVersion===972 || (companionVersion===973 || (companionVersion===974 || (companionVersion===975 || (companionVersion===976 || (companionVersion===977 || (companionVersion===978 || (companionVersion===979 || companionVersion===980))))))))) && rawPackedStatus!==null)

 brakeOverheat=Math.floor(rawPackedStatus/65536)%2===1 ? 1 : 0;

if(running && truck && !extra.brakeOverheat && brakeOverheatThresholdC!==null && brakeTemp!==-1000)

 brakeOverheat=brakeOverheat || (brakeTemp>=brakeOverheatThresholdC ? 1 : 0);

var psm=extraNum("psmMode",-1);

var offInput=first([extra.escOff,override.vdcOff],booleanValue,null);

var disabledForLaunch=disabledValue();

var escOff=offInput!==null ? offInput===1 : (beam && (companionVersion===971 || (companionVersion===972 || (companionVersion===973 || (companionVersion===974 || (companionVersion===975 || (companionVersion===976 || (companionVersion===977 || (companionVersion===978 || (companionVersion===979 || companionVersion===980))))))))) && rawPackedStatus!==null && (disabledForLaunch===2 || disabledForLaunch===3) && Math.floor(rawPackedStatus/131072)%2===1);

// Honour disabled state already decoded above, including old companion versions.

if(offInput===null && vdcOff===1)escOff=true;

// Legacy working F30 format: exact mode names, no Sport=>ESC-off inference.

var legacyDriveMode=beam?first([raw+"CurrentDriveMode",raw+"Display2"],function(v){

 var t=String(v).toLowerCase().replace(/^\s+|\s+$/g,"");

 return t==="esc & tc off"||t==="drift"||t==="comfort"||t==="sport"||t==="sport+"||t==="ttsport"||t==="ttsport+"?t:null;

},null):null;

if(offInput===null && !packedCompanion && (legacyDriveMode==="esc & tc off"||legacyDriveMode==="drift"))escOff=true;

if(psm<0) psm=tcState===1 ? 1 : ((tcState>=2 || escOff) ? 2 : 0);

var exactSpeed=first([prefix+"SpeedKmh"],numeric,null);

var exactRpm=first([prefix+"Rpms","TelemetryData.Rpms"],numeric,null);

var launch=0;

var tpmsCode=running ? extraNum("tpmsCode",-1) : -1;

// Only the all-four-flat pattern has a fully unambiguous supplied mapping.

if(tpmsCode<0 && beam && running) {

 var allFlat=true;

 for(var c=0;c<4;c++) if(first([raw+"wheel_isDeflated_"+["fl","fr","rl","rr"][c]],booleanValue,0)!==1) allFlat=false;

 tpmsCode=allFlat ? 0x55 : 0;

}

// Speed limits are normalized to km/h. G30 sign CAN encoding remains unmapped.

var speedLimit=running ? extraNum("speedLimitKmh",-1) : -1;

if(running && !extra.speedLimitKmh && truck)

 {
 speedLimit=first([raw+"NavigationValues.SpeedLimit.Kph",raw+"Navigation.SpeedLimitKmh",raw+"Job.SpeedLimitKmh"],numeric,-1);
 if(speedLimit<0){var roadMps=first([raw+"NavigationValues.SpeedLimit.Value",raw+"NavigationValues.SpeedLimit.Mps"],numeric,null);if(roadMps!==null)speedLimit=roadMps*3.6;}
}

if(running && !extra.speedLimitKmh && beam && (companionVersion===972 || (companionVersion===973 || (companionVersion===974 || (companionVersion===975 || (companionVersion===976 || (companionVersion===977 || (companionVersion===978 || (companionVersion===979 || companionVersion===980))))))))) {

 var roadPacked=numeric(get(raw+"reserved_2"));

 if(companionVersion===980 && roadPacked!==null)roadPacked=roadPacked%(originalBridge982?16384:32768);

 speedLimit=roadPacked!==null && roadPacked>=2 ? (Math.floor(roadPacked/2)-1)/10 : -1;

}

var explicitMapEnd=false;
if(directBeamFresh&&!extra.speedLimitKmh){var directLimit=numeric(get("F10AssistPlugin.BeamSpeedLimitKmh"));if(directLimit!==null){explicitMapEnd=directLimit===0;speedLimit=directLimit>0&&directLimit<=500?directLimit:-1;}}
// Zero means no posted limit; do not display it as a zero-speed sign.

if(assetto&&running&&!extra.speedLimitKmh&&acFlag([prefix+"IsInPitLane"],0)===1)speedLimit=first([prefix+"PitSpeedLimitKmh"],numeric,-1);
if(speedLimit<=0) speedLimit=-1;
// Explicit end-of-limit source only; zero/missing road limits are NOT unrestricted.
if(running&&(explicitMapEnd||first([extra.speedLimitEnded],booleanValue,0)===1))speedLimit=0;

var batteryVoltage=running ? first([extra.batteryVoltage,truck ? truckDash+"BatteryVoltage" : "",truck ? raw+"Drivetrain.BatteryVoltage" : ""],numeric,null) : null;

if(truck && batteryVoltage!==null)batteryVoltage=batteryVoltage*truckBatteryVoltageScale;

if(running && beam && !extra.batteryVoltage)batteryVoltage=13.1; // User-selected fixed BeamNG value.

root.bmwBatteryVoltage=batteryVoltage;

// Calibrated voltage is carried in serial field 42.

var altitude=running ? extraNum("altitudeM",-32768) : -32768;

if(running && !extra.altitudeM) altitude=first([beam ? raw+"posZ" : "",truck ? raw+"TruckValues.Positioning.TruckPosition.Position.Y" : "",truck ? raw+"TruckValues.CurrentValues.PositionValue.Position.Y" : "",truck ? raw+"Physics.CoordinateY" : ""],numeric,-32768);

var heading=running ? extraNum("headingDegrees",-1) : -1;

if(running && !extra.headingDegrees && truck){

 var turns=first([raw+"TruckValues.Positioning.TruckPosition.Orientation.Heading",raw+"TruckValues.CurrentValues.PositionValue.Orientation.Heading",raw+"Physics.RotationX"],numeric,null);

 if(turns!==null)heading=((turns*360)%360+360)%360;

}

if(running && !extra.headingDegrees && environmentPacked!==null) heading=Math.floor(environmentPacked/32768)-1;

if(heading>=0)heading=(Math.round(heading)%360+360)%360;

var outside=24; // Fixed Celsius value; ignore game temperature and extra.outsideTempC.

root.bmwOutsideTempC=24;

// PC local civil time ONLY. No game-clock selection or network plugin.
var pcCalendar=new Date();
var pcClockValid=isFinite(pcCalendar.getTime());
var clock=pcClockValid ? pcCalendar.getHours()*3600+pcCalendar.getMinutes()*60+pcCalendar.getSeconds() : -1;
root.bmwClockSeconds=clock;
root.bmwClockSource="pc";

function bmwMode(value){

 if(value===null||value===undefined)return null;

 var n=numeric(value);if(n!==null)return [0,1,2,3,4,5,7,8,9,10].indexOf(n)>=0?n:null;

 var name=String(value).toLowerCase().replace(/[ _-]/g,"");

 var modes={sport:1,ttsport:1,sportplus:2,"sport+":2,"ttsport+":2,sportindividual:3,comfort:4,normal:4,standard:4,"default":4,strada:4,comfortplus:5,"comfort+":5,eco:7,ecopro:7,ecoproplus:8,ecopro2:8,ecoproindividual:9,adaptive:10};

 return Object.prototype.hasOwnProperty.call(modes,name)?modes[name]:null;

}

var selectedMode=running ? first([extra.driveMode],bmwMode,0) : 0;

if(running && !extra.driveMode && beam && (companionVersion===976 || (companionVersion===977 || (companionVersion===978 || (companionVersion===979 || companionVersion===980))))){

 var modeCode=Math.floor(companionTag/2097152)%8;

 selectedMode=[0,4,1,2,7,5,3,10][modeCode];

}

if(running && !extra.driveMode && selectedMode===0 && legacyDriveMode!==null){

 if(legacyDriveMode==="comfort")selectedMode=4;

 if(legacyDriveMode==="sport"||legacyDriveMode==="ttsport")selectedMode=1;

 if(legacyDriveMode==="sport+"||legacyDriveMode==="ttsport+")selectedMode=2;

}

// Explicit % wins; game-native fuel values precede generic computed fallbacks.

function fuelPercentage(v){var n=numeric(v);return n!==null&&n>=0&&n<=100?n:null;}

var fuelPercent=running?first([extra.fuelPercent],fuelPercentage,null):null;

var fuelSource=fuelPercent!==null?"explicit percentage":"unavailable";

if(running&&fuelPercent===null&&beam){

 var volume=first([raw+"fuelVolume"],numeric,null),capacity=first([raw+"fuelCapacity"],numeric,null);

 if(volume!==null&&capacity!==null&&capacity>0&&volume>=0&&volume<=capacity){fuelPercent=volume*100/capacity;fuelSource="BeamNG volume/capacity";}

 if(fuelPercent===null){var fraction=first([raw+"fuel"],numeric,null);if(fraction!==null&&fraction>=0&&fraction<=1){fuelPercent=fraction*100;fuelSource="BeamNG fuel fraction";}}

}

if(running&&fuelPercent===null&&truck){

 var truckAmount=first([raw+"TruckValues.CurrentValues.DashboardValues.FuelValue.Amount"],numeric,null);

 var truckCapacity=first([raw+"TruckValues.ConstantsValues.CapacityValues.Fuel"],numeric,null);

 if(truckAmount!==null&&truckCapacity!==null&&truckCapacity>0&&truckAmount>=0&&truckAmount<=truckCapacity){fuelPercent=truckAmount*100/truckCapacity;fuelSource="SCS amount/capacity";}

}

if(running&&fuelPercent===null){

 var currentFuel=first([prefix+"Fuel"],numeric,null),maxFuel=first([prefix+"MaxFuel"],numeric,null);

 if(currentFuel!==null&&maxFuel!==null&&maxFuel>0&&currentFuel>=0&&currentFuel<=maxFuel){fuelPercent=currentFuel*100/maxFuel;fuelSource="SimHub fuel/max fuel";}

}

if(running&&fuelPercent===null){fuelPercent=first(["DataCorePlugin.Computed.Fuel_Percent"],fuelPercentage,null);if(fuelPercent!==null)fuelSource="SimHub computed percentage";}

if(fuelPercent===null)fuelPercent=-1;

root.bmwFuelPercent=fuelPercent;root.bmwFuelSource=fuelSource;

function coolantNumber(value){var n=numeric(value);return n!==null&&n>=-40&&n<=150?n:null;}

var coolantC=running?first([extra.coolantTempC,beam?raw+"waterTemp":"",truck?truckDash+"WaterTemperature":"",prefix+"WaterTemperature"],coolantNumber,null):null;

root.bmwCoolantTempC=coolantC;root.bmwOilTempC=oilTemp;

var engineOverheat=running ? first([extra.engineOverheat,truck ? truckDash+"WarningValues.WaterTemperature" : ""],booleanValue,null) : 0;

if(engineOverheat===null)engineOverheat=(coolantC!==null&&coolantC>=120)?1:0;

// User preference: Comfort displays the Eco Pro theme.

if(selectedMode===0&&running&&beam)selectedMode=first([raw+"CurrentDriveMode"],bmwMode,0);
if(selectedMode===4)selectedMode=7;

var beamDscState=directBeamFresh?numeric(get("F10AssistPlugin.BeamDscState")):-1;
if(beamDscState===null||beamDscState<0||beamDscState>2)beamDscState=-1;
var beamDriveMode=directBeamFresh?numeric(get("F10AssistPlugin.BeamDriveMode")):-1;
if(beam&&running&&key>=2&&[1,2,4,5,7,11].indexOf(beamDriveMode)>=0)selectedMode=beamDriveMode;
// BeamNG selector position is independent of drive mode: D, side-gate S, explicit M.

if(!override.gear){

 var automaticNumber=/^(?:[ASD])?([1-9])$/.exec(gear);

 if(beam){if(/^(?:[AD])?[1-9]$/.test(gear)||gear==="D")gear="D";}
 else if(automaticNumber && selectedMode!==0)gear=(selectedMode===1||selectedMode===2)?"S"+automaticNumber[1]:"D";

}

// BeamNG ESC/TC OFF is presented as TRACTION with the ESC/TC OFF lamp.
// Keep escOff and tcState as actual telemetry for launch detection/diagnostics.
var beamTractionDisplay=!!(running&&beam&&key>=2&&(beamDscState>=0?beamDscState===1:escOff));
// Game ESC & TC Off uses NORMAL; the dedicated HUD DSC short press still uses TRACTION.
var beamNormalOffDisplay=!!(running&&beam&&key>=2&&beamDscState<0&&(legacyDriveMode==="esc & tc off"||(escOff&&disabledForLaunch===2)));
if(beamNormalOffDisplay)beamTractionDisplay=false;
if(beamTractionDisplay)selectedMode=11;
else if(beamNormalOffDisplay)selectedMode=4; // Set after Comfort->Eco remap to retain NORMAL.

var displayTcState=beamTractionDisplay?3:(beamDscState===2?0:(beamDscState===0&&tcState>=2?0:tcState));
var displayEscOff=beamTractionDisplay?1:(beamDscState===0||beamDscState===2?0:(running&&escOff?1:0));
root.bmwSelectedDriveMode=selectedMode;root.bmwBeamTractionDisplay=beamTractionDisplay;

// BeamNG launch arms in Sport Plus or TRACTION; other games retain explicit ESC-off requirement.
// Oncearmed,noRPM/ESC/forward-gear/mode change clearsit. P/N/R cancels. Exit above20mph,OFF,gameexit,
// ormissing/invalidspeed. Use exacthostspeed toavoidroundedkm/h threshold errors.
var escEnabled=offInput!==null ? offInput===0 : !escOff;
root.bmwLaunchEscSource=offInput!==null?"explicit property":(beam&&packedCompanion?"BeamNG companion":"ESC off unavailable");
var launchForwardGear=/^(D|L|[DSMA]?[1-9])$/.test(gear);
var launchAllowed=beam?(selectedMode===2||selectedMode===11):escOff;
root.bmwLaunchModeAllowed=launchAllowed;
var launchContext=running&&key>=2&&launchForwardGear;
var launchSpeedValid=exactSpeed!==null&&isFinite(exactSpeed)&&exactSpeed>=0;
if(root.bmwLaunchVersion!==16||root.bmwLaunchGame!==game)root.bmwLaunchLatched=false;
if(!launchContext||!launchSpeedValid||exactSpeed>32.18688)root.bmwLaunchLatched=false;
else if(exactSpeed===0&&exactRpm!==null&&exactRpm>2500&&launchAllowed)root.bmwLaunchLatched=true;
var launchReason=!running?"game stopped":(key<2?"ignition off":(!launchSpeedValid?"speed unavailable":(exactSpeed>32.18688?"above20mph":(root.bmwLaunchLatched?"latched until above20mph":(!launchAllowed?(beam?"requires Sport Plus or TRACTION":"ESC off not confirmed"):(exactSpeed!==0?"needs exactstandstill":"needs RPM above2500"))))));
if(!launchForwardGear)launchReason="P/N/R or unsupported gear";
root.bmwLaunchReason=launchReason;root.bmwLaunchVersion=16;root.bmwLaunchGame=game;
launch=root.bmwLaunchLatched?1:0;

// One Date snapshot keeps time and calendar coherent across midnight.
var calendarDay=pcClockValid ? pcCalendar.getDate() : 0;
var calendarYear=pcClockValid ? pcCalendar.getFullYear() : 0;
var calendarMonth=pcClockValid ? pcCalendar.getMonth()+1 : 0;

var sportMode=running ? clamp(extraNum("sport",0),0,2) : 0;

var driveModeCode=running && beam && (companionVersion===975 || (companionVersion===976 || (companionVersion===977 || (companionVersion===978 || (companionVersion===979 || companionVersion===980))))) ? Math.floor(companionTag/2097152)%8 : 0;

if(running && beam && (companionVersion===975 || (companionVersion===976 || (companionVersion===977 || (companionVersion===978 || (companionVersion===979 || companionVersion===980))))) && !extra.sport) sportMode=driveModeCode===2 ? 1 : (driveModeCode===3 ? 2 : 0);

root.bmwDriveMode=driveModeCode===3 ? "Sport Plus" : (driveModeCode===2 ? "Sport" : (driveModeCode===1 ? "Comfort/Normal/Eco" : "unavailable/unmapped"));

root.bmwHeadingDegrees=heading;

root.bmwTireIssue=tpms;

root.bmwTireWarningUnmapped=!!(tpms && tpmsCode<=0);

// Original AC: derive injected fuel rate from measured litres over >=2 seconds.
// Reset on car/game changes, refuelling, replay/pause, or a long data gap.
var acFuelRate=-1,acAverage=-1;
if(assetto&&running){
 var acNow=Date.now(),acFuel=first([prefix+"Fuel"],numeric,null),acIdentity=String(get(prefix+"CarModel")||""),acStatus=numeric(get(raw+"Graphics.Status"));
 var acSampleValid=acFuel!==null&&acFuel>=0&&(acStatus===null||acStatus===2);
 var acMeter=root.bmwAcFuel;
 if(!acSampleValid){root.bmwAcFuel=null;}
 else{
  if(!acMeter||acMeter.car!==acIdentity||acNow<=acMeter.last||acNow-acMeter.last>5000)acMeter={car:acIdentity,last:acNow,baseAt:acNow,baseFuel:acFuel,fuel:0,km:0,rate:-1};
  else acMeter.km+=speed*(acNow-acMeter.last)/3600000;
  acMeter.last=acNow;
  var acElapsed=acNow-acMeter.baseAt,acUsed=acMeter.baseFuel-acFuel;
  if(acUsed<-.005){acMeter.fuel=acMeter.km=0;acMeter.rate=-1;acMeter.baseFuel=acFuel;acMeter.baseAt=acNow;}
  else if(acElapsed>=2000){
   var acRate=Math.max(0,acUsed)*3600000/acElapsed;
   if(acRate<=2000){acMeter.rate=acRate;acMeter.fuel+=Math.max(0,acUsed);}else{acMeter.rate=-1;}
   acMeter.baseFuel=acFuel;acMeter.baseAt=acNow;
  }
  acFuelRate=acMeter.rate;acAverage=acMeter.km>.05?acMeter.fuel*100/acMeter.km:-1;root.bmwAcFuel=acMeter;
 }
}else root.bmwAcFuel=null;
// Acquisition/diagnostics only until the F10 consumption and Eco CAN formats are established.

var averageConsumption=running ? extraNum("averageConsumptionL100km",-1) : -1;

if(running && truck && !extra.averageConsumptionL100km){

 var litresPerKm=first([truckDash+"FuelValue.AverageConsumption"],numeric,null);

 averageConsumption=litresPerKm!==null && litresPerKm>=0 ? litresPerKm*100 : -1;

}

if(assetto&&!extra.averageConsumptionL100km)averageConsumption=acAverage;
if(averageConsumption<0 || averageConsumption>1000)averageConsumption=-1;

root.bmwConsumptionL100km=averageConsumption;

root.bmwConsumptionMpgUS=averageConsumption>0 ? 235.214583/averageConsumption : -1;

root.bmwConsumptionKmPerL=averageConsumption>0 ? 100/averageConsumption : -1;

root.bmwFuelRateLph=running ? extraNum("fuelRateLph",-1) : -1;

if(assetto&&!extra.fuelRateLph)root.bmwFuelRateLph=acFuelRate;
root.bmwRecuperationKw=running ? extraNum("recuperationKw",-1) : -1;

root.bmwSpeedLimitKmh=running ? speedLimit : -1;

// X4M sketch gives event symbols, not ordinary left/right route-arrow encoding.

// Exact-property overrides only: do not substitute turn indicators or total route distance.

var ecoNavCode=running ? extraNum("ecoNavSymbolCode",7) : 7;

var nextManeuverMeters=running ? extraNum("nextManeuverDistanceM",-1) : -1;

if((ecoNavCode!==30&&ecoNavCode!==80&&ecoNavCode!==130)||nextManeuverMeters<0||nextManeuverMeters>2550){ecoNavCode=7;nextManeuverMeters=-1;}

// Gear-ring fill: source byte0 supports 0..8 segments. Scale from idle/zero to reported maximum RPM.

var ringMaxRpm=first([extra.shiftRingMaxRpm,prefix+"MaxRpm",prefix+"MaxRPM"],numeric,null);

if(ringMaxRpm===null || ringMaxRpm<1000 || ringMaxRpm>20000)ringMaxRpm=truck ? 2500 : 6500;

var ringLevel=running && key>=2 && rpm>0 ? Math.min(8,Math.floor(rpm*8/ringMaxRpm)) : 0;

root.bmwRingMaxRpm=ringMaxRpm;root.bmwRingLevel=ringLevel;

// Auto Hold: exact configured property wins; otherwise emulate the bench indicator.

var holdInput=first([extra.hold],booleanValue,null);

var holdBrake=beam?first([raw+"input_brake"],numeric,null):null;

var holdThrottle=beam?first([raw+"input_throttle"],numeric,null):null;

if(holdBrake===null){var commonBrake=first([prefix+"Brake"],numeric,null);holdBrake=commonBrake===null?null:commonBrake/100;}

if(holdThrottle===null){var commonThrottle=first([prefix+"Throttle"],numeric,null);holdThrottle=commonThrottle===null?null:commonThrottle/100;}

var holdGear=/^(?:[DSAM]?[1-9]|D|N|R|-1)$/.test(gear);

// 0 off,1 ready (CC57),2 stationary braking (CC58). No brake-release latch.

var holdEnabled=holdInput!==null?holdInput:(simulateAutoHoldIndicator?1:0);

var holdContext=running && key>=2 && (beam||truck) && holdGear && exactRpm!==null && exactRpm>0;

var autoHold=holdContext&&holdEnabled?1:0;

if(autoHold && exactSpeed!==null && speed===0)autoHold=2; // Use the same rounded km/h as the cluster; ignore both pedals.

if(scsFresh)autoHold=running&&key>=2?clamp(numeric(get("F10AssistPlugin.ScsHold"))||0,0,2):0;
if(truck&&!scsFresh&&!extra.hold)autoHold=0;
var observedHold=beam?numeric(get("F10AssistPlugin.BeamHoldState")):null;
if(beam)autoHold=directBeamFresh&&key>=2&&observedHold!==null&&observedHold>=0&&observedHold<=2?observedHold:0; // HUD controller is authoritative, including OFF; no legacy fallback.
root.bmwAutoHoldState=autoHold;

var hbaExplicit=first([extra.autoHighBeamActive],booleanValue,null);

// Indicator policy: assistant READY and actual blue high beam are mutually exclusive.
// BeamNG/SCS READY does not depend on low beams or parking/side lamps.
var hbaPreference=booleanValue(get("F10AssistPlugin.AutoHighBeam"));
var hbaReady=(beam||truck)?1:(hbaExplicit!==null?hbaExplicit:(autoHighBeamFallbackToActual?1:0));
var hbaActive=running&&key>=2&&!high&&hbaPreference!==0?hbaReady:0;
root.bmwHbaSource=(beam||truck)?"Ready except while actual high beam is ON":(hbaExplicit!==null?"explicit automatic-light property":"unavailable");

// v980 panel mask uses latch state, not door-handle input or guessed crash state.

var beamPanelPacked=beam&&companionVersion===980?numeric(get(raw+"reserved_2")):null;

var beamPanelCode=beamPanelPacked===null?0:Math.floor(beamPanelPacked/32768)%128;

function panelFlag(name,bit) {

 var explicit=first([extra[name]],booleanValue,null);

 if(!running)return 0;

 if(explicit!==null)return explicit;

 return beamPanelCode>=64?Math.floor(beamPanelCode/Math.pow(2,bit))%2:0;

}

// Source-supported ADAS bridge. No pedal/turn-signal inference of lane departure.
var laneDirection=running ? first([extra.laneDepartureDirection],numeric,null) : 0;
var bridgePacked=originalBridge982 ? numeric(get(raw+"reserved_2")) : null;
if(laneDirection===null){
 laneDirection=bridgePacked===null?0:((Math.floor(bridgePacked/16384)%2)+2*(Math.floor(bridgePacked/8388608)%2));
}
if(truck&&booleanValue(get("F10AssistPlugin.Available"))===1){
 laneDirection=booleanValue(get("F10AssistPlugin.LaneAvailable"))===1?clamp(numeric(get("F10AssistPlugin.LaneDirection"))||0,0,2):0;
}
laneDirection=clamp(laneDirection,0,3);
if(directBeamFresh)laneDirection=running&&booleanValue(get("F10AssistPlugin.BeamLaneAvailable"))===1?clamp(numeric(get("F10AssistPlugin.BeamLaneDirection"))||0,0,3):0;
// Indicated lane change: hold across the actual lamp's blink-off interval.
var laneSignalNow=Date.now();
if(!running||key<2){root.bmwLaneLeftSignalUntil=0;root.bmwLaneRightSignalUntil=0;}
else{
 if(left)root.bmwLaneLeftSignalUntil=laneSignalNow+1000;
 if(right)root.bmwLaneRightSignalUntil=laneSignalNow+1000;
}
if(laneSignalNow<(root.bmwLaneLeftSignalUntil||0)&&laneDirection%2)laneDirection-=1;
if(laneSignalNow<(root.bmwLaneRightSignalUntil||0)&&laneDirection>=2)laneDirection-=2;

var accActive=running ? first([extra.accActive],booleanValue,null) : 0;
if(accActive===null)accActive=f02Bridge983&&assistBit(0)&&assistBit(1)?1:0;
if(directBeamFresh&&!extra.accActive){var directAcc=numeric(get("F10AssistPlugin.BeamAccActive"));if(directAcc===0||directAcc===1)accActive=directAcc;}
var vehicleAhead=running ? first([extra.vehicleAhead],booleanValue,null) : 0;
if(vehicleAhead===null)vehicleAhead=f02Bridge983&&assistBit(2)?1:0;
var accGap=running ? first([extra.accGap],numeric,null) : 0;
if(accGap===null)accGap=proximityBridge984&&vehicleAhead?Math.floor(assistCode/8)%4+1:4;
accGap=running&&key>=2?clamp(accGap,1,4):0; // Display proximity, independent of ACC active.
var collisionWarning=running ? first([extra.collisionWarning],numeric,null) : 0;
if(collisionWarning===null)collisionWarning=bridgePacked!==null&&Math.floor(bridgePacked/4194304)%2?2:0;
collisionWarning=clamp(collisionWarning,0,2);
if(directBeamFresh&&running&&key>=2){collisionWarning=clamp(numeric(get("F10AssistPlugin.BeamCollisionWarning"))||0,0,2);vehicleAhead=booleanValue(get("F10AssistPlugin.BeamVehicleAhead"))===1?1:0;}
var laneEnabled=running&&key>=2 ? first([extra.laneAssist],booleanValue,null) : 0;
if(laneEnabled===null)laneEnabled=f02Bridge983&&assistBit(5)&&assistBit(6)?1:0;
// No standard road-sign channel for this restriction was found. Explicit input only.
var noOvertake=running ? first(beam&&directBeamFresh?[extra.noOvertake,"F10AssistPlugin.BeamNoOvertake"]:[extra.noOvertake],booleanValue,-1) : -1;
// Windows controls are requests only. Actual ignition gate is enforced here AND Arduino.
var controlAvailable=booleanValue(get("F10AssistPlugin.Available"))===1;
var controlEnabled=controlAvailable&&booleanValue(get("F10AssistPlugin.Enabled"))===1;
var manualAssist=running&&key>=2&&controlEnabled?1:0;
var manualLane=running&&key>=2&&controlAvailable&&booleanValue(get("F10AssistPlugin.LaneEnabled"))===1;
laneEnabled=manualLane?1:0;
accGap=manualAssist?clamp(numeric(get("F10AssistPlugin.Bars"))||0,0,4):(accActive?accGap:0);
// Lane display v2: bit2 means fresh lane-model availability; low bits remain departure.
var laneModelAvailable=running&&key>=2&&laneEnabled&&((directBeamFresh&&booleanValue(get("F10AssistPlugin.BeamLaneAvailable"))===1)||(truck&&controlAvailable&&booleanValue(get("F10AssistPlugin.LaneAvailable"))===1));
var laneDisplayState=running&&key>=2&&laneEnabled?laneDirection+(laneModelAvailable?4:0):0;
root.bmwLaneDirection=laneDirection;root.bmwAccActive=accActive;
root.bmwVehicleAhead=vehicleAhead;root.bmwCollisionWarning=collisionWarning;
root.bmwNoOvertakeSource=noOvertake<0?"unavailable":"explicit property or BeamNG sign observer";

// Cruise display follows live engagement; cancelled targets must not latch active.

var stateNow=Date.now();

var freshContext=running&&key>=2;

if(root.bmwMemoryGame!==game||!freshContext||!root.bmwMemoryTick||stateNow-root.bmwMemoryTick>2000||stateNow<root.bmwMemoryTick){

 root.bmwCruiseResumeKmh=0;root.bmwStartStopSeenEngine=false;root.bmwStoppedSince=null;

}

root.bmwMemoryGame=game;root.bmwMemoryTick=stateNow;

if(directBeamFresh&&!override.cruise){
 var directCc=numeric(get("F10AssistPlugin.BeamCruiseState"));
 var directTarget=numeric(get("F10AssistPlugin.BeamCruiseTargetKmh"));
 if(directCc===0){cruise=0;setSpeed=0;}
 else if(directCc===2){cruise=directTarget!==null&&directTarget>0?2:0;setSpeed=cruise===2?clamp(directTarget,0,500):0;}
}
if(scsFresh){var nativeTarget=numeric(get("F10AssistPlugin.ScsCruiseKmh"));cruise=nativeTarget!==null&&nativeTarget>0?2:0;setSpeed=cruise===2?clamp(nativeTarget,0,300):0;}
if(cruise===2&&setSpeed>0&&freshContext)root.bmwCruiseResumeKmh=setSpeed;
else root.bmwCruiseResumeKmh=0;

if(cruise===3)cruise=0;

if(cruise!==2)setSpeed=0;

root.bmwLimDisplaySimulated=false;

root.bmwCruiseDisplaySelected=cruise===2;

// Field37 (index36), unused PSM slot on F10:0 hidden,1 crossed,2 active.

var autoStopState=0;

var stopEnabled=first([extra.autoStartStopEnabled],booleanValue,null);

var stopActive=first([extra.autoStartStopActive],booleanValue,null);

var stopSpeedKnown=first([prefix+"SpeedKmh"],numeric,null);

var stopGearAllowed=/^[DSM][1-9]?$/.test(gear);

var measuredStop=freshContext&&stopGearAllowed&&stopSpeedKnown!==null&&stopSpeedKnown>=0&&stopSpeedKnown<=0.1&&rpmKnown!==null;

if(freshContext&&rpmKnown!==null&&rpmKnown>400)root.bmwStartStopSeenEngine=true;

if(measuredStop){if(root.bmwStoppedSince===null||root.bmwStoppedSince===undefined)root.bmwStoppedSince=stateNow;}

else root.bmwStoppedSince=null;

var waited=measuredStop&&stateNow-root.bmwStoppedSince>=3000;

var warm=oilTemp>45&&oilTemp<=200;

if(measuredStop&&stopEnabled!==0){

 // Show unavailable/waiting at a stop even when oil telemetry is missing or cold.

 autoStopState=1;

 if(stopActive!==null)autoStopState=stopActive?2:1;

 else if(rpmKnown>=0&&rpmKnown<400)autoStopState=2; // Mod already decides oil/delay; reflect actual stopped engine immediately.

}

root.bmwAutoStopReason=!freshContext?"ignition/game off":(!stopGearAllowed?"needs D/S/M gear":(!measuredStop?"moving or missing speed/RPM":(stopEnabled===0?"disabled":(autoStopState===2?"active":(!warm?"oil unavailable or <=45C":(!root.bmwStartStopSeenEngine?"engine not previously observed running":(!waited?"waiting 3seconds":"engine still running")))))));

// User-requested immediate parked/key-OFF indication; requires actual live speed.

if(running&&key===0&&stopSpeedKnown!==null&&stopSpeedKnown>=0&&stopSpeedKnown<=0.1){

 autoStopState=2;root.bmwAutoStopReason="immediate standstill + ignition OFF";

}

// Userdrivingpolicy:crossedout02wheneverliveknownspeedispositivewithignitionON.

if(freshContext&&stopSpeedKnown!==null&&stopSpeedKnown>0){autoStopState=1;root.bmwAutoStopReason="driving: crossed-out indicator";}

// ApplyoilgateafterALLactivationpaths,includingexplicittelemetryandkeyOFFbranch.

if(autoStopState===2&&!warm){autoStopState=1;root.bmwAutoStopReason="oil unavailable or <=45C";}

if(scsFresh){autoStopState=running&&key>=2?clamp(numeric(get("F10AssistPlugin.ScsStartStop"))||0,0,2):0;root.bmwAutoStopReason="SCS companion observed controller state";}
if(truck&&!scsFresh&&!extra.autoStartStopActive)autoStopState=0;
var observedStop=beam?numeric(get("F10AssistPlugin.BeamStopState")):null;
if(beam){autoStopState=directBeamFresh&&key>=2&&observedStop!==null&&observedStop>=0&&observedStop<=2?observedStop:0;root.bmwAutoStopReason=observedStop===null?"Update F10 Assist plugin: BeamStopState missing":"BeamNG HUD controller authoritative state";}
// Some car/mod controllers stop the engine without updating our private stop latch.
// Confirm actual stopped, warm engine while Auto Hold is engaged; ready alone is not active.
if(beam&&directBeamFresh&&observedStop===1&&observedHold===2&&freshContext&&stopGearAllowed&&stopSpeedKnown!==null&&stopSpeedKnown>=0&&stopSpeedKnown<=0.1&&rpmKnown!==null&&rpmKnown>=0&&rpmKnown<100&&warm){autoStopState=2;root.bmwAutoStopReason="Observed warm engine stopped while Auto Hold active";}
root.bmwAutoStopState=autoStopState;

root.bmwAutoStopSource=stopActive!==null?"bound telemetry":"D/S/M stationary + known RPM zero";

// Simulation policy: BeamNG's player vehicle is an occupied driver seat.
// Unknown belt status shows a reminder; explicit buckle/empty clears it.
// Bind extra.seatbelt to an actual WARNING flag to override this simulation.
var seatbeltWarning=extraFlag("seatbelt");
if(!extra.seatbelt&&beam&&directBeamFresh&&running&&key>=2){
 var occupied=numeric(get("F10AssistPlugin.BeamSeatOccupied"));
 var buckled=numeric(get("F10AssistPlugin.BeamSeatbeltFastened"));
 seatbeltWarning=occupied===1&&buckled!==1?1:0;
}
if(!running||key<2||!/^(P|N)$/.test(String(gear).toUpperCase()))seatbeltWarning=0; // User policy: warning only in Park or Neutral.
// Active cruise owns proximity visualization, independently of the ADAS request.
// Following-distance controls still set the actual following-time request separately.
var proximityCruise=running&&key>=2&&(cruise===2||accActive===1);
var leadDistance=directBeamFresh?numeric(get("F10AssistPlugin.BeamLeadDistanceM")):null;
if(proximityCruise){
 accGap=4;
 if(vehicleAhead&&leadDistance!==null&&leadDistance>=0){
  accGap=leadDistance>=60?4:(leadDistance>=30?3:(leadDistance>=12?2:1));
  var closeThreshold=Math.max(2,Math.min(8,speed/3.6*.35));
  if(leadDistance<=closeThreshold)collisionWarning=2;
 }
}
root.bmwAccLeadDistanceM=leadDistance===null?-1:leadDistance;
root.bmwAccDisplayBars=accGap;
var fields=[rpm,speed,gear,coolantC===null?0:clamp(coolantC,-40,150),key,

    parking,low,fog,high,left,right,check,handbrake,cruise,root.bmwHeartbeat,

    1010,abs,displayTcState,turbo,setSpeed,tpms,oilWarning,

    clamp(oilTemp,-1000,200),pressure<0 ? -1 : clamp(pressure*1000,0,5000),

    seatbeltWarning,(running&&beam&&booleanValue(get("F10AssistPlugin.BeamAirbagDeployed"))===1?1:extraFlag("airbag")),autoHold,extraFlag("brakeWarning"),

    panelFlag("trunk",5),panelFlag("hood",4),sportMode,

    running ? clamp(extraNum("suspension",0),0,11) : 0,running ? clamp(extraNum("menu",0),0,4) : 0,

    running ? clamp(speedLimit,-1,500) : -1,

    running ? clamp(altitude,-32768,7160) : -32768,

    laneDisplayState,autoStopState,launch,clamp(brakeTemp,-1000,2000),brakeOverheat,heading<0 ? -1 : heading,outside===-1000 ? -10000 : clamp(outside*10,-1000,1500),batteryVoltage===null ? -1 : clamp(batteryVoltage*1000,0,40000),clock<0 ? -1 : clamp(clock,0,86399),panelFlag("doorFL",0),panelFlag("doorFR",1),panelFlag("doorRL",2),panelFlag("doorRR",3),fuelPercent<0 ? -1 : clamp(fuelPercent,0,100),engineOverheat,selectedMode,displayEscOff,running&&key>=2 ? 1 : 0,hbaActive,laneEnabled,calendarDay,calendarYear,ecoNavCode,nextManeuverMeters<0?-1:clamp(nextManeuverMeters,0,2550),ringLevel,calendarMonth,accActive,vehicleAhead,accGap,collisionWarning,noOvertake,manualAssist,truck?(ats?2:1):0,truck?(ats?0:1):(beam&&directBeamFresh?first(["F10AssistPlugin.BeamDisplayMetric"],numeric,-1):-1)]; // Field 69: sign units -1 legacy, 0 mph, 1 km/h. Canonical speed stays km/h.

// Extra fields are AC-only: legacy BeamNG/ETS2/ATS remain exactly 69 fields.
if(assetto){fields[68]=acDisplayMetric?1:0;fields.push(acFuelRate>=0?clamp(acFuelRate*1000,0,2000000):-1,1);}
// v3.1 beta: optional field 72 is the ignition-gated non-CAS HUD dimmer.
var chosenBrightness=controlAvailable?numeric(get("F10AssistPlugin.Brightness")):null;
var hudBrightness=running&&key>=2?(chosenBrightness!==null?chosenBrightness:(beam&&directBeamFresh?numeric(get("F10AssistPlugin.BeamBrightness")):-1)):-1;
if(hudBrightness!==null&&hudBrightness>=0&&hudBrightness<=100){while(fields.length<71)fields.push(fields.length===69?-1:0);fields.push(Math.round(hudBrightness));}
// Optional Check Control inputs: throttle %, persistent service-due, rejected Park counter.
while(fields.length<72)fields.push(fields.length===69||fields.length===71?-1:0);
var ccThrottle=holdThrottle!==null?clamp(Math.round(holdThrottle*100),0,100):-1;
var ccPark=beam&&directBeamFresh?numeric(get("F10AssistPlugin.BeamParkRejectCounter")):null;
fields.push(ccThrottle,booleanValue(get("F10AssistPlugin.CheckServiceDue"))?1:0,ccPark!==null&&ccPark>=0?clamp(ccPark,0,65535):-1);
var ccDct=beam&&directBeamFresh&&booleanValue(get("F10AssistPlugin.BeamDct"));
if(beam&&directBeamFresh&&!override.gear){var actualDct=String(get("F10AssistPlugin.BeamGear")||"").toUpperCase();if(/^(?:[PNRD]|[MSD][1-9])$/.test(actualDct))fields[2]=!ccDct&&/^D[1-9]$/.test(actualDct)?"D":actualDct;}
var ccLim=beam&&directBeamFresh&&booleanValue(get("F10AssistPlugin.BeamLimActive"));
var ccLimTarget=numeric(get("F10AssistPlugin.BeamLimTargetKmh"));
fields.push(ccDct?1:0,ccLim?1:0,ccLimTarget!==null?clamp(Math.round(ccLimTarget),30,300):30);
if(diagnosticMode)return "appAvailable="+controlAvailable+"; appRequest="+controlEnabled+"; appEffective="+manualAssist+"; selectedBars="+accGap+"; profile="+fields[15]+"; fields="+fields.length+"; game="+game+"; marker="+companionVersion+"; low="+low+"; fog="+fog+"; high="+high+"; cruise="+cruise+"; targetKmh="+setSpeed+"; TCstate="+tcState+"; TPMS="+tpms+"; ESCoff="+escOff+"; launch="+launch+"; launchReason="+launchReason+"; gear="+gear+"; mode="+selectedMode+"; ESCenabled="+escEnabled+"; ESCsource="+root.bmwLaunchEscSource+"; coolantC="+coolantC+"; oilTempC="+oilTemp+"; fuelPercent="+fuelPercent+"; fuelSource="+fuelSource+"; CEL="+check+"; limitKmh="+root.bmwSpeedLimitKmh+"; avgL100km="+averageConsumption+"; mpgUS="+root.bmwConsumptionMpgUS+"; kmPerL="+root.bmwConsumptionKmPerL+"; fuelLph="+root.bmwFuelRateLph+"; recoveryKw="+root.bmwRecuperationKw+"; ecoNav="+ecoNavCode+"; nextManeuverM="+nextManeuverMeters+"; ringLevel="+ringLevel+"; ringMaxRpm="+ringMaxRpm+"; autoStop="+autoStopState+"; autoStopReason="+root.bmwAutoStopReason+"; autoStopSource="+root.bmwAutoStopSource+"; resumeKmh="+root.bmwCruiseResumeKmh+"; key="+key+"; ignitionLevel="+ignitionLevel+"; panels="+beamPanelCode+"; lane="+laneDirection+"; acc="+accActive+"; lead="+vehicleAhead+"; collision="+collisionWarning+"; noOvertake="+noOvertake;

return fields.join(";");







