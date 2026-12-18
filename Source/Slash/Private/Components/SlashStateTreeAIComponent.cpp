#include "Components/SlashStateTreeAIComponent.h"

#include "StateTree.h"

USlashStateTreeAIComponent::USlashStateTreeAIComponent(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	PrimaryComponentTick.bCanEverTick = true;

	// Should be started by its owner with its own StateTree asset.
	SetStartLogicAutomatically(false);
}

void USlashStateTreeAIComponent::StartStateTree(UStateTree* StateTree)
{
	if (!IsValid(StateTree))
	{
		return;
	}

	// SetStateTree won't change a running tree
	if (IsRunning())
	{
		StopLogic(TEXT("Switching StateTree"));
	}

	SetStateTree(StateTree);
	StartLogic();
}

void USlashStateTreeAIComponent::StopStateTree()
{
	StopLogic(TEXT("Stopped by code"));
	SetStateTree(nullptr);
}
