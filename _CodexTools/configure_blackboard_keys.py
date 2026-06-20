import json
import traceback

import unreal

OUT = r"C:\Users\Yaden\OneDrive\Documents\Unreal Projects\Project346\_CodexTools\blackboard_key_config_report.json"

report = {"configured": [], "warnings": [], "errors": [], "variables": {}}


def note(kind, text):
    report.setdefault(kind, []).append(text)
    unreal.log("[CodexEnemyAI] {0}: {1}".format(kind, text))


def load_key_class(class_name):
    path = "/Script/AIModule." + class_name
    cls = unreal.load_class(None, path)
    if not cls:
        note("errors", "Could not load " + path)
    return cls


def new_key_type(class_name, outer, base_class=None):
    cls = load_key_class(class_name)
    if not cls:
        return None
    obj = unreal.new_object(cls, outer=outer)
    if base_class is not None:
        try:
            obj.set_editor_property("base_class", base_class)
        except Exception as exc:
            note("warnings", "Could not set base_class on {0}: {1}".format(class_name, exc))
    return obj


def make_entry(name, key_type):
    entry = unreal.BlackboardEntry()
    entry.set_editor_property("entry_name", unreal.Name(name))
    entry.set_editor_property("key_type", key_type)
    return entry


def configure_blackboard():
    path = "/Game/_Game/Blueprints/AI/BB_Enemy"
    bb = unreal.EditorAssetLibrary.load_asset(path)
    if not bb:
        note("errors", "Could not load " + path)
        return

    actor_cls = unreal.Actor.static_class()
    wanted = [
        ("TargetActor", "BlackboardKeyType_Object", actor_cls),
        ("LastKnownLocation", "BlackboardKeyType_Vector", None),
        ("PatrolLocation", "BlackboardKeyType_Vector", None),
        ("PatrolIndex", "BlackboardKeyType_Int", None),
        ("IsInvestigating", "BlackboardKeyType_Bool", None),
    ]

    existing = []
    try:
        existing = list(bb.get_editor_property("keys"))
    except Exception as exc:
        note("warnings", "Could not read existing blackboard keys: " + str(exc))

    by_name = {}
    for entry in existing:
        try:
            by_name[str(entry.get_editor_property("entry_name"))] = entry
        except Exception:
            pass

    changed = False
    for name, class_name, base in wanted:
        if name in by_name:
            continue
        key_type = new_key_type(class_name, bb, base)
        if key_type is None:
            continue
        by_name[name] = make_entry(name, key_type)
        changed = True
        note("configured", "Added blackboard key " + name)

    # Preserve SelfActor if Unreal created it, then append required keys in order.
    ordered = []
    if "SelfActor" in by_name:
        ordered.append(by_name["SelfActor"])
    for name, _, _ in wanted:
        if name in by_name:
            ordered.append(by_name[name])

    if changed:
        bb.modify()
        bb.set_editor_property("keys", ordered)
        unreal.EditorAssetLibrary.save_asset(path, only_if_is_dirty=False)
        note("configured", "Saved BB_Enemy with required keys")
    else:
        note("warnings", "No blackboard key changes were made")


def verify_enemy_variables():
    path = "/Game/_Game/Blueprints/Enemy/BP_EnemyPlaceholder"
    cls = unreal.EditorAssetLibrary.load_blueprint_class(path)
    if not cls:
        return
    cdo = unreal.get_default_object(cls)
    for name in ["PatrolPoints", "FireRate", "AttackRange"]:
        try:
            value = cdo.get_editor_property(name)
            report["variables"][name] = "FOUND: " + str(value)
        except Exception as exc:
            report["variables"][name] = "NOT_FOUND: " + str(exc)


try:
    configure_blackboard()
    verify_enemy_variables()
except Exception:
    note("errors", traceback.format_exc())
finally:
    with open(OUT, "w", encoding="utf-8") as f:
        json.dump(report, f, indent=2)
    unreal.log("[CodexEnemyAI] Wrote blackboard config report to " + OUT)
