#include "HUD/HealthBarComponent.h"

#include "Components/AttributeComponent.h"
#include "HUD/HealthBar.h"

void UHealthBarComponent::InitToPercent(const float InitialPercent)
{
	if (UHealthBar* HealthBar = GetHealthBarWidget(); IsValid(HealthBar))
	{
		HealthBar->AnimatedHealthBar.InitToPercent(InitialPercent);
	}
}

void UHealthBarComponent::BeginPlay()
{
	Super::BeginPlay();

	UAttributeComponent* AttributeComponent = GetOwner()->FindComponentByClass<UAttributeComponent>();
	if (ensureMsgf(IsValid(AttributeComponent), TEXT("UHealthBarComponent: owner %s has no UAttributeComponent"),
	               *GetNameSafe(GetOwner())))
	{
		AttributeComponent->OnHealthChanged.AddDynamic(this, &UHealthBarComponent::HandleHealthChanged);
	}

	ensureMsgf(IsValid(GetHealthBarWidget()),
	           TEXT("UHealthBarComponent: %s has no UHealthBar widget"),
	           *GetNameSafe(GetOwner()));
}

void UHealthBarComponent::HandleHealthChanged(const float NewHealthPercent, const float HealthBarFillSpeed)
{
	if (UHealthBar* HealthBar = GetHealthBarWidget(); IsValid(HealthBar))
	{
		HealthBar->AnimatedHealthBar.SetTarget(NewHealthPercent, HealthBarFillSpeed);
	}
}

UHealthBar* UHealthBarComponent::GetHealthBarWidget()
{
	if (!IsValid(HealthBarWidget))
	{
		HealthBarWidget = Cast<UHealthBar>(GetUserWidgetObject());

		// The widget's NativeConstruct may not have run yet, so wire the bars here too
		if (IsValid(HealthBarWidget))
		{
			HealthBarWidget->EnsureWired();
		}
	}
	return HealthBarWidget;
}
