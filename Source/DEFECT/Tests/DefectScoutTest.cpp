#include "DEFECTCharacter.h"
#include "DefectScout.h"
#include "DefectEnergyComponent.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Camera/CameraComponent.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDefectScoutTest, "DEFECT.Scout.DirectControl",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDefectScoutTest::RunTest(const FString& Parameters)
{
    UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
    if (!TestNotNull(TEXT("World"), World)) return false;
    UClass* CharacterClass = LoadClass<ADEFECTCharacter>(nullptr,
        TEXT("/Game/FirstPerson/Blueprints/BP_FirstPersonCharacter.BP_FirstPersonCharacter_C"));
    ADEFECTCharacter* Character = CharacterClass
        ? World->SpawnActor<ADEFECTCharacter>(CharacterClass, FVector(0, 0, 100), FRotator::ZeroRotator)
        : nullptr;
    APlayerController* Controller = World->SpawnActor<APlayerController>();
    ADefectScout* Scout = World->SpawnActor<ADefectScout>(FVector(400, 0, 50), FRotator::ZeroRotator);
    ADefectScout* Other = World->SpawnActor<ADefectScout>(FVector(400, 400, 50), FRotator::ZeroRotator);
    if (TestNotNull(TEXT("Character"), Character) && TestNotNull(TEXT("Controller"), Controller)
        && TestNotNull(TEXT("Scout"), Scout) && TestNotNull(TEXT("Other scout"), Other))
    {
        UDefectEnergyComponent* Energy = Character->GetImplantEnergy();
        const FVector Start = Scout->GetActorLocation();
        Scout->MoveScout(0, 1, 1);
        TestTrue(TEXT("Uncaptured scout cannot move"), Scout->GetActorLocation().Equals(Start));
        TestFalse(TEXT("Cannot connect without player controller"), Character->StartScoutControl(Scout));
        // Transient worlds do not initialize the controller's camera manager for play.
        if (!Controller->PlayerCameraManager) Controller->SpawnPlayerCameraManager();
        TestNotNull(TEXT("Player camera manager"), Controller->PlayerCameraManager.Get());
        Controller->Possess(Character);
        TestTrue(TEXT("First connection succeeds"), Character->StartScoutControl(Scout));
        TestTrue(TEXT("Scout is captured"), Scout->IsCaptured());
        TestEqual(TEXT("First connection costs 40"), Energy->GetEnergy(), 60.0f);
        TestEqual(TEXT("No autonomous ally slot consumed"), Energy->GetAllyCount(), 0);
        TestTrue(TEXT("Active connection is the scout"), Character->GetControlledScout() == Scout);
        TestTrue(TEXT("Camera switched to scout"), Controller->GetViewTarget() == Scout);
        TestFalse(TEXT("Second simultaneous connection rejected"), Character->StartScoutControl(Other));
        TestFalse(TEXT("Other scout untouched"), Other->IsCaptured());
        Scout->MoveScout(0, 1, 0.5);
        TestTrue(TEXT("Scout advances"), Scout->GetActorLocation().X > Start.X);
        TestTrue(TEXT("Scout does not fly"), FMath::IsNearlyEqual(Scout->GetActorLocation().Z, Start.Z));
        Scout->LookScout(30, -15);
        TestTrue(TEXT("Scout yaw changes"), FMath::IsNearlyEqual(Scout->GetActorRotation().Yaw, 30.0));
        if (TestNotNull(TEXT("Scout camera"), Scout->GetScoutCamera()))
        {
            TestTrue(TEXT("Camera pitch changes"), FMath::Abs(Scout->GetScoutCamera()->GetRelativeRotation().Pitch) > 1);
        }
        Character->ReturnFromScout();
        TestTrue(TEXT("Returned to character camera"), Controller->GetViewTarget() == Character);
        TestTrue(TEXT("No active connection"), Character->GetControlledScout() == nullptr);
        TestTrue(TEXT("Scout remains captured"), Scout->IsCaptured());
        TestFalse(TEXT("Cooldown prevents new first connection"), Character->StartScoutControl(Other));
        TestTrue(TEXT("Already captured scout reconnects during cooldown"), Character->StartScoutControl(Scout));
        TestEqual(TEXT("Reconnection costs nothing"), Energy->GetEnergy(), 60.0f);
        Scout->Destroy();
        TestTrue(TEXT("Destroyed scout clears connection"), Character->GetControlledScout() == nullptr);
        TestTrue(TEXT("Destroyed scout restores body view"), Controller->GetViewTarget() == Character);
    }
    World->DestroyWorld(false);
    return true;
}
#endif
