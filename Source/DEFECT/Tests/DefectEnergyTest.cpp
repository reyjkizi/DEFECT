#include "DefectEnergyComponent.h"
#include "DefectTarget.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Engine/World.h"
#include "Misc/AutomationTest.h"
#include "UObject/UnrealType.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDefectEnergyTest, "DEFECT.Energy.CostCooldownRegeneration",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDefectEnergyTest::RunTest(const FString& Parameters)
{
    UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
    if (!TestNotNull(TEXT("World"), World)) return false;

    ADefectTarget* A = World->SpawnActor<ADefectTarget>(FVector(0, 0, 100), FRotator::ZeroRotator);
    ADefectTarget* B = World->SpawnActor<ADefectTarget>(FVector(300, 0, 100), FRotator::ZeroRotator);
    ADefectTarget* C = World->SpawnActor<ADefectTarget>(FVector(600, 0, 100), FRotator::ZeroRotator);
    UDefectEnergyComponent* Energy = NewObject<UDefectEnergyComponent>();
    if (TestNotNull(TEXT("A"), A) && TestNotNull(TEXT("B"), B) && TestNotNull(TEXT("C"), C))
    {
        const FBoolProperty* State = FindFProperty<FBoolProperty>(ADefectTarget::StaticClass(), TEXT("bIsCaptured"));
        if (!TestNotNull(TEXT("Captured state"), State)) { World->DestroyWorld(false); return false; }
        TestEqual(TEXT("Start full"), Energy->GetEnergy(), 100.0f);
        TestTrue(TEXT("Implant ready"), Energy->CanCapture());
        TestFalse(TEXT("Null target rejected"), Energy->TryCapture(nullptr));
        TestEqual(TEXT("Failed attempt costs nothing"), Energy->GetEnergy(), 100.0f);
        TestTrue(TEXT("First capture succeeds"), Energy->TryCapture(A));
        TestEqual(TEXT("First cost"), Energy->GetEnergy(), 60.0f);
        TestEqual(TEXT("Cooldown starts"), Energy->GetCooldownRemaining(), 2.0f);
        TestFalse(TEXT("Cooldown blocks another target"), Energy->TryCapture(B));
        TestFalse(TEXT("B still uncaptured"), State->GetPropertyValue_InContainer(B));
        TestEqual(TEXT("Cooldown attempt costs nothing"), Energy->GetEnergy(), 60.0f);
        Energy->AdvanceTime(2.0f);
        TestEqual(TEXT("No regen during initial delay"), Energy->GetEnergy(), 60.0f);
        TestTrue(TEXT("Ready after cooldown"), Energy->CanCapture());
        TestFalse(TEXT("Already captured rejected"), Energy->TryCapture(A));
        TestEqual(TEXT("Repeat costs nothing"), Energy->GetEnergy(), 60.0f);
        TestTrue(TEXT("Second capture succeeds"), Energy->TryCapture(B));
        TestEqual(TEXT("Second cost"), Energy->GetEnergy(), 20.0f);
        Energy->AdvanceTime(2.0f);
        TestFalse(TEXT("Too little energy blocks C"), Energy->TryCapture(C));
        TestFalse(TEXT("C stays uncaptured"), State->GetPropertyValue_InContainer(C));
        TestEqual(TEXT("Not enough energy costs nothing"), Energy->GetEnergy(), 20.0f);
        Energy->AdvanceTime(3.0f);
        TestEqual(TEXT("Regen starts after delay"), Energy->GetEnergy(), 40.0f);
        TestTrue(TEXT("Capture available at exact cost"), Energy->TryCapture(C));
        TestEqual(TEXT("Energy cannot become negative"), Energy->GetEnergy(), 0.0f);
        Energy->AdvanceTime(100.0f);
        TestEqual(TEXT("Regeneration clamps to maximum"), Energy->GetEnergy(), 100.0f);
    }
    World->DestroyWorld(false);
    return true;
}
#endif

