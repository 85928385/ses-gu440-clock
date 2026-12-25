param(
    [string]$BuildTools="$env:ANDROID_HOME/build-tools/33.0.2",
    [string]$Platform="$env:ANDROID_HOME/platforms/android-32"
)
$ErrorActionPreference="Stop"
function Invoke-ClockBuildStep($exe, [string[]]$arguments) {
    & $exe @arguments
    if ($LASTEXITCODE -ne 0) {throw "Failed $exe"}
}
Push-Location $PSScriptRoot
try {
    $build="../build/apk"
    New-Item -ItemType Directory -Force "$build/classes" | Out-Null
    New-Item -ItemType Directory -Force "$build/assets" | Out-Null
    Copy-Item -LiteralPath "../web/GU440.html" -Destination "$build/assets/editor.html"
    $jar="$Platform/android.jar"
    Invoke-ClockBuildStep javac @("-encoding","UTF-8","--release","8","-classpath",$jar,"-d","$build/classes","Clock.java","CanvasEditor.java")
    Invoke-ClockBuildStep "$BuildTools/aapt.exe" @("package","-f","-A","$build/assets","-S","res","-M","AndroidManifest.xml","-I",$jar,"-F","$build/raw.apk")
    $classes=Get-ChildItem -Recurse "$build/classes" -Filter "*.class" | ForEach-Object FullName
    Invoke-ClockBuildStep java (@("-cp","$BuildTools/lib/d8.jar","com.android.tools.r8.D8","--min-api","23","--lib",$jar,"--output",$build)+$classes)
    Push-Location $build
    try {
        Invoke-ClockBuildStep "$BuildTools/aapt.exe" @("add","raw.apk","classes.dex")
        Invoke-ClockBuildStep "$BuildTools/zipalign.exe" @("-f","4","raw.apk","aligned.apk")
    } finally {Pop-Location}
    $key="$HOME/.android/gu440-debug.jks"
    if (!(Test-Path $key)) {
        New-Item -ItemType Directory -Force "$HOME/.android" | Out-Null
        Invoke-ClockBuildStep keytool @("-genkeypair","-keystore",$key,"-alias","gu440","-keyalg","RSA","-validity","10000","-dname","CN=GU440 Debug","-storepass","android","-keypass","android")
    }
    Invoke-ClockBuildStep java @("-jar","$BuildTools/lib/apksigner.jar","sign","--ks",$key,"--ks-pass","pass:android","--v4-signing-enabled","false","--out","$build/GU440.apk","$build/aligned.apk")
    Invoke-ClockBuildStep java @("-jar","$BuildTools/lib/apksigner.jar","verify","--verbose","$build/GU440.apk")
} finally {Pop-Location}



