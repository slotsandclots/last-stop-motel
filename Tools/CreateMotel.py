"""One-time Unreal editor setup. Never overwrite an existing level or Blueprint."""
import unreal as ue

assets = ue.EditorAssetLibrary
tools = ue.AssetToolsHelpers.get_asset_tools()
levels = ue.get_editor_subsystem(ue.LevelEditorSubsystem)
actors = ue.get_editor_subsystem(ue.EditorActorSubsystem)
level = "/Game/Maps/OpeningShift"


def blueprint(name, parent):
    path = "/Game/Blueprints/" + name
    if not assets.does_asset_exist(path):
        factory = ue.BlueprintFactory()
        factory.set_editor_property("parent_class", parent)
        bp = tools.create_asset(name, "/Game/Blueprints", ue.Blueprint, factory)
        ue.BlueprintEditorLibrary.compile_blueprint(bp)
        assert assets.save_loaded_asset(bp, False)
    return assets.load_blueprint_class(path)


site = blueprint("BP_RoadsideMotel", ue.MotelSite)
player = blueprint("BP_Caretaker", ue.Caretaker)
mode = blueprint("BP_OpeningShift", ue.MotelMode)
defaults = ue.get_default_object(mode)
defaults.set_editor_property("default_pawn_class", player)
assert assets.save_asset("/Game/Blueprints/BP_OpeningShift", False)

if not assets.does_asset_exist(level):
    assert levels.new_level(level)
    motel = actors.spawn_actor_from_class(site, ue.Vector(0, 0, 0))
    motel.set_actor_label("Last Stop Motel")
    start = actors.spawn_actor_from_class(ue.PlayerStart, ue.Vector(-1110, -195, 100),
                                          ue.Rotator(yaw=14))
    start.set_actor_label("Arrival")
    assert levels.save_current_level()
    ue.log("MOTEL LEVEL CREATED")

