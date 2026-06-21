import json
import unreal

OUT = r"C:\Users\Yaden\OneDrive\Documents\Unreal Projects\Project346\_CodexTools\graph_editing_api_report.json"


def public_names(obj, needle=None):
    names = []
    for name in dir(obj):
        if name.startswith("_"):
            continue
        if needle and needle.lower() not in name.lower():
            continue
        names.append(name)
    return sorted(names)


def class_info(name):
    result = {"exists": hasattr(unreal, name)}
    if result["exists"]:
        cls = getattr(unreal, name)
        result["dir"] = public_names(cls)
        try:
            result["doc"] = cls.__doc__
        except Exception as exc:
            result["doc_error"] = str(exc)
    return result


report = {
    "graph_related_unreal_names": sorted(
        [
            name
            for name in dir(unreal)
            if any(token in name.lower() for token in ["graph", "k2node", "blueprint", "pin"])
        ]
    ),
    "classes": {
        name: class_info(name)
        for name in [
            "BlueprintEditorLibrary",
            "BlueprintEditorSubsystem",
            "BlueprintFunctionLibrary",
            "K2Node",
            "K2Node_CallFunction",
            "K2Node_Event",
            "K2Node_DynamicCast",
            "K2Node_VariableGet",
            "K2Node_VariableSet",
            "EdGraph",
            "EdGraphNode",
            "EdGraphPin",
            "EdGraphSchema_K2",
            "GraphEditorSubsystem",
            "GraphEditorLibrary",
        ]
    },
}

bp_path = "/Game/_Game/Blueprints/AI/BP_EnemyAIController"
bp = unreal.EditorAssetLibrary.load_asset(bp_path)
report["bp_loaded"] = str(bp) if bp else None
if bp:
    try:
        graph = unreal.BlueprintEditorLibrary.find_event_graph(bp)
        report["event_graph"] = str(graph)
        report["event_graph_dir"] = public_names(graph)[:500]
        try:
            report["event_graph_nodes"] = [str(node) for node in graph.get_editor_property("nodes")]
        except Exception as exc:
            report["event_graph_nodes_error"] = str(exc)
        try:
            report["event_graph_properties"] = [str(p) for p in graph.get_editor_property_names()]
        except Exception as exc:
            report["event_graph_properties_error"] = str(exc)
    except Exception as exc:
        report["find_event_graph_error"] = str(exc)

with open(OUT, "w", encoding="utf-8") as f:
    json.dump(report, f, indent=2)

unreal.log("[CodexEnemyAI] Wrote graph editing API report to " + OUT)
