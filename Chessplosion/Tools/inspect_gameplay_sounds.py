"""Read-only inspection of gameplay sound settings and current saved audio preferences."""
import unreal
from pathlib import Path
import wave
import array
import math

out = Path(unreal.Paths.project_saved_dir()) / "GameplaySoundInspection"
out.mkdir(parents=True, exist_ok=True)

for name in ("click", "misc_sound", "negative_2", "negative", "positive"):
    sound = unreal.load_asset("/Game/_Project/Audio/SFX/UI/" + name)
    values = {}
    for prop in ("duration", "volume", "pitch", "sound_class_object", "virtualization_mode", "num_channels", "sample_rate"):
        try:
            values[prop] = str(sound.get_editor_property(prop))
        except Exception:
            pass
    unreal.log("GAMEPLAY_SOUND {} {}".format(name, values))
    task = unreal.AssetExportTask()
    task.object = sound
    task.filename = str(out / (name + ".wav"))
    task.automated = True
    task.prompt = False
    task.replace_identical = True
    task.exporter = unreal.SoundExporterWAV()
    if unreal.Exporter.run_asset_export_task(task):
        with wave.open(task.filename, "rb") as wav:
            if wav.getsampwidth() == 2:
                samples = array.array("h", wav.readframes(wav.getnframes()))
                peak = max((abs(x) for x in samples), default=0) / 32768
                rms = math.sqrt(sum(x*x for x in samples) / max(len(samples), 1)) / 32768
                unreal.log("GAMEPLAY_SIGNAL {} peak={:.6f} rms={:.6f}".format(name, peak, rms))
save = unreal.GameplayStatics.load_game_from_slot("ChessSettingsSaveSlot", 0)
if save:
    for prop in ("master_volume", "music_volume", "sfx_volume", "ui_volume", "b_is_muted"):
        try:
            unreal.log("GAMEPLAY_PREF {} {}".format(prop, save.get_editor_property(prop)))
        except Exception:
            pass
