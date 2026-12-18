#include "StateTrees/Tasks/SlashUpdateMovementSpeedTask.h"

#include "Enemy/Enemy.h"
#include "SlashLogCategories.h"
#include "StateTrees/SlashStateTreeUtils.h"

#include "GameFramework/CharacterMovementComponent.h"

EStateTreeRunStatus USlashUpdateMovementSpeedTask::EnterState(FStateTreeExecutionContext& Context,
                                                              const FStateTreeTransitionResult& Transition)
{
	Super::EnterState(Context, Transition);

	if (!IsValid(EnemyCharacter))
	{
		UE_LOG(LogSlashAI, Error, TEXT("USlashUpdateMovementSpeedTask: EnemyCharacter context is not valid"));
		return EStateTreeRunStatus::Failed;
	}

	if (UCharacterMovementComponent* Movement = EnemyCharacter->GetCharacterMovement(); IsValid(Movement))
	{
		Movement->MaxWalkSpeed = TargetMaxWalkSpeed;
		return EStateTreeRunStatus::Succeeded;
	}

	UE_LOG(LogSlashAI, Error, TEXT("USlashUpdateMovementSpeedTask: MovementComponent not valid"));
	return EStateTreeRunStatus::Failed;
}

#if WITH_EDITOR
FText USlashUpdateMovementSpeedTask::GetDescription(
	const FGuid& ID,
	FStateTreeDataView InstanceDataView,
	const IStateTreeBindingLookup& BindingLookup,
	EStateTreeNodeFormatting Formatting) const
{
	// InstanceDataView is this node itself for a Blueprint-base node. Its members can be read directly.
	const FName PropertyName = GET_MEMBER_NAME_CHECKED(USlashUpdateMovementSpeedTask, TargetMaxWalkSpeed);
	const FString BoundName = SlashStateTree::GetBindingSourceName(BindingLookup, ID, PropertyName);

	const FText FormatTemplate = FText::FromString(TEXT("Set Actor Max Walk Speed to {0}"));

	FFormatOrderedArguments Args;

	if (BoundName.IsEmpty())
	{
		Args.Add(FText::AsNumber(TargetMaxWalkSpeed));
	}
	else
	{
		Args.Add(FText::FromString(BoundName));
	}

	return FText::Format(FormatTemplate, Args);
}
#endif
