#include "StateTrees/Tasks/SlashSetFocusTask.h"

#include "Controllers/EnemyAIController.h"
#include "SlashLogCategories.h"
#include "StateTrees/SlashStateTreeUtils.h"

#include "StateTreeExecutionContext.h"

EStateTreeRunStatus FSlashSetFocusTask::EnterState(FStateTreeExecutionContext& Context,
                                                   const FStateTreeTransitionResult& Transition) const
{
	const FSlashSetFocusTaskInstanceData& Data = Context.GetInstanceData(*this);

	if (IsValid(Data.AIController))
	{
		if (IsValid(Data.FocusActor))
		{
			Data.AIController->SetFocus(Data.FocusActor);
		}
	}
	else
	{
		UE_LOG(LogSlashAI, Error, TEXT("FSlashSetFocusTask: AIController context is not valid"));
	}

	// Never finishes on its own. Stays Running to hold the focus until the state exits.
	return EStateTreeRunStatus::Running;
}

void FSlashSetFocusTask::ExitState(FStateTreeExecutionContext& Context,
                                   const FStateTreeTransitionResult& Transition) const
{
	const FSlashSetFocusTaskInstanceData& Data = Context.GetInstanceData(*this);

	if (IsValid(Data.AIController))
	{
		Data.AIController->ClearFocus(EAIFocusPriority::Gameplay);
	}
}

#if WITH_EDITOR
FText FSlashSetFocusTask::GetDescription(
	const FGuid& ID,
	FStateTreeDataView InstanceDataView,
	const IStateTreeBindingLookup& BindingLookup,
	EStateTreeNodeFormatting Formatting) const
{
	const FSlashSetFocusTaskInstanceData* Data = InstanceDataView.GetPtr<FSlashSetFocusTaskInstanceData>();
	if (!Data)
	{
		return FText::FromString(TEXT("Set Focus Task"));
	}

	// Show the name of whatever FocusActor is bound to
	const FName PropertyName = GET_MEMBER_NAME_CHECKED(FSlashSetFocusTaskInstanceData, FocusActor);
	FString BoundName = SlashStateTree::GetBindingSourceName(BindingLookup, ID, PropertyName);

	if (BoundName.IsEmpty())
	{
		BoundName = TEXT("[Not Bound]");
	}

	const FText FormatTemplate = FText::FromString(TEXT("Set Focus to Actor {0}"));

	FFormatOrderedArguments Args;
	Args.Add(FText::FromString(BoundName));

	return FText::Format(FormatTemplate, Args);
}
#endif
