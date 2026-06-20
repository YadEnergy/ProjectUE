import json
import unreal

OUT = r"C:\Users\Yaden\OneDrive\Documents\Unreal Projects\Project346\_CodexTools\enemy_ai_validation_report.json"


def exists(path):
    return unreal.EditorAssetLibrary.does_asset_exist(path)


def load(path):
    return unreal.EditorAssetLibrary.load_asset(path)


def bp_class(path):
    return unreal.EditorAssetLibrary.load_blueprint_class(path)


def cdo_info(path, expected_attrs=None):
    result = {"asset_exists": exists(path)}
    cls = bp_class(path) if result["asset_exists"] else None
    result["class"] = str(cls) if cls else None
    if cls:
        cdo = unreal.get_default_object(cls)
        result["cdo_class"] = str(cdo.get_class())
        result["tags"] = [str(t) for t in cdo.get_editor_property("tags")] if hasattr(cdo, "tags") else []
        for attr in expected_attrs or []:
            try:
                value = cdo.get_editor_property(attr)
                result[attr] = str(value)
            except Exception as exc:
                result[attr + "_error"] = str(exc)
        result["has_attrs"] = {name: hasattr(cdo, name) for name in (expected_attrs or [])}
        result["dir_contains"] = {
            "PatrolPoints": "patrol_points" in dir(cdo) or "PatrolPoints" in dir(cdo),
            "FireRate": "fire_rate" in dir(cdo) or "FireRate" in dir(cdo),
            "AttackRange": "attack_range" in dir(cdo) or "AttackRange" in dir(cdo),
        }
    return result


def blackboard_info(path):
    result = {"asset_exists": exists(path)}
    bb = load(path) if result["asset_exists"] else None
    if bb:
        result["class"] = str(bb.get_class())
        try:
            keys = bb.get_editor_property("keys")
            result["keys"] = [str(k.get_editor_property("entry_name")) for k in keys]
            result["key_count"] = len(keys)
        except Exception as exc:
            result["keys_error"] = str(exc)
    return result


def behavior_tree_info(path):
    result = {"asset_exists": exists(path)}
    bt = load(path) if result["asset_exists"] else None
    if bt:
        result["class"] = str(bt.get_class())
        try:
            result["blackboard"] = str(bt.get_blackboard_asset())
        except Exception as exc:
            result["blackboard_error"] = str(exc)
    return result


report = {
    "assets": {
        path: exists(path)
        for path in [
            "/Game/_Game/Blueprints/Enemy/BP_EnemyPlaceholder",
            "/Game/_Game/Blueprints/AI/BP_EnemyAIController",
            "/Game/_Game/Blueprints/AI/BB_Enemy",
            "/Game/_Game/Blueprints/AI/BT_Enemy",
            "/Game/_Game/Blueprints/AI/BTTask_SetNextPatrolPoint",
            "/Game/_Game/Blueprints/AI/BTTask_FireAtTarget",
            "/Game/_Game/Blueprints/AI/BTTask_ClearLastKnownLocation",
            "/Game/_Game/Blueprints/AI/BP_PatrolPoint",
            "/Game/_Game/Maps/M_Test_AI",
            "/Game/FirstPerson/Blueprints/BP_FirstPersonCharacter",
        ]
    },
    "enemy": cdo_info(
        "/Game/_Game/Blueprints/Enemy/BP_EnemyPlaceholder",
        ["ai_controller_class", "auto_possess_ai", "PatrolPoints", "FireRate", "AttackRange"],
    ),
    "player": cdo_info("/Game/FirstPerson/Blueprints/BP_FirstPersonCharacter", []),
    "blackboard": blackboard_info("/Game/_Game/Blueprints/AI/BB_Enemy"),
    "behavior_tree": behavior_tree_info("/Game/_Game/Blueprints/AI/BT_Enemy"),
}

with open(OUT, "w", encoding="utf-8") as f:
    json.dump(report, f, indent=2)

unreal.log("[CodexEnemyAI] Wrote validation report to " + OUT)
