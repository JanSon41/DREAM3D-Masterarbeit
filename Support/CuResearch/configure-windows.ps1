. "$PSScriptRoot/common.ps1"
Assert-CuSource
$snapshot = "$Root/src/DREAM3D"
$revision = git -C $Source rev-parse HEAD
if (!(Test-Path "$snapshot/.git")) { Invoke-Checked git @("init","-q",$snapshot) }
Invoke-Checked git @("-C",$snapshot,"fetch","--no-tags","--depth=1",$Source,$revision)
Invoke-Checked git @("-C",$snapshot,"checkout","--detach","FETCH_HEAD")
if ((git -C $snapshot rev-parse HEAD) -ne $revision -or (git -C $snapshot tag --list)) { throw "Use a fresh tag-free CU_ROOT" }
Invoke-Checked git @("-C",$snapshot,"diff","--quiet","HEAD")
Use-CuCompiler
$hdfConfig = Get-ChildItem "$Sdk/hdf" -Recurse -Filter hdf5-config.cmake | Select-Object -First 1
if (!$hdfConfig) { throw 'Missing HDF5 config' }
$flags = '/O2 /DNDEBUG /DNOMINMAX /DH5_USE_110_API /DHDF5_VERSION_LIB_LOWER_BOUNDS=H5F_LIBVER_V18 /DHDF5_VERSION_LIB_UPPER_BOUNDS=H5F_LIBVER_V18 /FIcstdint /FIlimits /FIalgorithm /FIarray /FIstdexcept /FIcmath /utf-8 /bigobj'
$options = @('-S',$snapshot,'-B',$Build) + $Gen + @(
    '-DCMAKE_CONFIGURATION_TYPES=Release',"-DCMAKE_PROJECT_INCLUDE:FILEPATH=$($snapshot.Replace('\','/'))/Support/CuResearch/probe.cmake","-DCMAKE_CXX_FLAGS_RELEASE=$flags",
    "-DCMP_SOURCE_DIR=$Root/src/CMP","-DSIMPLProj_SOURCE_DIR=$Root/src/SIMPL","-DSIMPLViewProj_SOURCE_DIR=$Root/src/SIMPLView",
    "-DDREAM3D_DATA_DIR=$Root/src/DREAM3D_Data","-DCMAKE_PREFIX_PATH=$Qt;$Sdk/hdf;$Sdk/eigen;$Sdk/zlib;$Sdk/haru","-DCMP_HARU_ENABLE_COPY_INSTALL=OFF",
    "-DQt5_DIR=$Qt/lib/cmake/Qt5","-DHDF5_DIR=$($hdfConfig.DirectoryName)","-DHDF5_INSTALL=$Sdk/hdf",
    "-DEIGEN_INSTALL=$Sdk/eigen","-DEigen3_DIR=$Sdk/eigen/share/eigen3/cmake",
    "-DQWT_INCLUDE_DIR=$Root/src/qwt/src","-DQWT_LIBRARY_RELEASE=$Root/b-qwt/lib/qwt.lib",
    '-DCMP_QWT_ENABLE_COPY_INSTALL=OFF','-DCMP_HDF5_ENABLE_COPY=OFF','-DCMP_HDF5_ENABLE_INSTALL=OFF',
    '-DSIMPL_USE_MULTITHREADED_ALGOS=OFF','-DSIMPL_USE_ITK=OFF','-DSIMPL_ENABLE_PYTHON=OFF','-DSIMPL_BUILD_CLI_TOOLS=ON',
    '-DSIMPL_USE_DISCOUNT=OFF','-DSIMPL_USE_QtWebEngine=OFF','-DSIMPL_BUILD_TESTING=OFF','-DSIMPLView_BUILD_DOCUMENTATION=OFF',
    '-DSIMPLView_BUILD_DevHelper=OFF','-DDREAM3D_ENABLE_EMMPM=OFF','-DBUILD_SHARED_LIBS=ON')
foreach ($plugin in $Lock.plugins) { $options += "-DDREAM3D_ENABLE_$plugin=ON" }
# CMP forwards CMAKE_MODULE_PATH into generated try_compile scripts.
$options = @($options | ForEach-Object { $_.Replace('\','/') })
if ($env:GITHUB_ACTIONS -eq 'true') {
    Invoke-Checked cmake $options
    Get-ChildItem $Build -Filter *.vcxproj -Recurse | Where-Object BaseName -in 'DREAM3D','PipelineRunner','SIMPLib','SVWidgetsLib' | ForEach-Object {
        $mode = @(Select-String -Path $_.FullName -Pattern '<RuntimeLibrary>[^<]+' -AllMatches | ForEach-Object { $_.Matches.Value })
        Write-Host "Before CRT $($_.Name) $mode"
    }
}
$options += @("-DCMAKE_CXX_FLAGS_RELEASE=$flags /MD",'-DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreadedDLL')
Invoke-Checked cmake $options
