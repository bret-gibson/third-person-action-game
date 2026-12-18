#pragma once

#include "CoreMinimal.h"
#include "SlashLogCategories.h"
#include "Components/ProgressBar.h"

/**
 * A main bar plus a ghost bar behind it. On a loss the main bar drops right away and the ghost drains after a delay,
 * so the player can see how much was lost. Ticked by the widget that owns it.
 */
struct FAnimatedBar
{
	TWeakObjectPtr<UProgressBar> MainBar;
	TWeakObjectPtr<UProgressBar> GhostBar;

	/** Ghost drain speed, as a fraction of the bar per second */
	float GhostInterpSpeed = 5.f;

	/** Seconds after a loss before the ghost starts draining */
	float GhostDelay = 1.5f;

	/**
	 * Main bar fill speed on a gain, as a fraction of the bar per second. Set by SetTarget.
	 * At 0 the bar can't animate, so it snaps and logs a warning.
	 */
	float MainInterpSpeed = 0.f;

	float GhostDelayRemaining = 0.f;
	float Target = 1.f;

	// Set while a bar still has animating to do. The owner should only tick the struct while one of these is set.
	bool bIsMainDirty = false;
	bool bIsGhostDirty = false;

	void InitToPercent(const float InitialPercent)
	{
		if (!MainBar.IsValid() || !GhostBar.IsValid())
		{
			return;
		}

		MainBar->SetPercent(InitialPercent);
		GhostBar->SetPercent(InitialPercent);
		Target = InitialPercent;
		GhostDelayRemaining = 0.f;
		bIsMainDirty = false;
		bIsGhostDirty = false;
	}

	void Tick(const float DeltaTime)
	{
		if (!MainBar.IsValid() || !GhostBar.IsValid())
		{
			bIsMainDirty = false;
			bIsGhostDirty = false;
			return;
		}

		// Stays the same if the main bar isn't animating
		float NewMainBarPercent = MainBar->GetPercent();
		if (bIsMainDirty)
		{
			NewMainBarPercent = HandleMainBar(DeltaTime);
		}

		if (bIsGhostDirty)
		{
			HandleGhostBar(DeltaTime, NewMainBarPercent);
		}
	}

	/** Animates toward NewPercent. FillSpeed is the main bar's speed on a gain, as a fraction of the bar per second. */
	void SetTarget(const float NewPercent, const float FillSpeed)
	{
		if (!MainBar.IsValid() || !GhostBar.IsValid())
		{
			return;
		}

		MainInterpSpeed = FillSpeed;

		if (NewPercent > Target)
		{
			// Gain - the main bar animates up and the ghost follows it
			GhostBar->SetPercent(MainBar->GetPercent());
			GhostDelayRemaining = 0.f;
			bIsMainDirty = true;
		}
		else if (NewPercent < Target)
		{
			// Loss - the main bar snaps down and the ghost drains after a delay
			MainBar->SetPercent(NewPercent);
			GhostDelayRemaining = GhostDelay;
			bIsMainDirty = false;
		}

		Target = NewPercent;
		bIsGhostDirty = true;
	}

	/** Moves the main bar toward Target, snapping when it's close. Returns the new percent. */
	float HandleMainBar(const float DeltaTime)
	{
		const float MainPercent = MainBar->GetPercent();
		if (IsBarSettled(MainPercent))
		{
			MainBar->SetPercent(Target);
			bIsMainDirty = false;
		}
		else if (MainInterpSpeed > 0.f)
		{
			MainBar->SetPercent(FMath::FInterpConstantTo(MainPercent, Target, DeltaTime, MainInterpSpeed));
		}
		else
		{
			UE_LOG(LogSlash, Warning, TEXT("FAnimatedBar: MainInterpSpeed not set - bar cannot animate"));
			// Snap to Target so the bar doesn't stay dirty and tick forever
			MainBar->SetPercent(Target);
		}

		return MainBar->GetPercent();
	}

	/** On a loss, waits out the delay then drains to Target. On a gain, follows the main bar. */
	void HandleGhostBar(const float DeltaTime, const float NewMainPercent)
	{
		const float GhostPercent = GhostBar->GetPercent();

		if (GhostPercent > Target)
		{
			if (GhostDelayRemaining > 0.f)
			{
				GhostDelayRemaining -= DeltaTime;
			}
			else if (IsBarSettled(GhostPercent))
			{
				GhostBar->SetPercent(Target);
				bIsGhostDirty = false;
			}
			else
			{
				GhostBar->SetPercent(FMath::FInterpConstantTo(GhostPercent, Target, DeltaTime, GhostInterpSpeed));
			}
		}
		else
		{
			// Following a gain, which is only done once the main bar arrives
			GhostBar->SetPercent(NewMainPercent);
			if (IsBarSettled(NewMainPercent))
			{
				bIsGhostDirty = false;
			}
		}
	}

	bool IsBarSettled(const float CurrentPercent) const
	{
		return FMath::IsNearlyEqual(CurrentPercent, Target, 0.001f);
	}
};
