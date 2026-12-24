#include "DEFECTCharacter.h"
#include "DefectTarget.h"
#include "DefectEnergyComponent.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Engine/World.h"
#include "Misc/AutomationTest.h"
#include "UObject/UnrealType.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDefectWeakeningTest, "DEFECT.Target.ProtectedCapture",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDefectWeakeningTest::RunTest(const FString& Parameters)
{
    UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
    if (!TestNotNull(TEXT("World"), World)) return false;
    ADefectTarget* Protected = World->SpawnActor<ADefectTarget>(FVector(400, 0, 100), FRotator::ZeroRotator);
    ADefectTarget* Simple = World->SpawnActor<ADefectTarget>(FVector(400, 200, 100), FRotator::ZeroRotator);
    const FBoolProperty* Requires = FindFProperty<FBoolProperty>(ADefectTarget::StaticClass(), TEXT("bRequiresWeakening"));
    UDefectEnergyComponent* Energy = NewObject<UDefectEnergyComponent>();
    if (TestNotNull(TEXT("Protected target"), Protected) && TestNotNull(TEXT("Simple target"), Simple) && TestNotNull(TEXT("Protection option"), Requires))
    {
        Requires->SetPropertyValue_InContainer(Protected, true);
        const FVector Origin(0, 0, 100);
        const FVector End(800, 0, 100);
        TestEqual(TEXT("Protected starts intact"), Protected->GetIntegrity(), 100);
        TestFalse(TEXT("Protected target initially locked"), Protected->CanBeCaptured());
        TestFalse(TEXT("Full integrity blocks capture"), ADEFECTCharacter::TryCaptureAlongRay(World, Origin, End, nullptr, Energy));
        TestEqual(TEXT("Rejected capture costs nothing"), Energy->GetEnergy(), 100.0f);
        TestEqual(TEXT("Rejected capture starts no cooldown"), Energy->GetCooldownRemaining(), 0.0f);
        TestFalse(TEXT("Empty space cannot weaken"), ADEFECTCharacter::TryWeakenAlongRay(World, Origin, FVector(800, -400, 100), nullptr));
        TestFalse(TEXT("Simple target does not need weakening"), ADEFECTCharacter::TryWeakenAlongRay(World, Origin, FVector(800, 400, 100), nullptr));
        TestTrue(TEXT("First pulse weakens protected target"), ADEFECTCharacter::TryWeakenAlongRay(World, Origin, End, nullptr));
        TestEqual(TEXT("After first pulse"), Protected->GetIntegrity(), 70);
        TestFalse(TEXT("Still locked"), ADEFECTCharacter::TryCaptureAlongRay(World, Origin, End, nullptr, Energy));
        TestTrue(TEXT("Second pulse weakens protected target"), ADEFECTCharacter::TryWeakenAlongRay(World, Origin, End, nullptr));
        TestEqual(TEXT("At capture threshold"), Protected->GetIntegrity(), 40);
        TestTrue(TEXT("Protected target ready"), Protected->CanBeCaptured());
        TestFalse(TEXT("Ready target needs no more weakening"), Protected->ApplyWeakening());
        TestTrue(TEXT("Weakened target can be captured"), ADEFECTCharacter::TryCaptureAlongRay(World, Origin, End, nullptr, Energy));
        TestTrue(TEXT("Protected is captured"), Protected->IsCaptured());
        TestEqual(TEXT("Only success spends energy"), Energy->GetEnergy(), 60.0f);
        TestFalse(TEXT("Captured target cannot be weakened"), Protected->ApplyWeakening());
        TestEqual(TEXT("Other target unchanged"), Simple->GetIntegrity(), 100);
        Energy->AdvanceTime(2.0f);
        TestTrue(TEXT("Simple target still captures directly"), ADEFECTCharacter::TryCaptureAlongRay(World, Origin, FVector(800, 400, 100), nullptr, Energy));
    }
    World->DestroyWorld(false);
    return true;
}
#endif

