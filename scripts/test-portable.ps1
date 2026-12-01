#Requires -Version 5.1
[CmdletBinding()]
param([Parameter(Mandatory)][string]$Archive)

Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
$archivePath = (Resolve-Path -LiteralPath $Archive).Path
$tempRoot = [IO.Path]::GetTempPath()
$work = Join-Path $tempRoot ('StrobeSync-check-' + [guid]::NewGuid().ToString('N'))
$appDir = Join-Path $work 'portable app'
$process = $null
$window = [IntPtr]::Zero
try {
    Add-Type -AssemblyName System.IO.Compression.FileSystem
    # Process.MainWindowHandle only enumerates visible windows; keep this check off the user's desktop.
    if (-not ('StrobeSyncWindowProbe' -as [type])) {
        Add-Type -TypeDefinition @'
using System;
using System.Runtime.InteropServices;
using System.Text;
public static class StrobeSyncWindowProbe {
    private delegate bool Visitor(IntPtr window, IntPtr data);
    [DllImport("user32.dll")] private static extern bool EnumWindows(Visitor visit, IntPtr data);
    [DllImport("user32.dll")] private static extern uint GetWindowThreadProcessId(IntPtr window, out int pid);
    [DllImport("user32.dll", CharSet=CharSet.Unicode)]
    private static extern int GetWindowText(IntPtr window, StringBuilder text, int size);
    [DllImport("user32.dll")] private static extern IntPtr SendMessageTimeout(IntPtr window,
        uint message, IntPtr wParam, IntPtr lParam, uint flags, uint timeout, out UIntPtr result);
    [DllImport("user32.dll")] private static extern bool PostMessage(IntPtr window,
        uint message, IntPtr wParam, IntPtr lParam);

    public static IntPtr Find(int processId) {
        IntPtr found = IntPtr.Zero;
        EnumWindows(delegate(IntPtr window, IntPtr data) {
            int pid;
            GetWindowThreadProcessId(window, out pid);
            if (pid != processId) return true;
            var title = new StringBuilder(128);
            GetWindowText(window, title, title.Capacity);
            if (!title.ToString().StartsWith("StrobeSync", StringComparison.Ordinal)) return true;
            found = window;
            return false;
        }, IntPtr.Zero);
        return found;
    }
    public static bool Responds(IntPtr window) {
        UIntPtr result;
        return SendMessageTimeout(window, 0, IntPtr.Zero, IntPtr.Zero, 2, 2000, out result) != IntPtr.Zero;
    }
    public static void Close(IntPtr window) { PostMessage(window, 0x10, IntPtr.Zero, IntPtr.Zero); }
}
'@
    }
    [IO.Compression.ZipFile]::ExtractToDirectory($archivePath, $appDir)
    $info = New-Object Diagnostics.ProcessStartInfo
    $info.FileName = Join-Path $appDir 'StrobeSync.exe'
    $info.WorkingDirectory = $work
    $info.UseShellExecute = $false
    $info.WindowStyle = [Diagnostics.ProcessWindowStyle]::Hidden
    $info.EnvironmentVariables.Clear()
    foreach ($name in 'SystemRoot','WINDIR','SystemDrive','TEMP','TMP','USERPROFILE','APPDATA','LOCALAPPDATA','ProgramData') {
        $value = [Environment]::GetEnvironmentVariable($name)
        if ($value) { $info.EnvironmentVariables[$name] = $value }
    }
    $info.EnvironmentVariables['PATH'] = "$env:SystemRoot\System32;$env:SystemRoot"
    $process = [Diagnostics.Process]::Start($info)
    if (-not $process.WaitForInputIdle(15000)) { throw 'Application did not reach its Windows message loop.' }
    $deadline = [DateTime]::UtcNow.AddSeconds(12)
    do {
        if ($process.HasExited) { throw "Application exited during startup: $($process.ExitCode)" }
        $window = [StrobeSyncWindowProbe]::Find($process.Id)
        if ($window -ne [IntPtr]::Zero) { break }
        Start-Sleep -Milliseconds 100
    } until ([DateTime]::UtcNow -gt $deadline)
    if ($window -eq [IntPtr]::Zero -or -not [StrobeSyncWindowProbe]::Responds($window)) {
        throw 'The StrobeSync desktop window did not respond.'
    }
    $loaded = @{}
    foreach ($module in $process.Modules) { $loaded[$module.ModuleName] = $module.FileName }
    $expected = @('Qt6Core.dll','Qt6Gui.dll','Qt6Widgets.dll','platforms\qwindows.dll',
                  'libgcc_s_seh-1.dll','libstdc++-6.dll','libwinpthread-1.dll')
    foreach ($relative in $expected) {
        $name = [IO.Path]::GetFileName($relative)
        if ($loaded[$name] -ne (Join-Path $appDir $relative)) {
            throw "Unexpected runtime location for $name ($($loaded[$name]))."
        }
    }
    Write-Output "Portable smoke test passed. The native window responded and all $($expected.Count) runtime modules loaded from the extracted ZIP."
} finally {
    if ($null -ne $process) {
        if (-not $process.HasExited) {
            if ($window -ne [IntPtr]::Zero) { [StrobeSyncWindowProbe]::Close($window) }
            if (-not $process.WaitForExit(3000)) { $process.Kill(); $process.WaitForExit() }
        }
        $process.Dispose()
    }
    $fullWork = [IO.Path]::GetFullPath($work)
    if ([IO.Path]::GetDirectoryName($fullWork) -eq $tempRoot.TrimEnd('\') -and
        [IO.Path]::GetFileName($fullWork) -match '^StrobeSync-check-[0-9a-f]{32}$' -and
        (Test-Path -LiteralPath $fullWork)) {
        Remove-Item -LiteralPath $fullWork -Recurse -Force
    }
}
