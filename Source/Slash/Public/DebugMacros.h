#pragma once

#include "DrawDebugHelpers.h"

#define DRAW_SPHERE(Location, Radius, Color) if (IsValid(GetWorld())) DrawDebugSphere(GetWorld(), Location, Radius, 12, Color, true);
#define DRAW_SPHERE_SINGLE_FRAME(Location, Radius, Color) if (IsValid(GetWorld())) DrawDebugSphere(GetWorld(), Location, Radius, 12, Color, false, -1.f);
#define DRAW_BOX(Location, Extent, Color) if (IsValid(GetWorld())) DrawDebugBox(GetWorld(), Location, Extent, Color, true);
#define DRAW_BOX_SINGLE_FRAME(Location, Extent, Color) if (IsValid(GetWorld())) DrawDebugBox(GetWorld(), Location, Extent, Color, false, -1.f, 0, 1.f);
#define DRAW_LINE(StartLocation, EndLocation) if (IsValid(GetWorld())) DrawDebugLine(GetWorld(), StartLocation, EndLocation, FColor::Red, true, -1.f, 0, 1.f);
#define DRAW_LINE_SINGLE_FRAME(StartLocation, EndLocation) if (IsValid(GetWorld())) DrawDebugLine(GetWorld(), StartLocation, EndLocation, FColor::Red, false, -1.f, 0, 1.f);
#define DRAW_POINT(Location) if (IsValid(GetWorld())) DrawDebugPoint(GetWorld(), Location, 15.f, FColor::Red, true);
#define DRAW_POINT_SINGLE_FRAME(Location) if (IsValid(GetWorld())) DrawDebugPoint(GetWorld(), Location, 15.f, FColor::Red, false, -1.f);
#define DRAW_VECTOR(StartLocation, EndLocation) if (IsValid(GetWorld())) \
{ \
DrawDebugLine(GetWorld(), StartLocation, EndLocation, FColor::Red, true, -1.f, 0, 1.f); \
DrawDebugPoint(GetWorld(), EndLocation, 15.f, FColor::Red, true); \
}
#define DRAW_VECTOR_SINGLE_FRAME(StartLocation, EndLocation) if (IsValid(GetWorld())) \
{ \
DrawDebugLine(GetWorld(), StartLocation, EndLocation, FColor::Red, false, -1.f, 0, 1.f); \
DrawDebugPoint(GetWorld(), EndLocation, 15.f, FColor::Red, false, -1.f); \
}
