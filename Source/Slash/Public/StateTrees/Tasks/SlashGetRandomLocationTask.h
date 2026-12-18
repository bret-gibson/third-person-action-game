#pragma once

#include "CoreMinimal.h"
#include "StateTreeTaskBase.h"
#include "SlashGetRandomLocationTask.generated.h"

class AEnemy;

/** Instance data for the Get Random Location task */
USTRUCT(BlueprintType)
struct FSlashGetRandomLocationTaskInstanceData
{
	GENERATED_BODY()

	/** The enemy running this tree, from the StateTree's context */
	UPROPERTY(BlueprintReadOnly, Category = "Context")
	TObjectPtr<AEnemy> EnemyCharacter;

	/** Search radius around the enemy, in cm */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Task", meta = (ClampMin = "0"))
	float SearchRadius = 1000.f;

	/** A random point the enemy can reach on the navmesh */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Output")
	FVector RandomLocation = FVector::ZeroVector;
};

/** Picks a random point the enemy can reach on the navmesh within SearchRadius, e.g. for a patrol Move To */
USTRUCT(meta = (DisplayName = "Get Random Location", Category = "Slash"))
struct SLASH_API FSlashGetRandomLocationTask : public FStateTreeTaskCommonBase
{
	GENERATED_BODY()

	using FInstanceDataType = FSlashGetRandomLocationTaskInstanceData;

	//~ FStateTreeNodeBase overrides
	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }

	//~ FStateTreeTaskBase overrides
	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context,
	                                       const FStateTreeTransitionResult& Transition) const override;

#if WITH_EDITOR
	//~ FStateTreeNodeBase overrides
	virtual FName GetIconName() const override { return FName(TEXT("StateTreeEditorStyle|Node.Navigation")); }
	virtual FColor GetIconColor() const override { return UE::StateTree::Colors::Grey; }
	virtual FText GetDescription(
		const FGuid& ID,
		FStateTreeDataView InstanceDataView,
		const IStateTreeBindingLookup& BindingLookup,
		EStateTreeNodeFormatting Formatting = EStateTreeNodeFormatting::Text) const override;
#endif
};
