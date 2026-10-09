#include "SarLandscapeLibrary.h"

#include "Engine/Engine.h"
#include "Engine/World.h"

#if WITH_EDITOR
#include "Landscape.h"
#include "LandscapeProxy.h"
#include "LandscapeInfo.h"
#include "LandscapeLayerInfoObject.h"
#include "Materials/MaterialInterface.h"
#include "IImageWrapper.h"
#include "IImageWrapperModule.h"
#include "Misc/FileHelper.h"
#include "Modules/ModuleManager.h"
#endif

#if WITH_EDITOR
namespace
{
	/** Decode a PNG into raw samples at the requested bit depth. */
	bool DecodePNG(const FString& Path, int32 ExpectedX, int32 ExpectedY,
		ERGBFormat Format, int32 BitDepth, TArray64<uint8>& OutRaw)
	{
		TArray<uint8> FileData;
		if (!FFileHelper::LoadFileToArray(FileData, *Path))
		{
			UE_LOG(LogTemp, Error, TEXT("SarLandscapeLibrary: cannot read %s"), *Path);
			return false;
		}

		IImageWrapperModule& Module = FModuleManager::LoadModuleChecked<IImageWrapperModule>(FName("ImageWrapper"));
		TSharedPtr<IImageWrapper> Wrapper = Module.CreateImageWrapper(EImageFormat::PNG);
		if (!Wrapper.IsValid() || !Wrapper->SetCompressed(FileData.GetData(), FileData.Num()))
		{
			UE_LOG(LogTemp, Error, TEXT("SarLandscapeLibrary: %s is not a valid PNG"), *Path);
			return false;
		}
		if (Wrapper->GetWidth() != ExpectedX || Wrapper->GetHeight() != ExpectedY)
		{
			UE_LOG(LogTemp, Error, TEXT("SarLandscapeLibrary: %s is %dx%d but landscape needs %dx%d"),
				*Path, (int32)Wrapper->GetWidth(), (int32)Wrapper->GetHeight(), ExpectedX, ExpectedY);
			return false;
		}
		if (!Wrapper->GetRaw(Format, BitDepth, OutRaw))
		{
			UE_LOG(LogTemp, Error, TEXT("SarLandscapeLibrary: failed to decode %s at %d-bit"), *Path, BitDepth);
			return false;
		}
		return true;
	}

	/**
	 * Shared implementation. Layer arrays may be empty, in which case this
	 * behaves exactly like the original heightmap-only path.
	 */
	AActor* CreateLandscapeInternal(
		UObject* WorldContextObject,
		const FString& HeightmapPath,
		const TArray<FString>& LayerNames,
		const TArray<FString>& LayerWeightmapPaths,
		const TArray<UObject*>& LayerInfoObjects,
		UMaterialInterface* LandscapeMaterial,
		FVector Location, FVector Scale,
		int32 QuadsPerSection, int32 SectionsPerComponent,
		int32 ComponentCountX, int32 ComponentCountY)
	{
		UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::LogAndReturnNull) : nullptr;
		if (!World)
		{
			UE_LOG(LogTemp, Error, TEXT("SarLandscapeLibrary: no world from context object"));
			return nullptr;
		}

		const int32 QuadsPerComponent = SectionsPerComponent * QuadsPerSection;
		const int32 SizeX = ComponentCountX * QuadsPerComponent + 1;
		const int32 SizeY = ComponentCountY * QuadsPerComponent + 1;
		const int32 NumVerts = SizeX * SizeY;

		// ---- Heightmap ----
		TArray64<uint8> RawHeight;
		if (!DecodePNG(HeightmapPath, SizeX, SizeY, ERGBFormat::Gray, 16, RawHeight))
		{
			return nullptr;
		}
		TArray<uint16> HeightData;
		HeightData.SetNumUninitialized(NumVerts);
		FMemory::Memcpy(HeightData.GetData(), RawHeight.GetData(), NumVerts * sizeof(uint16));

		// ---- Layer weightmaps ----
		const int32 NumLayers = FMath::Min3(LayerNames.Num(), LayerWeightmapPaths.Num(), LayerInfoObjects.Num());
		if (LayerNames.Num() != LayerWeightmapPaths.Num() || LayerNames.Num() != LayerInfoObjects.Num())
		{
			UE_LOG(LogTemp, Warning,
				TEXT("SarLandscapeLibrary: layer arrays differ in length (%d names, %d weightmaps, %d infos); using %d"),
				LayerNames.Num(), LayerWeightmapPaths.Num(), LayerInfoObjects.Num(), NumLayers);
		}

		TArray<FLandscapeImportLayerInfo> ImportLayers;
		for (int32 i = 0; i < NumLayers; ++i)
		{
			ULandscapeLayerInfoObject* Info = Cast<ULandscapeLayerInfoObject>(LayerInfoObjects[i]);
			if (!Info)
			{
				UE_LOG(LogTemp, Error, TEXT("SarLandscapeLibrary: layer %d ('%s') has no ULandscapeLayerInfoObject; skipped"),
					i, *LayerNames[i]);
				continue;
			}

			TArray64<uint8> RawWeights;
			if (!DecodePNG(LayerWeightmapPaths[i], SizeX, SizeY, ERGBFormat::Gray, 8, RawWeights))
			{
				continue;
			}

			FLandscapeImportLayerInfo ImportLayer;
			ImportLayer.LayerName = FName(*LayerNames[i]);
			ImportLayer.LayerInfo = Info;
			ImportLayer.SourceFilePath = LayerWeightmapPaths[i];
			ImportLayer.LayerData.SetNumUninitialized(NumVerts);
			FMemory::Memcpy(ImportLayer.LayerData.GetData(), RawWeights.GetData(), NumVerts);
			ImportLayers.Add(MoveTemp(ImportLayer));

			UE_LOG(LogTemp, Display, TEXT("SarLandscapeLibrary: layer '%s' <- %s"),
				*LayerNames[i], *LayerWeightmapPaths[i]);
		}

		// ---- Spawn + Import, mirroring the editor's own New Landscape flow ----
		TMap<FGuid, TArray<uint16>> HeightDataPerLayers;
		HeightDataPerLayers.Add(FGuid(), MoveTemp(HeightData));
		TMap<FGuid, TArray<FLandscapeImportLayerInfo>> MaterialLayerDataPerLayers;
		MaterialLayerDataPerLayers.Add(FGuid(), MoveTemp(ImportLayers));

		ALandscape* Landscape = World->SpawnActor<ALandscape>(Location, FRotator::ZeroRotator);
		if (!Landscape)
		{
			UE_LOG(LogTemp, Error, TEXT("SarLandscapeLibrary: SpawnActor<ALandscape> failed"));
			return nullptr;
		}
		Landscape->SetActorRelativeScale3D(Scale);

		// The material MUST be set before Import(). Import prunes any layer the
		// currently assigned material does not reference, logging
		// "MapCheck: Removed unused layer weightmap" -- so assigning it
		// afterwards silently discards every weightmap we just imported and the
		// terrain still renders black.
		if (LandscapeMaterial)
		{
			Landscape->LandscapeMaterial = LandscapeMaterial;
		}
		// Lighting LOD heuristic copied from LandscapeEditorDetailCustomization_NewLandscape.cpp
		Landscape->StaticLightingLOD = FMath::DivideAndRoundUp(FMath::CeilLogTwo((SizeX * SizeY) / (2048 * 2048) + 1), (uint32)2);

		Landscape->Import(FGuid::NewGuid(), 0, 0, SizeX - 1, SizeY - 1,
			SectionsPerComponent, QuadsPerSection, HeightDataPerLayers,
			*HeightmapPath, MaterialLayerDataPerLayers,
			ELandscapeImportAlphamapType::Additive,
			TArrayView<const FLandscapeLayer>());

		ULandscapeInfo* Info = Landscape->GetLandscapeInfo();
		if (!Info)
		{
			Info = Landscape->CreateLandscapeInfo();
		}
		if (Info)
		{
			Info->UpdateLayerInfoMap(Landscape);
		}

		UE_LOG(LogTemp, Display, TEXT("SarLandscapeLibrary: created %dx%d landscape from %s with %d layer(s)"),
			SizeX, SizeY, *HeightmapPath, NumLayers);
		return Landscape;
	}
}
#endif

AActor* USarLandscapeLibrary::CreateLandscapeFromHeightmapPNG(
	UObject* WorldContextObject,
	const FString& HeightmapPath,
	FVector Location,
	FVector Scale,
	int32 QuadsPerSection,
	int32 SectionsPerComponent,
	int32 ComponentCountX,
	int32 ComponentCountY)
{
#if WITH_EDITOR
	return CreateLandscapeInternal(WorldContextObject, HeightmapPath,
		TArray<FString>(), TArray<FString>(), TArray<UObject*>(), nullptr,
		Location, Scale, QuadsPerSection, SectionsPerComponent,
		ComponentCountX, ComponentCountY);
#else
	return nullptr;
#endif
}

AActor* USarLandscapeLibrary::CreateLandscapeWithLayers(
	UObject* WorldContextObject,
	const FString& HeightmapPath,
	const TArray<FString>& LayerNames,
	const TArray<FString>& LayerWeightmapPaths,
	const TArray<UObject*>& LayerInfoObjects,
	UMaterialInterface* LandscapeMaterial,
	FVector Location,
	FVector Scale,
	int32 QuadsPerSection,
	int32 SectionsPerComponent,
	int32 ComponentCountX,
	int32 ComponentCountY)
{
#if WITH_EDITOR
	return CreateLandscapeInternal(WorldContextObject, HeightmapPath,
		LayerNames, LayerWeightmapPaths, LayerInfoObjects, LandscapeMaterial,
		Location, Scale, QuadsPerSection, SectionsPerComponent,
		ComponentCountX, ComponentCountY);
#else
	return nullptr;
#endif
}

