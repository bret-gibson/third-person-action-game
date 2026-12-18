#pragma once

#include "CoreMinimal.h"
#include "StateTreeTaskBase.h"
#include "SlashSetFocusTask.generated.h"

class AActor;
class AEnemyAIController;

/** Instance data for the Set Focus task */
USTRUCT(BlueprintType)
struct FSlashSetFocusTaskInstanceData
{
	GENERATED_BODY()

	/** The enemy's AI controller, from the StateTree's context */
	UPROPERTY(BlueprintReadOnly, Category = "Context")
	TObjectPtr<AEnemyAIController> AIController;

	/** The actor to look at while the state is active, usually bound to the acquired target */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	TObjectPtr<AActor> FocusActor;
};

/** Makes the AI controller focus on an actor while this state (or a child state) is active, and clears it on exit */
USTRUCT(meta = (DisplayName = "Set Focus Task", Category = "Slash"))
struct SLASH_API FSlashSetFocusTask : public FStateTreeTaskCommonBase
{
	GENERATED_BODY()

	FSlashSetFocusTask()
	{
		// State-like task: keep the focus while the tree moves between this state's child states
		bShouldStateChangeOnReselect = false;

		// Nothing to do per frame. The focus is set in EnterState and cleared in ExitState.
		bShouldCallTick = false;
	}

	using FInstanceDataType = FSlashSetFocusTaskInstanceData;

	//~ FStateTreeNodeBase overrides
	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }

	//~ FStateTreeTaskBase overrides
	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context,
	                                       const FStateTreeTransitionResult& Transition) const override;
	virtual void ExitState(FStateTreeExecutionContext& Context,
	                       const FStateTreeTransitionResult& Transition) const override;

#if WITH_EDITOR
	//~ FStateTreeNodeBase overrides
	virtual FName GetIconName() const override { return FName(TEXT("StateTreeEditorStyle|Node.Find")); }
	virtual FColor GetIconColor() const override { return UE::StateTree::Colors::Grey; }
	virtual FText GetDescription(
		const FGuid& ID,
		FStateTreeDataView InstanceDataView,
		const IStateTreeBindingLookup& BindingLookup,
		EStateTreeNodeFormatting Formatting = EStateTreeNodeFormatting::Text) const override;
#endif
};
