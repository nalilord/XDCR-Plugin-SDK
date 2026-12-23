library Scoreboard;

// The host owns per-instance state. Each call computes a candidate from the
// last accepted values, even after the host has replaced the worker process.
uses
  System.SysUtils, System.JSON,
  XDCR.PluginAPI in '../../delphi/XDCR.PluginAPI.pas';

function Invoke(Context: Pointer; Call: PXDCRCall; Output: PXDCRBuffer): Int32; cdecl;
var
  Doc, Values, Args, Reply: TJSONObject;
  Home, Away: Integer;
begin
  Result:=XDCR_INVALID;
  if (Call=nil) or (Call.Size<SizeOf(TXDCRCall)) or (Output=nil) then Exit;
  try
    Doc:=TJSONObject.ParseJSONValue(string(XDCRText(Call.JSON))) as TJSONObject;
    try
      Values:=Doc.GetValue<TJSONObject>('values');
      Args:=Doc.GetValue<TJSONObject>('args');
      Home:=Values.GetValue<Integer>('home');
      Away:=Values.GetValue<Integer>('away');
      var Method:=XDCRText(Call.Method);
      var Side: string;
      if Method='addPoint' then
      begin
        Side:=Args.GetValue<string>('side');
        if Side='home' then Inc(Home)
        else if Side='away' then Inc(Away)
        else Exit;
      end
      else if Method='reset' then
      begin
        Home:=0;
        Away:=0;
      end
      // Example upgrade preserves both scores and recomputes the derived flag.
      else if Method<>'$migrate' then Exit(XDCR_UNSUPPORTED);
      if (Home>999) or (Away>999) then Exit;
      Reply:=TJSONObject.Create;
      try
        var Next:=TJSONObject.Create;
        Reply.AddPair('values',Next);
        Next.AddPair('home',Home).AddPair('away',Away).AddPair('tied',Home=Away);
        var History:=TJSONArray.Create;
        Next.AddPair('history',History);
        if Method<>'reset' then
        begin
          // A v1 state has no history. Preserve real points on later migrations.
          if Values.GetValue('history') is TJSONArray then
            for var Row in TJSONArray(Values.GetValue('history')) do
              History.AddElement(Row.Clone as TJSONValue);
          if Method='addPoint' then
          begin
            if History.Count>=32 then History.Remove(0).Free;
            History.AddElement(TJSONObject.Create.AddPair('side',Side).AddPair('home',Home)
              .AddPair('away',Away).AddPair('tied',Home=Away));
          end;
        end;
        Result:=XDCRReply(Output,UTF8String(Reply.ToJSON));
      finally Reply.Free; end;
    finally Doc.Free; end;
  except
    Result:=XDCR_INVALID;
  end;
end;

procedure Release(Context: Pointer); cdecl;
begin
end;

function Query(InterfaceID, Major: UInt32; Host: PXDCRHost;
  Control: PXDCRControl): Int32; cdecl;
begin
  if (InterfaceID<>XDCR_CONTROL) or (Major<>XDCR_CONTROL_MAJOR) or
     (Host=nil) or (Host.Size<SizeOf(TXDCRHost)) or (Host.Major<>1) or
     (Control=nil) or (Control.Size<SizeOf(TXDCRControl)) then Exit(XDCR_UNSUPPORTED);
  Control.Size:=SizeOf(TXDCRControl);
  Control.Major:=Major;
  Control.Context:=nil;
  Control.Invoke:=Invoke;
  Control.Release:=Release;
  Result:=XDCR_OK;
end;

exports Query name 'xdcr_plugin_query';

begin
end.
