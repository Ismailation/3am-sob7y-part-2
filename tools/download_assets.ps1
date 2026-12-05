# Downloads the CC0 assets used by the two rooms.
# Usage: powershell -ExecutionPolicy Bypass -File tools/download_assets.ps1
#
# Models and textures come from Poly Haven (https://polyhaven.com), CC0.
# The player character comes from Kenney "Blocky Characters", CC0.

$ErrorActionPreference = "Stop"

$root      = Split-Path -Parent $PSScriptRoot
$assets    = Join-Path $root "assets"
$modelsDir = Join-Path $assets "models"
$texDir    = Join-Path $assets "textures"

New-Item -ItemType Directory -Force -Path $modelsDir, $texDir | Out-Null

$modelSets = [ordered]@{
    "living_room" = @(
        "sofa_03",
        "CoffeeTable_01",
        "ArmChair_01",
        "Television_01",
        "ClassicConsole_01",
        "wooden_bookshelf_worn",
        "potted_plant_01",
        "wall_clock",
        "side_table_01",
        "vintage_oil_lamp"
    )
    "bedroom" = @(
        "GothicBed_01",
        "drawer_cabinet",
        "metal_office_desk",
        "dining_chair_02",
        "desk_lamp_arm_01",
        "ornate_mirror_01",
        "potted_plant_02",
        "vintage_grandfather_clock_01",
        "ceramic_vase_01",
        "side_table_tall_01"
    )
}

$textures = @(
    "wood_floor",
    "old_wooden_floor_02",
    "white_plaster_rough_01",
    "blue_plaster_wall"
)

function Get-PolyHavenModel([string]$scene, [string]$id) {
    $target = Join-Path (Join-Path $modelsDir $scene) $id
    New-Item -ItemType Directory -Force -Path $target | Out-Null

    $files = Invoke-RestMethod "https://api.polyhaven.com/files/$id"
    $pack  = $files.gltf.("1k")
    if (-not $pack) { throw "No 1k glTF for $id" }

    $mainUrl  = $pack.gltf.url
    $mainName = Split-Path $mainUrl -Leaf
    $mainPath = Join-Path $target $mainName
    if (-not (Test-Path $mainPath)) {
        Write-Host "  $id : $mainName"
        Invoke-WebRequest $mainUrl -OutFile $mainPath -UseBasicParsing
    }

    foreach ($prop in $pack.gltf.include.PSObject.Properties) {
        $rel  = $prop.Name -replace '/', [IO.Path]::DirectorySeparatorChar
        $dest = Join-Path $target $rel
        New-Item -ItemType Directory -Force -Path (Split-Path $dest) | Out-Null
        if (-not (Test-Path $dest)) {
            Write-Host "  $id : $($prop.Name)"
            Invoke-WebRequest $prop.Value.url -OutFile $dest -UseBasicParsing
        }
    }
}

function Get-PolyHavenTexture([string]$id) {
    $files = Invoke-RestMethod "https://api.polyhaven.com/files/$id"
    $url   = $files.Diffuse.("1k").jpg.url
    $dest  = Join-Path $texDir ("{0}_diff_1k.jpg" -f $id)
    if (-not (Test-Path $dest)) {
        Write-Host "texture : $id"
        Invoke-WebRequest $url -OutFile $dest -UseBasicParsing
    }
}

Write-Host "Downloading room models..."
foreach ($scene in $modelSets.Keys) {
    Write-Host "Scene: $scene"
    foreach ($id in $modelSets[$scene]) {
        Get-PolyHavenModel $scene $id
    }
}

Write-Host "Downloading floor/wall textures..."
foreach ($id in $textures) {
    Get-PolyHavenTexture $id
}

# Player model (Kenney Blocky Characters, CC0).
$playerDir = Join-Path $modelsDir "player"
New-Item -ItemType Directory -Force -Path $playerDir | Out-Null
if (-not (Test-Path (Join-Path $playerDir "character-a.obj"))) {
    Write-Host "Downloading player model..."
    $headers = @{
        "Referer"    = "https://kenney.nl/assets/blocky-characters"
        "User-Agent" = "Mozilla/5.0 (Windows NT 10.0; Win64; x64)"
        "Accept"     = "application/json, text/plain, */*"
    }
    $link = Invoke-RestMethod "https://kenney.nl/download-link/6173736574732f626c6f636b792d63686172616374657273" -Headers $headers
    $zip  = Join-Path $env:TEMP "kenney_blocky_characters.zip"
    Invoke-WebRequest $link.url -Headers $headers -OutFile $zip -UseBasicParsing
    $tmp = Join-Path $env:TEMP "kenney_blocky_characters"
    Expand-Archive $zip -DestinationPath $tmp -Force

    $src = Join-Path $tmp "Models\OBJ format"
    Copy-Item (Join-Path $src "character-a.obj") $playerDir -Force
    Copy-Item (Join-Path $src "character-a.mtl") $playerDir -Force
    New-Item -ItemType Directory -Force -Path (Join-Path $playerDir "Textures") | Out-Null
    Copy-Item (Join-Path $src "Textures\texture-a.png") (Join-Path $playerDir "Textures") -Force
}

$credits = @"
ASSET CREDITS
=============

3D models and floor/wall textures:
  Poly Haven - https://polyhaven.com - CC0 (public domain)
  Living room models: sofa_03, CoffeeTable_01, ArmChair_01, Television_01,
    ClassicConsole_01, wooden_bookshelf_worn, potted_plant_01, wall_clock,
    side_table_01, vintage_oil_lamp
  Bedroom models: GothicBed_01, drawer_cabinet, metal_office_desk,
    dining_chair_02, desk_lamp_arm_01, ornate_mirror_01, potted_plant_02,
    vintage_grandfather_clock_01, ceramic_vase_01, side_table_tall_01
  Textures: wood_floor, old_wooden_floor_02, white_plaster_rough_01,
    blue_plaster_wall

Player model:
  Kenney "Blocky Characters" - https://kenney.nl/assets/blocky-characters - CC0
  character-a.obj / character-a.mtl / texture-a.png

All assets are CC0. No attribution is required, but it is included here
as good practice.
"@
Set-Content -Path (Join-Path $assets "ASSET_CREDITS.txt") -Value $credits -Encoding UTF8

Write-Host "Done. Assets are in $assets"
