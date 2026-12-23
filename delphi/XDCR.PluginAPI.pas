unit XDCR.PluginAPI;

interface

{$IFNDEF WIN64}
  {$MESSAGE FATAL 'The experimental XDCR plug-in ABI currently targets Win64'}
{$ENDIF}
{$ALIGN 8}

const
  XDCR_CALL_REHEARSAL = 1;
  XDCR_AUDIO_INSERT = 6;
  XDCR_INSERT_MAJOR = 1;
  XDCR_MEDIA_OUTPUT = 5;
  XDCR_OUTPUT_MAJOR = 1;
  XDCR_OUTPUT_END = 1;
  XDCR_OUTPUT_H264 = 2;
  XDCR_OUTPUT_AAC = 3;
  XDCR_OUTPUT_BGRA = 4;
  XDCR_OUTPUT_PCM = 5;
  XDCR_OUTPUT_KEY = 2;
  XDCR_OUTPUT_START = 4;
  XDCR_VIDEO_EFFECT = 4;
  XDCR_EFFECT_MAJOR = 1;
  XDCR_AUDIO_SOURCE = 3;
  XDCR_AUDIO_MAJOR = 1;
  XDCR_VIDEO_SOURCE = 2;
  XDCR_VIDEO_MAJOR = 1;
  XDCR_CONTROL = 1;
  XDCR_CONTROL_MAJOR = 1;
  XDCR_OK = 0;
  XDCR_UNSUPPORTED = 1;
  XDCR_INVALID = 2;
  XDCR_NO_SPACE = 3;
  XDCR_FAILED = 4;

type
  PXDCRView = ^TXDCRView;
  TXDCRView = record
    Data: PByte;
    Length, Reserved: UInt32;
  end;

  PXDCRBuffer = ^TXDCRBuffer;
  TXDCRBuffer = record
    Data: PByte;
    Capacity, Length: UInt32;
  end;

  PXDCRHost = ^TXDCRHost;
  TXDCRHost = record
    Size, Major: UInt32;
    NowMs: function: UInt64; cdecl;
  end;

  PXDCRCall = ^TXDCRCall;
  TXDCRCall = record
    Size, Flags: UInt32;
    ID, DeadlineMs: UInt64;
    Instance, Method, JSON: TXDCRView;
  end;

  PXDCROutputCall = ^TXDCROutputCall;
  TXDCROutputCall = record
    Size, Flags: UInt32;
    ID, DeadlineMs, Session: UInt64;
    Target: TXDCRView;
    Kind, Width, Height, TimeNum, TimeDen, Reserved: UInt32;
    Pts, Dts, Duration: Int64;
    Config, Data: TXDCRView;
  end;

  PXDCRMediaOutput = ^TXDCRMediaOutput;
  TXDCRMediaOutput = record
    Size, Major: UInt32;
    Context: Pointer;
    Consume: function(Context: Pointer; Call: PXDCROutputCall): Int32; cdecl;
    Release: procedure(Context: Pointer); cdecl;
  end;

  PXDCREffectCall = ^TXDCREffectCall;
  TXDCREffectCall = record
    Size, Flags: UInt32;
    ID, DeadlineMs, TimeUs: UInt64;
    Instance, Effect: TXDCRView;
    Width, Height, Inputs, Version, Progress, Mix, Count: UInt32;
    Settings: array[0..4] of Int32;
    A, B: TXDCRView;
  end;

  PXDCRVideoEffect = ^TXDCRVideoEffect;
  TXDCRVideoEffect = record
    Size, Major: UInt32;
    Context: Pointer;
    Process: function(Context: Pointer; Call: PXDCREffectCall; Output: PXDCRBuffer): Int32; cdecl;
    Release: procedure(Context: Pointer); cdecl;
  end;

  PXDCRAudioCall = ^TXDCRAudioCall;
  TXDCRAudioCall = record
    Size, Flags: UInt32;
    ID, DeadlineMs, FirstFrame: UInt64;
    Instance, Source: TXDCRView;
    Frames, Rate, Channels, Reserved: UInt32;
  end;

  PXDCRAudioInsert = ^TXDCRAudioInsert;
  TXDCRAudioInsert = record
    Size, Major: UInt32;
    Context: Pointer;
    Process: function(Context: Pointer; Call: PXDCRAudioCall; Input: PXDCRView; Output: PXDCRBuffer): Int32; cdecl;
    Release: procedure(Context: Pointer); cdecl;
  end;

  PXDCRAudioSource = ^TXDCRAudioSource;
  TXDCRAudioSource = record
    Size, Major: UInt32;
    Context: Pointer;
    Render: function(Context: Pointer; Call: PXDCRAudioCall; Output: PXDCRBuffer): Int32; cdecl;
    Release: procedure(Context: Pointer); cdecl;
  end;

  PXDCRVideoCall = ^TXDCRVideoCall;
  TXDCRVideoCall = record
    Size, Flags: UInt32;
    ID, DeadlineMs, TimeUs: UInt64;
    Instance, Source: TXDCRView;
    Width, Height: UInt32;
  end;

  PXDCRVideoSource = ^TXDCRVideoSource;
  TXDCRVideoSource = record
    Size, Major: UInt32;
    Context: Pointer;
    Render: function(Context: Pointer; Call: PXDCRVideoCall; Output: PXDCRBuffer): Int32; cdecl;
    Release: procedure(Context: Pointer); cdecl;
  end;

  PXDCRControl = ^TXDCRControl;
  TXDCRControl = record
    Size, Major: UInt32;
    Context: Pointer;
    Invoke: function(Context: Pointer; Call: PXDCRCall; Output: PXDCRBuffer): Int32; cdecl;
    Release: procedure(Context: Pointer); cdecl;
  end;

  TXDCRQuery = function(InterfaceID, Major: UInt32; Host: PXDCRHost;
    Control: PXDCRControl): Int32; cdecl;

function XDCRText(const V: TXDCRView): UTF8String;
function XDCRReply(Output: PXDCRBuffer; const JSON: UTF8String): Int32;

implementation

function XDCRText(const V: TXDCRView): UTF8String;
begin
  SetString(Result, PAnsiChar(V.Data), V.Length);
end;

function XDCRReply(Output: PXDCRBuffer; const JSON: UTF8String): Int32;
begin
  if UInt32(Length(JSON))>Output.Capacity then Exit(XDCR_NO_SPACE);
  Output.Length:=Length(JSON);
  if Output.Length>0 then Move(JSON[1],Output.Data^,Output.Length);
  Result:=XDCR_OK;
end;

{$IF (SizeOf(TXDCRMediaOutput) <> 32) or (SizeOf(TXDCROutputCall) <> 128)}
  {$MESSAGE FATAL 'XDCR output ABI layout mismatch'}
{$IFEND}

{$IF (SizeOf(TXDCRVideoEffect) <> 32) or (SizeOf(TXDCREffectCall) <> 144)}
  {$MESSAGE FATAL 'XDCR effect ABI layout mismatch'}
{$IFEND}

{$IF (SizeOf(TXDCRAudioInsert) <> 32) or (SizeOf(TXDCRAudioSource) <> 32) or (SizeOf(TXDCRAudioCall) <> 80)}
  {$MESSAGE FATAL 'XDCR audio ABI layout mismatch'}
{$IFEND}

{$IF (SizeOf(TXDCRVideoSource) <> 32) or (SizeOf(TXDCRVideoCall) <> 72)}
  {$MESSAGE FATAL 'XDCR video ABI layout mismatch'}
{$IFEND}

{$IF (SizeOf(TXDCRView) <> 16) or (SizeOf(TXDCRBuffer) <> 16) or (SizeOf(TXDCRHost) <> 16) or (SizeOf(TXDCRCall) <> 72) or (SizeOf(TXDCRControl) <> 32)}
  {$MESSAGE FATAL 'XDCR plug-in ABI layout mismatch'}
{$IFEND}

end.
