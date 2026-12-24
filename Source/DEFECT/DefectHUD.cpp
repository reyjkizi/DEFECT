#include "DefectHUD.h"
#include "DEFECTCharacter.h"
#include "DefectEnergyComponent.h"
#include "DefectTarget.h"
#include "DefectRobot.h"
#include "DefectScout.h"
#include "DefectTimedSwitch.h"
#include "Engine/Canvas.h"
#include "DefectLabObjective.h"
#include "Kismet/GameplayStatics.h"

void ADefectHUD::BeginPlay()
{
    Super::BeginPlay();
    Mission = Cast<ADefectLabObjective>(UGameplayStatics::GetActorOfClass(this, ADefectLabObjective::StaticClass()));
}

void ADefectHUD::DrawHUD()
{
    Super::DrawHUD();
    const ADEFECTCharacter* Character = Cast<ADEFECTCharacter>(GetOwningPawn());
    if (!Canvas || !Character || !Character->GetImplantEnergy())
    {
        return;
    }

    if (UGameplayStatics::IsGamePaused(this))
    {
        DrawRect(FLinearColor(0.015f, 0.025f, 0.035f, 0.85f), 0, 0, Canvas->ClipX, Canvas->ClipY);
        auto Centered = [this](const FString& Label, float Y, float Scale)
        {
            float TW = 0.0f, TH = 0.0f;
            GetTextSize(Label, TW, TH, nullptr, Scale);
            DrawText(Label, FLinearColor::White, (Canvas->ClipX - TW)*0.5f, Y, nullptr, Scale);
        };
        const float Middle = Canvas->ClipY * 0.5f;
        Centered(TEXT("PAUSED"), Middle - 92, 2.0f);
        Centered(TEXT("ESC / P   RESUME     |     R   RESTART     |     X   EXIT"), Middle - 26, 1.0f);
        Centered(TEXT("WASD MOVE  |  MOUSE LOOK  |  SPACE JUMP"), Middle + 24, 1.0f);
        Centered(TEXT("LMB WEAKEN  |  E CAPTURE / INTERACT  |  Q RETURN"), Middle + 48, 1.0f);
        return;
    }

    const UDefectEnergyComponent* Energy = Character->GetImplantEnergy();
    const float Ratio = FMath::Clamp(Energy->GetEnergy() / Energy->GetMaxEnergy(), 0.0f, 1.0f);
    const FLinearColor Accent = Energy->CanCapture() ? FLinearColor(0.15f, 0.95f, 0.80f) : FLinearColor(1.0f, 0.63f, 0.18f);
    constexpr float X = 24.0f;
    const float Y = Canvas->ClipY - 118.0f;
    constexpr float Width = 240.0f;
    DrawRect(FLinearColor(0.015f, 0.025f, 0.035f, 0.92f), X - 8, Y - 8, Width + 16, 102);
    DrawText(FString::Printf(TEXT("IMPLANT ENERGY   %.0f / %.0f"), Energy->GetEnergy(), Energy->GetMaxEnergy()), FLinearColor::White, X, Y);
    DrawRect(FLinearColor(0.10f, 0.15f, 0.18f), X, Y + 24, Width, 10);
    DrawRect(Accent, X, Y + 24, Width * Ratio, 10);

    FString Status = TEXT("IMPLANT READY");
    if (Energy->GetCooldownRemaining() > 0.0f)
    {
        Status = FString::Printf(TEXT("RECHARGING  %.1f s"), Energy->GetCooldownRemaining());
    }
    else if (!Energy->CanCapture())
    {
        Status = TEXT("NOT ENOUGH ENERGY");
    }
    DrawText(Status, Accent, X, Y + 40);
    const int32 AllyCount = Energy->GetAllyCount();
    const bool bAlliesFull = AllyCount >= Energy->GetMaxAllies();
    DrawText(FString::Printf(TEXT("ALLIES  %d / %d"), AllyCount, Energy->GetMaxAllies()),
        bAlliesFull ? FLinearColor(1.0f, 0.63f, 0.18f) : FLinearColor::White, X, Y + 60);
    if (const ADefectTimedSwitch* Switch = Character->GetActiveInterference())
    {
        const FString Timer = Switch->GetRemainingTime() > 0.0f
            ? FString::Printf(TEXT("FIELD OFFLINE  %.1f s"), Switch->GetRemainingTime())
            : TEXT("FIELD WAITING FOR CLEARANCE");
        DrawRect(FLinearColor(0.015f, 0.025f, 0.035f, 0.92f), X - 8, Y - 42, Width + 16, 28);
        DrawText(Timer, FLinearColor(1.0f, 0.63f, 0.18f), X, Y - 36);
    }
    if (const ADefectLabObjective* Objective = Mission.Get())
    {
        const bool bDone = Objective->IsComplete();
        const int32 Seconds = FMath::FloorToInt(Objective->GetElapsedSeconds());
        const FString Header = FString::Printf(TEXT("LAB TRIAL   %d / 4   %02d:%02d"), Objective->GetCompletedCount(), Seconds / 60, Seconds % 60);
        const FString Hint = Objective->GetObjectiveText();
        float TW = 0.0f, TH = 0.0f;
        GetTextSize(Hint, TW, TH);
        DrawRect(FLinearColor(0.015f, 0.025f, 0.035f, 0.92f), X - 8, 72, FMath::Max(240.0f, TW) + 16, 58);
        DrawText(Header, bDone ? FLinearColor(0.15f, 0.9f, 0.3f) : Accent, X, 80);
        DrawText(Hint, FLinearColor::White, X, 104);
        if (bDone)
        {
            GetTextSize(Hint, TW, TH, nullptr, 2.0f);
            const float BannerX = (Canvas->ClipX - TW) * 0.5f;
            const float BannerY = Canvas->ClipY * 0.25f;
            DrawRect(FLinearColor(0.015f, 0.025f, 0.035f, 0.94f), BannerX - 20, BannerY - 12, TW + 40, TH + 24);
            DrawText(Hint, FLinearColor(0.15f, 0.95f, 0.45f), BannerX, BannerY, nullptr, 2.0f);
            const FString Actions = TEXT("R  RESTART   |   X  EXIT");
            GetTextSize(Actions, TW, TH);
            DrawRect(FLinearColor(0.015f, 0.025f, 0.035f, 0.94f), (Canvas->ClipX - TW)*0.5f - 12, BannerY + 42, TW + 24, TH + 14);
            DrawText(Actions, FLinearColor::White, (Canvas->ClipX - TW)*0.5f, BannerY + 49);
        }
    }
    DrawText(TEXT("ESC / P   PAUSE"), FLinearColor::White, X, 24);
    const float CenterX = Canvas->ClipX * 0.5f;
    const float CenterY = Canvas->ClipY * 0.5f;
    DrawRect(FLinearColor::Black, CenterX - 3, CenterY - 3, 6, 6);
    DrawRect(Accent, CenterX - 1, CenterY - 1, 2, 2);
    if (const ADefectScout* Scout = Character->GetControlledScout())
    {
        const FString RemoteStatus = TEXT("SCOUT CONTROL   |   E INTERACT   |   Q RETURN");
        float TW = 0.0f, TH = 0.0f;
        GetTextSize(RemoteStatus, TW, TH);
        DrawRect(FLinearColor(0.015f, 0.025f, 0.035f, 0.9f), CenterX - TW * 0.5f - 8, 30, TW + 16, TH + 12);
        DrawText(RemoteStatus, Accent, CenterX - TW * 0.5f, 36);
        if (const ADefectTarget* Panel = Scout->GetAimedPanel())
        {
            const FString Prompt = Panel->IsCaptured() ? TEXT("SERVICE PANEL ACTIVE") : TEXT("SERVICE PANEL  |  E ACTIVATE");
            GetTextSize(Prompt, TW, TH);
            DrawRect(FLinearColor(0.015f, 0.025f, 0.035f, 0.9f), CenterX - TW * 0.5f - 8, CenterY + 22, TW + 16, TH + 12);
            DrawText(Prompt, Accent, CenterX - TW * 0.5f, CenterY + 28);
        }
        return;
    }
    const ADefectTarget* Target = Character->GetAimedTarget();
    if (Target)
    {
        const bool bRobot = Target->IsA<ADefectRobot>();
        FString TargetStatus;
        FLinearColor TargetColor = FLinearColor::White;
        if (const ADefectTimedSwitch* Switch = Cast<ADefectTimedSwitch>(Target))
        {
            TargetStatus = Switch->IsInterferenceActive()
                ? TEXT("FIELD OFFLINE")
                : TEXT("FIELD SWITCH  |  E DISRUPT");
            TargetColor = Accent;
        }
        else if (Target->IsScoutOnly())
        {
            TargetStatus = Target->IsCaptured() ? TEXT("SERVICE PANEL ACTIVE") : TEXT("SERVICE PANEL  |  SCOUT REQUIRED");
            TargetColor = Accent;
        }
        else if (Target->IsA<ADefectScout>())
        {
            TargetStatus = Target->IsCaptured() ? TEXT("SCOUT  |  E RECONNECT") : TEXT("SCOUT  |  E CONTROL");
            TargetColor = Accent;
        }
        else if (Target->IsCaptured())
        {
            TargetStatus = bRobot ? TEXT("ALLY  |  FOLLOWING") : TEXT("CAPTURED");
            TargetColor = FLinearColor(0.15f, 0.9f, 0.3f);
        }
        else if (!Target->CanBeCaptured())
        {
            TargetStatus = FString::Printf(TEXT("%s  %d%%  |  LMB WEAKEN"), bRobot ? TEXT("ROBOT") : TEXT("PROTECTED"), Target->GetIntegrity());
            TargetColor = FLinearColor(0.85f, 0.55f, 1.0f);
        }
        else if (bRobot && bAlliesFull)
        {
            TargetStatus = TEXT("ALLY LIMIT REACHED");
            TargetColor = FLinearColor(1.0f, 0.63f, 0.18f);
        }
        else
        {
            TargetStatus = Target->RequiresWeakening() ? TEXT("WEAKENED  |  E CAPTURE") : TEXT("UNPROTECTED  |  E CAPTURE");
            TargetColor = Accent;
        }
        float TextWidth = 0.0f, TextHeight = 0.0f;
        GetTextSize(TargetStatus, TextWidth, TextHeight);
        const float TextX = CenterX - TextWidth * 0.5f;
        DrawRect(FLinearColor(0.015f, 0.025f, 0.035f, 0.9f), TextX - 8, CenterY + 22, TextWidth + 16, TextHeight + 12);
        DrawText(TargetStatus, TargetColor, TextX, CenterY + 28);
    }
}

