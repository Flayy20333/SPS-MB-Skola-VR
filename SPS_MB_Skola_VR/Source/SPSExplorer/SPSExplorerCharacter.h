#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "GameFramework/GameModeBase.h"
#include "SPSExplorerCharacter.generated.h"

class UCameraComponent;
class UMotionControllerComponent;
class USceneComponent;
class UStaticMeshComponent;

UCLASS()
class ASPSExplorerCharacter : public ACharacter
{
    GENERATED_BODY()

public:
    ASPSExplorerCharacter();
    virtual void Tick(float DeltaSeconds) override;

protected:
    virtual void SetupPlayerInputComponent(UInputComponent* Input) override;

private:
    void MoveForward(float Value);
    void MoveRight(float Value);
    void LookYaw(float Value);
    void LookPitch(float Value);
    void SnapTurn(float Value);
    void TriggerTeleport(float Value);
    void BeginTeleport();
    void EndTeleport();
    void UpdateTeleportPreview();
    bool IsClearLanding(const FHitResult& Hit, FVector& Center) const;
    void UpdateViewMode();
    void SyncCapsuleToHead();
    float ViewYaw() const;

    UPROPERTY()
    TObjectPtr<USceneComponent> TrackingOrigin;

    UPROPERTY()
    TObjectPtr<UCameraComponent> SchoolCamera;

    UPROPERTY()
    TObjectPtr<UMotionControllerComponent> RightAim;

    UPROPERTY()
    TArray<TObjectPtr<UStaticMeshComponent>> ArcDots;

    UPROPERTY()
    TObjectPtr<UStaticMeshComponent> LandingMarker;

    FVector LandingCenter = FVector::ZeroVector;
    bool bVR = false;
    bool bAiming = false;
    bool bTriggerHeld = false;
    bool bSnapLatched = false;
    bool bLandingValid = false;
};

UCLASS()
class ASPSExplorerGameMode : public AGameModeBase
{
    GENERATED_BODY()

public:
    ASPSExplorerGameMode();
    virtual void RestartPlayer(AController* NewPlayer) override;
};
