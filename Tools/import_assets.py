import unreal, os

ROOT = r"D:/APPS By nRn World/Games/ToiletTycoonUE/ThirdParty"
FURN = ["toilet", "toiletSquare", "doorway", "doorwayOpen", "pottedPlant", "plantSmall1", "plantSmall2",
        "plantSmall3", "bathroomSink", "bathroomSinkSquare", "bathroomMirror", "trashcan", "rugDoormat",
        "lampRoundFloor", "lampSquareCeiling", "wall", "wallDoorway", "floorFull", "bathroomCabinet", "benchCushion"]
CHARS = ["character-" + c for c in "abcdefghijklmnopqr"]

def make_task(src, dest):
    t = unreal.AssetImportTask()
    t.filename = src
    t.destination_path = dest
    t.automated = True
    t.save = True
    t.replace_existing = True
    ui = unreal.FbxImportUI()
    ui.import_mesh = True
    ui.import_textures = True
    ui.import_materials = True
    ui.import_as_skeletal = False
    ui.mesh_type_to_import = unreal.FBXImportType.FBXIT_STATIC_MESH
    ui.static_mesh_import_data.combine_meshes = True
    t.options = ui
    return t

tasks = []
for n in FURN:
    p = f"{ROOT}/furniture/Models/FBX format/{n}.fbx"
    if os.path.exists(p):
        tasks.append(make_task(p, "/Game/Models/Furniture"))
    else:
        unreal.log_warning("missing " + p)
for n in CHARS:
    p = f"{ROOT}/characters/Models/FBX format/{n}.fbx"
    if os.path.exists(p):
        tasks.append(make_task(p, "/Game/Models/Characters"))

unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
unreal.log("IMPORTED %d tasks" % len(tasks))
