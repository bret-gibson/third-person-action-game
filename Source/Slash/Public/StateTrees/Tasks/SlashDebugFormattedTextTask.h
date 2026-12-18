#pragma once

#include "CoreMinimal.h"
#include "Blueprint/StateTreeTaskBlueprintBase.h"
#include "SlashDebugFormattedTextTask.generated.h"

/** Which value field of an FSlashDebugFormatParam holds the argument */
UENUM(BlueprintType)
enum class ESlashDebugParamType : uint8
{
	Float UMETA(DisplayName = "Float"),
	Int UMETA(DisplayName = "Int"),
	String UMETA(DisplayName = "String"),
	Name UMETA(DisplayName = "Name"),
	Text UMETA(DisplayName = "Text"),
	Bool UMETA(DisplayName = "Bool"),
};

/** One named argument for Debug Formatted Text: Key names the placeholder, Type picks the value used */
USTRUCT(BlueprintType)
struct FSlashDebugFormatParam
{
	GENERATED_BODY()

	/** Placeholder name in FormatText, e.g. Health for {Health} */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Param")
	FName Key;

	/** Which value slot to use */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Param")
	ESlashDebugParamType Type = ESlashDebugParamType::Float;

	/** Used when Type is Float */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Param")
	float FloatValue = 0.f;

	/** Used when Type is Int */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Param")
	int32 IntValue = 0;

	/** Used when Type is String */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Param")
	FString StringValue;

	/** Used when Type is Name */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Param")
	FName NameValue;

	/** Used when Type is Text */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Param")
	FText TextValue;

	/** Used when Type is Bool */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Param")
	bool BoolValue = false;
};

/**
 * Debug task that draws text at an actor for 2 seconds.
 * FormatText uses named {Key} placeholders, filled in from Params.
 */
UCLASS(meta = (DisplayName = "Debug Formatted Text", Category = "Slash"))
class SLASH_API USlashDebugFormattedTextTask : public UStateTreeTaskBlueprintBase
{
	GENERATED_BODY()

public:
	/** Text with named placeholders, e.g. "Health: {Health}" */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Task")
	FText FormatText = FText::FromString(TEXT("Type Something {Value}"));

	/** Values for the placeholders in FormatText */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Task")
	TArray<FSlashDebugFormatParam> Params;

	/** Actor to draw the text at */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	TObjectPtr<AActor> Actor;

	/** Also print the message to the screen */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Task", meta = (DisplayName = "Print To Screen"))
	bool bPrintToScreen = false;

	/** Where to draw the text, relative to Actor's location (world axes) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Task")
	FVector DrawOffset = FVector(0.f, 0.f, 100.f);

protected:
	//~ UStateTreeTaskBlueprintBase overrides
	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context,
	                                       const FStateTreeTransitionResult& Transition) override;

public:
#if WITH_EDITOR
	//~ UStateTreeNodeBlueprintBase overrides
	virtual FText GetDescription(
		const FGuid& ID,
		FStateTreeDataView InstanceDataView,
		const IStateTreeBindingLookup& BindingLookup,
		EStateTreeNodeFormatting Formatting = EStateTreeNodeFormatting::Text) const override
	{
		return FText::FromString(TEXT("Display Formatted Debug Text at Actor Location"));
	}
#endif
};
