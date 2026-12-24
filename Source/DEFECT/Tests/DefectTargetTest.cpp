#include "DefectTarget.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Engine/World.h"
#include "Misc/AutomationTest.h"
#include "UObject/Script.h"
#include "UObject/StructOnScope.h"
#include "UObject/UnrealType.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDefectCaptureTest, "DEFECT.Target.IndependentCapture",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDefectCaptureTest::RunTest(const FString& Parameters)
{
    UClass* TargetClass = ADefectTarget::StaticClass();
    const FBoolProperty* Captured = FindFProperty<FBoolProperty>(TargetClass, TEXT("bIsCaptured"));
    UFunction* Capture = TargetClass->FindFunctionByName(TEXT("TryCapture"));
    if (!TestNotNull(TEXT("Target exposes captured state"), Captured) ||
        !TestNotNull(TEXT("Target exposes TryCapture"), Capture))
    {
        return false;
    }
    const FBoolProperty* Result = CastField<FBoolProperty>(Capture->GetReturnProperty());
    if (!TestNotNull(TEXT("TryCapture returns success"), Result))
    {
        return false;
    }

    UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
    if (!TestNotNull(TEXT("Test world"), World))
    {
        return false;
    }
    ADefectTarget* A = World->SpawnActor<ADefectTarget>();
    ADefectTarget* B = World->SpawnActor<ADefectTarget>();
    if (TestNotNull(TEXT("First target"), A) && TestNotNull(TEXT("Second target"), B))
    {
        const auto TryCapture = [Capture, Result](ADefectTarget* Target)
        {
            FStructOnScope Arguments(Capture);
            // The isolated world is not playing; let the editor dispatch this reflected call.
            FEditorScriptExecutionGuard ScriptGuard;
            Target->ProcessEvent(Capture, Arguments.GetStructMemory());
            return Result->GetPropertyValue_InContainer(Arguments.GetStructMemory());
        };

        TestFalse(TEXT("A starts uncaptured"), Captured->GetPropertyValue_InContainer(A));
        TestFalse(TEXT("B starts uncaptured"), Captured->GetPropertyValue_InContainer(B));
        TestTrue(TEXT("First capture succeeds"), TryCapture(A));
        TestTrue(TEXT("A is now captured"), Captured->GetPropertyValue_InContainer(A));
        TestFalse(TEXT("B is not affected by A"), Captured->GetPropertyValue_InContainer(B));
        TestFalse(TEXT("Repeated capture does not succeed"), TryCapture(A));
        TestTrue(TEXT("A stays captured"), Captured->GetPropertyValue_InContainer(A));
        TestTrue(TEXT("B can be independently captured"), TryCapture(B));
        TestTrue(TEXT("B is now captured"), Captured->GetPropertyValue_InContainer(B));
    }
    World->DestroyWorld(false);
    return true;
}
#endif

