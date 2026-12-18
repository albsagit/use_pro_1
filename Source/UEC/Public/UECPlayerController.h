#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "UECPlayerController.generated.h"

UCLASS()
class UEC_API AUECPlayerController : public APlayerController
{
    GENERATED_BODY()

public:
    UPROPERTY(EditAnywhere, Category = "Input|Input Mapping")
    TArray<class UInputMappingContext*> DefaultMappingContext;

protected:
    virtual void SetupInputComponent() override;
    virtual void BeginPlay() override;
};
