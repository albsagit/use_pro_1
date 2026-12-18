#include "Modules/ModuleManager.h"

#include "AssetRegistry/AssetRegistryModule.h"
#include "Editor.h"
#include "Editor/EditorEngine.h"
#include "Engine/Blueprint.h"
#include "Engine/BlueprintGeneratedClass.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "EnhancedActionKeyMapping.h"
#include "GameFramework/GameMode.h"
#include "GameFramework/PlayerStart.h"
#include "GameFramework/WorldSettings.h"
#include "HAL/FileManager.h"
#include "InputAction.h"
#include "InputCoreTypes.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Misc/CoreDelegates.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "UECCharacter.h"
#include "UECPlayerController.h"
#include "UObject/Package.h"
#include "UObject/SavePackage.h"

DEFINE_LOG_CATEGORY_STATIC(LogUECEditor, Log, All);

namespace UECSetup
{
    bool SaveNewAsset(UObject* Asset)
    {
        UPackage* Package = Asset->GetOutermost();
        const FString Filename = FPackageName::LongPackageNameToFilename(
            Package->GetName(), FPackageName::GetAssetPackageExtension());
        IFileManager::Get().MakeDirectory(*FPaths::GetPath(Filename), true);

        FAssetRegistryModule::AssetCreated(Asset);
        Package->MarkPackageDirty();

        FSavePackageArgs Args;
        Args.TopLevelFlags = RF_Public | RF_Standalone;
        if (!UPackage::SavePackage(Package, Asset, *Filename, Args))
        {
            UE_LOG(LogUECEditor, Error, TEXT("Nie udało się zapisać %s"), *Filename);
            return false;
        }
        return true;
    }

    template<typename T>
    T* LoadExisting(const FString& PackageName)
    {
        const FString ObjectPath = PackageName + TEXT(".") + FPackageName::GetShortName(PackageName);
        return LoadObject<T>(nullptr, *ObjectPath);
    }

    UInputAction* CreateAction(const TCHAR* Name, EInputActionValueType Type)
    {
        const FString Path = FString(TEXT("/Game/Input/")) + Name;
        if (FPackageName::DoesPackageExist(Path))
        {
            return LoadExisting<UInputAction>(Path);
        }

        UInputAction* Action = NewObject<UInputAction>(CreatePackage(*Path), FName(Name),
            RF_Public | RF_Standalone | RF_Transactional);
        Action->ValueType = Type;
        return SaveNewAsset(Action) ? Action : nullptr;
    }

    UInputMappingContext* CreateContext(UInputAction* Jump, UInputAction* Move, UInputAction* Look)
    {
        const FString Path = TEXT("/Game/Input/IMC_CharacterContext");
        if (FPackageName::DoesPackageExist(Path))
        {
            return LoadExisting<UInputMappingContext>(Path);
        }

        UInputMappingContext* Context = NewObject<UInputMappingContext>(CreatePackage(*Path),
            FName(TEXT("IMC_CharacterContext")), RF_Public | RF_Standalone | RF_Transactional);

        Context->MapKey(Jump, EKeys::SpaceBar);
        Context->MapKey(Move, EKeys::D);
        Context->MapKey(Move, EKeys::A).Modifiers.Add(NewObject<UInputModifierNegate>(Context));

        for (const FKey& Key : { EKeys::W, EKeys::S })
        {
            FEnhancedActionKeyMapping& Mapping = Context->MapKey(Move, Key);
            UInputModifierSwizzleAxis* Swizzle = NewObject<UInputModifierSwizzleAxis>(Context);
            Swizzle->Order = EInputAxisSwizzle::YXZ;
            Mapping.Modifiers.Add(Swizzle);
            if (Key == EKeys::S)
            {
                Mapping.Modifiers.Add(NewObject<UInputModifierNegate>(Context));
            }
        }

        UInputModifierNegate* NegateY = NewObject<UInputModifierNegate>(Context);
        NegateY->bX = false;
        NegateY->bY = true;
        NegateY->bZ = false;
        Context->MapKey(Look, EKeys::Mouse2D).Modifiers.Add(NegateY);

        return SaveNewAsset(Context) ? Context : nullptr;
    }

    template<typename T>
    UClass* CreateBlueprint(const TCHAR* Name, TFunctionRef<void(T*)> Configure)
    {
        const FString Path = FString(TEXT("/Game/Blueprints/")) + Name;
        if (FPackageName::DoesPackageExist(Path))
        {
            UBlueprint* Existing = LoadExisting<UBlueprint>(Path);
            if (!Existing || !Existing->GeneratedClass || !Existing->GeneratedClass->IsChildOf(T::StaticClass()))
            {
                return nullptr;
            }
            return Existing->GeneratedClass;
        }

        UBlueprint* BP = FKismetEditorUtilities::CreateBlueprint(
            T::StaticClass(), CreatePackage(*Path), FName(Name), BPTYPE_Normal,
            UBlueprint::StaticClass(), UBlueprintGeneratedClass::StaticClass(), FName(TEXT("UECEditor")));
        if (!BP || !BP->GeneratedClass)
        {
            return nullptr;
        }

        T* Defaults = BP->GeneratedClass->GetDefaultObject<T>();
        Defaults->Modify();
        Configure(Defaults);
        FBlueprintEditorUtils::MarkBlueprintAsModified(BP);
        FKismetEditorUtilities::CompileBlueprint(BP);
        if (BP->Status == BS_Error || !BP->GeneratedClass || !SaveNewAsset(BP))
        {
            return nullptr;
        }
        return BP->GeneratedClass;
    }

    void CreateAssets()
    {
        UInputAction* Jump = CreateAction(TEXT("IA_Jump"), EInputActionValueType::Boolean);
        UInputAction* Move = CreateAction(TEXT("IA_Move"), EInputActionValueType::Axis2D);
        UInputAction* Look = CreateAction(TEXT("IA_Look"), EInputActionValueType::Axis2D);
        if (!Jump || !Move || !Look)
        {
            UE_LOG(LogUECEditor, Error, TEXT("Brak akcji wejścia."));
            return;
        }

        UInputMappingContext* Context = CreateContext(Jump, Move, Look);
        if (!Context)
        {
            UE_LOG(LogUECEditor, Error, TEXT("Brak IMC_CharacterContext."));
            return;
        }

        UClass* CharacterClass = CreateBlueprint<AUECCharacter>(TEXT("BP_CustomCharacter"),
            [Jump, Move, Look](AUECCharacter* Character)
            {
                Character->JumpAction = Jump;
                Character->MoveAction = Move;
                Character->LookAction = Look;
            });

        UClass* ControllerClass = CreateBlueprint<AUECPlayerController>(TEXT("BP_CustomPlayerController"),
            [Context](AUECPlayerController* Controller)
            {
                Controller->DefaultMappingContext = { Context };
            });

        if (!CharacterClass || !ControllerClass)
        {
            UE_LOG(LogUECEditor, Error, TEXT("Brak klasy postaci lub kontrolera."));
            return;
        }

        UClass* ModeClass = CreateBlueprint<AGameMode>(TEXT("BP_CustomGameMode"),
            [CharacterClass, ControllerClass](AGameMode* Mode)
            {
                Mode->DefaultPawnClass = CharacterClass;
                Mode->PlayerControllerClass = ControllerClass;
            });
        if (!ModeClass)
        {
            UE_LOG(LogUECEditor, Error, TEXT("Brak BP_CustomGameMode."));
        }
    }

    void CheckLevel(bool bIsSimulating)
    {
        if (bIsSimulating || !GEditor)
        {
            return;
        }
        UWorld* World = GEditor->GetEditorWorldContext().World();
        if (!World)
        {
            return;
        }

        if (World->GetWorldSettings()->DefaultGameMode)
        {
            UE_LOG(LogUECEditor, Warning, TEXT("W World Settings ustawiono GameMode Override."));
        }
        TActorIterator<APlayerStart> Start(World);
        if (!Start)
        {
            UE_LOG(LogUECEditor, Warning, TEXT("Na poziomie brakuje obiektu PlayerStart."));
        }
    }
}

class FUECEditorModule final : public IModuleInterface
{
public:
    virtual void StartupModule() override
    {
        if (GIsEditor && !IsRunningCommandlet())
        {
            InitHandle = FCoreDelegates::OnFEngineLoopInitComplete.AddStatic(&UECSetup::CreateAssets);
            PlayHandle = FEditorDelegates::PreBeginPIE.AddStatic(&UECSetup::CheckLevel);
        }
    }

    virtual void ShutdownModule() override
    {
        FCoreDelegates::OnFEngineLoopInitComplete.Remove(InitHandle);
        FEditorDelegates::PreBeginPIE.Remove(PlayHandle);
    }

private:
    FDelegateHandle InitHandle;
    FDelegateHandle PlayHandle;
};

IMPLEMENT_MODULE(FUECEditorModule, UECEditor)
