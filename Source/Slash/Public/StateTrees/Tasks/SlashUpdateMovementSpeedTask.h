#pragma once

#include "CoreMinimal.h"
#include "Blueprint/StateTreeTaskBlueprintBase.h"
#include "SlashUpdateMovementSpeedTask.generated.h"

class AEnemy;

/** Sets the enemy's max walk speed when the state is entered, so each state can move at its own speed */
UCLASS(meta = (DisplayName = "Update Movement Speed", Category = "Slash"))
class SLASH_API USlashUpdateMovementSpeedTask : public UStateTreeTaskBlueprintBase
{
	GENERATED_BODY()

public:
	/** The enemy running this tree, from the StateTree's context */
	UPROPERTY(BlueprintReadOnly, Category = "Context")
	TObjectPtr<AEnemy> EnemyCharacter;

	/** Max walk speed to set, in cm per second. It isn't restored when the state exits. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement", meta = (ClampMin = "0"))
	float TargetMaxWalkSpeed = 600.f;

protected:
	//~ UStateTreeTaskBlueprintBase overrides
	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context,
	                                       const FStateTreeTransitionResult& Transition) override;

public:
#if WITH_EDITOR
	//~ UStateTreeNodeBlueprintBase overrides
	virtual FText GetDescription(
		const FGuid& ID,
		FStateTreeDataView InstanceDataView,
		const IStateTreeBindingLookup& BindingLookup,
		EStateTreeNodeFormatting Formatting = EStateTreeNodeFormatting::Text) const override;
#endif
};
