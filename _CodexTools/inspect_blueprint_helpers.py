import json
import inspect
import unreal

OUT = r"C:\Users\Yaden\OneDrive\Documents\Unreal Projects\Project346\_CodexTools\blueprint_helper_inspection.json"

def public_names(obj):
    return sorted([n for n in dir(obj) if not n.startswith("_")])

result = {
    "BlueprintEditorLibrary": public_names(unreal.BlueprintEditorLibrary),
    "SubobjectDataBlueprintFunctionLibrary": public_names(unreal.SubobjectDataBlueprintFunctionLibrary),
    "SubobjectDataSubsystem": public_names(unreal.get_engine_subsystem(unreal.SubobjectDataSubsystem)) if hasattr(unreal, "SubobjectDataSubsystem") else [],
    "EdGraphPinType_exists": hasattr(unreal, "EdGraphPinType"),
    "EdGraphTerminalType_exists": hasattr(unreal, "EdGraphTerminalType"),
    "BlackboardEntry_dir": public_names(unreal.BlackboardEntry),
    "BlackboardKeyType_dir": public_names(unreal.BlackboardKeyType),
    "BehaviorTree_dir": public_names(unreal.BehaviorTree),
    "AutoPossessAI_values": [str(v) for v in dir(unreal.AutoPossessAI) if v.isupper()],
}

for cls_name in ["EdGraphPinType", "EdGraphTerminalType"]:
    cls = getattr(unreal, cls_name, None)
    if cls:
        try:
            obj = cls()
            result[cls_name + "_dir"] = public_names(obj)
        except Exception as exc:
            result[cls_name + "_error"] = str(exc)

for method_name in [
    "add_member_variable",
    "compile_blueprint",
    "set_blueprint_variable_instance_editable",
    "set_blueprint_variable_expose_on_spawn",
    "set_blueprint_variable_default_value",
]:
    method = getattr(unreal.BlueprintEditorLibrary, method_name, None)
    if method:
        result[method_name + "_doc"] = getattr(method, "__doc__", "")

with open(OUT, "w", encoding="utf-8") as f:
    json.dump(result, f, indent=2)

unreal.log("[CodexEnemyAI] Wrote helper inspection to " + OUT)
