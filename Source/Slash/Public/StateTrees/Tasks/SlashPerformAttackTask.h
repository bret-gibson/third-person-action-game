#pragma once

#include "CoreMinimal.h"
#include "StateTrees/SlashMontageSectionSelectMode.h"
#include "StateTreeTaskBase.h"
#include "SlashPerformAttackTask.generated.h"

class AEnemy;
class UAnimMontage;

/** Instance data for the Perform Attack task */
USTRUCT(BlueprintType)
struct FSlashPerformAttackTaskInstanceData
{
	GENERATED_BODY()

	/** The enemy running this tree, from the StateTree's context */
	UPROPERTY(BlueprintReadOnly, Category = "Context")
	TObjectPtr<AEnemy> EnemyCharacter;

	/** Optional override - when empty, the enemy's own attack montage is used */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack")
	TObjectPtr<UAnimMontage> AttackMontageOverride;

	/** How the montage section is picked */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack")
	ESlashMontageSectionSelectMode SelectionMode = ESlashMontageSectionSelectMode::Random;

	/** The montage EnterState started, so ExitState can stop it if the attack is cut short */
	UPROPERTY()
	TObjectPtr<UAnimMontage> PlayingMontage;
};

/**
 * Plays one section of the enemy's attack montage and finishes when it ends:
 * Succeeded when it plays out, Failed when it's interrupted
 */
USTRUCT(meta = (DisplayName = "Perform Attack", Category = "Slash"))
struct SLASH_API FSlashPerformAttackTask : public FStateTreeTaskCommonBase
{
	GENERATED_BODY()

	FSlashPerformAttackTask()
	{
		bShouldCallTick = false;
	}

	using FInstanceDataType = FSlashPerformAttackTaskInstanceData;

	//~ FStateTreeNodeBase overrides
	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }

	//~ FStateTreeTaskBase overrides
	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context,
	                                       const FStateTreeTransitionResult& Transition) const override;
	virtual void ExitState(FStateTreeExecutionContext& Context,
	                       const FStateTreeTransitionResult& Transition) const override;

#if WITH_EDITOR
	//~ FStateTreeNodeBase overrides
	virtual FName GetIconName() const override { return FName(TEXT("StateTreeEditorStyle|Node.Animation")); }
	virtual FColor GetIconColor() const override { return UE::StateTree::Colors::Grey; }
	virtual FText GetDescription(
		const FGuid& ID,
		FStateTreeDataView InstanceDataView,
		const IStateTreeBindingLookup& BindingLookup,
		EStateTreeNodeFormatting Formatting = EStateTreeNodeFormatting::Text) const override;
#endif
};
