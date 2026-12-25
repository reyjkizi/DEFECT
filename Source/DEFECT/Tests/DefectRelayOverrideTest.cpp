#include "DefectAllyRelay.h"
#include "DefectDoor.h"
#include "DefectRobot.h"
#include "DefectEnergyComponent.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Engine/World.h"
#include "Misc/AutomationTest.h"
#include "UObject/UnrealType.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDefectRelayOverrideTest, "DEFECT.Relay.EmergencyOverride",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDefectRelayOverrideTest::RunTest(const FString& Parameters)
{
    UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
    if (!TestNotNull(TEXT("World"), World)) return false;
    ADefectDoor* Door = World->SpawnActor<ADefectDoor>(FVector(600,0,150), FRotator::ZeroRotator);
    ADefectDoor* OtherDoor = World->SpawnActor<ADefectDoor>(FVector(1200,0,150), FRotator::ZeroRotator);
    ADefectAllyRelay* Relay = World->SpawnActor<ADefectAllyRelay>(FVector(0,0,6), FRotator::ZeroRotator);
    ADefectAllyRelay* Other = World->SpawnActor<ADefectAllyRelay>(FVector(900,0,6), FRotator::ZeroRotator);
    ADefectRobot* Ally = World->SpawnActor<ADefectRobot>(FVector(-300,0,100), FRotator::ZeroRotator);
    const FObjectProperty* Link = FindFProperty<FObjectProperty>(ADefectAllyRelay::StaticClass(), TEXT("Door"));
    if (TestNotNull(TEXT("Door"),Door) && TestNotNull(TEXT("Other door"),OtherDoor) &&
        TestNotNull(TEXT("Relay"),Relay) && TestNotNull(TEXT("Other relay"),Other) &&
        TestNotNull(TEXT("Ally"),Ally) && TestNotNull(TEXT("Link"),Link))
    {
        UDefectEnergyComponent* Energy = NewObject<UDefectEnergyComponent>();
        TestFalse(TEXT("Unlinked relay denied"),Relay->TryEmergencyOverride(Energy));
        TestEqual(TEXT("No cost for invalid relay"),Energy->GetEnergy(),100.0f);
        Link->SetObjectPropertyValue_InContainer(Relay,Door);
        Link->SetObjectPropertyValue_InContainer(Other,OtherDoor);
        Door->DispatchBeginPlay(); OtherDoor->DispatchBeginPlay();
        Relay->DispatchBeginPlay(); Other->DispatchBeginPlay();

        Ally->ApplyWeakening(); Ally->ApplyWeakening();
        TestTrue(TEXT("Capture ally"),Energy->TryCapture(Ally));
        Energy->AdvanceTime(8.0f);
        TestFalse(TEXT("With a live ally, use free command"),Relay->TryEmergencyOverride(Energy));
        TestEqual(TEXT("No cost if ally available"),Energy->GetEnergy(),100.0f);
        TestTrue(TEXT("Assign the ally"),Relay->AssignRobot(Ally));
        TestTrue(TEXT("Ally destroyed en route"),Energy->ReleaseAlly(Ally));
        TestFalse(TEXT("No stale assignment"),Relay->HasAssignment());

        Energy->RestoreTravelState(39.0f,0.0f,0.0f);
        TestFalse(TEXT("Low energy denied"),Relay->TryEmergencyOverride(Energy));
        TestEqual(TEXT("Low energy preserved"),Energy->GetEnergy(),39.0f);
        TestFalse(TEXT("Still locked"),Door->IsUnlocked());
        Energy->RestoreTravelState(100.0f,1.0f,2.0f);
        TestFalse(TEXT("Cooldown denied"),Relay->TryEmergencyOverride(Energy));
        TestEqual(TEXT("Cooldown request free"),Energy->GetEnergy(),100.0f);
        Energy->AdvanceTime(1.0f);

        TestTrue(TEXT("Emergency open with zero allies"),Relay->TryEmergencyOverride(Energy));
        TestTrue(TEXT("Relay activated"),Relay->IsActivated());
        TestTrue(TEXT("Door unlocked"),Door->IsUnlocked());
        TestEqual(TEXT("Exactly standard cost"),Energy->GetEnergy(),60.0f);
        TestEqual(TEXT("Standard cooldown"),Energy->GetCooldownRemaining(),2.0f);
        TestEqual(TEXT("Standard regen delay"),Energy->GetRegenDelayRemaining(),3.0f);
        Energy->AdvanceTime(10.0f);
        TestFalse(TEXT("Repeat denied even after recharge"),Relay->TryEmergencyOverride(Energy));
        TestEqual(TEXT("Repeat does not spend"),Energy->GetEnergy(),100.0f);
        OtherDoor->Open();
        TestFalse(TEXT("Already-opened linked door denied"),Other->TryEmergencyOverride(Energy));
        TestEqual(TEXT("Already open does not spend"),Energy->GetEnergy(),100.0f);
    }
    World->DestroyWorld(false);
    return true;
}
#endif