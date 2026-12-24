#include "DEFECTCharacter.h"
#include "DefectRobot.h"
#include "DefectAllyRelay.h"
#include "DefectDoor.h"
#include "DefectEnergyComponent.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Engine/World.h"
#include "Misc/AutomationTest.h"
#include "UObject/UnrealType.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDefectCapsuleDetourTest, "DEFECT.Robot.RelayDetourAroundPlayer",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDefectCapsuleDetourTest::RunTest(const FString& Parameters)
{
    UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
    if (!TestNotNull(TEXT("World"), World)) return false;
    UClass* CharacterClass = LoadClass<ADEFECTCharacter>(nullptr,
        TEXT("/Game/FirstPerson/Blueprints/BP_FirstPersonCharacter.BP_FirstPersonCharacter_C"));
    ADEFECTCharacter* Player = CharacterClass
        ? World->SpawnActor<ADEFECTCharacter>(CharacterClass, FVector(550,-300,100), FRotator::ZeroRotator) : nullptr;
    ADefectRobot* Robot = World->SpawnActor<ADefectRobot>(FVector(400,-300,100), FRotator::ZeroRotator);
    ADefectRobot* Reserve = World->SpawnActor<ADefectRobot>(FVector(400,-450,100), FRotator::ZeroRotator);
    ADefectTarget* Cover = World->SpawnActor<ADefectTarget>(FVector(500,-30,100), FRotator::ZeroRotator);
    ADefectAllyRelay* Relay = World->SpawnActor<ADefectAllyRelay>(FVector(700,-350,6), FRotator::ZeroRotator);
    ADefectDoor* Door = World->SpawnActor<ADefectDoor>(FVector(900,0,150), FRotator::ZeroRotator);
    const FObjectProperty* Link = FindFProperty<FObjectProperty>(ADefectAllyRelay::StaticClass(), TEXT("Door"));
    if (TestNotNull(TEXT("Player"), Player) && TestNotNull(TEXT("Robot"), Robot) &&
        TestNotNull(TEXT("Cover"), Cover) && TestNotNull(TEXT("Reserve"), Reserve) &&
        TestNotNull(TEXT("Relay"), Relay) && TestNotNull(TEXT("Door"), Door) && TestNotNull(TEXT("Door link"), Link))
    {
        Cover->SetActorScale3D(FVector(2,1.6,2));
        Link->SetObjectPropertyValue_InContainer(Relay, Door);
        Robot->DispatchBeginPlay();
        Relay->DispatchBeginPlay();
        Door->DispatchBeginPlay();
        Robot->ApplyWeakening(); Robot->ApplyWeakening();
        UDefectEnergyComponent* Energy = NewObject<UDefectEnergyComponent>();
        TestTrue(TEXT("Recruit ally"), Energy->TryCapture(Robot));
        TestTrue(TEXT("Assign to relay behind player"), Relay->AssignRobot(Robot));
        const FVector PlayerStart = Player->GetActorLocation();
        for (int32 i=0; i<240 && !Relay->IsActivated(); ++i)
        {
            Robot->AdvanceMovement(0.05f, Player);
            Relay->Tick(0.05f);
        }
        TestTrue(TEXT("Ally detours around stationary capsule to relay"), Relay->IsActivated());
        TestTrue(TEXT("Gate opens"), Door->IsUnlocked());
        TestTrue(TEXT("Player not moved by ally"), Player->GetActorLocation().Equals(PlayerStart, 0.1));
    }
    World->DestroyWorld(false);
    return true;
}
#endif
