. "$PSScriptRoot/common.ps1"
Use-CuCompiler
function Install-CuCmakeProject([string]$Name,[string[]]$Options) {
    $dir = "$Root/b-$Name"
    Invoke-Checked cmake (@('-S',"$Root/src/$Name",'-B',$dir) + $Gen + @("-DCMAKE_INSTALL_PREFIX=$Sdk/$Name",'-DBUILD_TESTING=OFF','-DBUILD_SHARED_LIBS=ON') + $Options)
    Invoke-Checked cmake @('--build',$dir,'--config','Release','--target','INSTALL','--parallel','2')
}
Install-CuCmakeProject zlib @('-DZLIB_BUILD_EXAMPLES=OFF')
Install-CuCmakeProject haru @('-DLIBHPDF_EXAMPLES=OFF','-DCMAKE_DISABLE_FIND_PACKAGE_PNG=ON',"-DZLIB_ROOT=$Sdk/zlib","-DCMAKE_PREFIX_PATH=$Sdk/zlib")
Require-Path "$Sdk/haru/lib/hpdf.lib"
Require-Path "$Sdk/haru/bin/hpdf.dll"
Install-CuCmakeProject eigen @('-DEIGEN_BUILD_DOC=OFF')
Install-CuCmakeProject hdf @('-DHDF5_BUILD_CPP_LIB=ON','-DHDF5_BUILD_HL_LIB=ON','-DHDF5_BUILD_TOOLS=OFF','-DHDF5_BUILD_EXAMPLES=OFF','-DHDF5_ENABLE_SZIP_SUPPORT=OFF','-DHDF5_ENABLE_Z_LIB_SUPPORT=ON',"-DZLIB_ROOT=$Sdk/zlib","-DCMAKE_PREFIX_PATH=$Sdk/zlib",'-DDEFAULT_API_VERSION=v110','-DHDF_PACKAGE_NAMESPACE=hdf5::')
# Qt is built from fixed open-source revisions, in a private prefix.
$env:CL = '/MP2'
foreach ($module in 'qtbase','qtsvg') {
    $dir = "$Root/b-$module"
    New-CuDirectory $dir
    Push-Location $dir
    try {
        if ($module -eq 'qtbase') {
            if (!(Test-Path Makefile)) {
                Invoke-Checked "$Root/src/qtbase/configure.bat" @('-prefix',$Qt,'-opensource','-confirm-license','-release','-shared','-platform','win32-msvc','-opengl','desktop','-nomake','examples','-nomake','tests','-no-icu','-no-openssl','-no-pch')
            }
        } else {
            Invoke-Checked "$Qt/bin/qmake.exe" @("$Root/src/qtsvg/qtsvg.pro")
        }
        Invoke-Checked nmake @('/NOLOGO')
        Invoke-Checked nmake @('/NOLOGO','install')
    } finally { Pop-Location }
}
if ((& "$Qt/bin/qmake.exe" -query QT_VERSION) -ne '5.15.2') { throw 'Qt version mismatch' }
New-CuDirectory "$Root/b-qwt/src"
Push-Location "$Root/b-qwt/src"
# Qt 5.15 no longer provides the transitive QPainterPath definition Qwt 6.1.4 expects.
try {
    Invoke-Checked "$Qt/bin/qmake.exe" @("$Root/src/qwt/src/src.pro","QMAKE_CXXFLAGS+=/FIQtGui/QPainterPath")
    Invoke-Checked nmake @('/NOLOGO','release')
} finally { Pop-Location }
Require-Path "$Root/b-qwt/lib/qwt.lib"
Require-Path "$Qt/plugins/platforms/qwindows.dll"
