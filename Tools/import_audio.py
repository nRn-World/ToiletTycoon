import unreal, os

SRC = r"D:/APPS By nRn World/Games/ToiletTycoonUE/ThirdParty/audio_out"
tasks = []
for f in sorted(os.listdir(SRC)):
    if not f.endswith(".wav"):
        continue
    t = unreal.AssetImportTask()
    t.filename = os.path.join(SRC, f)
    t.destination_path = "/Game/Audio"
    t.automated = True
    t.save = True
    t.replace_existing = True
    tasks.append(t)
unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)

music = unreal.load_asset("/Game/Audio/music_lofi")
if music:
    music.set_editor_property("looping", True)
    unreal.EditorAssetLibrary.save_loaded_asset(music)
unreal.log("IMPORTED_AUDIO %d" % len(tasks))
