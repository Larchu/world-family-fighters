# World Family Fighters - Unreal setup (headless, idempotent)
# Imports fighter/arena GLBs + WAV sounds, builds /Game/Maps/Arena with
# arena actors, neon lights, camera and the two FighterActors.
# Run AFTER the C++ module is compiled:
#   UnrealEditor-Cmd WorldFamilyFighters.uproject -run=pythonscript
#     -script=Scripts\setup_project.py -unattended -nopause -nosplash
# Source assets: C:\Users\Lars\world-family-fighters-blender\export\
#                C:\Users\Lars\world-family-fighters-blender\sounds\
import glob
import os

import unreal

EXPORT_DIR = r"C:\Users\Lars\world-family-fighters-blender\export"
SOUND_DIR = r"C:\Users\Lars\world-family-fighters-blender\sounds"
MAP_PATH = "/Game/Maps/Arena"

les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
tools = unreal.AssetToolsHelpers.get_asset_tools()


def log(msg):
    unreal.log("[WFF] " + msg)


def import_file(path, dest_path, dest_name=None):
    task = unreal.AssetImportTask()
    task.filename = path
    task.destination_path = dest_path
    if dest_name:
        task.destination_name = dest_name
    task.automated = True
    task.replace_existing = True
    task.save = True
    tools.import_asset_tasks([task])
    log("IMPORT %s -> %s" % (os.path.basename(path), task.imported_object_paths))
    return task.imported_object_paths


# ---------------------------------------------------------------- imports
for name in ("chema", "larry", "larry_pink"):
    import_file(os.path.join(EXPORT_DIR, name + ".glb"),
                "/Game/Fighters/" + name, name)
arena_paths = import_file(os.path.join(EXPORT_DIR, "arena.glb"),
                          "/Game/Arena", "arena")
for wav in sorted(glob.glob(os.path.join(SOUND_DIR, "*.wav"))):
    paths = import_file(wav, "/Game/Sounds")
    for p in paths:  # crowd loop
        asset = unreal.load_asset(p)
        if asset and asset.get_name() == "crowd":
            try:
                asset.set_editor_property("looping", True)
                unreal.EditorAssetLibrary.save_loaded_asset(asset)
                log("crowd looping enabled")
            except Exception as exc:
                unreal.log_warning("[WFF] crowd looping: " + str(exc))

# orientation diagnosis: bounds of a few joint meshes
for probe in ("/Game/Fighters/chema/chema/StaticMeshes/footL.footL",
              "/Game/Fighters/chema/StaticMeshes/footL.footL",
              "/Game/Fighters/chema/chema/StaticMeshes/torso.torso"):
    asset = unreal.load_asset(probe)
    if isinstance(asset, unreal.StaticMesh):
        b = asset.get_bounds()
        log("BOUNDS %s origin=%s extent=%s" % (probe, b.origin, b.box_extent))

# ---------------------------------------------------------------- level
if unreal.EditorAssetLibrary.does_asset_exist(MAP_PATH):
    les.load_level(MAP_PATH)
    for actor in list(eas.get_all_level_actors()):
        eas.destroy_actor(actor)
    log("level cleared: " + MAP_PATH)
else:
    les.new_level(MAP_PATH)
    log("level created: " + MAP_PATH)

# arena parts: geometry is baked in actor space with mapping
# UE = (BlenderX, -BlenderY, BlenderZ) (verified from mesh bounds:
# bar origin x=664,y=-160). Back wall sits at UE -Y, so yaw 180 puts it
# at +Y behind the ring, fight axis stays X, camera side is -Y.
arena_meshes = []
for p in arena_paths:
    asset = unreal.load_asset(p)
    if isinstance(asset, unreal.StaticMesh):
        arena_meshes.append(asset)
if not arena_meshes:  # fallback: scan the folder
    for p in unreal.EditorAssetLibrary.list_assets("/Game/Arena", True):
        asset = unreal.load_asset(p)
        if isinstance(asset, unreal.StaticMesh):
            arena_meshes.append(asset)
for mesh in arena_meshes:
    actor = eas.spawn_actor_from_class(
        unreal.StaticMeshActor, unreal.Vector(0, 0, 0),
        unreal.Rotator(0, 0, 180))
    actor.set_actor_label("Arena_" + mesh.get_name())
    for comp in actor.get_components_by_class(unreal.ActorComponent):
        if comp.get_class().get_name() == "StaticMeshComponent":
            comp.set_static_mesh(mesh)
            comp.set_editor_property("cast_shadow", False)
            comp.set_editor_property("mobility", unreal.ComponentMobility.STATIC)
    b = mesh.get_bounds()
    log("ARENA part %s origin=%s extent=%s" % (mesh.get_name(), b.origin, b.box_extent))

# ---------------------------------------------------------------- lights
def spawn(cls, loc, rot, label):
    actor = eas.spawn_actor_from_class(cls, loc, rot)
    actor.set_actor_label(label)
    return actor


def set_light(actor, color, intensity, radius=None):
    for comp in actor.get_components_by_class(unreal.ActorComponent):
        name = comp.get_class().get_name()
        if "LightComponent" in name:
            comp.set_editor_property("light_color", color)
            comp.set_editor_property("intensity", intensity)
            comp.set_editor_property("cast_shadows", False)
            if radius and hasattr(comp, "set_editor_property"):
                try:
                    comp.set_editor_property("attenuation_radius", radius)
                except Exception:
                    pass


# key spot on the ring
spot = spawn(unreal.SpotLight, unreal.Vector(0, -120, 560),
             unreal.Rotator(-62, 90, 0), "Light_RingSpot")
set_light(spot, unreal.Color(255, 240, 220, 255), 90000.0, 1400.0)
for comp in spot.get_components_by_class(unreal.ActorComponent):
    if comp.get_class().get_name() == "SpotLightComponent":
        comp.set_editor_property("inner_cone_angle", 32.0)
        comp.set_editor_property("outer_cone_angle", 52.0)
        comp.set_editor_property("cast_shadows", True)
# neon accents
set_light(spawn(unreal.PointLight, unreal.Vector(-520, 330, 330),
                unreal.Rotator(0, 0, 0), "Light_NeonMagenta"),
          unreal.Color(232, 62, 155, 255), 26000.0, 1100.0)
set_light(spawn(unreal.PointLight, unreal.Vector(520, 330, 330),
                unreal.Rotator(0, 0, 0), "Light_NeonCyan"),
          unreal.Color(25, 211, 218, 255), 26000.0, 1100.0)
set_light(spawn(unreal.PointLight, unreal.Vector(0, 420, 380),
                unreal.Rotator(0, 0, 0), "Light_LogoGlow"),
          unreal.Color(255, 190, 220, 255), 18000.0, 1000.0)
set_light(spawn(unreal.PointLight, unreal.Vector(0, -420, 300),
                unreal.Rotator(0, 0, 0), "Light_CameraFill"),
          unreal.Color(200, 215, 255, 255), 9000.0, 1300.0)
# disco colour points
for i, (x, col) in enumerate(((-260, unreal.Color(245, 197, 24, 255)),
                              (260, unreal.Color(63, 174, 74, 255)))):
    set_light(spawn(unreal.PointLight, unreal.Vector(x, 40, 430),
                    unreal.Rotator(0, 0, 0), "Light_Disco%d" % i),
              col, 12000.0, 900.0)

sky = spawn(unreal.SkyLight, unreal.Vector(0, 0, 400),
            unreal.Rotator(0, 0, 0), "Light_SkyAmbient")
set_light(sky, unreal.Color(90, 100, 140, 255), 0.55)

ppv = spawn(unreal.PostProcessVolume, unreal.Vector(0, 0, 150),
            unreal.Rotator(0, 0, 0), "PostProcess")
try:
    ppv.set_editor_property("unbound", True)
    settings = ppv.get_editor_property("settings")
    settings.set_editor_property("override_auto_exposure_method", True)
    settings.set_editor_property("auto_exposure_method",
                                 unreal.AutoExposureMethod.AEM_MANUAL)
    settings.set_editor_property("override_auto_exposure_bias", True)
    settings.set_editor_property("auto_exposure_bias", 0.4)
    settings.set_editor_property("override_bloom_intensity", True)
    settings.set_editor_property("bloom_intensity", 0.85)
    ppv.set_editor_property("settings", settings)
except Exception as exc:
    unreal.log_warning("[WFF] postprocess: " + str(exc))

# ---------------------------------------------------------------- actors
spawn(unreal.PlayerStart, unreal.Vector(0, -650, 160),
      unreal.Rotator(0, 90, 0), "PlayerStart")
cam = spawn(unreal.CameraActor, unreal.Vector(0, -720, 235),
            unreal.Rotator(-8, 90, 0), "Camera_Preview")
try:
    cam.get_cine_camera_component().set_editor_property("field_of_view", 46.0)
except Exception:
    pass

fighter_cls = unreal.load_class(None, "/Script/WorldFamilyFighters.FighterActor")
if fighter_cls is None:
    unreal.log_error("[WFF] FighterActor class missing - compile C++ first!")
else:
    defs = [("chema", 0, 1.72, 1.20, -185.0, -90.0),
            ("larry", 1, 1.78, 0.94, 185.0, 90.0)]
    for char_id, index, height, build, x, yaw in defs:
        actor = eas.spawn_actor_from_class(
            fighter_cls, unreal.Vector(x, 0, 12), unreal.Rotator(0, yaw, 0))
        actor.set_actor_label("Fighter_%s" % char_id)
        actor.set_editor_property("character_id", char_id)
        actor.set_editor_property("player_index", index)
        actor.set_editor_property("height_m", height)
        actor.set_editor_property("build_scale", build)
        log("FIGHTER placed %s index=%d" % (char_id, index))

# game mode override on the level as well (DefaultEngine.ini also sets it)
try:
    world = unreal.get_editor_subsystem(
        unreal.UnrealEditorSubsystem).get_editor_world()
    settings = world.get_world_settings()
    gm_cls = unreal.load_class(None, "/Script/WorldFamilyFighters.WFFGameMode")
    if gm_cls:
        settings.set_editor_property("default_game_mode", gm_cls)
        log("level game mode set")
except Exception as exc:
    unreal.log_warning("[WFF] game mode override: " + str(exc))

les.save_current_level()
unreal.EditorLoadingAndSavingUtils.save_dirty_packages(True, True)
log("SETUP FERTIG")
