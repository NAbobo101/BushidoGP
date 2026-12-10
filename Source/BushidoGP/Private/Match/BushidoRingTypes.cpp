#include "Match/BushidoRingTypes.h"

FBushidoRopeContact FBushidoRopeRules::Contact(const FVector2D& Position, const FVector2D& Center, float HalfSize, float BodyRadius)
{
	FBushidoRopeContact C;
	const FVector2D D = Position - Center;
	// Lado mais proximo (o que mais passou).
	const double Over[4] = { D.X + BodyRadius - HalfSize, -D.X + BodyRadius - HalfSize, D.Y + BodyRadius - HalfSize, -D.Y + BodyRadius - HalfSize };
	const FVector2D Normals[4] = { FVector2D(-1.f, 0.f), FVector2D(1.f, 0.f), FVector2D(0.f, -1.f), FVector2D(0.f, 1.f) };
	int32 Best = 0;
	for (int32 i = 1; i < 4; ++i)
	{
		if (Over[i] > Over[Best])
		{
			Best = i;
		}
	}
	C.Penetration = static_cast<float>(Over[Best]);
	C.Inward = Normals[Best];
	C.Side = Over[Best] > 0.f ? Best : INDEX_NONE;
	return C;
}

FVector2D FBushidoRopeRules::Clamp(const FVector2D& Position, const FVector2D& Center, float HalfSize, const FBushidoRopeSettings& S)
{
	const float Limit = HalfSize - S.BodyRadius + S.MaxGive;
	const FVector2D D = Position - Center;
	return Center + FVector2D(FMath::Clamp(D.X, -(double)Limit, (double)Limit), FMath::Clamp(D.Y, -(double)Limit, (double)Limit));
}

FVector2D FBushidoRopeRules::PushBack(const FBushidoRopeContact& Contact, const FBushidoRopeSettings& S)
{
	if (Contact.Penetration <= 0.f)
	{
		return FVector2D::ZeroVector;
	}
	const float Amount = FMath::Clamp(Contact.Penetration / FMath::Max(S.MaxGive, 1.f), S.MinPush, 1.f) * S.Stiffness;
	return Contact.Inward * Amount;
}

float FBushidoRopeRules::Deflection(const FBushidoRopeContact& Contact, const FBushidoRopeSettings& S)
{
	return FMath::Clamp(Contact.Penetration, 0.f, S.MaxGive);
}
