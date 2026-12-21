# Compila (si hace falta) y arranca servidor + grua + lacado, sin argumentos, para que las dos
# pantallas se conecten al mismo servidor. Lo lanza iniciar_todo.bat.
#
# Busca Qt solo: variable AGV_QT o QTDIR, o la version mas nueva de "<unidad>:\Qt\<version>\mingw_64".
# Si el proyecto no tiene carpeta de compilacion de Qt Creator para este Qt, crea una propia en
# "<proyecto>\build\script-mingw".
#
#   -SinCompilar    No compila, solo arranca lo ya compilado
#   -SoloComprobar  Solo muestra lo que encuentra. No cierra, compila ni arranca nada
#   -Qt <carpeta>   Carpeta de Qt a usar, por ejemplo C:\Qt\6.11.2\mingw_64
param(
    [switch]$SinCompilar,
    [switch]$SoloComprobar,
    [string]$Qt
)

$ErrorActionPreference = 'Stop'
$raiz = $PSScriptRoot
$proyectos = @(
    @{ Nombre = 'servidor';                 Exe = 'servidorAGV.exe' },
    @{ Nombre = 'Pantallas_AGV_zona_grua';  Exe = 'appPantallas_AGV_zona_grua.exe' },
    @{ Nombre = 'Pantallas_AGV_zona_lacado'; Exe = 'appPantallas_AGV_zona_lacado.exe' }
)
$minimoQt = [version]'6.10'

function Falla($texto) {
    Write-Host ''
    Write-Host "ERROR: $texto" -ForegroundColor Red
    exit 1
}

function Normaliza($ruta) {
    if (-not $ruta) { return '' }
    return ($ruta -replace '/', '\').TrimEnd('\').ToLowerInvariant()
}

# ---------- Qt ----------

function EsQtValido($carpeta) {
    return $carpeta -and (Test-Path (Join-Path $carpeta 'bin\Qt6Core.dll')) -and
           (Test-Path (Join-Path $carpeta 'lib\cmake\Qt6'))
}

function BuscaQt {
    if ($Qt) {   # Si se pide una carpeta concreta, no se cambia por otra
        if (EsQtValido $Qt) { return (Resolve-Path $Qt).Path }
        Falla "La carpeta de Qt indicada no es valida: $Qt (debe contener bin\Qt6Core.dll y lib\cmake\Qt6)."
    }
    foreach ($candidato in @($env:AGV_QT, $env:QTDIR)) {
        if ($candidato -and (EsQtValido $candidato)) { return (Resolve-Path $candidato).Path }
    }
    $mejor = $null
    $mejorVersion = $null
    foreach ($unidad in (Get-PSDrive -PSProvider FileSystem)) {
        $qtRaiz = Join-Path $unidad.Root 'Qt'
        if (-not (Test-Path $qtRaiz)) { continue }
        foreach ($carpeta in (Get-ChildItem $qtRaiz -Directory -ErrorAction SilentlyContinue)) {
            $version = $null
            if (-not [version]::TryParse($carpeta.Name, [ref]$version)) { continue }
            if ($version -lt $minimoQt) { continue }
            $kit = Join-Path $carpeta.FullName 'mingw_64'
            if ((EsQtValido $kit) -and ((-not $mejorVersion) -or ($version -gt $mejorVersion))) {
                $mejor = $kit
                $mejorVersion = $version
            }
        }
    }
    return $mejor
}

$qtDir = BuscaQt
if (-not $qtDir) {
    Falla ("No encuentro Qt 6.10 o mas nuevo para MinGW 64 bits.`n" +
           "  Instalalo con el instalador de Qt (componente 'MinGW 64-bit'), o indica la carpeta:`n" +
           "    iniciar_todo.bat -Qt C:\Qt\6.11.2\mingw_64`n" +
           "  o define la variable de entorno AGV_QT con esa carpeta.")
}
$qtRaiz = Split-Path (Split-Path $qtDir)   # ...\Qt

# ---------- Compilador y CMake ----------

function BuscaHerramienta($patronCarpeta, $exe) {
    $carpetaTools = Join-Path $qtRaiz 'Tools'
    if (Test-Path $carpetaTools) {
        $encontrada = Get-ChildItem $carpetaTools -Directory -Filter $patronCarpeta -ErrorAction SilentlyContinue |
            Sort-Object Name -Descending |
            ForEach-Object { Join-Path $_.FullName "bin\$exe" } |
            Where-Object { Test-Path $_ } | Select-Object -First 1
        if ($encontrada) { return $encontrada }
    }
    $enPath = Get-Command $exe -ErrorAction SilentlyContinue | Select-Object -First 1
    if ($enPath) { return $enPath.Source }
    return $null
}

$make = BuscaHerramienta 'mingw*_64' 'mingw32-make.exe'
$gxx = BuscaHerramienta 'mingw*_64' 'g++.exe'
$cmake = BuscaHerramienta 'CMake*' 'cmake.exe'
if (-not $SinCompilar) {
    if (-not $make -or -not $gxx) { Falla "No encuentro el compilador MinGW (mingw32-make y g++). Instala 'MinGW 64-bit' en Tools del instalador de Qt." }
    if (-not $cmake) { Falla 'No encuentro CMake. Instala CMake desde el instalador de Qt o desde cmake.org.' }
}

# ---------- Carpeta de compilacion de cada proyecto ----------

function LeeCache($cache, $clave) {
    $linea = Select-String -Path $cache -Pattern "^$clave(:[A-Z]+)?=" -ErrorAction SilentlyContinue | Select-Object -First 1
    if ($linea) { return ($linea.Line -split '=', 2)[1] }
    return $null
}

# Una carpeta de Qt Creator sirve si es de este proyecto, de este Qt y con makefiles de MinGW
function CarpetaSirve($carpeta, $proyecto) {
    $cache = Join-Path $carpeta 'CMakeCache.txt'
    if (-not (Test-Path $cache)) { return $false }
    if ((Normaliza (LeeCache $cache 'CMAKE_HOME_DIRECTORY')) -ne (Normaliza $proyecto)) { return $false }
    if ((LeeCache $cache 'CMAKE_GENERATOR') -ne 'MinGW Makefiles') { return $false }
    $qt6 = Normaliza (LeeCache $cache 'Qt6_DIR')
    return $qt6.StartsWith((Normaliza $qtDir))
}

function ElegirCarpetaBuild($proyecto) {
    $builds = Join-Path $proyecto 'build'
    if (Test-Path $builds) {
        $creator = Get-ChildItem $builds -Directory -Filter 'Desktop_Qt_*' -ErrorAction SilentlyContinue |
            Where-Object { CarpetaSirve $_.FullName $proyecto } |
            Sort-Object LastWriteTime -Descending | Select-Object -First 1
        if ($creator) { return $creator.FullName }
    }
    return (Join-Path $builds 'script-mingw')
}

$carpetas = @{}
foreach ($p in $proyectos) {
    $proyecto = Join-Path $raiz $p.Nombre
    if (-not (Test-Path (Join-Path $proyecto 'CMakeLists.txt'))) {
        Falla "No encuentro la carpeta del proyecto: $proyecto"
    }
    $carpetas[$p.Nombre] = ElegirCarpetaBuild $proyecto
}

Write-Host "Qt:        $qtDir"
Write-Host "MinGW:     $(if ($make) { Split-Path $make } else { '(no hace falta)' })"
Write-Host "CMake:     $(if ($cmake) { $cmake } else { '(no hace falta)' })"
foreach ($p in $proyectos) { Write-Host ("{0,-27}{1}" -f ($p.Nombre + ':'), $carpetas[$p.Nombre]) }
if ($SoloComprobar) { exit 0 }

# Los programas necesitan las DLL de Qt y de MinGW en el PATH
$extra = @((Join-Path $qtDir 'bin'))
if ($make) { $extra += (Split-Path $make) }
if ($cmake) { $extra += (Split-Path $cmake) }
$env:PATH = ($extra -join ';') + ';' + $env:PATH
$env:QT_PLUGIN_PATH = Join-Path $qtDir 'plugins'
$env:QML_IMPORT_PATH = Join-Path $qtDir 'qml'
$env:QML2_IMPORT_PATH = $env:QML_IMPORT_PATH

# ---------- Cerrar lo anterior ----------

Write-Host ''
Write-Host 'Cerrando programas anteriores...'
Get-Process -Name servidorAGV, appPantallas_AGV_zona_grua, appPantallas_AGV_zona_lacado -ErrorAction SilentlyContinue |
    Stop-Process -Force
Start-Sleep -Milliseconds 500

# ---------- Compilar ----------

if (-not $SinCompilar) {
    foreach ($p in $proyectos) {
        $proyecto = Join-Path $raiz $p.Nombre
        $carpeta = $carpetas[$p.Nombre]
        if (-not (Test-Path (Join-Path $carpeta 'CMakeCache.txt'))) {
            Write-Host "Configurando $($p.Nombre) (la primera vez tarda varios minutos al compilar)..."
            & $cmake -S $proyecto -B $carpeta -G 'MinGW Makefiles' "-DCMAKE_PREFIX_PATH=$($qtDir -replace '\\','/')" `
                '-DCMAKE_BUILD_TYPE=Release' "-DCMAKE_MAKE_PROGRAM=$($make -replace '\\','/')" `
                "-DCMAKE_CXX_COMPILER=$($gxx -replace '\\','/')"
            if ($LASTEXITCODE -ne 0) { Falla "No se pudo configurar $($p.Nombre)." }
        }
        Write-Host "Compilando $($p.Nombre)..."
        & $cmake --build $carpeta -j $env:NUMBER_OF_PROCESSORS
        if ($LASTEXITCODE -ne 0) { Falla "Error al compilar $($p.Nombre). No se arranca nada." }
    }
}

# ---------- Arrancar ----------

foreach ($p in $proyectos) {
    $exe = Join-Path $carpetas[$p.Nombre] $p.Exe
    if (-not (Test-Path $exe)) { Falla "No existe $exe. Ejecuta de nuevo sin 'sin-compilar'." }
}

Write-Host 'Arrancando servidor...'
Start-Process (Join-Path $carpetas['servidor'] 'servidorAGV.exe')
Start-Sleep -Seconds 3
Write-Host 'Arrancando pantalla de grua...'
Start-Process (Join-Path $carpetas['Pantallas_AGV_zona_grua'] 'appPantallas_AGV_zona_grua.exe')
Write-Host 'Arrancando pantalla de lacado...'
Start-Process (Join-Path $carpetas['Pantallas_AGV_zona_lacado'] 'appPantallas_AGV_zona_lacado.exe')
Start-Sleep -Seconds 4

$conexiones = @(Get-NetTCPConnection -RemotePort 4850 -State Established -ErrorAction SilentlyContinue).Count
Write-Host ''
if ($conexiones -ge 2) {
    Write-Host "Pantallas conectadas al servidor: $conexiones (correcto)." -ForegroundColor Green
} else {
    Write-Host "Pantallas conectadas al servidor: $conexiones. Deberian ser 2: espera unos segundos o revisa las ventanas." -ForegroundColor Yellow
}
