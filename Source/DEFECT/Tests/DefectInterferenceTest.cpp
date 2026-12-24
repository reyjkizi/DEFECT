#include "DefectTimedSwitch.h"
#include "DefectEnergyComponent.h"
#include "DefectScout.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Engine/World.h"
#include "Misc/AutomationTest.h"
#include "UObject/UnrealType.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDefectInterferenceTest, "DEFECT.Interference.TemporaryBarrier",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDefectInterferenceTest::RunTest(const FString& Parameters)
{
    UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
    if (!TestNotNull(TEXT("World"), World)) return false;
    ADefectTimedSwitch* Switch = World->SpawnActor<ADefectTimedSwitch>(FVector(0, 300, 100), FRotator::ZeroRotator);
    ADefectTarget* Barrier = World->SpawnActor<ADefectTarget>(FVector(400, 0, 100), FRotator::ZeroRotator);
    ADefectScout* Occupant = World->SpawnActor<ADefectScout>(FVector(-300, 0, 42), FRotator::ZeroRotator);
    const FObjectProperty* Link = FindFProperty<FObjectProperty>(ADefectTimedSwitch::StaticClass(), TEXT("Barrier"));
    if (TestNotNull(TEXT("Switch"), Switch) && TestNotNull(TEXT("Barrier"), Barrier) &&
        TestNotNull(TEXT("Occupant"), Occupant) && TestNotNull(TEXT("Barrier link"), Link))
    {
        UDefectEnergyComponent* Energy = NewObject<UDefectEnergyComponent>();
        TestFalse(TEXT("Unlinked switch cannot consume energy"), Energy->TryCapture(Switch));
        TestEqual(TEXT("No initial cost"), Energy->GetEnergy(), 100.0f);
        Link->SetObjectPropertyValue_InContainer(Switch, Barrier);
        Switch->DispatchBeginPlay();
        auto IsBlocked = [&]()
        {
            FHitResult Hit;
            return World->LineTraceSingleByChannel(Hit, FVector(200,0,100), FVector(600,0,100), ECC_Visibility);
        };
        TestTrue(TEXT("Barrier initially blocks"), IsBlocked());
        TestTrue(TEXT("Interference succeeds"), Energy->TryCapture(Switch));
        TestEqual(TEXT("Interference costs standard energy"), Energy->GetEnergy(), 60.0f);
        TestFalse(TEXT("Switch is not permanently captured"), Switch->IsCaptured());
        TestTrue(TEXT("Interference active"), Switch->IsInterferenceActive());
        TestEqual(TEXT("Duration is six seconds"), Switch->GetRemainingTime(), 6.0f);
        TestFalse(TEXT("Barrier actually stops blocking"), IsBlocked());
        TestTrue(TEXT("Barrier hidden while off"), Barrier->IsHidden());
        Energy->AdvanceTime(2.0f);
        Switch->Tick(2.0f);
        TestEqual(TEXT("Timer counts down"), Switch->GetRemainingTime(), 4.0f);
        TestFalse(TEXT("Cannot extend active effect"), Energy->TryCapture(Switch));
        TestEqual(TEXT("Rejected repeat costs nothing"), Energy->GetEnergy(), 60.0f);
        Occupant->SetActorLocation(FVector(400,0,42), false);
        Switch->Tick(4.0f);
        TestTrue(TEXT("Wait while device occupies field"), Switch->IsInterferenceActive());
        TestFalse(TEXT("No collision restoration on occupant"), Barrier->GetActorEnableCollision());
        Occupant->SetActorLocation(FVector(700,0,42), false);
        Switch->Tick(0.1f);
        TestFalse(TEXT("Interference ends after clearance"), Switch->IsInterferenceActive());
        TestTrue(TEXT("Barrier restored"), IsBlocked());
        TestFalse(TEXT("Barrier visible again"), Barrier->IsHidden());
        TestTrue(TEXT("Switch reusable after timer"), Energy->TryCapture(Switch));
        TestEqual(TEXT("Second activation costs energy"), Energy->GetEnergy(), 20.0f);
        Switch->Tick(6.0f);
        TestTrue(TEXT("Barrier restores normally when empty"), IsBlocked());
    }
    World->DestroyWorld(false);
    return true;
}
#endif
