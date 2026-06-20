import json
import unreal

OUT = r"C:\Users\Yaden\OneDrive\Documents\Unreal Projects\Project346\_CodexTools\unreal_api_inspection.json"

def names_containing(text):
    return sorted([name for name in dir(unreal) if text.lower() in name.lower()])

def props(obj):
    out = []
    for name in dir(obj):
        if name.startswith("_"):
            continue
        out.append(name)
    return sorted(out)

result = {
    "blackboard_names": names_containing("Blackboard"),
    "behavior_tree_names": names_containing("BehaviorTree"),
    "blueprint_names": names_containing("Blueprint"),
    "editor_library_names": names_containing("Editor"),
    "ai_names": names_containing("AI"),
    "auto_possess_names": names_containing("AutoPossess"),
}

assets = {
    "enemy_bp": "/Game/_Game/Blueprints/Enemy/BP_EnemyPlaceholder",
    "ai_bp": "/Game/_Game/Blueprints/AI/BP_EnemyAIController",
    "bt": "/Game/_Game/Blueprints/AI/BT_Enemy",
    "bb": "/Game/_Game/Blueprints/AI/BB_Enemy",
    "player_bp": "/Game/FirstPerson/Blueprints/BP_FirstPersonCharacter",
}

for key, path in assets.items():
    asset = unreal.EditorAssetLibrary.load_asset(path)
    result[key] = {
        "path": path,
        "asset_class": str(asset.get_class()) if asset else None,
        "dir_subset": props(asset)[:300] if asset else [],
    }
    if asset:
        try:
            result[key]["editor_properties"] = [str(p) for p in asset.get_editor_property_names()]
        except Exception as exc:
            result[key]["editor_properties_error"] = str(exc)
        try:
            bp_cls = unreal.EditorAssetLibrary.load_blueprint_class(path)
            result[key]["load_blueprint_class"] = str(bp_cls)
            if bp_cls:
                cdo = unreal.get_default_object(bp_cls)
                result[key]["cdo_class"] = str(cdo.get_class())
                try:
                    result[key]["cdo_properties"] = [str(p) for p in cdo.get_editor_property_names()]
                except Exception as exc:
                    result[key]["cdo_properties_error"] = str(exc)
                result[key]["cdo_dir_subset"] = props(cdo)[:300]
        except Exception as exc:
            result[key]["load_blueprint_class_error"] = str(exc)

with open(OUT, "w", encoding="utf-8") as f:
    json.dump(result, f, indent=2)

unreal.log("[CodexEnemyAI] Wrote API inspection to " + OUT)
