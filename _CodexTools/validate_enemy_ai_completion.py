import json
import unreal

OUT = r"C:\Users\Yaden\OneDrive\Documents\Unreal Projects\Project346\_CodexTools\enemy_ai_completion_validation.json"


def load(path):
    return unreal.EditorAssetLibrary.load_asset(path)


def class_name(obj):
    if not obj:
        return None
    try:
        return obj.get_class().get_name()
    except Exception:
        return str(obj)


def prop(obj, name):
    try:
        return obj.get_editor_property(name)
    except Exception as exc:
        return "ERROR: " + str(exc)


def inspect_bt():
    bt = load("/Game/_Game/Blueprints/AI/BT_Enemy")
    result = {"exists": bool(bt)}
    if not bt:
        return result

    result["blackboard"] = str(bt.get_blackboard_asset())
    root = prop(bt, "root_node")
    result["root_class"] = class_name(root)
    children = prop(root, "children") if root else []
    result["root_children_count"] = len(children) if isinstance(children, list) else str(children)
    branches = []
    if isinstance(children, list):
        for child in children:
            composite = child.get_editor_property("child_composite")
            task = child.get_editor_property("child_task")
            decorators = child.get_editor_property("decorators")
            branch = {
                "child_composite": class_name(composite),
                "child_task": class_name(task),
                "decorator_classes": [class_name(d) for d in decorators],
            }
            sequence_children = prop(composite, "children") if composite else []
            branch["sequence_children_count"] = len(sequence_children) if isinstance(sequence_children, list) else str(sequence_children)
            branch["sequence_tasks"] = []
            if isinstance(sequence_children, list):
                for seq_child in sequence_children:
                    seq_task = seq_child.get_editor_property("child_task")
                    seq_comp = seq_child.get_editor_property("child_composite")
                    branch["sequence_tasks"].append(class_name(seq_task or seq_comp))
            branches.append(branch)
    result["branches"] = branches
    return result


def inspect_level():
    result = {}
    try:
        unreal.EditorLoadingAndSavingUtils.load_map("/Game/_Game/Maps/M_Test_AI")
        actors = unreal.EditorLevelLibrary.get_all_level_actors()
        labels = [a.get_actor_label() for a in actors]
        result["labels"] = labels
        result["has_floor"] = "Codex_AI_Test_Floor" in labels
        result["has_nav"] = "Codex_AI_NavMeshBounds" in labels
        result["patrol_labels"] = [label for label in labels if label.startswith("Codex_PatrolPoint_")]
        enemy = next((a for a in actors if a.get_actor_label() == "Codex_EnemyPlaceholder"), None)
        result["has_enemy"] = bool(enemy)
        if enemy:
            points = prop(enemy, "PatrolPoints")
            result["enemy_patrol_points_count"] = len(points) if isinstance(points, list) else str(points)
    except Exception as exc:
        result["error"] = str(exc)
    return result


report = {
    "behavior_tree": inspect_bt(),
    "level": inspect_level(),
}

with open(OUT, "w", encoding="utf-8") as f:
    json.dump(report, f, indent=2)

unreal.log("[CodexEnemyAI] Wrote completion validation report to " + OUT)
