#include "DefectHealthComponent.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDefectHealthTest, "DEFECT.Health.DamageAndDefeat",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDefectHealthTest::RunTest(const FString& Parameters)
{
    UDefectHealthComponent* Health = NewObject<UDefectHealthComponent>();
    int32 Defeats = 0;
    Health->OnDepleted.AddLambda([&Defeats](){ ++Defeats; });
    TestEqual(TEXT("Starts at full health"), Health->GetHealth(), 100.0f);
    TestFalse(TEXT("Negative damage rejected"), Health->ApplyDamage(-5.0f));
    TestFalse(TEXT("Zero damage rejected"), Health->ApplyDamage(0.0f));
    TestTrue(TEXT("Valid damage accepted"), Health->ApplyDamage(15.0f));
    TestEqual(TEXT("Health reduced"), Health->GetHealth(), 85.0f);
    TestEqual(TEXT("No premature defeat"), Defeats, 0);
    TestTrue(TEXT("Lethal damage accepted"), Health->ApplyDamage(200.0f));
    TestEqual(TEXT("Health clamps at zero"), Health->GetHealth(), 0.0f);
    TestTrue(TEXT("Depleted"), Health->IsDepleted());
    TestFalse(TEXT("Further damage rejected"), Health->ApplyDamage(20.0f));
    TestEqual(TEXT("Exactly one defeat event"), Defeats, 1);
    return true;
}
#endif
