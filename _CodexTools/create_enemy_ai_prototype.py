import json
import traceback

import unreal


REPORT_PATH = r"C:\Users\Yaden\OneDrive\Documents\Unreal Projects\Project346\_CodexTools\enemy_ai_automation_report.json"


report = {
    "created": [],
    "already_exists": [],
    "configured": [],
    "warnings": [],
    "errors": [],
    "manual_required": [],
}


def note(kind, value):
    report.setdefault(kind, []).append(value)
    unreal.log("[CodexEnemyAI] {0}: {1}".format(kind, value))


def asset_exists(path):
    return unreal.EditorAssetLibrary.does_asset_exist(path)


def load_asset(path):
    return unreal.EditorAssetLibrary.load_asset(path)


def make_dir(path):
    try:
        if unreal.EditorAssetLibrary.does_directory_exist(path):
            note("already_exists", path)
        else:
            unreal.EditorAssetLibrary.make_directory(path)
            note("created", path)
    except Exception as exc:
        note("errors", "Could not create directory {0}: {1}".format(path, exc))


def save_asset(asset_path):
    try:
        unreal.EditorAssetLibrary.save_asset(asset_path, only_if_is_dirty=False)
    except Exception as exc:
        note("warnings", "Could not save {0}: {1}".format(asset_path, exc))


def get_class(name):
    cls = getattr(unreal, name, None)
    if cls is None:
        note("warnings", "Unreal Python class not found: unreal.{0}".format(name))
    return cls


def create_blueprint(name, package_path, parent_class_name):
    asset_path = package_path + "/" + name
    if asset_exists(asset_path):
        note("already_exists", asset_path)
        return load_asset(asset_path)

    parent_class = get_class(parent_class_name)
    if parent_class is None:
        note("errors", "Cannot create {0}; missing parent class {1}".format(asset_path, parent_class_name))
        return None

    try:
        factory = unreal.BlueprintFactory()
        factory.set_editor_property("parent_class", parent_class)
        asset = unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, package_path, None, factory)
        if asset:
            note("created", asset_path)
            save_asset(asset_path)
            return asset
        note("errors", "Unreal returned no asset for {0}".format(asset_path))
    except Exception as exc:
        note("errors", "Could not create Blueprint {0}: {1}".format(asset_path, exc))
    return None


def create_factory_asset(name, package_path, asset_class_name, factory_class_name):
    asset_path = package_path + "/" + name
    if asset_exists(asset_path):
        note("already_exists", asset_path)
        return load_asset(asset_path)

    asset_class = get_class(asset_class_name)
    factory_class = get_class(factory_class_name)
    if asset_class is None or factory_class is None:
        note("errors", "Cannot create {0}; missing {1} or {2}".format(asset_path, asset_class_name, factory_class_name))
        return None

    try:
        factory = factory_class()
        asset = unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, package_path, asset_class, factory)
        if asset:
            note("created", asset_path)
            save_asset(asset_path)
            return asset
        note("errors", "Unreal returned no asset for {0}".format(asset_path))
    except Exception as exc:
        note("errors", "Could not create asset {0}: {1}".format(asset_path, exc))
    return None


def make_blackboard_key(name, key_class_name, base_class=None):
    entry = unreal.BlackboardEntry()
    entry.set_editor_property("entry_name", unreal.Name(name))
    key_class = get_class(key_class_name)
    if key_class is None:
        raise RuntimeError("Missing key type " + key_class_name)
    key_type = key_class()
    if base_class is not None:
        key_type.set_editor_property("base_class", base_class)
    entry.set_editor_property("key_type", key_type)
    return entry


def configure_blackboard(bb):
    if bb is None:
        return
    try:
        actor_class = get_class("Actor")
        keys = [
            make_blackboard_key("TargetActor", "BlackboardKeyType_Object", actor_class),
            make_blackboard_key("LastKnownLocation", "BlackboardKeyType_Vector"),
            make_blackboard_key("PatrolLocation", "BlackboardKeyType_Vector"),
            make_blackboard_key("PatrolIndex", "BlackboardKeyType_Int"),
            make_blackboard_key("IsInvestigating", "BlackboardKeyType_Bool"),
        ]
        bb.set_editor_property("keys", keys)
        note("configured", "BB_Enemy keys: TargetActor, LastKnownLocation, PatrolLocation, PatrolIndex, IsInvestigating")
        save_asset("/Game/_Game/Blueprints/AI/BB_Enemy")
    except Exception as exc:
        note("errors", "Could not configure BB_Enemy keys: {0}".format(exc))


def configure_behavior_tree(bt, bb):
    if bt is None or bb is None:
        return
    try:
        bt.set_editor_property("blackboard_asset", bb)
        note("configured", "BT_Enemy blackboard_asset set to BB_Enemy")
        save_asset("/Game/_Game/Blueprints/AI/BT_Enemy")
    except Exception as exc:
        note("warnings", "Could not set BT_Enemy blackboard_asset automatically: {0}".format(exc))


def compile_blueprint(bp, label):
    if bp is None:
        return
    try:
        unreal.KismetEditorUtilities.compile_blueprint(bp)
        note("configured", "Compiled {0}".format(label))
    except Exception as exc:
        note("warnings", "Could not compile {0}: {1}".format(label, exc))


def configure_actor_tags(bp, asset_path, tag_name):
    if bp is None:
        return
    try:
        compile_blueprint(bp, asset_path)
        generated_class = bp.get_editor_property("generated_class")
        cdo = unreal.get_default_object(generated_class)
        tags = list(cdo.get_editor_property("tags"))
        tag = unreal.Name(tag_name)
        if tag not in tags:
            tags.append(tag)
            cdo.set_editor_property("tags", tags)
            note("configured", "{0} default Actor Tags includes {1}".format(asset_path, tag_name))
        else:
            note("already_exists", "{0} already has Actor Tag {1}".format(asset_path, tag_name))
        save_asset(asset_path)
    except Exception as exc:
        note("warnings", "Could not set Actor Tag {0} on {1}: {2}".format(tag_name, asset_path, exc))
        note("manual_required", "Add Actor Tag Player to BP_FirstPersonCharacter class defaults.")


def configure_enemy_defaults(enemy_bp, ai_bp):
    if enemy_bp is None or ai_bp is None:
        return
    try:
        compile_blueprint(ai_bp, "BP_EnemyAIController")
        compile_blueprint(enemy_bp, "BP_EnemyPlaceholder")
        ai_class = ai_bp.get_editor_property("generated_class")
        enemy_class = enemy_bp.get_editor_property("generated_class")
        cdo = unreal.get_default_object(enemy_class)
        cdo.set_editor_property("ai_controller_class", ai_class)

        auto_possess_enum = getattr(unreal, "AutoPossessAI", None)
        if auto_possess_enum:
            cdo.set_editor_property("auto_possess_ai", auto_possess_enum.PLACED_IN_WORLD_OR_SPAWNED)
        else:
            note("warnings", "Could not find AutoPossessAI enum for enemy default.")

        note("configured", "BP_EnemyPlaceholder AI Controller Class and Auto Possess AI defaults")
        save_asset("/Game/_Game/Blueprints/Enemy/BP_EnemyPlaceholder")
    except Exception as exc:
        note("warnings", "Could not configure BP_EnemyPlaceholder defaults: {0}".format(exc))
        note("manual_required", "Set BP_EnemyPlaceholder AI Controller Class and Auto Possess AI manually.")


def duplicate_test_map():
    src = "/Game/FirstPerson/Lvl_FirstPerson"
    dst = "/Game/_Game/Maps/M_Test_AI"
    try:
        if asset_exists(dst):
            note("already_exists", dst)
            return
        if not asset_exists(src):
            note("warnings", "Could not duplicate map because source map is missing: " + src)
            note("manual_required", "Create M_Test_AI manually from a new or existing level.")
            return
        ok = unreal.EditorAssetLibrary.duplicate_asset(src, dst)
        if ok:
            note("created", dst)
            save_asset(dst)
        else:
            note("warnings", "Unreal duplicate_asset returned false for M_Test_AI.")
            note("manual_required", "Duplicate Lvl_FirstPerson to Content/_Game/Maps/M_Test_AI manually.")
    except Exception as exc:
        note("warnings", "Could not duplicate test map: {0}".format(exc))
        note("manual_required", "Duplicate Lvl_FirstPerson to Content/_Game/Maps/M_Test_AI manually.")


def main():
    dirs = [
        "/Game/_Game",
        "/Game/_Game/Blueprints",
        "/Game/_Game/Blueprints/Player",
        "/Game/_Game/Blueprints/Enemy",
        "/Game/_Game/Blueprints/AI",
        "/Game/_Game/Blueprints/Weapons",
        "/Game/_Game/Blueprints/Interfaces",
        "/Game/_Game/Maps",
        "/Game/_Game/Materials",
        "/Game/_Game/Widgets",
        "/Game/_Game/Testing",
    ]
    for directory in dirs:
        make_dir(directory)

    enemy_ai = create_blueprint("BP_EnemyAIController", "/Game/_Game/Blueprints/AI", "AIController")
    enemy = create_blueprint("BP_EnemyPlaceholder", "/Game/_Game/Blueprints/Enemy", "Character")
    patrol = create_blueprint("BP_PatrolPoint", "/Game/_Game/Blueprints/AI", "Actor")
    task_next = create_blueprint("BTTask_SetNextPatrolPoint", "/Game/_Game/Blueprints/AI", "BTTask_BlueprintBase")
    task_fire = create_blueprint("BTTask_FireAtTarget", "/Game/_Game/Blueprints/AI", "BTTask_BlueprintBase")
    task_clear = create_blueprint("BTTask_ClearLastKnownLocation", "/Game/_Game/Blueprints/AI", "BTTask_BlueprintBase")

    bb = create_factory_asset("BB_Enemy", "/Game/_Game/Blueprints/AI", "BlackboardData", "BlackboardDataFactory")
    bt = create_factory_asset("BT_Enemy", "/Game/_Game/Blueprints/AI", "BehaviorTree", "BehaviorTreeFactory")

    configure_blackboard(bb)
    configure_behavior_tree(bt, bb)
    configure_enemy_defaults(enemy, enemy_ai)

    first_person = load_asset("/Game/FirstPerson/Blueprints/BP_FirstPersonCharacter")
    if first_person:
        configure_actor_tags(first_person, "/Game/FirstPerson/Blueprints/BP_FirstPersonCharacter", "Player")
    else:
        note("warnings", "BP_FirstPersonCharacter was not found at /Game/FirstPerson/Blueprints/BP_FirstPersonCharacter")
        note("manual_required", "Find the player Blueprint and add Actor Tag Player manually.")

    duplicate_test_map()

    for bp, label in [
        (enemy_ai, "BP_EnemyAIController"),
        (enemy, "BP_EnemyPlaceholder"),
        (patrol, "BP_PatrolPoint"),
        (task_next, "BTTask_SetNextPatrolPoint"),
        (task_fire, "BTTask_FireAtTarget"),
        (task_clear, "BTTask_ClearLastKnownLocation"),
    ]:
        compile_blueprint(bp, label)

    note("manual_required", "Build BP_EnemyAIController Event Graph: On Possess runs BT_Enemy; AI Perception Sight updates TargetActor and LastKnownLocation.")
    note("manual_required", "Build BT_Enemy graph branches: Attack, Investigate, Patrol.")
    note("manual_required", "Build BTTask_SetNextPatrolPoint Receive Execute AI graph.")
    note("manual_required", "Build BTTask_FireAtTarget Receive Execute AI graph.")
    note("manual_required", "Build BTTask_ClearLastKnownLocation Receive Execute AI graph.")
    note("manual_required", "Add PatrolPoints variable and FireAtTarget function to BP_EnemyPlaceholder if automation did not add them.")
    note("manual_required", "Open M_Test_AI and place enemy, patrol points, and NavMeshBoundsVolume.")


try:
    main()
except Exception:
    note("errors", traceback.format_exc())
finally:
    with open(REPORT_PATH, "w", encoding="utf-8") as handle:
        json.dump(report, handle, indent=2)
    unreal.log("[CodexEnemyAI] Wrote report to " + REPORT_PATH)
