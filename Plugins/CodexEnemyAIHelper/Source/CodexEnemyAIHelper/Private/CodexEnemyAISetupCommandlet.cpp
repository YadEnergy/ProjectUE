#include "CodexEnemyAISetupCommandlet.h"

#include "AIController.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "AssetToolsModule.h"
#include "BehaviorTree/BehaviorTree.h"
#include "BehaviorTree/Blackboard/BlackboardKeyEnums.h"
#include "BehaviorTree/Blackboard/BlackboardKeyType_Bool.h"
#include "BehaviorTree/Blackboard/BlackboardKeyType_Int.h"
#include "BehaviorTree/Blackboard/BlackboardKeyType_Object.h"
#include "BehaviorTree/Blackboard/BlackboardKeyType_Vector.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "BehaviorTree/BlackboardData.h"
#include "BehaviorTree/BTCompositeNode.h"
#include "BehaviorTree/Composites/BTComposite_Selector.h"
#include "BehaviorTree/Composites/BTComposite_Sequence.h"
#include "BehaviorTree/Decorators/BTDecorator_Blackboard.h"
#include "BehaviorTree/Tasks/BTTask_MoveTo.h"
#include "BehaviorTree/Tasks/BTTask_RotateToFaceBBEntry.h"
#include "BehaviorTree/Tasks/BTTask_Wait.h"
#include "BehaviorTree/Tasks/BTTask_BlueprintBase.h"
#include "BehaviorTreeGraph.h"
#include "Blueprint/AIBlueprintHelperLibrary.h"
#include "Components/BillboardComponent.h"
#include "Components/StaticMeshComponent.h"
#include "EdGraph/EdGraph.h"
#include "EdGraph/EdGraphNode.h"
#include "EdGraph/EdGraphPin.h"
#include "EdGraphSchema_K2.h"
#include "Engine/Blueprint.h"
#include "Engine/SCS_Node.h"
#include "Engine/SimpleConstructionScript.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "FileHelpers.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerStart.h"
#include "IAssetTools.h"
#include "K2Node_CallArrayFunction.h"
#include "K2Node_CallFunction.h"
#include "K2Node_DynamicCast.h"
#include "K2Node_Event.h"
#include "K2Node_FunctionEntry.h"
#include "K2Node_IfThenElse.h"
#include "K2Node_VariableGet.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetArrayLibrary.h"
#include "Kismet/KismetMathLibrary.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "NavMesh/NavMeshBoundsVolume.h"
#include "Perception/AIPerceptionComponent.h"
#include "Perception/AISenseConfig_Sight.h"
#include "Perception/AISense_Sight.h"
#include "UObject/SavePackage.h"

namespace
{
	const TCHAR* ReportPath = TEXT("C:/Users/Yaden/OneDrive/Documents/Unreal Projects/Project346/_CodexTools/codex_enemy_ai_completion_report.txt");
	const TCHAR* LegacyReportPath = TEXT("C:/Users/Yaden/OneDrive/Documents/Unreal Projects/Project346/_CodexTools/codex_enemy_ai_helper_report.txt");

	void AddReportLine(FString& Report, const FString& Line)
	{
		Report += Line;
		Report += LINE_TERMINATOR;
		UE_LOG(LogTemp, Display, TEXT("[CodexEnemyAIHelper] %s"), *Line);
	}

	UEdGraphPin* FindPinLoose(UEdGraphNode* Node, const TArray<FName>& Names, const FString& FriendlyContains = FString())
	{
		if (!Node)
		{
			return nullptr;
		}

		for (FName Name : Names)
		{
			if (UEdGraphPin* Pin = Node->FindPin(Name))
			{
				return Pin;
			}
		}

		if (!FriendlyContains.IsEmpty())
		{
			for (UEdGraphPin* Pin : Node->Pins)
			{
				if (!Pin)
				{
					continue;
				}

				const FString PinName = Pin->PinName.ToString();
				const FString Friendly = Pin->PinFriendlyName.ToString();
				if (PinName.Contains(FriendlyContains) || Friendly.Contains(FriendlyContains))
				{
					return Pin;
				}
			}
		}

		return nullptr;
	}

	UEdGraphPin* FindExecPin(const UEdGraphSchema_K2* Schema, UEdGraphNode* Node, EEdGraphPinDirection Direction)
	{
		if (!Schema || !Node)
		{
			return nullptr;
		}
		return Schema->FindExecutionPin(*Node, Direction);
	}

	bool ConnectPins(const UEdGraphSchema_K2* Schema, UEdGraphPin* FromPin, UEdGraphPin* ToPin)
	{
		if (!Schema || !FromPin || !ToPin)
		{
			return false;
		}
		return Schema->TryCreateConnection(FromPin, ToPin);
	}

	bool ConnectExec(const UEdGraphSchema_K2* Schema, UEdGraphNode* FromNode, UEdGraphNode* ToNode)
	{
		return ConnectPins(Schema, FindExecPin(Schema, FromNode, EGPD_Output), FindExecPin(Schema, ToNode, EGPD_Input));
	}

	template <typename NodeType>
	NodeType* SpawnNodeBasic(UEdGraph* Graph, int32 X, int32 Y)
	{
		NodeType* Node = NewObject<NodeType>(Graph);
		Graph->AddNode(Node, true, false);
		Node->NodePosX = X;
		Node->NodePosY = Y;
		Node->CreateNewGuid();
		Node->PostPlacedNewNode();
		Node->AllocateDefaultPins();
		return Node;
	}

	UK2Node_CallFunction* SpawnCallNode(UEdGraph* Graph, UFunction* Function, int32 X, int32 Y)
	{
		if (!Graph || !Function)
		{
			return nullptr;
		}

		UK2Node_CallFunction* Node = NewObject<UK2Node_CallFunction>(Graph);
		Graph->AddNode(Node, true, false);
		Node->NodePosX = X;
		Node->NodePosY = Y;
		Node->CreateNewGuid();
		Node->SetFromFunction(Function);
		Node->AllocateDefaultPins();
		return Node;
	}

	UK2Node_CallArrayFunction* SpawnArrayCallNode(UEdGraph* Graph, UFunction* Function, int32 X, int32 Y)
	{
		if (!Graph || !Function)
		{
			return nullptr;
		}

		UK2Node_CallArrayFunction* Node = NewObject<UK2Node_CallArrayFunction>(Graph);
		Graph->AddNode(Node, true, false);
		Node->NodePosX = X;
		Node->NodePosY = Y;
		Node->CreateNewGuid();
		Node->SetFromFunction(Function);
		Node->AllocateDefaultPins();
		return Node;
	}

	UK2Node_Event* SpawnOverrideEvent(UEdGraph* Graph, UClass* OwnerClass, FName EventName, int32 X, int32 Y)
	{
		if (!Graph || !OwnerClass)
		{
			return nullptr;
		}

		UK2Node_Event* EventNode = NewObject<UK2Node_Event>(Graph);
		Graph->AddNode(EventNode, true, false);
		EventNode->NodePosX = X;
		EventNode->NodePosY = Y;
		EventNode->CreateNewGuid();
		EventNode->EventReference.SetExternalMember(EventName, OwnerClass);
		EventNode->bOverrideFunction = true;
		EventNode->AllocateDefaultPins();
		return EventNode;
	}

	bool SetPinDefault(UEdGraphPin* Pin, const FString& Value)
	{
		if (!Pin)
		{
			return false;
		}
		Pin->DefaultValue = Value;
		return true;
	}

	bool SetPinDefaultName(UEdGraphPin* Pin, FName Value)
	{
		return SetPinDefault(Pin, Value.ToString());
	}

	bool SetPinDefaultBool(UEdGraphPin* Pin, bool bValue)
	{
		return SetPinDefault(Pin, bValue ? TEXT("true") : TEXT("false"));
	}

	bool SetPinDefaultObject(const UEdGraphSchema_K2* Schema, UEdGraphPin* Pin, UObject* Object)
	{
		if (!Schema || !Pin || !Object)
		{
			return false;
		}
		Schema->TrySetDefaultObject(*Pin, Object);
		return true;
	}

	bool SaveObjectPackage(UObject* Object, FString& Report, const FString& Label)
	{
		if (!Object)
		{
			AddReportLine(Report, Label + TEXT(": missing object"));
			return false;
		}

		UPackage* Package = Object->GetOutermost();
		Package->MarkPackageDirty();
		const FString PackageFileName = FPackageName::LongPackageNameToFilename(Package->GetName(), FPackageName::GetAssetPackageExtension());
		FSavePackageArgs SaveArgs;
		SaveArgs.TopLevelFlags = RF_Public | RF_Standalone;
		SaveArgs.SaveFlags = SAVE_NoError;
		const bool bSaved = UPackage::SavePackage(Package, Object, *PackageFileName, SaveArgs);
		AddReportLine(Report, FString::Printf(TEXT("%s save: %s"), *Label, bSaved ? TEXT("ok") : TEXT("failed")));
		return bSaved;
	}

	bool CompileAndSaveBlueprint(UBlueprint* Blueprint, FString& Report, const FString& Label)
	{
		if (!Blueprint)
		{
			AddReportLine(Report, Label + TEXT(": missing blueprint"));
			return false;
		}

		FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(Blueprint);
		FKismetEditorUtilities::CompileBlueprint(Blueprint);
		const bool bCompiled = Blueprint->Status != BS_Error;
		AddReportLine(Report, FString::Printf(TEXT("%s compile: %s"), *Label, bCompiled ? TEXT("ok") : TEXT("error")));
		return bCompiled && SaveObjectPackage(Blueprint, Report, Label);
	}

	USCS_Node* FindSCSNode(UBlueprint* Blueprint, FName VariableName)
	{
		if (!Blueprint || !Blueprint->SimpleConstructionScript)
		{
			return nullptr;
		}

		TArray<USCS_Node*> Nodes = Blueprint->SimpleConstructionScript->GetAllNodes();
		for (USCS_Node* Node : Nodes)
		{
			if (Node && Node->GetVariableName() == VariableName)
			{
				return Node;
			}
		}
		return nullptr;
	}

	template <typename ComponentType>
	USCS_Node* EnsureComponentNode(UBlueprint* Blueprint, FName VariableName, FString& Report, const FString& Label)
	{
		if (!Blueprint || !Blueprint->SimpleConstructionScript)
		{
			AddReportLine(Report, Label + TEXT(": missing SimpleConstructionScript"));
			return nullptr;
		}

		if (USCS_Node* Existing = FindSCSNode(Blueprint, VariableName))
		{
			AddReportLine(Report, FString::Printf(TEXT("%s component already exists"), *VariableName.ToString()));
			return Existing;
		}

		USCS_Node* NewNode = Blueprint->SimpleConstructionScript->CreateNode(ComponentType::StaticClass(), VariableName);
		Blueprint->SimpleConstructionScript->AddNode(NewNode);
		AddReportLine(Report, FString::Printf(TEXT("%s component created"), *VariableName.ToString()));
		return NewNode;
	}

	bool EnsureBlueprintVariable(UBlueprint* Blueprint, FName VarName, const FEdGraphPinType& PinType, const FString& DefaultValue, bool bInstanceEditable, FString& Report)
	{
		if (!Blueprint)
		{
			return false;
		}

		const int32 ExistingIndex = FBlueprintEditorUtils::FindNewVariableIndex(Blueprint, VarName);
		if (ExistingIndex == INDEX_NONE)
		{
			const bool bAdded = FBlueprintEditorUtils::AddMemberVariable(Blueprint, VarName, PinType, DefaultValue);
			AddReportLine(Report, FString::Printf(TEXT("Add variable %s: %s"), *VarName.ToString(), bAdded ? TEXT("ok") : TEXT("failed")));
		}
		else
		{
			AddReportLine(Report, FString::Printf(TEXT("Variable %s already exists"), *VarName.ToString()));
		}

		const int32 Index = FBlueprintEditorUtils::FindNewVariableIndex(Blueprint, VarName);
		if (Index != INDEX_NONE && Blueprint->NewVariables.IsValidIndex(Index))
		{
			if (bInstanceEditable)
			{
				Blueprint->NewVariables[Index].PropertyFlags |= CPF_Edit;
			}
			if (!DefaultValue.IsEmpty())
			{
				Blueprint->NewVariables[Index].DefaultValue = DefaultValue;
			}
		}

		return true;
	}

	void SetFloatDefaultOnCDO(UBlueprint* Blueprint, FName VarName, float Value, FString& Report)
	{
		if (!Blueprint || !Blueprint->GeneratedClass)
		{
			return;
		}

		UObject* CDO = Blueprint->GeneratedClass->GetDefaultObject();
		if (FFloatProperty* FloatProperty = FindFProperty<FFloatProperty>(Blueprint->GeneratedClass, VarName))
		{
			CDO->Modify();
			FloatProperty->SetPropertyValue_InContainer(CDO, Value);
			AddReportLine(Report, FString::Printf(TEXT("%s default set to %.2f"), *VarName.ToString(), Value));
		}
		else
		{
			AddReportLine(Report, FString::Printf(TEXT("%s default property not found"), *VarName.ToString()));
		}
	}

	bool EnsureNameVariable(UBlueprint* Blueprint, const FName VarName, const FString& DefaultValue, FString& Report)
	{
		if (!Blueprint)
		{
			return false;
		}

		FEdGraphPinType PinType;
		PinType.PinCategory = UEdGraphSchema_K2::PC_Name;
		return EnsureBlueprintVariable(Blueprint, VarName, PinType, DefaultValue, false, Report);
	}

	UK2Node_VariableGet* SpawnNameGetter(UBlueprint* Blueprint, UEdGraph* Graph, const UEdGraphSchema_K2* Schema, const FName VarName, const FVector2D Position)
	{
		if (!Blueprint || !Graph || !Schema)
		{
			return nullptr;
		}

		UStruct* Source = Blueprint->SkeletonGeneratedClass ? Cast<UStruct>(Blueprint->SkeletonGeneratedClass) : Cast<UStruct>(Blueprint->GeneratedClass);
		if (!Source)
		{
			Source = Blueprint->GeneratedClass;
		}

		return Schema->SpawnVariableGetNode(Position, Graph, VarName, Source);
	}

	UEdGraphPin* GetVariableOutputPin(UK2Node_VariableGet* Getter)
	{
		if (!Getter)
		{
			return nullptr;
		}

		for (UEdGraphPin* Pin : Getter->Pins)
		{
			if (Pin && Pin->Direction == EGPD_Output && Pin->PinName != UEdGraphSchema_K2::PN_Self)
			{
				return Pin;
			}
		}

		return nullptr;
	}

	bool ConnectKeyPin(UBlueprint* Blueprint, UEdGraph* Graph, const UEdGraphSchema_K2* Schema, UEdGraphPin* KeyPin, const FName VarName, const FVector2D Position, FString& Report)
	{
		if (!Blueprint || !Graph || !Schema || !KeyPin)
		{
			return false;
		}

		if (KeyPin->LinkedTo.Num() > 0)
		{
			return true;
		}

		UK2Node_VariableGet* Getter = SpawnNameGetter(Blueprint, Graph, Schema, VarName, Position);
		UEdGraphPin* OutputPin = GetVariableOutputPin(Getter);
		if (!Getter || !OutputPin)
		{
			AddReportLine(Report, FString::Printf(TEXT("Could not spawn getter for %s"), *VarName.ToString()));
			return false;
		}

		return ConnectPins(Schema, OutputPin, KeyPin);
	}

	int32 WireBlackboardKeyPins(UBlueprint* Blueprint, FString& Report)
	{
		UEdGraph* Graph = FBlueprintEditorUtils::FindEventGraph(Blueprint);
		const UEdGraphSchema_K2* Schema = Graph ? Cast<UEdGraphSchema_K2>(Graph->GetSchema()) : nullptr;
		if (!Graph || !Schema)
		{
			AddReportLine(Report, TEXT("Could not find AIController Event Graph or K2 schema"));
			return 0;
		}

		int32 ConnectionCount = 0;
		int32 Index = 0;

		TArray<UEdGraphNode*> ExistingNodes(Graph->Nodes);
		for (UEdGraphNode* Node : ExistingNodes)
		{
			UK2Node_CallFunction* Call = Cast<UK2Node_CallFunction>(Node);
			if (!Call)
			{
				continue;
			}

			const FName FunctionName = Call->GetFunctionName();
			const bool bNeedsTargetActor = FunctionName == GET_FUNCTION_NAME_CHECKED(UBlackboardComponent, SetValueAsObject)
				|| FunctionName == TEXT("ClearValue");
			const bool bNeedsLastKnownLocation = FunctionName == GET_FUNCTION_NAME_CHECKED(UBlackboardComponent, SetValueAsVector);

			if (!bNeedsTargetActor && !bNeedsLastKnownLocation)
			{
				continue;
			}

			UEdGraphPin* KeyPin = FindPinLoose(Call, { TEXT("KeyName"), TEXT("Key Name") }, TEXT("Key"));
			if (!KeyPin)
			{
				continue;
			}

			const FName VarName = bNeedsTargetActor ? TEXT("TargetActorKey") : TEXT("LastKnownLocationKey");
			if (ConnectKeyPin(Blueprint, Graph, Schema, KeyPin, VarName, FVector2D(Call->NodePosX - 220.0f, Call->NodePosY + Index * 24.0f), Report))
			{
				++ConnectionCount;
			}
			++Index;
		}

		AddReportLine(Report, FString::Printf(TEXT("AIController Blackboard key connections made or confirmed: %d"), ConnectionCount));
		return ConnectionCount;
	}

	UK2Node_FunctionEntry* FindFunctionEntry(UEdGraph* Graph)
	{
		if (!Graph)
		{
			return nullptr;
		}

		TArray<UK2Node_FunctionEntry*> Entries;
		Graph->GetNodesOfClass(Entries);
		return Entries.Num() > 0 ? Entries[0] : nullptr;
	}

	void ClearGraphNodes(UEdGraph* Graph)
	{
		if (!Graph)
		{
			return;
		}

		TArray<UEdGraphNode*> Nodes(Graph->Nodes);
		for (UEdGraphNode* Node : Nodes)
		{
			if (Node)
			{
				Node->DestroyNode();
			}
		}
	}

	UEdGraph* RecreateFunctionGraph(UBlueprint* Blueprint, FName FunctionName)
	{
		if (!Blueprint)
		{
			return nullptr;
		}

		TArray<UEdGraph*> ExistingGraphs(Blueprint->FunctionGraphs);
		for (UEdGraph* Graph : ExistingGraphs)
		{
			if (Graph && Graph->GetFName() == FunctionName)
			{
				FBlueprintEditorUtils::RemoveGraph(Blueprint, Graph, EGraphRemoveFlags::MarkTransient);
				break;
			}
		}

		UEdGraph* NewGraph = FBlueprintEditorUtils::CreateNewGraph(Blueprint, FunctionName, UEdGraph::StaticClass(), UEdGraphSchema_K2::StaticClass());
		FBlueprintEditorUtils::AddFunctionGraph(Blueprint, NewGraph, true, static_cast<UClass*>(nullptr));
		return NewGraph;
	}

	bool SetBlackboardKeySelector(UObject* Node, FName KeyName, UBlackboardData* Blackboard)
	{
		if (!Node)
		{
			return false;
		}

		if (FStructProperty* Prop = FindFProperty<FStructProperty>(Node->GetClass(), TEXT("BlackboardKey")))
		{
			FBlackboardKeySelector* Selector = Prop->ContainerPtrToValuePtr<FBlackboardKeySelector>(Node);
			Selector->SelectedKeyName = KeyName;
			if (Blackboard)
			{
				Selector->ResolveSelectedKey(*Blackboard);
			}
			return true;
		}
		return false;
	}

	void SetEnumByteByName(UObject* Object, FName PropertyName, int64 Value)
	{
		if (!Object)
		{
			return;
		}

		if (FByteProperty* ByteProp = FindFProperty<FByteProperty>(Object->GetClass(), PropertyName))
		{
			ByteProp->SetPropertyValue_InContainer(Object, static_cast<uint8>(Value));
		}
		else if (FEnumProperty* EnumProp = FindFProperty<FEnumProperty>(Object->GetClass(), PropertyName))
		{
			EnumProp->GetUnderlyingProperty()->SetIntPropertyValue(EnumProp->ContainerPtrToValuePtr<void>(Object), Value);
		}
	}

	void SetStructFloatDefault(UObject* Object, FName StructPropertyName, float Value)
	{
		if (!Object)
		{
			return;
		}

		if (FStructProperty* StructProp = FindFProperty<FStructProperty>(Object->GetClass(), StructPropertyName))
		{
			void* StructPtr = StructProp->ContainerPtrToValuePtr<void>(Object);
			if (FFloatProperty* DefaultValueProp = FindFProperty<FFloatProperty>(StructProp->Struct, TEXT("DefaultValue")))
			{
				DefaultValueProp->SetPropertyValue_InContainer(StructPtr, Value);
			}
		}
	}

	UBTDecorator_Blackboard* MakeBlackboardDecorator(UBehaviorTree* Tree, UBlackboardData* Blackboard, FName KeyName)
	{
		UBTDecorator_Blackboard* Decorator = NewObject<UBTDecorator_Blackboard>(Tree);
		Decorator->SetFlags(RF_Transactional);
		SetBlackboardKeySelector(Decorator, KeyName, Blackboard);
		SetEnumByteByName(Decorator, TEXT("BasicOperation"), EBasicKeyOperation::Set);
		SetEnumByteByName(Decorator, TEXT("OperationType"), EBlackboardKeyOperation::Basic);
		SetEnumByteByName(Decorator, TEXT("FlowAbortMode"), EBTFlowAbortMode::Both);
#if WITH_EDITOR
		Decorator->BuildDescription();
#endif
		return Decorator;
	}

	FBTCompositeChild MakeCompositeChild(UBTCompositeNode* Composite, UBTDecorator* Decorator = nullptr)
	{
		FBTCompositeChild Child;
		Child.ChildComposite = Composite;
		if (Decorator)
		{
			Child.Decorators.Add(Decorator);
		}
		return Child;
	}

	FBTCompositeChild MakeTaskChild(UBTTaskNode* Task)
	{
		FBTCompositeChild Child;
		Child.ChildTask = Task;
		return Child;
	}

	bool EnsureBlackboardKeys(UBlackboardData* Blackboard, FString& Report)
	{
		if (!Blackboard)
		{
			AddReportLine(Report, TEXT("BB_Enemy missing"));
			return false;
		}

		Blackboard->Modify();
		auto EnsureKey = [&](FName KeyName, UClass* KeyClass, UClass* ObjectBaseClass = nullptr)
		{
			FBlackboardEntry* Entry = Blackboard->Keys.FindByPredicate([&](const FBlackboardEntry& Candidate)
			{
				return Candidate.EntryName == KeyName;
			});

			if (!Entry)
			{
				FBlackboardEntry NewEntry;
				NewEntry.EntryName = KeyName;
				NewEntry.KeyType = NewObject<UBlackboardKeyType>(Blackboard, KeyClass);
				Blackboard->Keys.Add(NewEntry);
				Entry = &Blackboard->Keys.Last();
			}
			else if (!Entry->KeyType || Entry->KeyType->GetClass() != KeyClass)
			{
				Entry->KeyType = NewObject<UBlackboardKeyType>(Blackboard, KeyClass);
			}

			if (UBlackboardKeyType_Object* ObjectKey = Cast<UBlackboardKeyType_Object>(Entry->KeyType))
			{
				ObjectKey->BaseClass = ObjectBaseClass ? ObjectBaseClass : AActor::StaticClass();
			}
		};

		EnsureKey(TEXT("SelfActor"), UBlackboardKeyType_Object::StaticClass(), AActor::StaticClass());
		EnsureKey(TEXT("TargetActor"), UBlackboardKeyType_Object::StaticClass(), AActor::StaticClass());
		EnsureKey(TEXT("LastKnownLocation"), UBlackboardKeyType_Vector::StaticClass());
		EnsureKey(TEXT("PatrolLocation"), UBlackboardKeyType_Vector::StaticClass());
		EnsureKey(TEXT("PatrolIndex"), UBlackboardKeyType_Int::StaticClass());
		EnsureKey(TEXT("IsInvestigating"), UBlackboardKeyType_Bool::StaticClass());
		AddReportLine(Report, TEXT("BB_Enemy keys ensured"));
		return SaveObjectPackage(Blackboard, Report, TEXT("BB_Enemy"));
	}

	bool EnsurePlayerTag(FString& Report)
	{
		UBlueprint* PlayerBP = LoadObject<UBlueprint>(nullptr, TEXT("/Game/FirstPerson/Blueprints/BP_FirstPersonCharacter.BP_FirstPersonCharacter"));
		UClass* PlayerClass = LoadObject<UClass>(nullptr, TEXT("/Game/FirstPerson/Blueprints/BP_FirstPersonCharacter.BP_FirstPersonCharacter_C"));
		AActor* PlayerCDO = PlayerClass ? Cast<AActor>(PlayerClass->GetDefaultObject()) : nullptr;
		if (!PlayerBP || !PlayerCDO)
		{
			AddReportLine(Report, TEXT("BP_FirstPersonCharacter missing"));
			return false;
		}

		PlayerCDO->Modify();
		if (!PlayerCDO->Tags.Contains(TEXT("Player")))
		{
			PlayerCDO->Tags.Add(TEXT("Player"));
			AddReportLine(Report, TEXT("Player tag added to BP_FirstPersonCharacter"));
		}
		else
		{
			AddReportLine(Report, TEXT("Player tag already present"));
		}
		return CompileAndSaveBlueprint(PlayerBP, Report, TEXT("BP_FirstPersonCharacter"));
	}

	bool EnsureEnemyPlaceholder(UBlueprint* EnemyBP, UClass* ControllerClass, FString& Report)
	{
		if (!EnemyBP)
		{
			AddReportLine(Report, TEXT("BP_EnemyPlaceholder missing"));
			return false;
		}

		EnemyBP->Modify();

		FEdGraphPinType ActorArrayPin;
		ActorArrayPin.PinCategory = UEdGraphSchema_K2::PC_Object;
		ActorArrayPin.PinSubCategoryObject = AActor::StaticClass();
		ActorArrayPin.ContainerType = EPinContainerType::Array;
		EnsureBlueprintVariable(EnemyBP, TEXT("PatrolPoints"), ActorArrayPin, FString(), true, Report);

		FEdGraphPinType FloatPin;
		FloatPin.PinCategory = UEdGraphSchema_K2::PC_Real;
		FloatPin.PinSubCategory = UEdGraphSchema_K2::PC_Float;
		EnsureBlueprintVariable(EnemyBP, TEXT("FireRate"), FloatPin, TEXT("0.5"), false, Report);
		EnsureBlueprintVariable(EnemyBP, TEXT("AttackRange"), FloatPin, TEXT("2000.0"), false, Report);

		CompileAndSaveBlueprint(EnemyBP, Report, TEXT("BP_EnemyPlaceholder pre-defaults"));

		if (EnemyBP->GeneratedClass)
		{
			if (ACharacter* EnemyCDO = Cast<ACharacter>(EnemyBP->GeneratedClass->GetDefaultObject()))
			{
				EnemyCDO->Modify();
				EnemyCDO->AIControllerClass = ControllerClass;
				EnemyCDO->AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
				AddReportLine(Report, TEXT("Enemy AI controller and auto possess defaults set"));
			}
		}

		SetFloatDefaultOnCDO(EnemyBP, TEXT("FireRate"), 0.5f, Report);
		SetFloatDefaultOnCDO(EnemyBP, TEXT("AttackRange"), 2000.0f, Report);

		USCS_Node* MeshNode = EnsureComponentNode<UStaticMeshComponent>(EnemyBP, TEXT("PlaceholderMesh"), Report, TEXT("BP_EnemyPlaceholder"));
		if (MeshNode)
		{
			UStaticMeshComponent* MeshTemplate = Cast<UStaticMeshComponent>(MeshNode->ComponentTemplate);
			if (MeshTemplate)
			{
				MeshTemplate->Modify();
				MeshTemplate->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
				MeshTemplate->SetRelativeLocation(FVector(0.0, 0.0, -40.0));
				MeshTemplate->SetRelativeScale3D(FVector(0.75, 0.75, 1.5));
			}
		}

		return CompileAndSaveBlueprint(EnemyBP, Report, TEXT("BP_EnemyPlaceholder"));
	}

	bool BuildFireAtTargetFunction(UBlueprint* EnemyBP, FString& Report)
	{
		if (!EnemyBP)
		{
			return false;
		}

		UEdGraph* Graph = RecreateFunctionGraph(EnemyBP, TEXT("FireAtTarget"));
		const UEdGraphSchema_K2* Schema = Graph ? Cast<UEdGraphSchema_K2>(Graph->GetSchema()) : nullptr;
		UK2Node_FunctionEntry* Entry = FindFunctionEntry(Graph);
		if (!Graph || !Schema || !Entry)
		{
			AddReportLine(Report, TEXT("FireAtTarget graph creation failed"));
			return false;
		}

		Entry->NodePosX = -900;
		Entry->NodePosY = -80;
		FEdGraphPinType ActorPin;
		ActorPin.PinCategory = UEdGraphSchema_K2::PC_Object;
		ActorPin.PinSubCategoryObject = AActor::StaticClass();
		Entry->CreateUserDefinedPin(TEXT("TargetActor"), ActorPin, EGPD_Output, false);
		UEdGraphPin* TargetActorPin = FindPinLoose(Entry, { TEXT("TargetActor") }, TEXT("Target"));

		UK2Node_CallFunction* IsValid = SpawnCallNode(Graph, UKismetSystemLibrary::StaticClass()->FindFunctionByName(TEXT("IsValid")), -650, -160);
		UK2Node_IfThenElse* ValidBranch = SpawnNodeBasic<UK2Node_IfThenElse>(Graph, -430, -110);
		UK2Node_CallFunction* SelfLocation = SpawnCallNode(Graph, AActor::StaticClass()->FindFunctionByName(TEXT("K2_GetActorLocation")), -430, 170);
		UK2Node_CallFunction* TargetLocation = SpawnCallNode(Graph, AActor::StaticClass()->FindFunctionByName(TEXT("K2_GetActorLocation")), -430, 330);
		UK2Node_CallFunction* LookAt = SpawnCallNode(Graph, UKismetMathLibrary::StaticClass()->FindFunctionByName(TEXT("FindLookAtRotation")), -160, 240);
		UK2Node_CallFunction* SetRotation = SpawnCallNode(Graph, AActor::StaticClass()->FindFunctionByName(TEXT("K2_SetActorRotation")), 90, -110);
		UK2Node_CallFunction* Trace = SpawnCallNode(Graph, UKismetSystemLibrary::StaticClass()->FindFunctionByName(TEXT("LineTraceSingle")), 320, -110);
		UK2Node_CallFunction* BreakHit = SpawnCallNode(Graph, UGameplayStatics::StaticClass()->FindFunctionByName(TEXT("BreakHitResult")), 560, 150);
		UK2Node_CallFunction* ActorHasTag = SpawnCallNode(Graph, AActor::StaticClass()->FindFunctionByName(TEXT("ActorHasTag")), 790, 20);
		UK2Node_IfThenElse* HitBranch = SpawnNodeBasic<UK2Node_IfThenElse>(Graph, 1010, -110);
		UK2Node_CallFunction* Print = SpawnCallNode(Graph, UKismetSystemLibrary::StaticClass()->FindFunctionByName(TEXT("PrintString")), 1230, -110);

		ConnectExec(Schema, Entry, ValidBranch);
		ConnectPins(Schema, IsValid ? IsValid->GetReturnValuePin() : nullptr, ValidBranch ? ValidBranch->GetConditionPin() : nullptr);
		ConnectExec(Schema, ValidBranch, SetRotation);
		ConnectExec(Schema, SetRotation, Trace);
		ConnectExec(Schema, Trace, HitBranch);
		ConnectExec(Schema, HitBranch, Print);

		ConnectPins(Schema, TargetActorPin, FindPinLoose(IsValid, { TEXT("Object") }, TEXT("Object")));
		ConnectPins(Schema, TargetActorPin, FindPinLoose(TargetLocation, { TEXT("self"), TEXT("Target") }, TEXT("Target")));
		ConnectPins(Schema, FindPinLoose(SelfLocation, { TEXT("ReturnValue") }, TEXT("Return")), FindPinLoose(LookAt, { TEXT("Start") }, TEXT("Start")));
		ConnectPins(Schema, FindPinLoose(TargetLocation, { TEXT("ReturnValue") }, TEXT("Return")), FindPinLoose(LookAt, { TEXT("Target") }, TEXT("Target")));
		ConnectPins(Schema, FindPinLoose(LookAt, { TEXT("ReturnValue") }, TEXT("Return")), FindPinLoose(SetRotation, { TEXT("NewRotation") }, TEXT("Rotation")));

		ConnectPins(Schema, FindPinLoose(SelfLocation, { TEXT("ReturnValue") }, TEXT("Return")), FindPinLoose(Trace, { TEXT("Start") }, TEXT("Start")));
		ConnectPins(Schema, FindPinLoose(TargetLocation, { TEXT("ReturnValue") }, TEXT("Return")), FindPinLoose(Trace, { TEXT("End") }, TEXT("End")));
		SetPinDefault(FindPinLoose(Trace, { TEXT("TraceChannel") }, TEXT("Trace")), TEXT("TraceTypeQuery1"));
		SetPinDefault(FindPinLoose(Trace, { TEXT("DrawDebugType") }, TEXT("Draw")), TEXT("ForDuration"));
		SetPinDefaultBool(FindPinLoose(Trace, { TEXT("bIgnoreSelf") }, TEXT("Ignore")), true);

		ConnectPins(Schema, FindPinLoose(Trace, { TEXT("OutHit") }, TEXT("Hit")), FindPinLoose(BreakHit, { TEXT("Hit") }, TEXT("Hit")));
		ConnectPins(Schema, FindPinLoose(BreakHit, { TEXT("HitActor") }, TEXT("Actor")), FindPinLoose(ActorHasTag, { TEXT("self"), TEXT("Target") }, TEXT("Target")));
		SetPinDefaultName(FindPinLoose(ActorHasTag, { TEXT("Tag") }, TEXT("Tag")), TEXT("Player"));
		ConnectPins(Schema, ActorHasTag ? ActorHasTag->GetReturnValuePin() : nullptr, HitBranch ? HitBranch->GetConditionPin() : nullptr);
		SetPinDefault(FindPinLoose(Print, { TEXT("InString") }, TEXT("String")), TEXT("Enemy fired"));

		AddReportLine(Report, TEXT("FireAtTarget graph rebuilt"));
		return CompileAndSaveBlueprint(EnemyBP, Report, TEXT("BP_EnemyPlaceholder FireAtTarget"));
	}

	bool EnsurePatrolPoint(UBlueprint* PatrolBP, FString& Report)
	{
		if (!PatrolBP)
		{
			AddReportLine(Report, TEXT("BP_PatrolPoint missing"));
			return false;
		}

		PatrolBP->Modify();
		EnsureComponentNode<UBillboardComponent>(PatrolBP, TEXT("Billboard"), Report, TEXT("BP_PatrolPoint"));
		USCS_Node* SphereNode = EnsureComponentNode<UStaticMeshComponent>(PatrolBP, TEXT("PatrolPointMesh"), Report, TEXT("BP_PatrolPoint"));
		if (SphereNode)
		{
			UStaticMeshComponent* SphereTemplate = Cast<UStaticMeshComponent>(SphereNode->ComponentTemplate);
			if (SphereTemplate)
			{
				SphereTemplate->Modify();
				SphereTemplate->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere")));
				SphereTemplate->SetRelativeScale3D(FVector(0.25, 0.25, 0.25));
			}
		}
		return CompileAndSaveBlueprint(PatrolBP, Report, TEXT("BP_PatrolPoint"));
	}

	bool BuildTaskClearLastKnown(UBlueprint* TaskBP, FString& Report)
	{
		if (!TaskBP)
		{
			return false;
		}

		EnsureNameVariable(TaskBP, TEXT("LastKnownLocationKey"), TEXT("LastKnownLocation"), Report);
		UEdGraph* Graph = FBlueprintEditorUtils::FindEventGraph(TaskBP);
		const UEdGraphSchema_K2* Schema = Graph ? Cast<UEdGraphSchema_K2>(Graph->GetSchema()) : nullptr;
		if (!Graph || !Schema)
		{
			return false;
		}
		ClearGraphNodes(Graph);

		UK2Node_Event* Event = SpawnOverrideEvent(Graph, UBTTask_BlueprintBase::StaticClass(), TEXT("ReceiveExecuteAI"), -800, -80);
		UK2Node_CallFunction* GetBB = SpawnCallNode(Graph, UAIBlueprintHelperLibrary::StaticClass()->FindFunctionByName(TEXT("GetBlackboard")), -560, 80);
		UK2Node_CallFunction* Clear = SpawnCallNode(Graph, UBlackboardComponent::StaticClass()->FindFunctionByName(TEXT("ClearValue")), -330, -80);
		UK2Node_CallFunction* Finish = SpawnCallNode(Graph, UBTTask_BlueprintBase::StaticClass()->FindFunctionByName(TEXT("FinishExecute")), -90, -80);

		ConnectExec(Schema, Event, Clear);
		ConnectExec(Schema, Clear, Finish);
		ConnectPins(Schema, FindPinLoose(Event, { TEXT("OwnerController") }, TEXT("Owner")), FindPinLoose(GetBB, { TEXT("Target") }, TEXT("Target")));
		ConnectPins(Schema, GetBB ? GetBB->GetReturnValuePin() : nullptr, FindPinLoose(Clear, { TEXT("self"), TEXT("Target") }, TEXT("Target")));
		ConnectKeyPin(TaskBP, Graph, Schema, FindPinLoose(Clear, { TEXT("KeyName") }, TEXT("Key")), TEXT("LastKnownLocationKey"), FVector2D(-560, -160), Report);
		SetPinDefaultBool(FindPinLoose(Finish, { TEXT("bSuccess") }, TEXT("Success")), true);

		AddReportLine(Report, TEXT("BTTask_ClearLastKnownLocation graph rebuilt"));
		return CompileAndSaveBlueprint(TaskBP, Report, TEXT("BTTask_ClearLastKnownLocation"));
	}

	bool BuildTaskFireAtTarget(UBlueprint* TaskBP, UClass* EnemyClass, FString& Report)
	{
		if (!TaskBP || !EnemyClass)
		{
			return false;
		}

		EnsureNameVariable(TaskBP, TEXT("TargetActorKey"), TEXT("TargetActor"), Report);
		UEdGraph* Graph = FBlueprintEditorUtils::FindEventGraph(TaskBP);
		const UEdGraphSchema_K2* Schema = Graph ? Cast<UEdGraphSchema_K2>(Graph->GetSchema()) : nullptr;
		UFunction* FireFunction = EnemyClass->FindFunctionByName(TEXT("FireAtTarget"));
		if (!Graph || !Schema || !FireFunction)
		{
			AddReportLine(Report, TEXT("BTTask_FireAtTarget missing graph/schema/fire function"));
			return false;
		}
		ClearGraphNodes(Graph);

		UK2Node_Event* Event = SpawnOverrideEvent(Graph, UBTTask_BlueprintBase::StaticClass(), TEXT("ReceiveExecuteAI"), -900, -80);
		UK2Node_CallFunction* GetBB = SpawnCallNode(Graph, UAIBlueprintHelperLibrary::StaticClass()->FindFunctionByName(TEXT("GetBlackboard")), -670, 90);
		UK2Node_CallFunction* GetTarget = SpawnCallNode(Graph, UBlackboardComponent::StaticClass()->FindFunctionByName(TEXT("GetValueAsObject")), -430, 20);
		UK2Node_DynamicCast* CastEnemy = SpawnNodeBasic<UK2Node_DynamicCast>(Graph, -420, -180);
		CastEnemy->TargetType = EnemyClass;
		CastEnemy->ReconstructNode();
		UK2Node_CallFunction* Fire = SpawnCallNode(Graph, FireFunction, -150, -170);
		UK2Node_CallFunction* Finish = SpawnCallNode(Graph, UBTTask_BlueprintBase::StaticClass()->FindFunctionByName(TEXT("FinishExecute")), 120, -170);

		ConnectExec(Schema, Event, CastEnemy);
		ConnectPins(Schema, CastEnemy ? CastEnemy->GetValidCastPin() : nullptr, FindExecPin(Schema, Fire, EGPD_Input));
		ConnectExec(Schema, Fire, Finish);
		ConnectPins(Schema, FindPinLoose(Event, { TEXT("OwnerController") }, TEXT("Owner")), FindPinLoose(GetBB, { TEXT("Target") }, TEXT("Target")));
		ConnectPins(Schema, GetBB ? GetBB->GetReturnValuePin() : nullptr, FindPinLoose(GetTarget, { TEXT("self"), TEXT("Target") }, TEXT("Target")));
		ConnectKeyPin(TaskBP, Graph, Schema, FindPinLoose(GetTarget, { TEXT("KeyName") }, TEXT("Key")), TEXT("TargetActorKey"), FVector2D(-660, 10), Report);
		ConnectPins(Schema, FindPinLoose(Event, { TEXT("ControlledPawn") }, TEXT("Pawn")), CastEnemy ? CastEnemy->GetCastSourcePin() : nullptr);
		ConnectPins(Schema, CastEnemy ? CastEnemy->GetCastResultPin() : nullptr, FindPinLoose(Fire, { TEXT("self"), TEXT("Target") }, TEXT("Target")));
		ConnectPins(Schema, GetTarget ? GetTarget->GetReturnValuePin() : nullptr, FindPinLoose(Fire, { TEXT("TargetActor") }, TEXT("TargetActor")));
		SetPinDefaultBool(FindPinLoose(Finish, { TEXT("bSuccess") }, TEXT("Success")), true);

		AddReportLine(Report, TEXT("BTTask_FireAtTarget graph rebuilt"));
		return CompileAndSaveBlueprint(TaskBP, Report, TEXT("BTTask_FireAtTarget"));
	}

	bool BuildTaskSetNextPatrolPoint(UBlueprint* TaskBP, UClass* EnemyClass, FString& Report)
	{
		if (!TaskBP || !EnemyClass)
		{
			return false;
		}

		EnsureNameVariable(TaskBP, TEXT("PatrolIndexKey"), TEXT("PatrolIndex"), Report);
		EnsureNameVariable(TaskBP, TEXT("PatrolLocationKey"), TEXT("PatrolLocation"), Report);
		UEdGraph* Graph = FBlueprintEditorUtils::FindEventGraph(TaskBP);
		const UEdGraphSchema_K2* Schema = Graph ? Cast<UEdGraphSchema_K2>(Graph->GetSchema()) : nullptr;
		if (!Graph || !Schema)
		{
			return false;
		}
		ClearGraphNodes(Graph);

		UK2Node_Event* Event = SpawnOverrideEvent(Graph, UBTTask_BlueprintBase::StaticClass(), TEXT("ReceiveExecuteAI"), -1200, -80);
		UK2Node_DynamicCast* CastEnemy = SpawnNodeBasic<UK2Node_DynamicCast>(Graph, -960, -100);
		CastEnemy->TargetType = EnemyClass;
		CastEnemy->ReconstructNode();
		UK2Node_CallFunction* GetBB = SpawnCallNode(Graph, UAIBlueprintHelperLibrary::StaticClass()->FindFunctionByName(TEXT("GetBlackboard")), -960, 150);
		UK2Node_CallFunction* GetIndex = SpawnCallNode(Graph, UBlackboardComponent::StaticClass()->FindFunctionByName(TEXT("GetValueAsInt")), -700, 110);
		UK2Node_VariableGet* GetPatrolPoints = Schema->SpawnVariableGetNode(FVector2D(-700, -180), Graph, TEXT("PatrolPoints"), EnemyClass);
		UK2Node_CallArrayFunction* Length = SpawnArrayCallNode(Graph, UKismetArrayLibrary::StaticClass()->FindFunctionByName(TEXT("Array_Length")), -450, -180);
		UK2Node_CallFunction* Greater = SpawnCallNode(Graph, UKismetMathLibrary::StaticClass()->FindFunctionByName(TEXT("Greater_IntInt")), -230, -230);
		UK2Node_IfThenElse* HasPointsBranch = SpawnNodeBasic<UK2Node_IfThenElse>(Graph, -10, -100);
		UK2Node_CallArrayFunction* ArrayGet = SpawnArrayCallNode(Graph, UKismetArrayLibrary::StaticClass()->FindFunctionByName(TEXT("Array_Get")), 210, -170);
		UK2Node_CallFunction* PointLocation = SpawnCallNode(Graph, AActor::StaticClass()->FindFunctionByName(TEXT("K2_GetActorLocation")), 450, -170);
		UK2Node_CallFunction* SetPatrolLocation = SpawnCallNode(Graph, UBlackboardComponent::StaticClass()->FindFunctionByName(TEXT("SetValueAsVector")), 690, -100);
		UK2Node_CallFunction* AddOne = SpawnCallNode(Graph, UKismetMathLibrary::StaticClass()->FindFunctionByName(TEXT("Add_IntInt")), 690, 140);
		UK2Node_CallFunction* Modulo = SpawnCallNode(Graph, UKismetMathLibrary::StaticClass()->FindFunctionByName(TEXT("Percent_IntInt")), 910, 130);
		UK2Node_CallFunction* SetIndex = SpawnCallNode(Graph, UBlackboardComponent::StaticClass()->FindFunctionByName(TEXT("SetValueAsInt")), 1130, -100);
		UK2Node_CallFunction* Finish = SpawnCallNode(Graph, UBTTask_BlueprintBase::StaticClass()->FindFunctionByName(TEXT("FinishExecute")), 1370, -100);

		ConnectExec(Schema, Event, CastEnemy);
		ConnectPins(Schema, CastEnemy ? CastEnemy->GetValidCastPin() : nullptr, FindExecPin(Schema, HasPointsBranch, EGPD_Input));
		ConnectExec(Schema, HasPointsBranch, SetPatrolLocation);
		ConnectExec(Schema, SetPatrolLocation, SetIndex);
		ConnectExec(Schema, SetIndex, Finish);

		ConnectPins(Schema, FindPinLoose(Event, { TEXT("ControlledPawn") }, TEXT("Pawn")), CastEnemy ? CastEnemy->GetCastSourcePin() : nullptr);
		ConnectPins(Schema, FindPinLoose(Event, { TEXT("OwnerController") }, TEXT("Owner")), FindPinLoose(GetBB, { TEXT("Target") }, TEXT("Target")));
		ConnectPins(Schema, GetBB ? GetBB->GetReturnValuePin() : nullptr, FindPinLoose(GetIndex, { TEXT("self"), TEXT("Target") }, TEXT("Target")));
		ConnectKeyPin(TaskBP, Graph, Schema, FindPinLoose(GetIndex, { TEXT("KeyName") }, TEXT("Key")), TEXT("PatrolIndexKey"), FVector2D(-930, 60), Report);
		ConnectPins(Schema, CastEnemy ? CastEnemy->GetCastResultPin() : nullptr, FindPinLoose(GetPatrolPoints, { TEXT("self"), TEXT("Target") }, TEXT("Target")));
		UEdGraphPin* PatrolArrayPin = GetVariableOutputPin(GetPatrolPoints);
		ConnectPins(Schema, PatrolArrayPin, FindPinLoose(Length, { TEXT("TargetArray") }, TEXT("Array")));
		ConnectPins(Schema, Length ? Length->GetReturnValuePin() : nullptr, FindPinLoose(Greater, { TEXT("A") }, TEXT("A")));
		SetPinDefault(FindPinLoose(Greater, { TEXT("B") }, TEXT("B")), TEXT("0"));
		ConnectPins(Schema, Greater ? Greater->GetReturnValuePin() : nullptr, HasPointsBranch ? HasPointsBranch->GetConditionPin() : nullptr);

		ConnectPins(Schema, PatrolArrayPin, FindPinLoose(ArrayGet, { TEXT("TargetArray") }, TEXT("Array")));
		ConnectPins(Schema, GetIndex ? GetIndex->GetReturnValuePin() : nullptr, FindPinLoose(ArrayGet, { TEXT("Index") }, TEXT("Index")));
		ConnectPins(Schema, FindPinLoose(ArrayGet, { TEXT("Item") }, TEXT("Item")), FindPinLoose(PointLocation, { TEXT("self"), TEXT("Target") }, TEXT("Target")));
		ConnectPins(Schema, GetBB ? GetBB->GetReturnValuePin() : nullptr, FindPinLoose(SetPatrolLocation, { TEXT("self"), TEXT("Target") }, TEXT("Target")));
		ConnectKeyPin(TaskBP, Graph, Schema, FindPinLoose(SetPatrolLocation, { TEXT("KeyName") }, TEXT("Key")), TEXT("PatrolLocationKey"), FVector2D(470, -40), Report);
		ConnectPins(Schema, FindPinLoose(PointLocation, { TEXT("ReturnValue") }, TEXT("Return")), FindPinLoose(SetPatrolLocation, { TEXT("VectorValue") }, TEXT("Vector")));

		ConnectPins(Schema, GetIndex ? GetIndex->GetReturnValuePin() : nullptr, FindPinLoose(AddOne, { TEXT("A") }, TEXT("A")));
		SetPinDefault(FindPinLoose(AddOne, { TEXT("B") }, TEXT("B")), TEXT("1"));
		ConnectPins(Schema, AddOne ? AddOne->GetReturnValuePin() : nullptr, FindPinLoose(Modulo, { TEXT("A") }, TEXT("A")));
		ConnectPins(Schema, Length ? Length->GetReturnValuePin() : nullptr, FindPinLoose(Modulo, { TEXT("B") }, TEXT("B")));
		ConnectPins(Schema, GetBB ? GetBB->GetReturnValuePin() : nullptr, FindPinLoose(SetIndex, { TEXT("self"), TEXT("Target") }, TEXT("Target")));
		ConnectKeyPin(TaskBP, Graph, Schema, FindPinLoose(SetIndex, { TEXT("KeyName") }, TEXT("Key")), TEXT("PatrolIndexKey"), FVector2D(910, -40), Report);
		ConnectPins(Schema, Modulo ? Modulo->GetReturnValuePin() : nullptr, FindPinLoose(SetIndex, { TEXT("IntValue") }, TEXT("Int")));
		SetPinDefaultBool(FindPinLoose(Finish, { TEXT("bSuccess") }, TEXT("Success")), true);

		if (Length)
		{
			Length->NotifyPinConnectionListChanged(FindPinLoose(Length, { TEXT("TargetArray") }, TEXT("Array")));
		}
		if (ArrayGet)
		{
			ArrayGet->NotifyPinConnectionListChanged(FindPinLoose(ArrayGet, { TEXT("TargetArray") }, TEXT("Array")));
		}

		AddReportLine(Report, TEXT("BTTask_SetNextPatrolPoint graph rebuilt"));
		return CompileAndSaveBlueprint(TaskBP, Report, TEXT("BTTask_SetNextPatrolPoint"));
	}

	bool EnsureAIController(UBlueprint* ControllerBP, UBehaviorTree* Tree, FString& Report)
	{
		if (!ControllerBP)
		{
			return false;
		}

		ControllerBP->Modify();
		USCS_Node* PerceptionNode = EnsureComponentNode<UAIPerceptionComponent>(ControllerBP, TEXT("AIPerception"), Report, TEXT("BP_EnemyAIController"));
		if (PerceptionNode)
		{
			UAIPerceptionComponent* Perception = Cast<UAIPerceptionComponent>(PerceptionNode->ComponentTemplate);
			if (Perception)
			{
				Perception->Modify();
				UAISenseConfig_Sight* Sight = NewObject<UAISenseConfig_Sight>(Perception, TEXT("SightConfig"));
				Sight->SightRadius = 2000.0f;
				Sight->LoseSightRadius = 2500.0f;
				Sight->PeripheralVisionAngleDegrees = 80.0f;
				Sight->DetectionByAffiliation.bDetectNeutrals = true;
				Sight->DetectionByAffiliation.bDetectEnemies = true;
				Sight->DetectionByAffiliation.bDetectFriendlies = false;
				Perception->ConfigureSense(*Sight);
				Perception->SetDominantSense(UAISense_Sight::StaticClass());
				AddReportLine(Report, TEXT("AI Perception Sight config set"));
			}
		}

		EnsureNameVariable(ControllerBP, TEXT("TargetActorKey"), TEXT("TargetActor"), Report);
		EnsureNameVariable(ControllerBP, TEXT("LastKnownLocationKey"), TEXT("LastKnownLocation"), Report);
		WireBlackboardKeyPins(ControllerBP, Report);

		if (Tree)
		{
			UEdGraph* Graph = FBlueprintEditorUtils::FindEventGraph(ControllerBP);
			const UEdGraphSchema_K2* Schema = Graph ? Cast<UEdGraphSchema_K2>(Graph->GetSchema()) : nullptr;
			if (Graph && Schema)
			{
				for (UEdGraphNode* Node : Graph->Nodes)
				{
					if (UK2Node_CallFunction* Call = Cast<UK2Node_CallFunction>(Node))
					{
						if (Call->GetFunctionName() == TEXT("RunBehaviorTree"))
						{
							SetPinDefaultObject(Schema, FindPinLoose(Call, { TEXT("BTAsset") }, TEXT("BT")), Tree);
							AddReportLine(Report, TEXT("RunBehaviorTree BTAsset set to BT_Enemy"));
						}
					}
				}
			}
		}

		return CompileAndSaveBlueprint(ControllerBP, Report, TEXT("BP_EnemyAIController"));
	}

	bool BuildBehaviorTree(UBehaviorTree* Tree, UBlackboardData* Blackboard, UClass* FireTaskClass, UClass* SetPatrolTaskClass, UClass* ClearLastKnownClass, FString& Report)
	{
		if (!Tree || !Blackboard || !FireTaskClass || !SetPatrolTaskClass || !ClearLastKnownClass)
		{
			AddReportLine(Report, TEXT("BT_Enemy build skipped because an asset/class is missing"));
			return false;
		}

		Tree->Modify();
		Tree->BlackboardAsset = Blackboard;
		Tree->RootDecorators.Empty();
		Tree->RootDecoratorOps.Empty();

		UBTComposite_Selector* Selector = NewObject<UBTComposite_Selector>(Tree, TEXT("BT_Selector_Root"));
		UBTComposite_Sequence* Attack = NewObject<UBTComposite_Sequence>(Tree, TEXT("BT_Sequence_Attack"));
		UBTComposite_Sequence* Investigate = NewObject<UBTComposite_Sequence>(Tree, TEXT("BT_Sequence_Investigate"));
		UBTComposite_Sequence* Patrol = NewObject<UBTComposite_Sequence>(Tree, TEXT("BT_Sequence_Patrol"));

		UBTTask_RotateToFaceBBEntry* Rotate = NewObject<UBTTask_RotateToFaceBBEntry>(Tree, TEXT("BT_Rotate_TargetActor"));
		SetBlackboardKeySelector(Rotate, TEXT("TargetActor"), Blackboard);
		SetStructFloatDefault(Rotate, TEXT("Precision"), 10.0f);
		UBTTaskNode* FireTask = NewObject<UBTTaskNode>(Tree, FireTaskClass, TEXT("BTTask_FireAtTarget_Node"));
		UBTTask_Wait* AttackWait = NewObject<UBTTask_Wait>(Tree, TEXT("BT_Wait_Attack"));
		AttackWait->WaitTime = FValueOrBBKey_Float(0.4f);

		UBTTask_MoveTo* MoveToLastKnown = NewObject<UBTTask_MoveTo>(Tree, TEXT("BT_MoveTo_LastKnownLocation"));
		SetBlackboardKeySelector(MoveToLastKnown, TEXT("LastKnownLocation"), Blackboard);
		UBTTask_Wait* InvestigateWait = NewObject<UBTTask_Wait>(Tree, TEXT("BT_Wait_Investigate"));
		InvestigateWait->WaitTime = FValueOrBBKey_Float(4.0f);
		UBTTaskNode* ClearTask = NewObject<UBTTaskNode>(Tree, ClearLastKnownClass, TEXT("BTTask_ClearLastKnownLocation_Node"));

		UBTTaskNode* SetPatrolTask = NewObject<UBTTaskNode>(Tree, SetPatrolTaskClass, TEXT("BTTask_SetNextPatrolPoint_Node"));
		UBTTask_MoveTo* MoveToPatrol = NewObject<UBTTask_MoveTo>(Tree, TEXT("BT_MoveTo_PatrolLocation"));
		SetBlackboardKeySelector(MoveToPatrol, TEXT("PatrolLocation"), Blackboard);
		UBTTask_Wait* PatrolWait = NewObject<UBTTask_Wait>(Tree, TEXT("BT_Wait_Patrol"));
		PatrolWait->WaitTime = FValueOrBBKey_Float(1.5f);

		Attack->Children.Reset();
		Attack->Children.Add(MakeTaskChild(Rotate));
		Attack->Children.Add(MakeTaskChild(FireTask));
		Attack->Children.Add(MakeTaskChild(AttackWait));

		Investigate->Children.Reset();
		Investigate->Children.Add(MakeTaskChild(MoveToLastKnown));
		Investigate->Children.Add(MakeTaskChild(InvestigateWait));
		Investigate->Children.Add(MakeTaskChild(ClearTask));

		Patrol->Children.Reset();
		Patrol->Children.Add(MakeTaskChild(SetPatrolTask));
		Patrol->Children.Add(MakeTaskChild(MoveToPatrol));
		Patrol->Children.Add(MakeTaskChild(PatrolWait));

		Selector->Children.Reset();
		Selector->Children.Add(MakeCompositeChild(Attack, MakeBlackboardDecorator(Tree, Blackboard, TEXT("TargetActor"))));
		Selector->Children.Add(MakeCompositeChild(Investigate, MakeBlackboardDecorator(Tree, Blackboard, TEXT("LastKnownLocation"))));
		Selector->Children.Add(MakeCompositeChild(Patrol));
		Tree->RootNode = Selector;

		if (Tree->BTGraph)
		{
			Tree->BTGraph->Modify();
			ClearGraphNodes(Tree->BTGraph);
		}
		else
		{
			Tree->BTGraph = NewObject<UBehaviorTreeGraph>(Tree, TEXT("BT_EnemyGraph"));
		}

		if (UBehaviorTreeGraph* Graph = Cast<UBehaviorTreeGraph>(Tree->BTGraph))
		{
			Graph->Modify();
			const UEdGraphSchema* Schema = Graph->GetSchema();
			if (Schema)
			{
				Schema->CreateDefaultNodesForGraph(*Graph);
			}
			Graph->SpawnMissingNodes();
			Graph->UpdateAsset();
			AddReportLine(Report, TEXT("BT_Enemy graph rebuilt from runtime tree"));
		}

		return SaveObjectPackage(Tree, Report, TEXT("BT_Enemy"));
	}

	AActor* FindActorByLabel(UWorld* World, const FString& Label)
	{
		if (!World)
		{
			return nullptr;
		}

		for (TActorIterator<AActor> It(World); It; ++It)
		{
			AActor* Actor = *It;
			if (Actor && Actor->GetActorLabel() == Label)
			{
				return Actor;
			}
		}
		return nullptr;
	}

	AActor* SpawnOrFindActor(UWorld* World, UClass* Class, const FString& Label, const FVector& Location, const FRotator& Rotation)
	{
		if (!World || !Class)
		{
			return nullptr;
		}

		if (AActor* Existing = FindActorByLabel(World, Label))
		{
			Existing->Modify();
			Existing->SetActorLocation(Location);
			Existing->SetActorRotation(Rotation);
			return Existing;
		}

		AActor* Actor = World->SpawnActor<AActor>(Class, FTransform(Rotation, Location));
		if (Actor)
		{
			Actor->SetActorLabel(Label);
		}
		return Actor;
	}

	bool AssignPatrolPoints(AActor* EnemyActor, const TArray<AActor*>& PatrolActors, FString& Report)
	{
		if (!EnemyActor)
		{
			return false;
		}

		FArrayProperty* ArrayProp = FindFProperty<FArrayProperty>(EnemyActor->GetClass(), TEXT("PatrolPoints"));
		FObjectProperty* InnerProp = ArrayProp ? CastField<FObjectProperty>(ArrayProp->Inner) : nullptr;
		if (!ArrayProp || !InnerProp)
		{
			AddReportLine(Report, TEXT("Placed enemy PatrolPoints property missing"));
			return false;
		}

		EnemyActor->Modify();
		void* ArrayPtr = ArrayProp->ContainerPtrToValuePtr<void>(EnemyActor);
		FScriptArrayHelper Helper(ArrayProp, ArrayPtr);
		Helper.EmptyAndAddValues(PatrolActors.Num());
		for (int32 Index = 0; Index < PatrolActors.Num(); ++Index)
		{
			InnerProp->SetObjectPropertyValue(Helper.GetRawPtr(Index), PatrolActors[Index]);
		}
		AddReportLine(Report, FString::Printf(TEXT("Assigned %d PatrolPoints on placed enemy"), PatrolActors.Num()));
		return true;
	}

	FVector FindFloorLocation(UWorld* World, const FVector& Candidate, float FallbackZ)
	{
		if (!World)
		{
			return FVector(Candidate.X, Candidate.Y, FallbackZ);
		}

		FHitResult Hit;
		const FVector TraceStart = Candidate + FVector(0, 0, 1500);
		const FVector TraceEnd = Candidate - FVector(0, 0, 4000);
		FCollisionQueryParams Params(SCENE_QUERY_STAT(CodexEnemyTestFloorTrace), false);
		if (World->LineTraceSingleByChannel(Hit, TraceStart, TraceEnd, ECC_WorldStatic, Params) && Hit.bBlockingHit)
		{
			return Hit.Location + FVector(0, 0, 96);
		}

		return FVector(Candidate.X, Candidate.Y, FallbackZ);
	}

	bool HasVisiblePrimitive(AActor* Actor)
	{
		if (!Actor)
		{
			return false;
		}

		TArray<UPrimitiveComponent*> PrimitiveComponents;
		Actor->GetComponents<UPrimitiveComponent>(PrimitiveComponents);
		for (UPrimitiveComponent* Primitive : PrimitiveComponents)
		{
			if (Primitive && Primitive->IsVisible() && !Primitive->bHiddenInGame)
			{
				return true;
			}
		}
		return false;
	}

	bool DuplicateFirstPersonMapIfNeeded(FString& Report, bool bForceRecreate = false)
	{
		const FString SourcePackage = TEXT("/Game/FirstPerson/Lvl_FirstPerson");
		const FString TargetPackage = TEXT("/Game/_Game/Maps/M_EnemyTest");
		const FString SourceMapFileName = FPackageName::LongPackageNameToFilename(SourcePackage, FPackageName::GetMapPackageExtension());
		const FString TargetMapFileName = FPackageName::LongPackageNameToFilename(TargetPackage, FPackageName::GetMapPackageExtension());

		const bool bSourceFound = FPaths::FileExists(SourceMapFileName);
		AddReportLine(Report, FString::Printf(TEXT("Lvl_FirstPerson found: %s"), bSourceFound ? TEXT("yes") : TEXT("no")));
		if (!bSourceFound)
		{
			return false;
		}

		if (FPaths::FileExists(TargetMapFileName) && !bForceRecreate)
		{
			AddReportLine(Report, TEXT("M_EnemyTest already exists; updating enemy setup in existing map"));
			return true;
		}
		if (bForceRecreate)
		{
			AddReportLine(Report, TEXT("M_EnemyTest is being recreated from Lvl_FirstPerson"));
		}

		if (!FEditorFileUtils::LoadMap(SourceMapFileName, true, true))
		{
			AddReportLine(Report, TEXT("Failed to load Lvl_FirstPerson as template"));
			return false;
		}

		UWorld* TemplateWorld = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
		if (!TemplateWorld)
		{
			AddReportLine(Report, TEXT("No editor world after loading Lvl_FirstPerson template"));
			return false;
		}

		TemplateWorld->MarkPackageDirty();
		const bool bSavedMap = FEditorFileUtils::SaveMap(TemplateWorld, TargetMapFileName);
		const bool bSavedMapData = FEditorFileUtils::SaveMapDataPackages(TemplateWorld, false);
		const bool bSavedDirty = FEditorFileUtils::SaveDirtyPackages(false, true, true);
		const bool bSavedCopy = bSavedMap && bSavedMapData && bSavedDirty;
		AddReportLine(Report, FString::Printf(TEXT("M_EnemyTest copied from Lvl_FirstPerson: %s"), bSavedCopy ? TEXT("ok") : TEXT("failed")));
		AddReportLine(Report, FString::Printf(TEXT("M_EnemyTest copy save details: map=%s mapData=%s dirtyPackages=%s"),
			bSavedMap ? TEXT("ok") : TEXT("failed"),
			bSavedMapData ? TEXT("ok") : TEXT("failed"),
			bSavedDirty ? TEXT("ok") : TEXT("failed")));
		return bSavedCopy;
	}

	bool SetupTestMap(UClass* EnemyClass, UClass* PatrolClass, FString& Report)
	{
		if (!DuplicateFirstPersonMapIfNeeded(Report))
		{
			return false;
		}

		const FString MapPackage = TEXT("/Game/_Game/Maps/M_EnemyTest");
		const FString MapFileName = FPackageName::LongPackageNameToFilename(MapPackage, FPackageName::GetMapPackageExtension());
		if (!FEditorFileUtils::LoadMap(MapFileName, false, true))
		{
			AddReportLine(Report, TEXT("Failed to load M_EnemyTest"));
			return false;
		}

		UWorld* World = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
		if (!World)
		{
			AddReportLine(Report, TEXT("No editor world after loading M_EnemyTest"));
			return false;
		}

		APlayerStart* PlayerStart = nullptr;
		for (TActorIterator<APlayerStart> It(World); It; ++It)
		{
			PlayerStart = *It;
			break;
		}

		if (!PlayerStart)
		{
			AddReportLine(Report, TEXT("M_EnemyTest PlayerStart found: no"));
			if (DuplicateFirstPersonMapIfNeeded(Report, true) && FEditorFileUtils::LoadMap(MapFileName, false, true))
			{
				World = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
				if (World)
				{
					for (TActorIterator<APlayerStart> It(World); It; ++It)
					{
						PlayerStart = *It;
						break;
					}
				}
			}
			if (!PlayerStart)
			{
				AddReportLine(Report, TEXT("M_EnemyTest PlayerStart found after recreate: no"));
				return false;
			}
			AddReportLine(Report, TEXT("M_EnemyTest PlayerStart found after recreate: yes"));
		}

		const FVector PlayerLocation = PlayerStart->GetActorLocation();
		FVector Forward = PlayerStart->GetActorForwardVector();
		FVector Right = PlayerStart->GetActorRightVector();
		if (Forward.IsNearlyZero())
		{
			Forward = FVector::ForwardVector;
		}
		if (Right.IsNearlyZero())
		{
			Right = FVector::RightVector;
		}
		Forward.Z = 0;
		Right.Z = 0;
		Forward.Normalize();
		Right.Normalize();

		TArray<FVector> Directions;
		Directions.Add(Forward);
		Directions.Add(Right);
		Directions.Add(-Right);
		Directions.Add(-Forward);
		Directions.Add((Forward + Right).GetSafeNormal());
		Directions.Add((Forward - Right).GetSafeNormal());

		FVector EnemyLocation = PlayerLocation + Forward * 700.0;
		for (const FVector& Direction : Directions)
		{
			if (Direction.IsNearlyZero())
			{
				continue;
			}

			const FVector Candidate = PlayerLocation + Direction * 700.0;
			const FVector FloorCandidate = FindFloorLocation(World, Candidate, PlayerLocation.Z);
			if (FVector::Dist2D(PlayerLocation, FloorCandidate) >= 550.0)
			{
				EnemyLocation = FloorCandidate;
				break;
			}
		}

		AActor* Enemy = SpawnOrFindActor(World, EnemyClass, TEXT("Codex_EnemyTest_Enemy"), EnemyLocation, PlayerStart->GetActorRotation());
		if (Enemy)
		{
			Enemy->Modify();
			Enemy->SetActorLocation(EnemyLocation);
			Enemy->SetActorHiddenInGame(false);
		}

		const FVector PatrolLocation1 = FindFloorLocation(World, EnemyLocation + Forward * 180.0, EnemyLocation.Z);
		const FVector PatrolLocation2 = FindFloorLocation(World, EnemyLocation + Right * 520.0, EnemyLocation.Z);
		const FVector PatrolLocation3 = FindFloorLocation(World, EnemyLocation - Forward * 520.0, EnemyLocation.Z);

		TArray<AActor*> PatrolActors;
		PatrolActors.Add(SpawnOrFindActor(World, PatrolClass, TEXT("Codex_EnemyTest_PatrolPoint_1"), PatrolLocation1, FRotator::ZeroRotator));
		PatrolActors.Add(SpawnOrFindActor(World, PatrolClass, TEXT("Codex_EnemyTest_PatrolPoint_2"), PatrolLocation2, FRotator::ZeroRotator));
		PatrolActors.Add(SpawnOrFindActor(World, PatrolClass, TEXT("Codex_EnemyTest_PatrolPoint_3"), PatrolLocation3, FRotator::ZeroRotator));
		PatrolActors.RemoveAll([](AActor* Actor) { return Actor == nullptr; });

		for (AActor* PatrolActor : PatrolActors)
		{
			if (PatrolActor)
			{
				PatrolActor->Modify();
				PatrolActor->SetActorHiddenInGame(false);
			}
		}

		const bool bPatrolAssigned = AssignPatrolPoints(Enemy, PatrolActors, Report);

		FBox TestArea(ForceInit);
		TestArea += PlayerLocation;
		TestArea += EnemyLocation;
		for (AActor* PatrolActor : PatrolActors)
		{
			if (PatrolActor)
			{
				TestArea += PatrolActor->GetActorLocation();
			}
		}

		const FVector BoxCenter = TestArea.GetCenter();
		const FVector BoxExtent = TestArea.GetExtent() + FVector(1000, 1000, 400);
		ANavMeshBoundsVolume* NavVolume = Cast<ANavMeshBoundsVolume>(SpawnOrFindActor(World, ANavMeshBoundsVolume::StaticClass(), TEXT("Codex_EnemyTest_NavMeshBounds"), BoxCenter + FVector(0, 0, 120), FRotator::ZeroRotator));
		if (NavVolume)
		{
			NavVolume->Modify();
			NavVolume->SetActorLocation(BoxCenter + FVector(0, 0, 120));
			NavVolume->SetActorScale3D(FVector(
				FMath::Max(BoxExtent.X / 100.0, 12.0),
				FMath::Max(BoxExtent.Y / 100.0, 12.0),
				FMath::Max(BoxExtent.Z / 100.0, 5.0)));
		}

		const float DistanceToPlayer = Enemy ? FVector::Dist(PlayerLocation, Enemy->GetActorLocation()) : 0.0f;
		const bool bEnemyVisible = HasVisiblePrimitive(Enemy);
		const bool bNavCoversArea = NavVolume != nullptr;

		AddReportLine(Report, FString::Printf(TEXT("M_EnemyTest PlayerStart location: %s"), *PlayerLocation.ToCompactString()));
		AddReportLine(Report, FString::Printf(TEXT("Enemy actor label: %s object=%s"), Enemy ? *Enemy->GetActorLabel() : TEXT("missing"), Enemy ? *Enemy->GetName() : TEXT("missing")));
		AddReportLine(Report, FString::Printf(TEXT("Enemy class path: %s"), EnemyClass ? *EnemyClass->GetPathName() : TEXT("missing")));
		AddReportLine(Report, FString::Printf(TEXT("Enemy location: %s"), Enemy ? *Enemy->GetActorLocation().ToCompactString() : TEXT("missing")));
		AddReportLine(Report, FString::Printf(TEXT("PlayerStart to enemy distance: %.1f"), DistanceToPlayer));
		for (int32 Index = 0; Index < PatrolActors.Num(); ++Index)
		{
			AActor* PatrolActor = PatrolActors[Index];
			AddReportLine(Report, FString::Printf(TEXT("PatrolPoint %d: %s object=%s location=%s"),
				Index + 1,
				PatrolActor ? *PatrolActor->GetActorLabel() : TEXT("missing"),
				PatrolActor ? *PatrolActor->GetName() : TEXT("missing"),
				PatrolActor ? *PatrolActor->GetActorLocation().ToCompactString() : TEXT("missing")));
		}
		AddReportLine(Report, FString::Printf(TEXT("Enemy PatrolPoints array assigned: %s"), bPatrolAssigned ? TEXT("yes") : TEXT("no")));
		AddReportLine(Report, FString::Printf(TEXT("NavMeshBoundsVolume exists and covers test area: %s"), bNavCoversArea ? TEXT("yes") : TEXT("no")));
		AddReportLine(Report, FString::Printf(TEXT("NavMeshBoundsVolume location: %s scale: %s"),
			NavVolume ? *NavVolume->GetActorLocation().ToCompactString() : TEXT("missing"),
			NavVolume ? *NavVolume->GetActorScale3D().ToCompactString() : TEXT("missing")));
		AddReportLine(Report, FString::Printf(TEXT("Enemy visible primitive found: %s"), bEnemyVisible ? TEXT("yes") : TEXT("no")));

		World->MarkPackageDirty();
		const bool bSavedMap = FEditorFileUtils::SaveMap(World, MapFileName);
		const bool bSavedMapData = FEditorFileUtils::SaveMapDataPackages(World, false);
		const bool bSavedDirty = FEditorFileUtils::SaveDirtyPackages(false, true, true);
		const bool bSaved = bSavedMap && bSavedMapData && bSavedDirty;
		AddReportLine(Report, FString::Printf(TEXT("M_EnemyTest setup save: %s"), bSaved ? TEXT("ok") : TEXT("failed")));
		AddReportLine(Report, FString::Printf(TEXT("M_EnemyTest save details: map=%s mapData=%s dirtyPackages=%s"),
			bSavedMap ? TEXT("ok") : TEXT("failed"),
			bSavedMapData ? TEXT("ok") : TEXT("failed"),
			bSavedDirty ? TEXT("ok") : TEXT("failed")));
		return bSaved && bPatrolAssigned && bEnemyVisible && bNavCoversArea;
	}
}

UCodexEnemyAISetupCommandlet::UCodexEnemyAISetupCommandlet()
{
	IsClient = false;
	IsEditor = true;
	IsServer = false;
	LogToConsole = true;
}

int32 UCodexEnemyAISetupCommandlet::Main(const FString& Params)
{
	FString Report;
	AddReportLine(Report, TEXT("Codex Enemy AI completion helper started"));
	AddReportLine(Report, TEXT("Guide read: _CodexTools/RemainingManualEnemyAISetup.md"));

	UBlackboardData* Blackboard = LoadObject<UBlackboardData>(nullptr, TEXT("/Game/_Game/Blueprints/AI/BB_Enemy.BB_Enemy"));
	UBehaviorTree* Tree = LoadObject<UBehaviorTree>(nullptr, TEXT("/Game/_Game/Blueprints/AI/BT_Enemy.BT_Enemy"));
	UBlueprint* EnemyBP = LoadObject<UBlueprint>(nullptr, TEXT("/Game/_Game/Blueprints/Enemy/BP_EnemyPlaceholder.BP_EnemyPlaceholder"));
	UBlueprint* ControllerBP = LoadObject<UBlueprint>(nullptr, TEXT("/Game/_Game/Blueprints/AI/BP_EnemyAIController.BP_EnemyAIController"));
	UBlueprint* PatrolBP = LoadObject<UBlueprint>(nullptr, TEXT("/Game/_Game/Blueprints/AI/BP_PatrolPoint.BP_PatrolPoint"));
	UBlueprint* TaskClearBP = LoadObject<UBlueprint>(nullptr, TEXT("/Game/_Game/Blueprints/AI/BTTask_ClearLastKnownLocation.BTTask_ClearLastKnownLocation"));
	UBlueprint* TaskFireBP = LoadObject<UBlueprint>(nullptr, TEXT("/Game/_Game/Blueprints/AI/BTTask_FireAtTarget.BTTask_FireAtTarget"));
	UBlueprint* TaskPatrolBP = LoadObject<UBlueprint>(nullptr, TEXT("/Game/_Game/Blueprints/AI/BTTask_SetNextPatrolPoint.BTTask_SetNextPatrolPoint"));
	UClass* ControllerClass = LoadObject<UClass>(nullptr, TEXT("/Game/_Game/Blueprints/AI/BP_EnemyAIController.BP_EnemyAIController_C"));

	bool bAllOk = true;
	bAllOk &= EnsurePlayerTag(Report);
	bAllOk &= EnsureBlackboardKeys(Blackboard, Report);
	bAllOk &= EnsureAIController(ControllerBP, Tree, Report);
	bAllOk &= EnsureEnemyPlaceholder(EnemyBP, ControllerClass, Report);
	bAllOk &= BuildFireAtTargetFunction(EnemyBP, Report);
	bAllOk &= EnsurePatrolPoint(PatrolBP, Report);

	UClass* EnemyClass = LoadObject<UClass>(nullptr, TEXT("/Game/_Game/Blueprints/Enemy/BP_EnemyPlaceholder.BP_EnemyPlaceholder_C"));
	bAllOk &= BuildTaskClearLastKnown(TaskClearBP, Report);
	bAllOk &= BuildTaskFireAtTarget(TaskFireBP, EnemyClass, Report);
	bAllOk &= BuildTaskSetNextPatrolPoint(TaskPatrolBP, EnemyClass, Report);

	UClass* FireTaskClass = LoadObject<UClass>(nullptr, TEXT("/Game/_Game/Blueprints/AI/BTTask_FireAtTarget.BTTask_FireAtTarget_C"));
	UClass* PatrolTaskClass = LoadObject<UClass>(nullptr, TEXT("/Game/_Game/Blueprints/AI/BTTask_SetNextPatrolPoint.BTTask_SetNextPatrolPoint_C"));
	UClass* ClearTaskClass = LoadObject<UClass>(nullptr, TEXT("/Game/_Game/Blueprints/AI/BTTask_ClearLastKnownLocation.BTTask_ClearLastKnownLocation_C"));
	bAllOk &= BuildBehaviorTree(Tree, Blackboard, FireTaskClass, PatrolTaskClass, ClearTaskClass, Report);

	UClass* PatrolClass = LoadObject<UClass>(nullptr, TEXT("/Game/_Game/Blueprints/AI/BP_PatrolPoint.BP_PatrolPoint_C"));
	EnemyClass = LoadObject<UClass>(nullptr, TEXT("/Game/_Game/Blueprints/Enemy/BP_EnemyPlaceholder.BP_EnemyPlaceholder_C"));
	bAllOk &= SetupTestMap(EnemyClass, PatrolClass, Report);

	AddReportLine(Report, bAllOk ? TEXT("COMPLETION RESULT: ok") : TEXT("COMPLETION RESULT: incomplete or errors"));
	FFileHelper::SaveStringToFile(Report, ReportPath);
	FFileHelper::SaveStringToFile(Report, LegacyReportPath);
	return bAllOk ? 0 : 2;
}
