#include "UECCharacter.h"

#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "EnhancedInputComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Controller.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputAction.h"
#include "Math/RotationMatrix.h"
#include "UObject/ConstructorHelpers.h"

AUECCharacter::AUECCharacter()
{
    PrimaryActorTick.bCanEverTick = true;

    SpringArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("Spring Arm"));
    SpringArm->SetupAttachment(RootComponent);
    SpringArm->TargetArmLength = 400.0f;
    SpringArm->bUsePawnControlRotation = true;

    Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
    Camera->SetupAttachment(SpringArm, USpringArmComponent::SocketName);
    Camera->bUsePawnControlRotation = true;

    bUseControllerRotationPitch = false;
    bUseControllerRotationYaw = false;
    bUseControllerRotationRoll = false;
    GetCharacterMovement()->bOrientRotationToMovement = true;

    Cylinder = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Cylinder"));
    Cylinder->SetupAttachment(GetCapsuleComponent());
    Cylinder->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(
        TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    if (CylinderMesh.Succeeded())
    {
        Cylinder->SetStaticMesh(CylinderMesh.Object);
        constexpr float MeshRadius = 50.0f;
        constexpr float MeshHalfHeight = 50.0f;
        const float Radius = GetCapsuleComponent()->GetUnscaledCapsuleRadius();
        const float HalfHeight = GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight();
        Cylinder->SetRelativeScale3D(
            FVector(Radius / MeshRadius, Radius / MeshRadius, HalfHeight / MeshHalfHeight));
    }
}

void AUECCharacter::BeginPlay()
{
    Super::BeginPlay();
}

void AUECCharacter::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
}

void AUECCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
    Super::SetupPlayerInputComponent(PlayerInputComponent);

    if (UEnhancedInputComponent* Input = Cast<UEnhancedInputComponent>(PlayerInputComponent))
    {
        Input->BindAction(JumpAction, ETriggerEvent::Started, this, &ACharacter::Jump);
        Input->BindAction(JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping);
        Input->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AUECCharacter::Move);
        Input->BindAction(LookAction, ETriggerEvent::Triggered, this, &AUECCharacter::Look);
    }
}

void AUECCharacter::Move(const FInputActionValue& InputActionValue)
{
    const FVector2D MovementVector = InputActionValue.Get<FVector2D>();
    const AController* PlayerController = GetController();
    if (!PlayerController)
    {
        return;
    }

    const FRotator Rotation = PlayerController->GetControlRotation();
    const FRotator YawRotation(0.0, Rotation.Yaw, 0.0);
    const FRotationMatrix YawMatrix(YawRotation);
    const FVector ForwardDirection = YawMatrix.GetUnitAxis(EAxis::X);
    const FVector RightDirection = YawMatrix.GetUnitAxis(EAxis::Y);

    AddMovementInput(ForwardDirection, MovementVector.Y);
    AddMovementInput(RightDirection, MovementVector.X);
}

void AUECCharacter::Look(const FInputActionValue& InputActionValue)
{
    const FVector2D LookVector = InputActionValue.Get<FVector2D>();
    if (!GetController())
    {
        return;
    }

    AddControllerYawInput(LookVector.X);
    AddControllerPitchInput(LookVector.Y);
}
