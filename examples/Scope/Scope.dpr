library Scope;

// A local confidence monitor. Its window, GDI calls and display thread
// live entirely in the worker. No audio device, file or network output.
uses
  Winapi.Windows, Winapi.Messages, System.SysUtils, System.Classes, System.SyncObjs, System.Math,
  XDCR.PluginAPI in '../../delphi/XDCR.PluginAPI.pas';

type
  TPicture = record
    Width,Height:Integer;
    Pixels:TBytes;
    Left,Right:Single;
    Updated:UInt64;
  end;

const
  WindowClass='XDCRExampleScope';
var
  Guard:TCriticalSection;
  Display:TThread;
  Latest:TPicture;
  Session:UInt64;
  LastVideo,LastAudio:Int64;

procedure Paint(Window:HWND; DC:HDC);
var
  Frame:TPicture;
  Info:TBitmapInfo;
  R:TRect;
begin
  Guard.Acquire;
  try Frame:=Latest; finally Guard.Release; end;
  GetClientRect(Window,R);
  var W:=R.Right;
  var H:=R.Bottom-18;
  if (W<1) or (H<1) then Exit;
  var Brush:=CreateSolidBrush(RGB(12,15,23));
  try FillRect(DC,R,Brush); finally DeleteObject(Brush); end;
  if (Frame.Pixels=nil) or (GetTickCount64-Frame.Updated>750) then Exit;
  var Scale:=Min(W/Frame.Width,H/Frame.Height);
  var DW:=Round(Frame.Width*Scale);
  var DH:=Round(Frame.Height*Scale);
  Info:=Default(TBitmapInfo);
  with Info.bmiHeader do
  begin
    biSize:=SizeOf(TBitmapInfoHeader);
    biWidth:=Frame.Width;
    biHeight:=-Frame.Height;
    biPlanes:=1;
    biBitCount:=32;
    biCompression:=BI_RGB;
  end;
  SetStretchBltMode(DC,HALFTONE);
  SetBrushOrgEx(DC,0,0,nil);
  StretchDIBits(DC,(W-DW) div 2,(H-DH) div 2,DW,DH,0,0,Frame.Width,Frame.Height,
    @Frame.Pixels[0],Info,DIB_RGB_COLORS,SRCCOPY);
  Brush:=CreateSolidBrush(RGB(67,222,189));
  try
    for var Channel:=0 to 1 do
    begin
      var Level:=Frame.Left;
      if Channel=1 then Level:=Frame.Right;
      if Level<=0 then Continue;
      R.Left:=6;
      R.Right:=6+Round(Max(0,W-12)*EnsureRange(1+Log10(Level)/3,0.0,1.0));
      R.Top:=H+3+Channel*6;
      R.Bottom:=R.Top+4;
      FillRect(DC,R,Brush);
    end;
  finally DeleteObject(Brush); end;
end;

function WindowProc(Window:HWND; Msg:UINT; W:WPARAM; L:LPARAM):LRESULT; stdcall;
var
  PaintData:TPaintStruct;
begin
  Result:=0;
  case Msg of
    WM_CLOSE:ShowWindow(Window,SW_MINIMIZE);
    WM_TIMER:if not IsIconic(Window) then InvalidateRect(Window,nil,False);
    WM_PAINT:
      begin
        var DC:=BeginPaint(Window,PaintData);
        try Paint(Window,DC); finally EndPaint(Window,PaintData); end;
      end;
  else Result:=DefWindowProc(Window,Msg,W,L);
  end;
end;

procedure ShowMonitor;
var
  WC:TWndClass;
  Msg:TMsg;
begin
  WC:=Default(TWndClass);
  WC.hInstance:=HInstance;
  WC.lpfnWndProc:=@WindowProc;
  WC.lpszClassName:=WindowClass;
  WC.hCursor:=LoadCursor(0,IDC_ARROW);
  if Winapi.Windows.RegisterClass(WC)=0 then Exit;
  try
    var Window:=CreateWindowEx(0,WindowClass,'Scope  /  XDCR confidence monitor',
      WS_OVERLAPPEDWINDOW,CW_USEDEFAULT,CW_USEDEFAULT,736,462,0,0,HInstance,nil);
    if Window=0 then Exit;
    try
      SetTimer(Window,1,33,nil);
      ShowWindow(Window,SW_SHOWNOACTIVATE);
      while not TThread.CheckTerminated do
      begin
        if PeekMessage(Msg,0,0,0,PM_REMOVE) then
        begin
          TranslateMessage(Msg);
          DispatchMessage(Msg);
        end
        else MsgWaitForMultipleObjects(0,Msg,False,25,QS_ALLINPUT);
      end;
    finally DestroyWindow(Window); end;
  finally Winapi.Windows.UnregisterClass(WindowClass,HInstance); end;
end;

procedure StopMonitor;
begin
  if Display<>nil then
  begin
    Display.Terminate;
    Display.WaitFor;
    FreeAndNil(Display);
  end;
  Latest:=Default(TPicture);
  Session:=0;
end;

function Consume(Context:Pointer; Item:PXDCROutputCall):Int32; cdecl;
begin
  Result:=XDCR_INVALID;
  try
    if (Item=nil) or (Item.Size<SizeOf(TXDCROutputCall)) or (Item.Session=0) then Exit;
    if Item.Flags and XDCR_OUTPUT_START<>0 then
    begin
      if Item.Kind<>XDCR_OUTPUT_BGRA then Exit;
      Session:=Item.Session;
      LastVideo:=Low(Int64);
      LastAudio:=Low(Int64);
    end;
    if Item.Session<>Session then Exit;
    case Item.Kind of
      XDCR_OUTPUT_END: StopMonitor;
      XDCR_OUTPUT_BGRA:
        begin
          if (Item.Width=0) or (Item.Width>1920) or (Item.Height=0) or (Item.Height>1080)
            or (Item.Data.Length<>Item.Width*Item.Height*4) or (Item.Data.Data=nil)
            or (Item.TimeNum<>1) or (Item.TimeDen<>1000000) or (Item.Pts<=LastVideo) then Exit;
          LastVideo:=Item.Pts;
          var Picture:TBytes;
          SetLength(Picture,Item.Data.Length);
          Move(Item.Data.Data^,Picture[0],Length(Picture));
          Guard.Acquire;
          try
            Latest.Width:=Item.Width;
            Latest.Height:=Item.Height;
            Latest.Pixels:=Picture;
            Latest.Updated:=GetTickCount64;
          finally Guard.Release; end;
          if (Display=nil) and (Item.Flags and XDCR_CALL_REHEARSAL=0) then
          begin
            Display:=TThread.CreateAnonymousThread(procedure begin ShowMonitor; end);
            Display.FreeOnTerminate:=False;
            Display.Start;
          end;
        end;
      XDCR_OUTPUT_PCM:
        begin
          if (Item.Data.Data=nil) or (Item.TimeNum<>1) or (Item.TimeDen<>48000)
            or (Item.Duration<=0) or (Item.Duration>1920) or (Item.Data.Length<>Item.Duration*8)
            or (Item.Pts<LastAudio) then Exit;
          LastAudio:=Item.Pts+Item.Duration;
          var Samples:=System.PSingle(Item.Data.Data);
          var L:Single:=0;
          var R:Single:=0;
          for var I:=1 to Integer(Item.Duration) do
          begin
            L:=Max(L,Abs(Samples^)); Inc(Samples);
            R:=Max(R,Abs(Samples^)); Inc(Samples);
          end;
          Guard.Acquire;
          try
            Latest.Left:=Max(L,Latest.Left*0.94);
            Latest.Right:=Max(R,Latest.Right*0.94);
          finally Guard.Release; end;
        end;
    else Exit;
    end;
    Result:=XDCR_OK;
  except Result:=XDCR_FAILED; end;
end;

function Invoke(Context:Pointer; Call:PXDCRCall; Output:PXDCRBuffer):Int32; cdecl;
begin
  Result:=XDCR_UNSUPPORTED;
end;

procedure Release(Context:Pointer); cdecl;
begin
  StopMonitor;
  FreeAndNil(Guard);
end;

function Query(ID,Major:UInt32; Host:PXDCRHost; Control:PXDCRControl):Int32; cdecl;
begin
  if (Control=nil) or (Control.Size<SizeOf(TXDCRControl)) or (Host=nil) or
     (Host.Major<>1) or (Major<>1) then Exit(XDCR_UNSUPPORTED);
  Control.Major:=1;
  Control.Release:=Release;
  if ID=XDCR_CONTROL then Control.Invoke:=Invoke
  else if ID=XDCR_MEDIA_OUTPUT then
  begin
    Guard:=TCriticalSection.Create;
    PXDCRMediaOutput(Control).Consume:=Consume;
  end
  else Exit(XDCR_UNSUPPORTED);
  Result:=XDCR_OK;
end;

exports Query name 'xdcr_plugin_query';
begin
end.
