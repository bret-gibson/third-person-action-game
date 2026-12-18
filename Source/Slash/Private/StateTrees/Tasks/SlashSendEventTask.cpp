#include "StateTrees/Tasks/SlashSendEventTask.h"

#include "Enemy/Enemy.h"
#include "SlashLogCategories.h"

#include "StateTreeExecutionContext.h"

EStateTreeRunStatus FSlashSendEventTask::EnterState(FStateTreeExecutionContext& Context,
                                                    const FStateTreeTransitionResult& Transition) const
{
	const FSlashSendEventTaskInstanceData& Data = Context.GetInstanceData(*this);

	// Finish right away, even when there's no tag to send
	if (!Data.EventTag.IsValid())
	{
		UE_LOG(LogSlashAI, Error, TEXT("FSlashSendEventTask: No EventTag set on the task"));
		return EStateTreeRunStatus::Succeeded;
	}

	UE_LOG(LogSlashAI, Verbose, TEXT("FSlashSendEventTask: %s sent %s"), *GetNameSafe(Data.EnemyCharacter),
	       *Data.EventTag.ToString());

	Context.SendEvent(Data.EventTag);
	return EStateTreeRunStatus::Succeeded;
}

#if WITH_EDITOR
FText FSlashSendEventTask::GetDescription(
	const FGuid& ID,
	FStateTreeDataView InstanceDataView,
	const IStateTreeBindingLookup& BindingLookup,
	EStateTreeNodeFormatting Formatting) const
{
	const FSlashSendEventTaskInstanceData* Data = InstanceDataView.GetPtr<FSlashSendEventTaskInstanceData>();

	if (!Data || !Data->EventTag.IsValid())
	{
		return FText::FromString(TEXT("Send Event Task (No Tag)"));
	}

	const FText FormatTemplate = FText::FromString(TEXT("Send Event: {0}"));

	FFormatOrderedArguments Args;
	Args.Add(FText::FromName(Data->EventTag.GetTagName()));

	return FText::Format(FormatTemplate, Args);
}
#endif
