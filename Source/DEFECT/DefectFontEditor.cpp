// Editor-only reproducible offline font atlas generation for the world signs.
#if WITH_EDITOR
#include "CoreMinimal.h"
#include "Factories/TrueTypeFontFactory.h"
#include "Engine/Font.h"
#include "Engine/FontImportOptions.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "UObject/Package.h"
#include "UObject/SavePackage.h"
#include "Misc/PackageName.h"
#include "HAL/IConsoleManager.h"
#include "DEFECT.h"

namespace
{
    void CreateSignFont()
    {
        const FString PackageName = TEXT("/Game/Defect/UI/F_DefectSigns");
        if (UFont* Existing = LoadObject<UFont>(nullptr, TEXT("/Game/Defect/UI/F_DefectSigns.F_DefectSigns")))
        {
            float W = 0, H = 0;
            Existing->GetCharSize(TCHAR(0x42f), W, H);
            if (Existing->RemapChar(TCHAR(0x42f)) != UFont::NULLCHARACTER && W > 0)
            {
                UE_LOG(LogDEFECT, Display, TEXT("DEFECT_SIGN_FONT_VERIFIED: existing Cyrillic glyph %.1f x %.1f"), W, H);
                return;
            }
        }
        UTrueTypeFontFactory* Factory = NewObject<UTrueTypeFontFactory>();
        Factory->SetupFontImportOptions();
        FFontImportOptionsData& Options = Factory->ImportOptions->Data;
        Options.FontName = TEXT("Roboto");
        Options.Height = 28;
        Options.bEnableBold = true;
        Options.bIncludeASCIIRange = true;
        Options.bCreatePrintableOnly = true;
        Options.TexturePageWidth = 1024;
        Options.TexturePageMaxHeight = 1024;
        Options.bUseDistanceFieldAlpha = true;
        Options.DistanceFieldScaleFactor = 8;
        Options.XPadding = 4;
        Options.YPadding = 4;
        Options.Chars.Empty();
        for (uint32 C = 32; C <= 126; ++C) Options.Chars.AppendChar(TCHAR(C));
        for (uint32 C = 0x410; C <= 0x44f; ++C) Options.Chars.AppendChar(TCHAR(C));
        Options.Chars.AppendChar(TCHAR(0x401)); Options.Chars.AppendChar(TCHAR(0x451));
        Options.Chars.AppendChar(TCHAR(0x2014));
        Factory->bPropertiesConfigured = true;
        Factory->bFontSelected = true;
        UPackage* Package = CreatePackage(*PackageName);
        UFont* Font = Cast<UFont>(Factory->FactoryCreateNew(UFont::StaticClass(), Package, FName(TEXT("F_DefectSigns")),
            RF_Public | RF_Standalone, nullptr, GWarn));
        float W = 0, H = 0;
        if (Font) Font->GetCharSize(TCHAR(0x42f), W, H);
        if (!Font || Font->RemapChar(TCHAR(0x42f)) == UFont::NULLCHARACTER || W <= 0)
        {
            UE_LOG(LogDEFECT, Error, TEXT("DEFECT_SIGN_FONT_FAILED: Roboto Cyrillic glyph missing"));
            return;
        }
        FAssetRegistryModule::AssetCreated(Font);
        Package->MarkPackageDirty();
        const FString Filename = FPackageName::LongPackageNameToFilename(PackageName, FPackageName::GetAssetPackageExtension());
        FSavePackageArgs Args;
        Args.TopLevelFlags = RF_Public | RF_Standalone;
        if (UPackage::SavePackage(Package, Font, *Filename, Args)) {
            UE_LOG(LogDEFECT, Display, TEXT("DEFECT_SIGN_FONT_VERIFIED: Roboto Cyrillic glyph %.1f x %.1f"), W, H); }
        else
            UE_LOG(LogDEFECT, Error, TEXT("DEFECT_SIGN_FONT_FAILED: cannot save package"));
    }
    FAutoConsoleCommand CreateFontCommand(TEXT("DEFECT.CreateSignFont"), TEXT("Build offline Roboto Latin/Cyrillic glyph atlas"),
        FConsoleCommandDelegate::CreateStatic(&CreateSignFont));
}
#endif
