// Editor-scripting bridge for programmatic Landscape creation.
//
// ALandscapeProxy::Import() â€” the engine's real landscape-creation entry point â€”
// is plain LANDSCAPE_API C++ under WITH_EDITOR, not a UFUNCTION, so it is
// unreachable from Python/Blueprint. This library wraps it so the SAR terrain
// bake script (see Scenic/examples/airsim/terrain/) can build whole variant
// levels headlessly: heightmap PNG in, Landscape actor out.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "SarLandscapeLibrary.generated.h"

UCLASS()
class SARENV_API USarLandscapeLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/**
	 * Create a Landscape actor from a 16-bit grayscale PNG heightmap. Editor only
	 * (returns null in a packaged game).
	 *
	 * The PNG resolution must equal (ComponentCountX * SectionsPerComponent *
	 * QuadsPerSection + 1) x (the same for Y) â€” e.g. the defaults give 505x505,
	 * matching generate_heightmaps.py's output.
	 *
	 * Location is where the landscape's min corner vertex goes; pass
	 * (-half, -half, 0) of the scaled world size to center it on the origin.
	 */
	UFUNCTION(BlueprintCallable, Category = "SAR|Landscape")
	static AActor* CreateLandscapeFromHeightmapPNG(
		UObject* WorldContextObject,
		const FString& HeightmapPath,
		FVector Location,
		FVector Scale,
		int32 QuadsPerSection = 63,
		int32 SectionsPerComponent = 1,
		int32 ComponentCountX = 8,
		int32 ComponentCountY = 8);

	/**
	 * As above, but also imports painted layer weightmaps.
	 *
	 * WHY THIS EXISTS. A weightmap-driven landscape material (Brushify's
	 * auto-material, and most auto-materials) samples per-layer weights via
	 * LandscapeLayerSample nodes. With no layers painted every sample returns
	 * zero and the terrain renders pure black â€” lit trees over a black floor.
	 * Import() has always accepted layer data; the original wrapper simply
	 * passed an empty map.
	 *
	 * LayerNames, LayerWeightmapPaths and LayerInfoObjects are parallel arrays.
	 * Each weightmap must be an 8-bit grayscale PNG at the same resolution as
	 * the heightmap, where 255 means full weight for that layer.
	 *
	 * Weights are imported as Additive, so layers should sum to roughly 255
	 * across the set at any given texel; the engine normalises, but wildly
	 * unnormalised input gives washed-out blending.
	 *
	 * LandscapeMaterial must be supplied here rather than assigned afterwards.
	 * Import() prunes any layer the *currently assigned* material does not
	 * reference, logging "MapCheck: Removed unused layer weightmap" -- so
	 * assigning the material after import silently discards every weightmap and
	 * the terrain still renders black.
	 */
	UFUNCTION(BlueprintCallable, Category = "SAR|Landscape")
	static AActor* CreateLandscapeWithLayers(
		UObject* WorldContextObject,
		const FString& HeightmapPath,
		const TArray<FString>& LayerNames,
		const TArray<FString>& LayerWeightmapPaths,
		const TArray<UObject*>& LayerInfoObjects,
		UMaterialInterface* LandscapeMaterial,
		FVector Location,
		FVector Scale,
		int32 QuadsPerSection = 63,
		int32 SectionsPerComponent = 1,
		int32 ComponentCountX = 8,
		int32 ComponentCountY = 8);
};

