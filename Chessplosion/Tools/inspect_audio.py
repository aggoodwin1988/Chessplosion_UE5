"""Run with UnrealEditor-Cmd -run=pythonscript -script=<this file>. Read only."""
import unreal
from pathlib import Path

out = Path(unreal.Paths.project_saved_dir()) / "AudioInspection"
out.mkdir(parents=True, exist_ok=True)
for name in ("WBP_SettingsMenu", "WBP_GlobalControls", "WBP_MainMenu", "WBP_AndroidMenuBase"):
    asset = unreal.load_asset("/Game/_Project/UI/Widgets/Menu/" + name)
    task = unreal.AssetExportTask()
    task.object = asset
    task.filename = str(out / (name + ".t3d"))
    task.automated = True
    task.prompt = False
    task.exporter = unreal.ObjectExporterT3D()
    unreal.log("AUDIO_INSPECT export {} {}".format(name, unreal.Exporter.run_asset_export_task(task)))
for name in ("WBP_CompanySplash", "WBP_TitleSplash"):
    task = unreal.AssetExportTask()
    task.object = unreal.load_asset("/Game/_Project/UI/Widgets/Startup/" + name)
    task.filename = str(out / (name + ".t3d"))
    task.automated = True
    task.prompt = False
    task.exporter = unreal.ObjectExporterT3D()
    unreal.Exporter.run_asset_export_task(task)
asset = unreal.load_asset("/Game/_Project/DataAssets/DA_ChessAudio_Runtime")
for prop in ("ui_sounds", "entity_sounds", "music_sounds", "explosion_sounds", "result_sounds"):
    unreal.log("AUDIO_INSPECT {} {}".format(prop, asset.get_editor_property(prop)))
