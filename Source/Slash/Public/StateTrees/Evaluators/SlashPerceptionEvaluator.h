#pragma once

#include "CoreMinimal.h"
#include "Blueprint/StateTreeEvaluatorBlueprintBase.h"
#include "StateTrees/SlashStateTreeEvents.h"
#include "Perception/AIPerceptionTypes.h"
#include "SlashPerceptionEvaluator.generated.h"

class AEnemyAIController;

/**
 * Picks the enemy's target from the AI controller's perception events and passes target changes
 * to the StateTree as events. Outputs the AI controller's AcquiredTarget.
 */
UCLASS(meta = (DisplayName = "AI Perception Evaluator", Category = "Slash"))
class SLASH_API USlashPerceptionEvaluator : public UStateTreeEvaluatorBlueprintBase
{
	GENERATED_BODY()

public:
	/** The enemy's AI controller, from the StateTree's context */
	UPROPERTY(BlueprintReadOnly, Category = "Context")
	TObjectPtr<AEnemyAIController> AIController;

	/** Mirrors the controller's AcquiredTarget so StateTree tasks can bind to it */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Output")
	TObjectPtr<AActor> AcquiredTarget;

protected:
	//~ UStateTreeEvaluatorBlueprintBase overrides
	virtual void TreeStart(FStateTreeExecutionContext& Context) override;
	virtual void TreeStop(FStateTreeExecutionContext& Context) override;

private:
	// Bound to the AI controller's perception delegates
	UFUNCTION()
	void HandleSightStimulus(AActor* Actor, const FAIStimulus& Stimulus);

	UFUNCTION()
	void HandleStimulusForgotten(AActor* Actor);

	UFUNCTION()
	void HandleDamageStimulus(AActor* Actor, const FAIStimulus& Stimulus);

	UFUNCTION()
	void HandleTargetChanged();

	/** True if Actor can become the target - there's no target yet, and Actor is valid and alive */
	bool CanAcquireTarget(const AActor* Actor) const;

	/** Sends the StateTree.Event gameplay tag that matches EventToSend */
	void SendEvent(const ESlashStateTreeEvent EventToSend);

public:
#if WITH_EDITOR
	//~ UStateTreeNodeBlueprintBase overrides
	virtual FText GetDescription(
		const FGuid& ID,
		FStateTreeDataView InstanceDataView,
		const IStateTreeBindingLookup& BindingLookup,
		EStateTreeNodeFormatting Formatting = EStateTreeNodeFormatting::Text) const override
	{
		return FText::FromString(TEXT("Picks a target from the AI controller's perception"));
	}
#endif
};
