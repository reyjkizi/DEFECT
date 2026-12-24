#include "DEFECTCharacter.h"
#include "DefectTarget.h"
#include "DefectEnergyComponent.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Engine/World.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/AutomationTest.h"
#include "UObject/UnrealType.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDefectAimTest, "DEFECT.Target.AimedCapture",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDefectAimTest::RunTest(const FString& Parameters)
{
    UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
    if (!TestNotNull(TEXT("Test world"), World))
    {
        return false;
    }
    ADefectTarget* A = World->SpawnActor<ADefectTarget>(FVector(400, 0, 100), FRotator::ZeroRotator);
    ADefectTarget* B = World->SpawnActor<ADefectTarget>(FVector(400, 200, 100), FRotator::ZeroRotator);
    const FBoolProperty* State = FindFProperty<FBoolProperty>(ADefectTarget::StaticClass(), TEXT("bIsCaptured"));
    if (TestNotNull(TEXT("Target A"), A) && TestNotNull(TEXT("Target B"), B) && TestNotNull(TEXT("Captured state"), State))
    {
        const FVector Origin(0, 0, 100);
        UDefectEnergyComponent* Energy = NewObject<UDefectEnergyComponent>();
        TestFalse(TEXT("Empty space does not capture"), ADEFECTCharacter::TryCaptureAlongRay(World, Origin, FVector(800, -400, 100), nullptr, Energy));
        TestEqual(TEXT("Empty space costs nothing"), Energy->GetEnergy(), 100.0f);
        TestTrue(TEXT("Hit A captures A"), ADEFECTCharacter::TryCaptureAlongRay(World, Origin, FVector(800, 0, 100), nullptr, Energy));
        TestTrue(TEXT("A captured"), State->GetPropertyValue_InContainer(A));
        TestFalse(TEXT("B remains uncaptured"), State->GetPropertyValue_InContainer(B));
        Energy->AdvanceTime(2.0f);
        TestFalse(TEXT("Repeated hit on A fails"), ADEFECTCharacter::TryCaptureAlongRay(World, Origin, FVector(800, 0, 100), nullptr, Energy));
        TestEqual(TEXT("Repeated hit costs nothing"), Energy->GetEnergy(), 60.0f);
        TestTrue(TEXT("Hit B captures B"), ADEFECTCharacter::TryCaptureAlongRay(World, Origin, FVector(800, 400, 100), nullptr, Energy));

        UStaticMeshComponent* Mesh = A->FindComponentByClass<UStaticMeshComponent>();
        if (TestNotNull(TEXT("A has visible mesh"), Mesh))
        {
            const UMaterialInstanceDynamic* Material = Cast<UMaterialInstanceDynamic>(Mesh->GetMaterial(0));
            if (TestNotNull(TEXT("A receives its own dynamic material"), Material))
            {
                FLinearColor Actual;
                TestTrue(TEXT("Material has Color parameter"), Material->GetVectorParameterValue(FMaterialParameterInfo(TEXT("Color")), Actual));
                TestTrue(TEXT("Captured color is green"), Actual.G > Actual.R && Actual.G > Actual.B);
            }
        }
    }
    World->DestroyWorld(false);
    return true;
}
#endif

