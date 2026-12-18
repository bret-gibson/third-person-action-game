#pragma once

#include "CoreMinimal.h"
#include "Components/StateTreeAIComponent.h"
#include "SlashStateTreeAIComponent.generated.h"

/** StateTree AI component that can start a StateTree chosen at runtime, so each enemy can set its own tree */
UCLASS(ClassGroup = (Slash), meta = (BlueprintSpawnableComponent, DisplayName = "Slash State Tree AI Component"))
class SLASH_API USlashStateTreeAIComponent : public UStateTreeAIComponent
{
	GENERATED_BODY()

public:
	USlashStateTreeAIComponent(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

	/** Stops any running tree, then sets and starts the given one. Does nothing if StateTree is null. */
	UFUNCTION(BlueprintCallable, Category = "AI|State Tree")
	void StartStateTree(UStateTree* StateTree);

	/** Stops the running StateTree and clears it */
	UFUNCTION(BlueprintCallable, Category = "AI|State Tree")
	void StopStateTree();
};
