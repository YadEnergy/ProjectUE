import json
import traceback

import unreal


OUT = r"C:\Users\Yaden\OneDrive\Documents\Unreal Projects\Project346\_CodexTools\enemy_ai_defaults_report.json"

report = {
    "configured": [],
    "already_ok": [],
    "warnings": [],
    "errors": [],
}


def note(kind, text):
    report.setdefault(kind, []).append(text)
    unreal.log("[CodexEnemyAI] {0}: {1}".format(kind, text))


def load_asset(path):
    return unreal.EditorAssetLibrary.load_asset(path)


def load_bp_class(path):
    return unreal.EditorAssetLibrary.load_blueprint_class(path)


def save(path):
    try:
        unreal.EditorAssetLibrary.save_asset(path, only_if_is_dirty=False)
    except Exception as exc:
        note("warnings", "Could not save {0}: {1}".format(path, exc))


def compile_bp(bp, label):
    try:
        unreal.BlueprintEditorLibrary.compile_blueprint(bp)
        note("configured", "Compiled " + label)
    except Exception as exc:
        note("warnings", "Could not compile {0}: {1}".format(label, exc))


def ensure_tag(bp_path, tag_text):
    bp = load_asset(bp_path)
    bp_class = load_bp_class(bp_path)
    if not bp or not bp_class:
        note("errors", "Could not load Blueprint/class for " + bp_path)
        return
    cdo = unreal.get_default_object(bp_class)
    tags = list(cdo.get_editor_property("tags"))
    tag = unreal.Name(tag_text)
    if tag in tags:
        note("already_ok", "{0} already has Actor Tag {1}".format(bp_path, tag_text))
    else:
        cdo.modify()
        tags.append(tag)
        cdo.set_editor_property("tags", tags)
        note("configured", "{0} Actor Tags now includes {1}".format(bp_path, tag_text))
    compile_bp(bp, bp_path)
    save(bp_path)


def ensure_enemy_defaults(enemy_path, ai_path):
    enemy_bp = load_asset(enemy_path)
    enemy_class = load_bp_class(enemy_path)
    ai_class = load_bp_class(ai_path)
    if not enemy_bp or not enemy_class or not ai_class:
        note("errors", "Could not load enemy Blueprint/class or AI class.")
        return

    cdo = unreal.get_default_object(enemy_class)
    cdo.modify()
    cdo.set_editor_property("ai_controller_class", ai_class)
    cdo.set_editor_property("auto_possess_ai", unreal.AutoPossessAI.PLACED_IN_WORLD_OR_SPAWNED)
    note("configured", "BP_EnemyPlaceholder AI Controller Class set to BP_EnemyAIController")
    note("configured", "BP_EnemyPlaceholder Auto Possess AI set to Placed in World or Spawned")
    compile_bp(enemy_bp, enemy_path)
    save(enemy_path)


def graph_pin_type_from_text(text):
    pin = unreal.EdGraphPinType()
    pin.import_text(text)
    return pin


def ensure_variable(bp_path, variable_name, pin_type, instance_editable=False):
    bp = load_asset(bp_path)
    if not bp:
        note("errors", "Could not load Blueprint for variable: " + bp_path)
        return

    added = False
    try:
        added = unreal.BlueprintEditorLibrary.add_member_variable(bp, unreal.Name(variable_name), pin_type)
    except Exception as exc:
        note("warnings", "Add variable {0} raised: {1}".format(variable_name, exc))

    if added:
        note("configured", "{0}: added variable {1}".format(bp_path, variable_name))
    else:
        note("already_ok", "{0}: variable {1} already exists or could not be re-added".format(bp_path, variable_name))

    try:
        unreal.BlueprintEditorLibrary.set_blueprint_variable_instance_editable(bp, unreal.Name(variable_name), instance_editable)
        note("configured", "{0}: {1} Instance Editable = {2}".format(bp_path, variable_name, instance_editable))
    except Exception as exc:
        note("warnings", "Could not set Instance Editable for {0}: {1}".format(variable_name, exc))

    compile_bp(bp, bp_path)
    save(bp_path)


def main():
    enemy_path = "/Game/_Game/Blueprints/Enemy/BP_EnemyPlaceholder"
    ai_path = "/Game/_Game/Blueprints/AI/BP_EnemyAIController"
    player_path = "/Game/FirstPerson/Blueprints/BP_FirstPersonCharacter"

    # EdGraphPinType text is Unreal's native export format. This keeps variable
    # creation in Unreal's editor API, without touching .uasset bytes directly.
    actor_array_type = graph_pin_type_from_text(
        "(PinCategory=\"object\",PinSubCategory=\"\",PinSubCategoryObject=\"/Script/Engine.Actor\",ContainerType=Array,bIsReference=False,bIsConst=False)"
    )
    float_type = graph_pin_type_from_text(
        "(PinCategory=\"real\",PinSubCategory=\"float\",PinSubCategoryObject=None,ContainerType=None,bIsReference=False,bIsConst=False)"
    )

    ensure_variable(enemy_path, "PatrolPoints", actor_array_type, instance_editable=True)
    ensure_variable(enemy_path, "FireRate", float_type, instance_editable=False)
    ensure_variable(enemy_path, "AttackRange", float_type, instance_editable=False)
    ensure_enemy_defaults(enemy_path, ai_path)
    ensure_tag(player_path, "Player")


try:
    main()
except Exception:
    note("errors", traceback.format_exc())
finally:
    with open(OUT, "w", encoding="utf-8") as f:
        json.dump(report, f, indent=2)
    unreal.log("[CodexEnemyAI] Wrote defaults report to " + OUT)
