#pragma once

#include "CoreMinimal.h"
#include "Blueprint/StateTreeEvaluatorBlueprintBase.h"
#include "SlashPlayerEvaluator.generated.h"

class AEnemy;

/** Evaluates the player for the enemy StateTree, exposing the results as outputs for conditions and tasks */
UCLASS(meta = (DisplayName = "Player Evaluator", Category = "Slash"))
class SLASH_API USlashPlayerEvaluator : public UStateTreeEvaluatorBlueprintBase
{
	GENERATED_BODY()

public:
	/** Resets the outputs, used when there's no enemy or player to measure */
	void SetDefaultValues(FStateTreeExecutionContext& Context);

	/** The enemy running this tree, from the StateTree's context */
	UPROPERTY(BlueprintReadOnly, Category = "Context")
	TObjectPtr<AEnemy> EnemyCharacter;

	/** Distance from the enemy to the player in cm, or 0 when either is missing */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Output")
	float DistanceToPlayer = 0.f;

protected:
	//~ UStateTreeEvaluatorBlueprintBase overrides
	virtual void Tick(FStateTreeExecutionContext& Context, const float DeltaTime) override;
	virtual void TreeStop(FStateTreeExecutionContext& Context) override;

public:
#if WITH_EDITOR
	//~ UStateTreeNodeBlueprintBase overrides
	virtual FText GetDescription(
		const FGuid& ID,
		FStateTreeDataView InstanceDataView,
		const IStateTreeBindingLookup& BindingLookup,
		EStateTreeNodeFormatting Formatting = EStateTreeNodeFormatting::Text) const override
	{
		return FText::FromString(TEXT("Monitors the Player"));
	}
#endif
};
