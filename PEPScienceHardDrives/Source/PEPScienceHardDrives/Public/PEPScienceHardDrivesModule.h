#pragma once

#include "CoreMinimal.h"
#include "Containers/Map.h"
#include "Containers/Set.h"
#include "Delegates/IDelegateInstance.h"
#include "FGFactoryBlueprintTypes.h"
#include "Modules/ModuleManager.h"
#include "Templates/SubclassOf.h"
#include "UObject/ObjectKey.h"
#include "UObject/WeakObjectPtr.h"

DECLARE_LOG_CATEGORY_EXTERN(LogPEPScienceHardDrives, Log, All);

class AActor;
class AFGBuildable;
class AFGBuildableBlueprintDesigner;
class AFGBuildableFactory;
class AFGBuildableHologram;
class AFGBuildableResourceExtractorBase;
class AFGPlayerController;
class AFGRecipeManager;
class AFGResourceNode;
class AFGResourceNodeBase;
class AFGSchematicManager;
class UBoxComponent;
class UClass;
class UFGRecipe;
class UStaticMeshComponent;

template <typename TCallable>
struct TCallScope;

/**
 * Runtime SML module providing:
 * 1) Blueprint Designer serialization/deserialization cleanup & local node rebinding
 *    for buildable resource nodes (vanilla/PEP/Skyblock Plus) and extractors.
 * 2) Compact 1x1 foundation visual, hologram, and clearance footprints ONLY for
 *    Skyblock Plus Algal Mass, Dirt, Loam, and Peat buildable nodes.
 */
class FPEPScienceHardDrivesModule : public IModuleInterface
{
public:
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;

private:
	struct FBlueprintSerializationStash
	{
		// AFGBuildableResourceExtractorBase state
		bool bHasExtractorState = false;
		TWeakObjectPtr<AActor> ExtractableResource;
		TWeakObjectPtr<AFGResourceNode> ExtractResourceNode;

		// AKLMMBuildableBase (SF+ Modular Miner) state
		bool bHasModularResourceClass = false;
		TWeakObjectPtr<UClass> ModularResourceToProduce;

		// ASFPDirtProofBuildable state
		bool bHasDirtNode = false;
		TWeakObjectPtr<AActor> NativeNode;
		bool bHasNodeCreatedFlag = false;
		bool bNodeCreated = false;

		// ASFPNitrogenWellProofBuildable state
		bool bHasWellNodes = false;
		TWeakObjectPtr<AActor> NativeCore;
		TWeakObjectPtr<AActor> NativeSatellite;
		bool bHasWellCreatedFlag = false;
		bool bWellCreated = false;

		// ASFPToxicAirSourceBuildable state
		bool bHasToxicSource = false;
		TWeakObjectPtr<AActor> NativeSource;
		bool bHasSourceCreatedFlag = false;
		bool bSourceCreated = false;
	};

	static void HandleDesignerBeforeSaveBlueprint(
		TCallScope<void(*)(AFGBuildableBlueprintDesigner*, FBlueprintRecord, AFGPlayerController*, bool)>& Scope,
		AFGBuildableBlueprintDesigner* Designer,
		FBlueprintRecord BlueprintRecord,
		AFGPlayerController* Controller,
		bool bUpdateLastEditedBy);

	static void HandleDesignerAfterSaveBlueprint(
		AFGBuildableBlueprintDesigner* Designer,
		FBlueprintRecord BlueprintRecord,
		AFGPlayerController* Controller,
		bool bUpdateLastEditedBy);

	static void HandleDesignerBeforeDismantleCurrentBuildables(
		TCallScope<void(*)(AFGBuildableBlueprintDesigner*, AFGPlayerController*)>& Scope,
		AFGBuildableBlueprintDesigner* Designer,
		AFGPlayerController* Controller);

	static void HandleDesignerAfterDismantleCurrentBuildables(
		AFGBuildableBlueprintDesigner* Designer,
		AFGPlayerController* Controller);

	static void StashAndClearBuildableForBlueprintSave(
		AFGBuildable* Buildable);

	static void RestoreBuildableAfterBlueprintSave(
		AFGBuildable* Buildable);

	static void HandleBuildablePostSerializedFromBlueprint(
		AFGBuildable* Buildable,
		bool bIsBlueprintWorld);

	static void HandleExtractorBeforeBeginPlay(
		TCallScope<void(*)(AFGBuildableResourceExtractorBase*)>& Scope,
		AFGBuildableResourceExtractorBase* Extractor);

	static void HandleBuildableAfterBeginPlay(
		AFGBuildable* Buildable);

	static void HandleHologramAfterBeginPlay(
		AFGBuildableHologram* Hologram);

	static void HandleFactoryGetProducingPowerConsumptionBase(
		TCallScope<float(*)(const AFGBuildableFactory*)>& Scope,
		const AFGBuildableFactory* Factory);

	static bool IsRemovedRecipe(
		const UClass* RecipeClass);

	static void StripRemovedRecipesFromSchematics(
		AFGSchematicManager* SchematicManager);

	static void HandleSchematicManagerAfterBeginPlay(
		AFGSchematicManager* SchematicManager);

	static void HandleRecipeManagerBeforeAddAvailableRecipe(
		TCallScope<void(*)(AFGRecipeManager*, TSubclassOf<UFGRecipe>)>& Scope,
		AFGRecipeManager* RecipeManager,
		TSubclassOf<UFGRecipe> Recipe);

	static void HandleRecipeManagerBeforeAddAvailableRecipes(
		TCallScope<void(*)(AFGRecipeManager*, TArray<TSubclassOf<UFGRecipe>>)>& Scope,
		AFGRecipeManager* RecipeManager,
		TArray<TSubclassOf<UFGRecipe>> Recipes);

	static bool TryRebindExtractorToLocalNode(
		AFGBuildableResourceExtractorBase* Extractor,
		bool bBeforeBeginPlay);

	static void ScheduleDeferredExtractorRebind(
		AFGBuildableResourceExtractorBase* Extractor);

	static void CompactSpawnedNativeNode(
		AFGBuildable* Buildable);

	static void CompactHologramMeshComponent(
		UStaticMeshComponent* MeshComp);

	static void ClampBoxComponentHorizAndZ(
		UBoxComponent* BoxComp,
		double MinHorizCm,
		double MaxHorizCm,
		double MaxHeightCm);

	static void ClearExtractorReferences(
		AFGBuildableResourceExtractorBase* Extractor);

	static void ClearSkyblockRuntimeNodeRefs(
		AFGBuildable* Buildable,
		bool bCreatedFlagValue);

	static void ClearStaleSkyblockNodeRefsInBeginPlay(
		AFGBuildable* Buildable);

	static void PruneTrackedMaps();

	FDelegateHandle DesignerBeforeSaveBlueprintHandle;
	FDelegateHandle DesignerAfterSaveBlueprintHandle;
	FDelegateHandle DesignerBeforeDismantleHandle;
	FDelegateHandle DesignerAfterDismantleHandle;
	FDelegateHandle BuildablePostSerializeFromBlueprintHandle;
	FDelegateHandle ExtractorBeginPlayHandle;
	FDelegateHandle BuildableBeginPlayHandle;
	FDelegateHandle HologramBeginPlayHandle;
	FDelegateHandle FactoryGetProducingPowerBaseHandle;
	FDelegateHandle SchematicManagerBeginPlayHandle;
	FDelegateHandle RecipeManagerAddAvailableRecipeHandle;
	FDelegateHandle RecipeManagerAddAvailableRecipesHandle;

	static TMap<TObjectKey<AFGBuildable>, FBlueprintSerializationStash> SerializationStashes;
	static TSet<TObjectKey<AFGBuildable>> BlueprintPreviewActors;
	static TSet<TObjectKey<AFGBuildableResourceExtractorBase>> PendingBlueprintExtractors;
	static TMap<TObjectKey<AFGBuildableBlueprintDesigner>, TArray<TWeakObjectPtr<AFGBuildable>>> PendingClearDesignerBuildables;
	static FName Name_AtmoCollectorClass;
	static FName Name_HarvestWaterLowRecipe;
	static FName Name_HarvestWaterHighRecipe;
};
