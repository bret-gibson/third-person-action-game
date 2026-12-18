#include "StateTrees/Evaluators/SlashPerceptionEvaluator.h"

#include "Characters/BaseCharacter.h"
#include "Components/SlashStateTreeAIComponent.h"
#include "Controllers/EnemyAIController.h"
#include "SlashLogCategories.h"

void USlashPerceptionEvaluator::TreeStart(FStateTreeExecutionContext& Context)
{
	Super::TreeStart(Context);

	// The StateTree fills in the Context properties from its context data before TreeStart runs
	if (!IsValid(AIController))
	{
		UE_LOG(LogSlashAI, Error,
		       TEXT("USlashPerceptionEvaluator: AIController isn't bound to the StateTree's context"));
		return;
	}

	// Unique binds since TreeStart runs again whenever the tree restarts
	AIController->OnSightStimulusDetected.AddUniqueDynamic(this, &USlashPerceptionEvaluator::HandleSightStimulus);
	AIController->OnStimulusForgotten.AddUniqueDynamic(this, &USlashPerceptionEvaluator::HandleStimulusForgotten);
	AIController->OnDamageStimulusDetected.AddUniqueDynamic(this, &USlashPerceptionEvaluator::HandleDamageStimulus);
	AIController->OnAcquiredTargetChanged.AddUniqueDynamic(this, &USlashPerceptionEvaluator::HandleTargetChanged);

	AcquiredTarget = AIController->GetAcquiredTarget();
}

void USlashPerceptionEvaluator::TreeStop(FStateTreeExecutionContext& Context)
{
	Super::TreeStop(Context);

	if (IsValid(AIController))
	{
		AIController->OnSightStimulusDetected.RemoveDynamic(this, &USlashPerceptionEvaluator::HandleSightStimulus);
		AIController->OnStimulusForgotten.RemoveDynamic(this, &USlashPerceptionEvaluator::HandleStimulusForgotten);
		AIController->OnDamageStimulusDetected.RemoveDynamic(this, &USlashPerceptionEvaluator::HandleDamageStimulus);
		AIController->OnAcquiredTargetChanged.RemoveDynamic(this, &USlashPerceptionEvaluator::HandleTargetChanged);
	}

	AcquiredTarget = nullptr;
}

void USlashPerceptionEvaluator::HandleSightStimulus(AActor* Actor, const FAIStimulus& Stimulus)
{
	if (!CanAcquireTarget(Actor))
	{
		return;
	}

	UE_LOG(LogSlashAI, Verbose, TEXT("USlashPerceptionEvaluator: %s saw %s"), *GetNameSafe(AIController->GetPawn()),
	       *GetNameSafe(Actor));

	AIController->SetAcquiredTarget(Actor);
}

void USlashPerceptionEvaluator::HandleStimulusForgotten(AActor* Actor)
{
	if (!IsValid(AIController) || Actor != AIController->GetAcquiredTarget())
	{
		return;
	}

	UE_LOG(LogSlashAI, Verbose, TEXT("USlashPerceptionEvaluator: %s forgot %s"), *GetNameSafe(AIController->GetPawn()),
	       *GetNameSafe(Actor));

	AIController->SetAcquiredTarget(nullptr);
}

void USlashPerceptionEvaluator::HandleDamageStimulus(AActor* Actor, const FAIStimulus& Stimulus)
{
	if (!CanAcquireTarget(Actor))
	{
		return;
	}

	UE_LOG(LogSlashAI, Verbose, TEXT("USlashPerceptionEvaluator: %s was damaged by %s"),
	       *GetNameSafe(AIController->GetPawn()), *GetNameSafe(Actor));

	AIController->SetAcquiredTarget(Actor);
}

void USlashPerceptionEvaluator::HandleTargetChanged()
{
	if (IsValid(AIController))
	{
		AcquiredTarget = AIController->GetAcquiredTarget();
		SendEvent(IsValid(AcquiredTarget) ? ESlashStateTreeEvent::TargetAcquired : ESlashStateTreeEvent::TargetLost);
	}
}

bool USlashPerceptionEvaluator::CanAcquireTarget(const AActor* Actor) const
{
	if (!IsValid(AIController) || !IsValid(Actor) || IsValid(AIController->GetAcquiredTarget()))
	{
		return false;
	}

	// Only characters can die. Any other actor passes this check and can still become the target.
	const ABaseCharacter* Character = Cast<ABaseCharacter>(Actor);
	return !IsValid(Character) || Character->IsAlive();
}

void USlashPerceptionEvaluator::SendEvent(const ESlashStateTreeEvent EventToSend)
{
	FGameplayTag EventTag;
	switch (EventToSend)
	{
	case ESlashStateTreeEvent::TargetAcquired:
		EventTag = FGameplayTag::RequestGameplayTag(FName(TEXT("StateTree.Event.TargetAcquired")));
		break;
	case ESlashStateTreeEvent::TargetLost:
		EventTag = FGameplayTag::RequestGameplayTag(FName(TEXT("StateTree.Event.TargetLost")));
		break;
	default:
		return; // Only the target events are sent from here
	}

	if (IsValid(AIController))
	{
		UE_LOG(LogSlashAI, Verbose, TEXT("USlashPerceptionEvaluator: %s sent %s"),
		       *GetNameSafe(AIController->GetPawn()),
		       *EventTag.ToString());
		AIController->GetStateTreeAIComponent()->SendStateTreeEvent(EventTag);
	}
}
