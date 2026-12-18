#include "StateTrees/Tasks/SlashDebugFormattedTextTask.h"

#include "SlashLogCategories.h"

#include "DrawDebugHelpers.h"
#include "StateTreeExecutionContext.h"

EStateTreeRunStatus USlashDebugFormattedTextTask::EnterState(FStateTreeExecutionContext& Context,
                                                             const FStateTreeTransitionResult& Transition)
{
	UWorld* World = IsValid(Actor)
		                ? Actor->GetWorld()
		                : Context.GetWorld();

	if (!IsValid(World))
	{
		UE_LOG(LogSlashAI, Error, TEXT("USlashDebugFormattedTextTask: No valid World"));
		return EStateTreeRunStatus::Failed;
	}

	FFormatNamedArguments Args;
	for (const FSlashDebugFormatParam& Param : Params)
	{
		const FString KeyString = Param.Key.ToString();

		switch (Param.Type)
		{
		case ESlashDebugParamType::Float:
			Args.Add(KeyString, FFormatArgumentValue(Param.FloatValue));
			break;

		case ESlashDebugParamType::Int:
			Args.Add(KeyString, FFormatArgumentValue(Param.IntValue));
			break;

		case ESlashDebugParamType::String:
			Args.Add(KeyString, FFormatArgumentValue(FText::FromString(Param.StringValue)));
			break;

		case ESlashDebugParamType::Name:
			Args.Add(KeyString, FFormatArgumentValue(FText::FromName(Param.NameValue)));
			break;

		case ESlashDebugParamType::Text:
			Args.Add(KeyString, FFormatArgumentValue(Param.TextValue));
			break;

		case ESlashDebugParamType::Bool:
			Args.Add(KeyString, FFormatArgumentValue(Param.BoolValue));
			break;
		}
	}

	const FText FormattedText = FText::Format(FormatText, Args);
	const FString Message = FormattedText.ToString();

	DrawDebugString(World, DrawOffset, Message, Actor.Get(), FColor::Cyan, 2.f, true);

	if (bPrintToScreen && IsValid(GEngine))
	{
		GEngine->AddOnScreenDebugMessage(-1, 2.f, FColor::Cyan, Message);
	}

	return EStateTreeRunStatus::Succeeded;
}
