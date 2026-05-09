Write-Host "=== Chess-Plosion Unreal Folder Setup ==="

# ---------------------------------------------------
# CONTENT
# ---------------------------------------------------

$ContentFolders = @(
    "Content/_Project",

    "Content/_Project/Blueprints",
    "Content/_Project/Blueprints/Core",
    "Content/_Project/Blueprints/Board",
    "Content/_Project/Blueprints/Pieces",
    "Content/_Project/Blueprints/UI",
    "Content/_Project/Blueprints/Audio",
    "Content/_Project/Blueprints/VFX",
    "Content/_Project/Blueprints/Input",
    "Content/_Project/Blueprints/Save",

    "Content/_Project/Art",
    "Content/_Project/Art/Sprites",
    "Content/_Project/Art/Pieces",
    "Content/_Project/Art/Board",
    "Content/_Project/Art/UI",
    "Content/_Project/Art/Palettes",
    "Content/_Project/Art/References",

    "Content/_Project/Audio",
    "Content/_Project/Audio/Music",
    "Content/_Project/Audio/SFX",

    "Content/_Project/VFX",
    "Content/_Project/VFX/Explosions",
    "Content/_Project/VFX/Highlights",
    "Content/_Project/VFX/Captures",

    "Content/_Project/Maps",
    "Content/_Project/Maps/Test",
    "Content/_Project/Maps/Prototype",
    "Content/_Project/Maps/Main",

    "Content/_Project/Data",
    "Content/_Project/Data/MatchConfig",
    "Content/_Project/Data/Pieces",
    "Content/_Project/Data/BoardLayouts",
    "Content/_Project/Data/Rules",

    "Content/_Project/UI",
    "Content/_Project/UI/Widgets",
    "Content/_Project/UI/HUD",
    "Content/_Project/UI/Menus",
    "Content/_Project/UI/Promotion",
    "Content/_Project/UI/EndGame",

    "Content/_Project/Materials",
    "Content/_Project/Materials/Board",
    "Content/_Project/Materials/Pieces",
    "Content/_Project/Materials/UI",
    "Content/_Project/Materials/VFX",

    "Content/_Project/Input",
    "Content/_Project/Input/Actions",
    "Content/_Project/Input/MappingContexts",

    "Content/_Project/Developer",
    "Content/_Project/Developer/Blockouts",
    "Content/_Project/Developer/TestAssets"
)

# ---------------------------------------------------
# SOURCE
# ---------------------------------------------------

$SourceFolders = @(
    "Source/Chessplosion/Public/Core",
    "Source/Chessplosion/Public/Board",
    "Source/Chessplosion/Public/Pieces",
    "Source/Chessplosion/Public/Rules",
    "Source/Chessplosion/Public/UI",
    "Source/Chessplosion/Public/Audio",
    "Source/Chessplosion/Public/VFX",
    "Source/Chessplosion/Public/Input",
    "Source/Chessplosion/Public/Multiplayer",
    "Source/Chessplosion/Public/Mobile",

    "Source/Chessplosion/Private/Core",
    "Source/Chessplosion/Private/Board",
    "Source/Chessplosion/Private/Pieces",
    "Source/Chessplosion/Private/Rules",
    "Source/Chessplosion/Private/UI",
    "Source/Chessplosion/Private/Audio",
    "Source/Chessplosion/Private/VFX",
    "Source/Chessplosion/Private/Input",
    "Source/Chessplosion/Private/Multiplayer",
    "Source/Chessplosion/Private/Mobile"
)

# ---------------------------------------------------
# CREATE FOLDERS
# ---------------------------------------------------

foreach ($Folder in $ContentFolders)
{
    New-Item -ItemType Directory -Path $Folder -Force | Out-Null
}

foreach ($Folder in $SourceFolders)
{
    New-Item -ItemType Directory -Path $Folder -Force | Out-Null
}

Write-Host ""
Write-Host "Folder setup complete."
Write-Host ""
Write-Host "You should now regenerate Visual Studio project files."