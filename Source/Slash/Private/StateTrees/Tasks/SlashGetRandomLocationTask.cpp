#include "StateTrees/Tasks/SlashGetRandomLocationTask.h"

#include "Enemy/Enemy.h"
#include "SlashLogCategories.h"
#include "StateTrees/SlashStateTreeUtils.h"

#include "NavigationSystem.h"
#include "StateTreeExecutionContext.h"

EStateTreeRunStatus FSlashGetRandomLocationTask::EnterState(FStateTreeExecutionContext& Context,
                                                            const FStateTreeTransitionResult& Transition) const
{
	FSlashGetRandomLocationTaskInstanceData& Data = Context.GetInstanceData(*this);

	if (!IsValid(Data.EnemyCharacter))
	{
		UE_LOG(LogSlashAI, Error, TEXT("FSlashGetRandomLocationTask: EnemyCharacter context is not valid"));
		return EStateTreeRunStatus::Failed;
	}

	UNavigationSystemV1* NavSys = FNavigationSystem::GetCurrent<UNavigationSystemV1>(
		Data.EnemyCharacter->GetWorld());

	if (!IsValid(NavSys))
	{
		UE_LOG(LogSlashAI, Error, TEXT("FSlashGetRandomLocationTask: No navigation system in the world"));
		return EStateTreeRunStatus::Failed;
	}

	const FVector Origin = Data.EnemyCharacter->GetActorLocation();
	FNavLocation NavLocation;

	const bool bFound = NavSys->GetRandomReachablePointInRadius(Origin, Data.SearchRadius, NavLocation);
	if (bFound)
	{
		Data.RandomLocation = NavLocation.Location;
		return EStateTreeRunStatus::Succeeded;
	}

	UE_LOG(LogSlashAI, Warning, TEXT("FSlashGetRandomLocationTask: Could not find random location"));
	return EStateTreeRunStatus::Failed;
}

#if WITH_EDITOR
FText FSlashGetRandomLocationTask::GetDescription(
	const FGuid& ID,
	FStateTreeDataView InstanceDataView,
	const IStateTreeBindingLookup& BindingLookup,
	EStateTreeNodeFormatting Formatting) const
{
	const FSlashGetRandomLocationTaskInstanceData* Data =
		InstanceDataView.GetPtr<FSlashGetRandomLocationTaskInstanceData>();

	if (!Data)
	{
		return FText::FromString(TEXT("Get Random Location"));
	}

	const FText FormatTemplate = FText::FromString(
		TEXT("Get random reachable location around the Context Actor, within {0} cm"));

	// Show what SearchRadius is bound to or the typed value if it isn't bound
	const FName PropertyName = GET_MEMBER_NAME_CHECKED(FSlashGetRandomLocationTaskInstanceData, SearchRadius);
	const FString BoundName = SlashStateTree::GetBindingSourceName(BindingLookup, ID, PropertyName);

	FFormatOrderedArguments Args;

	if (BoundName.IsEmpty())
	{
		Args.Add(FText::AsNumber(Data->SearchRadius));
	}
	else
	{
		Args.Add(FText::FromString(BoundName));
	}

	return FText::Format(FormatTemplate, Args);
}
#endif
