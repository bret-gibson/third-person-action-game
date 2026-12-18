#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "StateTreeTaskBase.h"
#include "SlashSendEventTask.generated.h"

class AEnemy;

/** Instance data for the Send Event task */
USTRUCT(BlueprintType)
struct FSlashSendEventTaskInstanceData
{
	GENERATED_BODY()

	/** The enemy running this tree, from the StateTree's context */
	UPROPERTY(BlueprintReadOnly, Category = "Context")
	TObjectPtr<AEnemy> EnemyCharacter;

	/** The event to send */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Task")
	FGameplayTag EventTag;
};

/** Sends a gameplay-tag event to this enemy's StateTree, then finishes right away */
USTRUCT(meta = (DisplayName = "Send State Tree Event", Category = "Slash"))
struct SLASH_API FSlashSendEventTask : public FStateTreeTaskCommonBase
{
	GENERATED_BODY()

	using FInstanceDataType = FSlashSendEventTaskInstanceData;

	//~ FStateTreeNodeBase overrides
	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }

	//~ FStateTreeTaskBase overrides
	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context,
	                                       const FStateTreeTransitionResult& Transition) const override;

#if WITH_EDITOR
	//~ FStateTreeNodeBase overrides
	virtual FName GetIconName() const override { return FName(TEXT("StateTreeEditorStyle|Node.Event")); }
	virtual FColor GetIconColor() const override { return UE::StateTree::Colors::Grey; }
	virtual FText GetDescription(
		const FGuid& ID,
		FStateTreeDataView InstanceDataView,
		const IStateTreeBindingLookup& BindingLookup,
		EStateTreeNodeFormatting Formatting = EStateTreeNodeFormatting::Text) const override;
#endif
};
