#include "SPSExplorerCharacter.h"

#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/InputComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "HeadMountedDisplayFunctionLibrary.h"
#include "HeadMountedDisplayTypes.h"
#include "MotionControllerComponent.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
constexpr float CapsuleRadius = 22.f;
constexpr float CapsuleHalfHeight = 88.f;
constexpr float WalkSpeed = 180.f;
constexpr float TeleportSpeed = 950.f;
constexpr float Gravity = 980.f;
constexpr float ArcStepSeconds = 0.06f;
constexpr int32 ArcSteps = 24;
}

ASPSExplorerCharacter::ASPSExplorerCharacter()
{
    PrimaryActorTick.bCanEverTick = true;
    GetCapsuleComponent()->InitCapsuleSize(CapsuleRadius, CapsuleHalfHeight);
    bUseControllerRotationYaw = false;
    GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;
    GetCharacterMovement()->MaxStepHeight = 24.f;
    GetCharacterMovement()->bOrientRotationToMovement = false;

    TrackingOrigin = CreateDefaultSubobject<USceneComponent>(TEXT("TrackingOrigin"));
    TrackingOrigin->SetupAttachment(GetCapsuleComponent());
    TrackingOrigin->SetRelativeLocation(FVector(0., 0., -CapsuleHalfHeight));

    SchoolCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("SchoolCamera"));
    SchoolCamera->SetupAttachment(TrackingOrigin);
    SchoolCamera->SetRelativeLocation(FVector(0., 0., 165.));
    SchoolCamera->bLockToHmd = false;
    SchoolCamera->bUsePawnControlRotation = true;

    RightAim = CreateDefaultSubobject<UMotionControllerComponent>(TEXT("RightControllerAim"));
    RightAim->SetupAttachment(TrackingOrigin);
    RightAim->SetTrackingMotionSource(TEXT("RightAim"));
    RightAim->PrimaryComponentTick.bStartWithTickEnabled = false;

    static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    for (int32 Index = 0; Index < ArcSteps; ++Index)
    {
        auto* Dot = CreateDefaultSubobject<UStaticMeshComponent>(
            FName(*FString::Printf(TEXT("TeleportDot%02d"), Index)));
        Dot->SetupAttachment(GetCapsuleComponent());
        Dot->SetStaticMesh(Sphere.Object);
        Dot->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Dot->SetCanEverAffectNavigation(false);
        Dot->SetCastShadow(false);
        Dot->SetVisibility(false);
        Dot->SetWorldScale3D(FVector(0.052));
        ArcDots.Add(Dot);
    }

    LandingMarker = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("TeleportLanding"));
    LandingMarker->SetupAttachment(GetCapsuleComponent());
    LandingMarker->SetStaticMesh(Cylinder.Object);
    LandingMarker->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    LandingMarker->SetCanEverAffectNavigation(false);
    LandingMarker->SetCastShadow(false);
    LandingMarker->SetVisibility(false);
    LandingMarker->SetWorldScale3D(FVector(0.45, 0.45, 0.018));
}

void ASPSExplorerCharacter::UpdateViewMode()
{
    const bool bStereo = IsLocallyControlled() && GEngine && GEngine->IsStereoscopic3D();
    if (bVR == bStereo)
    {
        return;
    }

    bVR = bStereo;
    RightAim->SetComponentTickEnabled(bVR);
    if (bVR)
    {
        UHeadMountedDisplayFunctionLibrary::SetTrackingOrigin(EHMDTrackingOrigin::LocalFloor);
    }
    TrackingOrigin->SetRelativeLocation(FVector(0., 0., -CapsuleHalfHeight));
    SchoolCamera->SetRelativeLocation(bVR ? FVector::ZeroVector : FVector(0., 0., 165.));
    SchoolCamera->SetRelativeRotation(FRotator::ZeroRotator);
    SchoolCamera->bLockToHmd = bVR;
    SchoolCamera->bUsePawnControlRotation = !bVR;
}

void ASPSExplorerCharacter::SetupPlayerInputComponent(UInputComponent* Input)
{
    Super::SetupPlayerInputComponent(Input);
    Input->BindAxis(TEXT("SchoolForward"), this, &ASPSExplorerCharacter::MoveForward);
    Input->BindAxis(TEXT("SchoolRight"), this, &ASPSExplorerCharacter::MoveRight);
    Input->BindAxis(TEXT("SchoolLookYaw"), this, &ASPSExplorerCharacter::LookYaw);
    Input->BindAxis(TEXT("SchoolLookPitch"), this, &ASPSExplorerCharacter::LookPitch);
    Input->BindAxis(TEXT("SchoolSnapTurn"), this, &ASPSExplorerCharacter::SnapTurn);
    Input->BindAxis(TEXT("SchoolTeleportTrigger"), this, &ASPSExplorerCharacter::TriggerTeleport);
    Input->BindAction(TEXT("SchoolTeleportMouse"), IE_Pressed, this, &ASPSExplorerCharacter::BeginTeleport);
    Input->BindAction(TEXT("SchoolTeleportMouse"), IE_Released, this, &ASPSExplorerCharacter::EndTeleport);
}

void ASPSExplorerCharacter::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    UpdateViewMode();
    if (bVR)
    {
        SyncCapsuleToHead();
    }
    if (bAiming)
    {
        UpdateTeleportPreview();
    }
}

float ASPSExplorerCharacter::ViewYaw() const
{
    return bVR ? SchoolCamera->GetComponentRotation().Yaw : GetControlRotation().Yaw;
}

void ASPSExplorerCharacter::MoveForward(float Value)
{
    if (FMath::Abs(Value) > 0.16f)
    {
        AddMovementInput(FRotator(0., ViewYaw(), 0.).Vector(), Value);
    }
}

void ASPSExplorerCharacter::MoveRight(float Value)
{
    if (FMath::Abs(Value) > 0.16f)
    {
        AddMovementInput(FRotator(0., ViewYaw() + 90., 0.).Vector(), Value);
    }
}

void ASPSExplorerCharacter::LookYaw(float Value)
{
    if (!bVR)
    {
        AddControllerYawInput(Value);
    }
}

void ASPSExplorerCharacter::LookPitch(float Value)
{
    if (!bVR)
    {
        AddControllerPitchInput(Value);
    }
}

void ASPSExplorerCharacter::SyncCapsuleToHead()
{
    if (!UHeadMountedDisplayFunctionLibrary::HasValidTrackingPosition())
    {
        return;
    }

    FRotator HeadOrientation;
    FVector HeadPosition;
    UHeadMountedDisplayFunctionLibrary::GetOrientationAndPosition(HeadOrientation, HeadPosition);
    const FVector HeadWorld = TrackingOrigin->GetComponentTransform().TransformPosition(HeadPosition);
    const FVector Offset(HeadWorld.X - GetActorLocation().X, HeadWorld.Y - GetActorLocation().Y, 0.);
    if (!Offset.IsNearlyZero(0.5f))
    {
        const FVector OriginalOrigin = TrackingOrigin->GetComponentLocation();
        FHitResult Hit;
        GetCharacterMovement()->SafeMoveUpdatedComponent(Offset, GetActorQuat(), true, Hit);
        // Preserve the tracked head pose when the capsule follows freely.
        // On obstruction remove only the movement rejected by the sweep.
        const FVector RejectedMovement = Offset - (TrackingOrigin->GetComponentLocation() - OriginalOrigin);
        TrackingOrigin->SetWorldLocation(OriginalOrigin - RejectedMovement);
    }
}

void ASPSExplorerCharacter::SnapTurn(float Value)
{
    if (!bVR)
    {
        return;
    }
    if (FMath::Abs(Value) < 0.25f)
    {
        bSnapLatched = false;
    }
    if (!bSnapLatched && FMath::Abs(Value) > 0.65f)
    {
        SyncCapsuleToHead();
        AddActorWorldRotation(FRotator(0., FMath::Sign(Value) * 30., 0.));
        bSnapLatched = true;
    }
}

void ASPSExplorerCharacter::TriggerTeleport(float Value)
{
    if (!bVR)
    {
        return;
    }
    const bool bPressed = Value > (bTriggerHeld ? 0.35f : 0.60f);
    if (bPressed != bTriggerHeld)
    {
        bTriggerHeld = bPressed;
        if (bPressed)
        {
            BeginTeleport();
        }
        else
        {
            EndTeleport();
        }
    }
}

void ASPSExplorerCharacter::BeginTeleport()
{
    bAiming = true;
}

void ASPSExplorerCharacter::EndTeleport()
{
    if (!bAiming)
    {
        return;
    }

    UpdateTeleportPreview();
    if (bLandingValid && TeleportTo(LandingCenter, GetActorRotation(), false, false))
    {
        GetCharacterMovement()->StopMovementImmediately();
    }
    bAiming = false;
    LandingMarker->SetVisibility(false);
    for (UStaticMeshComponent* Dot : ArcDots)
    {
        Dot->SetVisibility(false);
    }
}

bool ASPSExplorerCharacter::IsClearLanding(const FHitResult& Hit, FVector& Center) const
{
    const double FloorZ = GetActorLocation().Z - CapsuleHalfHeight;
    if (Hit.ImpactNormal.Z < 0.72 || FMath::Abs(Hit.ImpactPoint.Z - FloorZ) > 265.)
    {
        return false;
    }

    Center = Hit.ImpactPoint + FVector(0., 0., CapsuleHalfHeight + 3.);
    const FCollisionQueryParams Query(SCENE_QUERY_STAT(SchoolLanding), false, this);
    FHitResult Blocking;
    if (GetWorld()->OverlapBlockingTestByProfile(
        Center, FQuat::Identity, GetCapsuleComponent()->GetCollisionProfileName(),
        FCollisionShape::MakeCapsule(CapsuleRadius + 2.f, CapsuleHalfHeight), Query))
    {
        return false;
    }

    const FCollisionQueryParams FloorQuery(SCENE_QUERY_STAT(SchoolLandingFloor), false, this);
    if (GetWorld()->LineTraceTestByChannel(GetActorLocation(), Center, ECC_Visibility, FloorQuery))
    {
        return false;
    }

    for (const FVector2D& Offset : {FVector2D(19., 0.), FVector2D(-19., 0.),
                                    FVector2D(0., 19.), FVector2D(0., -19.)})
    {
        FVector Sample = Hit.ImpactPoint + FVector(Offset.X, Offset.Y, 0.);
        if (!GetWorld()->LineTraceSingleByChannel(Blocking, Sample + FVector(0., 0., 13.),
            Sample - FVector(0., 0., 13.), ECC_Visibility, FloorQuery) || Blocking.ImpactNormal.Z < 0.72)
        {
            return false;
        }
    }
    return true;
}

void ASPSExplorerCharacter::UpdateTeleportPreview()
{
    bLandingValid = false;
    const bool bTrackedAim = !bVR || RightAim->IsTracked();
    const USceneComponent* Aim = bVR ? static_cast<USceneComponent*>(RightAim.Get()) : SchoolCamera.Get();
    const FVector Start = Aim->GetComponentLocation();
    const FVector Velocity = Aim->GetForwardVector() * TeleportSpeed;
    const FCollisionQueryParams Query(SCENE_QUERY_STAT(SchoolTeleport), false, this);
    FVector Previous = Start;
    bool bFinished = !bTrackedAim;

    for (int32 Index = 0; Index < ArcSteps; ++Index)
    {
        auto* Dot = ArcDots[Index].Get();
        if (bFinished)
        {
            Dot->SetVisibility(false);
            continue;
        }
        const float Time = (Index + 1) * ArcStepSeconds;
        const FVector Point = Start + Velocity * Time - FVector(0., 0., 0.5f * Gravity * Time * Time);
        FHitResult Hit;
        bFinished = GetWorld()->LineTraceSingleByChannel(Hit, Previous, Point, ECC_Visibility, Query);
        if (bFinished)
        {
            bLandingValid = IsClearLanding(Hit, LandingCenter);
            if (bLandingValid)
            {
                LandingMarker->SetWorldLocation(Hit.ImpactPoint + FVector(0., 0., 1.4));
            }
        }
        Dot->SetWorldLocation(bFinished ? Hit.ImpactPoint : Point);
        Dot->SetVisibility(true);
        Previous = Point;
    }

    LandingMarker->SetVisibility(bLandingValid);
}

ASPSExplorerGameMode::ASPSExplorerGameMode()
{
    DefaultPawnClass = ASPSExplorerCharacter::StaticClass();
}

void ASPSExplorerGameMode::RestartPlayer(AController* NewPlayer)
{
    Super::RestartPlayer(NewPlayer);
}
