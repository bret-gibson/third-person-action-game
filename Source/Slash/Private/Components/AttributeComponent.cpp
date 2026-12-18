#include "Components/AttributeComponent.h"

UAttributeComponent::UAttributeComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

bool UAttributeComponent::TryAddHealth(const float AddedHealth)
{
	if (Health >= MaxHealth || !IsAlive())
	{
		return false;
	}

	Health = FMath::Clamp(Health + AddedHealth, 0.f, MaxHealth);
	OnHealthChanged.Broadcast(GetHealthPercent(), GetHealthBarFillSpeed());
	return true;
}

void UAttributeComponent::ReceiveDamage(const float Damage)
{
	Health = FMath::Clamp(Health - Damage, 0.f, MaxHealth);
	OnHealthChanged.Broadcast(GetHealthPercent(), GetHealthBarFillSpeed());
}

bool UAttributeComponent::TryUseStamina(const float StaminaCost)
{
	if (Stamina < StaminaCost)
	{
		return false;
	}

	Stamina = FMath::Clamp(Stamina - StaminaCost, 0.f, MaxStamina);

	OnStaminaChanged.Broadcast(GetStaminaPercent(), GetStaminaRegenStepSpeed());

	StartStaminaRegen();

	return true;
}

void UAttributeComponent::StartStaminaRegen()
{
	if (AActor* Owner = GetOwner(); IsValid(Owner))
	{
		Owner->GetWorldTimerManager().SetTimer(StaminaRegenTimerHandle, this, &UAttributeComponent::RegenerateStamina,
		                                       StaminaRegenRate, true, StaminaRegenDelay);
	}
}

void UAttributeComponent::RegenerateStamina()
{
	Stamina = FMath::Clamp(Stamina + StaminaRegenAmount, 0.f, MaxStamina);

	OnStaminaChanged.Broadcast(GetStaminaPercent(), GetStaminaRegenStepSpeed());

	AActor* Owner = GetOwner();
	if (Stamina >= MaxStamina && IsValid(Owner))
	{
		Owner->GetWorldTimerManager().ClearTimer(StaminaRegenTimerHandle);
	}
}

float UAttributeComponent::GetHealthPercent() const
{
	return Health / MaxHealth;
}

float UAttributeComponent::GetStaminaPercent() const
{
	return Stamina / MaxStamina;
}

bool UAttributeComponent::IsAlive() const
{
	return Health > 0.f;
}
