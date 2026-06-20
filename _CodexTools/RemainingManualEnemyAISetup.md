# Remaining Manual Enemy AI Setup

These steps finish the Blueprint graph and level wiring that could not be safely completed through Unreal command-line automation.

## Step 1 - Open The Project And Confirm Assets

### What to do

1. Open File Explorer.
2. Go to `C:\Users\Yaden\OneDrive\Documents\Unreal Projects\Project346`.
3. Double-click `Project346.uproject`.
4. Wait for Unreal Editor to open.
5. Click `Content Drawer`.
6. Go to `Content/_Game/Blueprints/AI`.
7. Confirm these assets exist: `BP_EnemyAIController`, `BB_Enemy`, `BT_Enemy`, `BP_PatrolPoint`, `BTTask_SetNextPatrolPoint`, `BTTask_FireAtTarget`, `BTTask_ClearLastKnownLocation`.
8. Go to `Content/_Game/Blueprints/Enemy`.
9. Confirm `BP_EnemyPlaceholder` exists.
10. Go to `Content/_Game/Maps`.
11. Confirm `M_Test_AI` exists.

### Blueprint nodes to add

None.

### How to connect

Nothing to connect.

### Values to set

None.

### Expected result

All listed assets are visible in the Content Drawer.

### Save/Compile

Click `File` -> `Save All`.

### Common mistake

Looking in `Content/FirstPerson` instead of `Content/_Game`.

## Step 2 - Check The Player Tag

### What to do

1. In Content Drawer, go to `Content/FirstPerson/Blueprints`.
2. Double-click `BP_FirstPersonCharacter`.
3. In the toolbar, click `Class Defaults`.
4. In the Details panel search box, type `Tags`.
5. Find the `Actor` section.
6. Find `Tags`.
7. Confirm there is one entry named exactly `Player`.
8. If it is missing, click `+` next to Tags.
9. Type `Player` in the new element.

### Blueprint nodes to add

None.

### How to connect

Nothing to connect.

### Values to set

Actor Tag: `Player`

### Expected result

`BP_FirstPersonCharacter` has Actor Tag `Player`.

### Save/Compile

Click `Compile`, then `Save`.

### Common mistake

Do not add a Gameplay Tag. This must be the normal Actor `Tags` array.

## Step 3 - Check Blackboard Keys

### What to do

1. In Content Drawer, go to `Content/_Game/Blueprints/AI`.
2. Double-click `BB_Enemy`.
3. Look at the left Blackboard panel.
4. Confirm these keys exist: `TargetActor`, `LastKnownLocation`, `PatrolLocation`, `PatrolIndex`, `IsInvestigating`.
5. Click `TargetActor`.
6. In Details, make sure Key Type is `Object`.
7. If a `Base Class` field is visible, set it to `Actor`.
8. Click `LastKnownLocation`; confirm type is `Vector`.
9. Click `PatrolLocation`; confirm type is `Vector`.
10. Click `PatrolIndex`; confirm type is `Int`.
11. Click `IsInvestigating`; confirm type is `Bool`.

### Blueprint nodes to add

None.

### How to connect

Nothing to connect.

### Values to set

`TargetActor`: Object, Base Class Actor if visible.

### Expected result

The Blackboard has all required keys.

### Save/Compile

Click `Save`.

### Common mistake

If `TargetActor` is not an Object key, delete it and recreate it as Object.

## Step 4 - Finish BP_EnemyPlaceholder Defaults

### What to do

1. Open `Content/_Game/Blueprints/Enemy/BP_EnemyPlaceholder`.
2. Click `Class Defaults`.
3. In Details search, type `AI Controller Class`.
4. Confirm it is `BP_EnemyAIController`.
5. Search `Auto Possess AI`.
6. Confirm it is `Placed in World or Spawned`.
7. In My Blueprint, confirm variables exist: `PatrolPoints`, `FireRate`, `AttackRange`.
8. Click `FireRate`; in Details set Default Value to `0.5`.
9. Click `AttackRange`; in Details set Default Value to `2000.0`.
10. If `PatrolPoints` is not visible in placed actor Details later, click `PatrolPoints`, then in Details turn on `Instance Editable`.
11. In Components, click `Add`.
12. Search `Static Mesh`.
13. Click `Static Mesh` and name it `PlaceholderMesh`.
14. Select `PlaceholderMesh`.
15. In Details, set Static Mesh to `Cube`.
16. Set Relative Location to `X 0`, `Y 0`, `Z -40`.
17. Set Relative Scale to `X 0.75`, `Y 0.75`, `Z 1.5`.

### Blueprint nodes to add

None in this step.

### How to connect

Nothing to connect.

### Values to set

`FireRate = 0.5`, `AttackRange = 2000.0`, AI Controller Class `BP_EnemyAIController`, Auto Possess AI `Placed in World or Spawned`.

### Expected result

The enemy has a visible cube body and correct AI defaults.

### Save/Compile

Click `Compile`, then `Save`.

### Common mistake

Do not set Auto Possess Player. Only set Auto Possess AI.

## Step 5 - Add FireAtTarget Function

### What to do

1. Stay in `BP_EnemyPlaceholder`.
2. In My Blueprint, under Functions, click `+`.
3. Name the function `FireAtTarget`.
4. With the function open, select the function entry node.
5. In Details, under Inputs, click `+`.
6. Name the input `TargetActor`.
7. Set its type to `Actor Object Reference`.

### Blueprint nodes to add

Add these nodes in the function graph: `Is Valid`, `Get Actor Location`, `Find Look at Rotation`, `Set Actor Rotation`, `Line Trace By Channel`, `Break Hit Result`, `Actor Has Tag`, `Branch`, `Print String`.

### How to connect

1. Connect function entry exec to `Is Valid`.
2. Connect `TargetActor` input to `Is Valid` Input Object.
3. From `Is Valid` exec, connect to `Set Actor Rotation`.
4. Add `Get Actor Location` for `Self`.
5. Add `Get Actor Location` for `TargetActor`.
6. Connect both locations into `Find Look at Rotation`.
7. Connect `Find Look at Rotation` Return Value to `Set Actor Rotation` New Rotation.
8. From `Set Actor Rotation`, connect to `Line Trace By Channel`.
9. Use Self location as Start.
10. Use TargetActor location as End.
11. Connect `Out Hit` to `Break Hit Result`.
12. Connect `Hit Actor` to `Actor Has Tag`.
13. Set the tag on `Actor Has Tag` to `Player`.
14. Connect `Actor Has Tag` Return Value to `Branch` Condition.
15. From Branch True, connect to `Print String`.

### Values to set

Line Trace Channel: `Visibility`; Draw Debug Type: `For Duration`; Print String text: `Enemy fired`.

### Expected result

Calling `FireAtTarget` rotates the enemy toward the target, traces toward it, and prints `Enemy fired` if the trace hits the player.

### Save/Compile

Click `Compile`, then `Save`.

### Common mistake

Do not cast the player to `BP_FirstPersonCharacter`. Use the `Player` tag check.

## Step 6 - Configure BP_EnemyAIController

### What to do

1. Open `Content/_Game/Blueprints/AI/BP_EnemyAIController`.
2. Open the Components panel.
3. Click `Add`.
4. Search `AI Perception`.
5. Click `AI Perception`.
6. Select the `AIPerception` component.
7. In Details, find `AI Perception`.
8. Find `Senses Config`.
9. Click `+`.
10. Choose `AI Sight Config`.
11. Expand the new Sight config.

### Blueprint nodes to add

In Event Graph, add: `Event On Possess`, `Run Behavior Tree`, `Event On Target Perception Updated`, `Actor Has Tag`, `Break AIStimulus`, `Branch`, `Get Blackboard Component`, `Set Value as Object`, `Set Value as Vector`, `Clear Value`, `Get Actor Location`.

### How to connect

1. Connect `Event On Possess` exec to `Run Behavior Tree`.
2. Set `Run Behavior Tree` BTAsset to `BT_Enemy`.
3. Select the `AIPerception` component.
4. In Details, click `+` beside `On Target Perception Updated` to add the event.
5. From the event `Actor` pin, connect to `Actor Has Tag`.
6. Set the tag to `Player`.
7. Connect `Actor Has Tag` Return Value to a Branch Condition.
8. From Branch True, connect to `Break AIStimulus`.
9. Connect the event `Stimulus` pin to `Break AIStimulus`.
10. Connect `Was Successfully Sensed` to a second Branch Condition.
11. True path: get `Blackboard Component`, set Object key `TargetActor` to event `Actor`.
12. True path continued: get event `Actor Location`, set Vector key `LastKnownLocation`.
13. False path: get `Blackboard Component`, Clear Value key `TargetActor`.
14. False path continued: set Vector key `LastKnownLocation` from `Break AIStimulus` Stimulus Location.

### Values to set

Sight Radius `2000`; Lose Sight Radius `2500`; Peripheral Vision Angle Degrees `80`; Detect Neutrals `true`; Detect Enemies `true`; Detect Friendlies `false`.

### Expected result

The AI controller can run `BT_Enemy` and update Blackboard keys when it sees or loses the player.

### Save/Compile

Click `Compile`, then `Save`.

### Common mistake

Do not use Cast To `BP_FirstPersonCharacter`. The detection check must be `Actor Has Tag` with tag `Player`.

## Step 7 - Configure The Three BTTask Blueprints

### What to do

1. Open `BTTask_ClearLastKnownLocation`.
2. In Event Graph, use `Event Receive Execute AI`.
3. Add `Get Blackboard Component`.
4. Add `Clear Value`.
5. Set Key Name to `LastKnownLocation`.
6. Add `Finish Execute`.
7. Set Success to true.
8. Compile and Save.
9. Open `BTTask_FireAtTarget`.
10. Use `Event Receive Execute AI`.
11. From Owner Controller, get Blackboard Component.
12. Add `Get Value as Object`; Key Name `TargetActor`.
13. From Controlled Pawn, add `Cast To BP_EnemyPlaceholder`.
14. From cast success, call `FireAtTarget`.
15. Connect `Get Value as Object` return value to `FireAtTarget` TargetActor.
16. Add `Finish Execute`; Success true.
17. Compile and Save.
18. Open `BTTask_SetNextPatrolPoint`.
19. Use `Event Receive Execute AI`.
20. From Controlled Pawn, cast to `BP_EnemyPlaceholder`.
21. Get `PatrolPoints`.
22. Get Blackboard Component from Owner Controller.
23. Get Value as Int, Key Name `PatrolIndex`.
24. Get array element from `PatrolPoints` using `PatrolIndex`.
25. Get Actor Location from that patrol point.
26. Set Value as Vector, Key Name `PatrolLocation`.
27. Add `PatrolIndex + 1`.
28. Add `%` integer modulo using `Length` of `PatrolPoints`.
29. Set Value as Int, Key Name `PatrolIndex`.
30. Add `Finish Execute`; Success true.
31. Compile and Save.

### Blueprint nodes to add

`Event Receive Execute AI`, `Get Blackboard Component`, `Get Value as Object`, `Get Value as Int`, `Set Value as Vector`, `Set Value as Int`, `Clear Value`, `Cast To BP_EnemyPlaceholder`, `Get`, `Length`, integer `+`, integer `%`, `Finish Execute`.

### How to connect

Use the execution order described above for each task.

### Values to set

Key names: `TargetActor`, `LastKnownLocation`, `PatrolLocation`, `PatrolIndex`.

### Expected result

The tasks can clear investigation, fire at target, and choose patrol locations.

### Save/Compile

Compile and Save each task before opening the next.

### Common mistake

If `PatrolPoints` length is zero, patrol will fail. Add a Branch later if needed: Length > 0 before using Get.

## Step 8 - Build BT_Enemy

### What to do

1. Open `BT_Enemy`.
2. In Details, set Blackboard Asset to `BB_Enemy`.
3. Right-click the graph and add `Selector`.
4. Connect Root to Selector.
5. Add three `Sequence` nodes under Selector.
6. Rename/comment them mentally as Attack, Investigate, Patrol.

### Blueprint nodes to add

Attack branch: `Blackboard Decorator`, `Rotate to Face BBEntry`, `BTTask_FireAtTarget`, `Wait`.
Investigate branch: `Blackboard Decorator`, `Move To`, `Wait`, `BTTask_ClearLastKnownLocation`.
Patrol branch: `BTTask_SetNextPatrolPoint`, `Move To`, `Wait`.

### How to connect

1. Connect Selector child 1 to Attack Sequence.
2. Add Blackboard decorator to Attack Sequence.
3. Set Blackboard Key to `TargetActor`; Key Query `Is Set`; Observer Aborts `Both`.
4. Add `Rotate to Face BBEntry`; set Blackboard Key to `TargetActor`.
5. Add `BTTask_FireAtTarget`.
6. Add `Wait`; set Wait Time `0.4`.
7. Connect these in order under Attack.
8. Connect Selector child 2 to Investigate Sequence.
9. Add Blackboard decorator to Investigate Sequence.
10. Set Blackboard Key to `LastKnownLocation`; Key Query `Is Set`; Observer Aborts `Both`.
11. Add `Move To`; set Blackboard Key to `LastKnownLocation`.
12. Add `Wait`; set Wait Time `4.0`.
13. Add `BTTask_ClearLastKnownLocation`.
14. Connect these in order under Investigate.
15. Connect Selector child 3 to Patrol Sequence.
16. Add `BTTask_SetNextPatrolPoint`.
17. Add `Move To`; set Blackboard Key to `PatrolLocation`.
18. Add `Wait`; set Wait Time `1.5`.
19. Connect these in order under Patrol.

### Values to set

Blackboard Asset `BB_Enemy`; Wait attack `0.4`; Wait investigate `4.0`; Wait patrol `1.5`; Observer Aborts `Both`.

### Expected result

Behavior Tree chooses Attack first, then Investigate, then Patrol.

### Save/Compile

Click `Save`.

### Common mistake

If `BT_Enemy` does not use `BB_Enemy`, none of the Blackboard key dropdowns will show the right keys.

## Step 9 - Finish BP_PatrolPoint Visibility

### What to do

1. Open `BP_PatrolPoint`.
2. In Components, click `Add`.
3. Search `Billboard`.
4. Add `Billboard`.
5. Optionally add `Static Mesh`.
6. Select the Static Mesh component.
7. Set Static Mesh to `Sphere`.
8. Set Relative Scale to `0.25`, `0.25`, `0.25`.

### Blueprint nodes to add

None.

### How to connect

Nothing to connect.

### Values to set

Static Mesh `Sphere`; scale `0.25`.

### Expected result

Patrol points are easy to see in the level.

### Save/Compile

Click `Compile`, then `Save`.

### Common mistake

Do not add gameplay logic to patrol points yet.

## Step 10 - Set Up M_Test_AI

### What to do

1. Open `Content/_Game/Maps/M_Test_AI`.
2. If the map looks empty, use Place Actors -> Shapes -> Cube to add a floor.
3. Set floor Location to `0, 0, 0`.
4. Set floor Scale to `20, 20, 0.2`.
5. Open Place Actors panel.
6. Search `NavMeshBoundsVolume`.
7. Drag it into the level.
8. Set its Location to `0, 0, 100`.
9. Set its Scale to `20, 20, 5`.
10. Drag three `BP_PatrolPoint` actors into the level.
11. Place them on the floor in a triangle around the patrol area.
12. Drag one `BP_EnemyPlaceholder` into the level.
13. Select the enemy in the level.
14. In Details, search `PatrolPoints`.
15. Click `+` three times.
16. Assign each patrol point to an array element using the dropdown or eyedropper.
17. Press `P` in the viewport.
18. Confirm a green navigation area appears.

### Blueprint nodes to add

None.

### How to connect

Nothing to connect.

### Values to set

NavMeshBoundsVolume should cover player, enemy, and all patrol points.

### Expected result

The enemy and patrol points sit on green NavMesh.

### Save/Compile

Click `File` -> `Save Current Level`, then `File` -> `Save All`.

### Common mistake

If no green area appears after pressing `P`, the enemy cannot patrol.

## Step 11 - Test And Debug

### What to do

1. Click `Play`.
2. Move the player near the enemy.
3. Press the apostrophe key `'`.
4. If needed, click or cycle to the enemy debug target.
5. Look at the Blackboard debug panel.
6. Walk into enemy sight.
7. Hide behind a wall or leave sight.

### Blueprint nodes to add

None.

### How to connect

Nothing to connect.

### Values to set

None.

### Expected result

`TargetActor` is set while the player is visible. `TargetActor` clears when the player is lost. `LastKnownLocation` gets a Vector after loss. `PatrolLocation` changes during patrol.

### Save/Compile

Stop Play Mode before editing anything else.

### Common mistake

If the enemy does not move, check NavMesh first by pressing `P`.
