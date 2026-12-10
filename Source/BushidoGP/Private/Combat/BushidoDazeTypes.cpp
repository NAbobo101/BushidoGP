#include "Combat/BushidoDazeTypes.h"

float FBushidoDazeRules::AfterHeadHit(float Daze, float HeadDamage, const FBushidoDazeSettings& S)
{
	return FMath::Clamp(Daze + FMath::Max(HeadDamage, 0.f) * S.DazePerHeadDamage, 0.f, 1.f);
}

float FBushidoDazeRules::Recover(float Daze, float DeltaSeconds, float SinceLastHeadHit, const FBushidoDazeSettings& S)
{
	if (SinceLastHeadHit < S.RecoveryDelay)
	{
		return Daze;
	}
	return FMath::Clamp(Daze - S.RecoveryRate * FMath::Max(DeltaSeconds, 0.f), 0.f, 1.f);
}

float FBushidoDazeRules::Wobble(float Daze, const FBushidoDazeSettings& S)
{
	const float Range = FMath::Max(1.f - S.WobbleThreshold, KINDA_SMALL_NUMBER);
	return FMath::Clamp((Daze - S.WobbleThreshold) / Range, 0.f, 1.f);
}

float FBushidoDazeRules::MoveSpeedMultiplier(float Daze, const FBushidoDazeSettings& S)
{
	return FMath::Lerp(1.f, S.MinMoveSpeed, Wobble(Daze, S));
}

float FBushidoDazeRules::StrikeTimeMultiplier(float Daze, const FBushidoDazeSettings& S)
{
	return 1.f + S.StrikeSlowdown * Wobble(Daze, S);
}
