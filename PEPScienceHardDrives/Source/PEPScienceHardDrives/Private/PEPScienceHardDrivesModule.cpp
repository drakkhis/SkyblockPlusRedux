#include "PEPScienceHardDrivesModule.h"

#include "Buildables/FGBuildable.h"
#include "Buildables/FGBuildableBlueprintDesigner.h"
#include "Buildables/FGBuildableFactory.h"
#include "Buildables/FGBuildableManufacturer.h"
#include "Buildables/FGBuildableResourceExtractorBase.h"
#include "Buildables/FGBuildableWaterPump.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "FGClearanceData.h"
#include "FGDismantleInterface.h"
#include "FGRecipe.h"
#include "FGRecipeManager.h"
#include "FGSchematic.h"
#include "FGSchematicManager.h"
#include "Hologram/FGBuildableHologram.h"
#include "Hologram/FGHologram.h"
#include "Misc/CoreMiscDefines.h"
#include "NodeCompactionMath.h"
#include "Patching/NativeHookManager.h"
#include "Resources/FGBuildingDescriptor.h"
#include "Resources/FGExtractableResourceInterface.h"
#include "Resources/FGResourceNode.h"
#include "Resources/FGResourceNodeBase.h"
#include "TimerManager.h"
#include "UObject/Package.h"
#include "UObject/UnrealType.h"
#include "Unlocks/FGUnlock.h"
#include "Unlocks/FGUnlockRecipe.h"

#include <initializer_list>
#include <limits>
#include <string>

DEFINE_LOG_CATEGORY(LogPEPScienceHardDrives);

TMap<TObjectKey<AFGBuildable>, FPEPScienceHardDrivesModule::FBlueprintSerializationStash>
	FPEPScienceHardDrivesModule::SerializationStashes;
TSet<TObjectKey<AFGBuildable>> FPEPScienceHardDrivesModule::BlueprintPreviewActors;
TSet<TObjectKey<AFGBuildableResourceExtractorBase>> FPEPScienceHardDrivesModule::PendingBlueprintExtractors;
TMap<TObjectKey<AFGBuildableBlueprintDesigner>, TArray<TWeakObjectPtr<AFGBuildable>>>
	FPEPScienceHardDrivesModule::PendingClearDesignerBuildables;
FName FPEPScienceHardDrivesModule::Name_AtmoCollectorClass(NAME_None);
FName FPEPScienceHardDrivesModule::Name_HarvestWaterLowRecipe(NAME_None);
FName FPEPScienceHardDrivesModule::Name_HarvestWaterHighRecipe(NAME_None);

namespace
{
	const TCHAR* PropName_NativeNode = TEXT("NativeNode");
	const TCHAR* PropName_NodeCreated = TEXT("bNodeCreated");
	const TCHAR* PropName_NativeCore = TEXT("NativeCore");
	const TCHAR* PropName_NativeSatellite = TEXT("NativeSatellite");
	const TCHAR* PropName_WellCreated = TEXT("bWellCreated");
	const TCHAR* PropName_NativeSource = TEXT("NativeSource");
	const TCHAR* PropName_SourceCreated = TEXT("bSourceCreated");
	const TCHAR* PropName_DirtMesh = TEXT("DirtMesh");
	const TCHAR* PropName_ResourceToProduce = TEXT("mResourceToProduce");
	const TCHAR* PropName_MasterBuilding = TEXT("mMasterBuilding");
	const TCHAR* CompName_AlgalPlacementTarget = TEXT("SFPAlgalPlacementTarget");
	const TCHAR* CompName_DirtMesh = TEXT("DirtMesh");

	bool IsSFPPEPINTClass(const UClass* CandidateClass)
	{
		if (!CandidateClass)
		{
			return false;
		}
		const UPackage* Pkg = CandidateClass->GetOuterUPackage();
		return Pkg && Pkg->GetName().Equals(TEXT("/Script/SFPPEPINT"), ESearchCase::CaseSensitive);
	}

	bool IsCompactNodeClass(const UClass* CandidateClass)
	{
		if (!CandidateClass)
		{
			return false;
		}
		const UPackage* Pkg = CandidateClass->GetOuterUPackage();
		if (!Pkg)
		{
			return false;
		}

		const FString PkgName = Pkg->GetName();
		const FString ClsName = CandidateClass->GetName();
		const auto PkgUtf8 = StringCast<UTF8CHAR>(*PkgName);
		const auto ClsUtf8 = StringCast<UTF8CHAR>(*ClsName);
		return PEPSHD::IsCompactSkyblockNodeClass(
			std::string_view(reinterpret_cast<const char*>(PkgUtf8.Get()), PkgUtf8.Length()),
			std::string_view(reinterpret_cast<const char*>(ClsUtf8.Get()), ClsUtf8.Length()));
	}

	bool ReadObjectProperty(const UObject* Obj, const TCHAR* PropName, UObject*& OutValue)
	{
		OutValue = nullptr;
		if (!Obj)
		{
			return false;
		}
		if (const FObjectPropertyBase* ObjProp = FindFProperty<FObjectPropertyBase>(Obj->GetClass(), PropName))
		{
			OutValue = ObjProp->GetObjectPropertyValue_InContainer(Obj);
			return true;
		}
		return false;
	}

	bool WriteObjectProperty(UObject* Obj, const TCHAR* PropName, UObject* Value)
	{
		if (!Obj)
		{
			return false;
		}
		if (const FObjectPropertyBase* ObjProp = FindFProperty<FObjectPropertyBase>(Obj->GetClass(), PropName))
		{
			ObjProp->SetObjectPropertyValue_InContainer(Obj, Value);
			return true;
		}
		return false;
	}

	bool ReadBoolProperty(const UObject* Obj, const TCHAR* PropName, bool& OutValue)
	{
		OutValue = false;
		if (!Obj)
		{
			return false;
		}
		if (const FBoolProperty* BoolProp = FindFProperty<FBoolProperty>(Obj->GetClass(), PropName))
		{
			OutValue = BoolProp->GetPropertyValue_InContainer(Obj);
			return true;
		}
		return false;
	}

	bool WriteBoolProperty(UObject* Obj, const TCHAR* PropName, bool Value)
	{
		if (!Obj)
		{
			return false;
		}
		if (const FBoolProperty* BoolProp = FindFProperty<FBoolProperty>(Obj->GetClass(), PropName))
		{
			BoolProp->SetPropertyValue_InContainer(Obj, Value);
			return true;
		}
		return false;
	}

	bool ReadClassProperty(const UObject* Obj, const TCHAR* PropName, UClass*& OutClass)
	{
		OutClass = nullptr;
		if (!Obj)
		{
			return false;
		}
		if (const FClassProperty* ClassProp = FindFProperty<FClassProperty>(Obj->GetClass(), PropName))
		{
			OutClass = Cast<UClass>(ClassProp->GetObjectPropertyValue_InContainer(Obj));
			return true;
		}
		return false;
	}

	bool WriteClassProperty(UObject* Obj, const TCHAR* PropName, UClass* Value)
	{
		if (!Obj)
		{
			return false;
		}
		if (const FClassProperty* ClassProp = FindFProperty<FClassProperty>(Obj->GetClass(), PropName))
		{
			ClassProp->SetObjectPropertyValue_InContainer(Obj, Value);
			return true;
		}
		return false;
	}

	void CompactClearanceArray(TArray<FFGClearanceData>& ClearanceList)
	{
		for (FFGClearanceData& Entry : ClearanceList)
		{
			if (!Entry.ClearanceBox.IsValid)
			{
				continue;
			}
			const PEPSHD::FBox3d InputBox{
				static_cast<double>(Entry.ClearanceBox.Min.X),
				static_cast<double>(Entry.ClearanceBox.Min.Y),
				static_cast<double>(Entry.ClearanceBox.Min.Z),
				static_cast<double>(Entry.ClearanceBox.Max.X),
				static_cast<double>(Entry.ClearanceBox.Max.Y),
				static_cast<double>(Entry.ClearanceBox.Max.Z)
			};
			const PEPSHD::FBox3d OutputBox = PEPSHD::CompactClearanceBox(InputBox);
			Entry.ClearanceBox.Min = FVector(OutputBox.MinX, OutputBox.MinY, OutputBox.MinZ);
			Entry.ClearanceBox.Max = FVector(OutputBox.MaxX, OutputBox.MaxY, OutputBox.MaxZ);
		}
	}

	UStaticMeshComponent* FindDirtMeshComponent(const AFGBuildable* Buildable)
	{
		if (!Buildable)
		{
			return nullptr;
		}

		UObject* PropObj = nullptr;
		if (ReadObjectProperty(Buildable, PropName_DirtMesh, PropObj))
		{
			if (UStaticMeshComponent* MeshComp = Cast<UStaticMeshComponent>(PropObj))
			{
				return MeshComp;
			}
		}

		TInlineComponentArray<UStaticMeshComponent*> MeshComps(Buildable);
		for (UStaticMeshComponent* MeshComp : MeshComps)
		{
			if (MeshComp && MeshComp->GetFName().ToString().Equals(CompName_DirtMesh, ESearchCase::IgnoreCase))
			{
				return MeshComp;
			}
		}
		return nullptr;
	}

	bool IsDistFromActorBeyond(const AActor* A, const AActor* B, double ThresholdCm)
	{
		if (!A || !B)
		{
			return false;
		}
		const FVector Delta = B->GetActorLocation() - A->GetActorLocation();
		return PEPSHD::IsStaleExternalDistance(Delta.X, Delta.Y, Delta.Z, ThresholdCm);
	}
} // namespace

void FPEPScienceHardDrivesModule::PruneTrackedMaps()
{
	for (auto It = SerializationStashes.CreateIterator(); It; ++It)
	{
		if (!It.Key().ResolveObjectPtr())
		{
			It.RemoveCurrent();
		}
	}
	for (auto It = BlueprintPreviewActors.CreateIterator(); It; ++It)
	{
		if (!It->ResolveObjectPtr())
		{
			It.RemoveCurrent();
		}
	}
	for (auto It = PendingBlueprintExtractors.CreateIterator(); It; ++It)
	{
		if (!It->ResolveObjectPtr())
		{
			It.RemoveCurrent();
		}
	}
	for (auto It = PendingClearDesignerBuildables.CreateIterator(); It; ++It)
	{
		if (!It.Key().ResolveObjectPtr())
		{
			It.RemoveCurrent();
		}
	}
}

void FPEPScienceHardDrivesModule::ClearExtractorReferences(AFGBuildableResourceExtractorBase* Extractor)
{
	if (!Extractor)
	{
		return;
	}
	// Clear backing properties directly instead of calling DisconnectExtractableResource()
	// so any shared resource node in a Blueprint Designer never gets marked unoccupied.
	Extractor->mExtractableResource = nullptr;
	Extractor->mExtractResourceNode = nullptr;
	WriteClassProperty(Extractor, PropName_ResourceToProduce, nullptr);
}

void FPEPScienceHardDrivesModule::ClearSkyblockRuntimeNodeRefs(AFGBuildable* Buildable, bool bCreatedFlagValue)
{
	if (!Buildable || !IsSFPPEPINTClass(Buildable->GetClass()))
	{
		return;
	}

	WriteObjectProperty(Buildable, PropName_NativeNode, nullptr);
	WriteBoolProperty(Buildable, PropName_NodeCreated, bCreatedFlagValue);

	WriteObjectProperty(Buildable, PropName_NativeCore, nullptr);
	WriteObjectProperty(Buildable, PropName_NativeSatellite, nullptr);
	WriteBoolProperty(Buildable, PropName_WellCreated, bCreatedFlagValue);

	WriteObjectProperty(Buildable, PropName_NativeSource, nullptr);
	WriteBoolProperty(Buildable, PropName_SourceCreated, bCreatedFlagValue);
}

void FPEPScienceHardDrivesModule::ClearStaleSkyblockNodeRefsInBeginPlay(AFGBuildable* Buildable)
{
	if (!Buildable || !Buildable->HasAuthority() || !IsSFPPEPINTClass(Buildable->GetClass()))
	{
		return;
	}

	auto ClearIfAnyStale = [&](std::initializer_list<const TCHAR*> ActorProps, const TCHAR* FlagProp)
	{
		bool bAnyStale = false;
		for (const TCHAR* Prop : ActorProps)
		{
			UObject* Obj = nullptr;
			if (ReadObjectProperty(Buildable, Prop, Obj) && Obj)
			{
				const AActor* Actor = Cast<AActor>(Obj);
				if (!IsValid(Actor) || IsDistFromActorBeyond(Buildable, Actor, PEPSHD::kStaleNodeDistanceCm))
				{
					bAnyStale = true;
					break;
				}
			}
		}
		if (!bAnyStale)
		{
			return;
		}
		UE_LOG(LogPEPScienceHardDrives, Log,
			TEXT("Clearing stale runtime node reference (%s) on %s before BeginPlay."),
			FlagProp, *Buildable->GetName());
		for (const TCHAR* Prop : ActorProps)
		{
			WriteObjectProperty(Buildable, Prop, nullptr);
		}
		WriteBoolProperty(Buildable, FlagProp, false);
	};

	ClearIfAnyStale({ PropName_NativeNode }, PropName_NodeCreated);
	ClearIfAnyStale({ PropName_NativeCore, PropName_NativeSatellite }, PropName_WellCreated);
	ClearIfAnyStale({ PropName_NativeSource }, PropName_SourceCreated);
}

void FPEPScienceHardDrivesModule::CompactHologramMeshComponent(UStaticMeshComponent* MeshComp)
{
	if (!MeshComp)
	{
		return;
	}

	const FVector CurScale = MeshComp->GetRelativeScale3D();
	const FVector CurLoc = MeshComp->GetRelativeLocation();
	double Factor = 1.0;

	if (UStaticMesh* Mesh = MeshComp->GetStaticMesh())
	{
		const FVector Ext = Mesh->GetBounds().BoxExtent;
		const double WorldHalfX = static_cast<double>(Ext.X) * FMath::Abs(static_cast<double>(CurScale.X));
		const double WorldHalfY = static_cast<double>(Ext.Y) * FMath::Abs(static_cast<double>(CurScale.Y));
		Factor = PEPSHD::ComputeUniformCompactFactor(WorldHalfX, WorldHalfY);
	}
	else if (CurScale.GetAbsMax() > 0.99)
	{
		Factor = PEPSHD::kCompactFallbackScale;
	}

	if (Factor < 0.999)
	{
		MeshComp->SetRelativeScale3D(CurScale * Factor);
		MeshComp->SetRelativeLocation(CurLoc * Factor);
		MeshComp->UpdateBounds();
	}
}

void FPEPScienceHardDrivesModule::ClampBoxComponentHorizAndZ(
	UBoxComponent* BoxComp,
	double MinHorizCm,
	double MaxHorizCm,
	double MaxHeightCm)
{
	if (!IsValid(BoxComp))
	{
		return;
	}

	const FVector WorldScale = BoxComp->GetComponentScale().GetAbs();
	const double SafeScaleX = WorldScale.X > 1e-3 ? static_cast<double>(WorldScale.X) : 1.0;
	const double SafeScaleY = WorldScale.Y > 1e-3 ? static_cast<double>(WorldScale.Y) : 1.0;
	const double SafeScaleZ = WorldScale.Z > 1e-3 ? static_cast<double>(WorldScale.Z) : 1.0;

	auto ComputeTargetHoriz = [MinHorizCm, MaxHorizCm](double WorldHalf) -> double
	{
		if (MinHorizCm > 0.0)
		{
			const double Clamped = PEPSHD::ClampAimBoxHalfExtent(WorldHalf, MinHorizCm, MaxHorizCm);
			return Clamped < MinHorizCm ? MinHorizCm : Clamped;
		}
		return (MaxHorizCm > 0.0 && WorldHalf > MaxHorizCm) ? MaxHorizCm : WorldHalf;
	};

	const FVector Unscaled = BoxComp->GetUnscaledBoxExtent();
	const double TargetWorldHalfX = ComputeTargetHoriz(static_cast<double>(Unscaled.X) * SafeScaleX);
	const double TargetWorldHalfY = ComputeTargetHoriz(static_cast<double>(Unscaled.Y) * SafeScaleY);

	double TargetWorldHalfZ = static_cast<double>(Unscaled.Z) * SafeScaleZ;
	if (MaxHeightCm > 0.0 && TargetWorldHalfZ > MaxHeightCm)
	{
		TargetWorldHalfZ = MaxHeightCm;
	}
	if (MinHorizCm > 0.0 && TargetWorldHalfZ < 40.0)
	{
		TargetWorldHalfZ = 40.0;
	}

	const FVector NewUnscaled(
		TargetWorldHalfX / SafeScaleX,
		TargetWorldHalfY / SafeScaleY,
		TargetWorldHalfZ / SafeScaleZ);

	if (!NewUnscaled.Equals(Unscaled, 0.25))
	{
		BoxComp->SetBoxExtent(NewUnscaled, /*bUpdateOverlaps=*/true);
	}
}

void FPEPScienceHardDrivesModule::CompactSpawnedNativeNode(AFGBuildable* Buildable)
{
	if (!IsValid(Buildable) || Buildable->IsActorBeingDestroyed())
	{
		return;
	}

	UObject* NodeObj = nullptr;
	if (!ReadObjectProperty(Buildable, PropName_NativeNode, NodeObj) || !NodeObj)
	{
		return;
	}

	AFGResourceNodeBase* ResourceNode = Cast<AFGResourceNodeBase>(NodeObj);
	if (!IsValid(ResourceNode) || ResourceNode->IsActorBeingDestroyed())
	{
		return;
	}

	CompactClearanceArray(ResourceNode->mClearanceData);

	if (IsValid(ResourceNode->mBoxComponent))
	{
		ClampBoxComponentHorizAndZ(
			ResourceNode->mBoxComponent,
			PEPSHD::kCompactMinAimBoxHalfExtentCm,
			PEPSHD::kCompactTargetHalfExtentCm,
			PEPSHD::kCompactMaxHeightCm);
	}

	TInlineComponentArray<UBoxComponent*> NodeBoxes(ResourceNode);
	for (UBoxComponent* BoxComp : NodeBoxes)
	{
		if (BoxComp && BoxComp->GetFName().ToString().Equals(CompName_AlgalPlacementTarget, ESearchCase::IgnoreCase))
		{
			ClampBoxComponentHorizAndZ(
				BoxComp,
				PEPSHD::kCompactMinAimBoxHalfExtentCm,
				PEPSHD::kCompactTargetHalfExtentCm,
				PEPSHD::kCompactMaxHeightCm);
		}
	}
}

void FPEPScienceHardDrivesModule::StashAndClearBuildableForBlueprintSave(AFGBuildable* Buildable)
{
	if (!IsValid(Buildable))
	{
		return;
	}

	FBlueprintSerializationStash Stash;
	bool bShouldStash = false;

	if (AFGBuildableResourceExtractorBase* Extractor = Cast<AFGBuildableResourceExtractorBase>(Buildable))
	{
		Stash.bHasExtractorState = true;
		Stash.ExtractableResource = Extractor->mExtractableResource.Get();
		Stash.ExtractResourceNode = Extractor->mExtractResourceNode.Get();

		UClass* ProduceClass = nullptr;
		if (ReadClassProperty(Extractor, PropName_ResourceToProduce, ProduceClass))
		{
			Stash.bHasModularResourceClass = true;
			Stash.ModularResourceToProduce = ProduceClass;
		}

		ClearExtractorReferences(Extractor);
		bShouldStash = true;
	}

	if (IsSFPPEPINTClass(Buildable->GetClass()))
	{
		UObject* ObjVal = nullptr;
		bool bVal = false;

		if (ReadObjectProperty(Buildable, PropName_NativeNode, ObjVal))
		{
			Stash.bHasDirtNode = true;
			Stash.NativeNode = Cast<AActor>(ObjVal);
			bShouldStash = true;
		}
		if (ReadBoolProperty(Buildable, PropName_NodeCreated, bVal))
		{
			Stash.bHasNodeCreatedFlag = true;
			Stash.bNodeCreated = bVal;
			bShouldStash = true;
		}

		if (ReadObjectProperty(Buildable, PropName_NativeCore, ObjVal))
		{
			Stash.bHasWellNodes = true;
			Stash.NativeCore = Cast<AActor>(ObjVal);
			bShouldStash = true;
		}
		if (ReadObjectProperty(Buildable, PropName_NativeSatellite, ObjVal))
		{
			Stash.bHasWellNodes = true;
			Stash.NativeSatellite = Cast<AActor>(ObjVal);
			bShouldStash = true;
		}
		if (ReadBoolProperty(Buildable, PropName_WellCreated, bVal))
		{
			Stash.bHasWellCreatedFlag = true;
			Stash.bWellCreated = bVal;
			bShouldStash = true;
		}

		if (ReadObjectProperty(Buildable, PropName_NativeSource, ObjVal))
		{
			Stash.bHasToxicSource = true;
			Stash.NativeSource = Cast<AActor>(ObjVal);
			bShouldStash = true;
		}
		if (ReadBoolProperty(Buildable, PropName_SourceCreated, bVal))
		{
			Stash.bHasSourceCreatedFlag = true;
			Stash.bSourceCreated = bVal;
			bShouldStash = true;
		}

		ClearSkyblockRuntimeNodeRefs(Buildable, /*bCreatedFlagValue=*/false);
	}

	if (bShouldStash)
	{
		SerializationStashes.Add(TObjectKey<AFGBuildable>(Buildable), MoveTemp(Stash));
	}
}

void FPEPScienceHardDrivesModule::RestoreBuildableAfterBlueprintSave(AFGBuildable* Buildable)
{
	if (!IsValid(Buildable))
	{
		return;
	}

	FBlueprintSerializationStash Stash;
	if (!SerializationStashes.RemoveAndCopyValue(TObjectKey<AFGBuildable>(Buildable), Stash))
	{
		return;
	}

	if (Stash.bHasExtractorState)
	{
		if (AFGBuildableResourceExtractorBase* Extractor = Cast<AFGBuildableResourceExtractorBase>(Buildable))
		{
			Extractor->mExtractableResource = Stash.ExtractableResource.Get();
			Extractor->mExtractResourceNode = Stash.ExtractResourceNode.Get();
			if (Stash.bHasModularResourceClass)
			{
				WriteClassProperty(Extractor, PropName_ResourceToProduce, Stash.ModularResourceToProduce.Get());
			}
		}
	}

	if (Stash.bHasDirtNode)
	{
		WriteObjectProperty(Buildable, PropName_NativeNode, Stash.NativeNode.Get());
	}
	if (Stash.bHasNodeCreatedFlag)
	{
		WriteBoolProperty(Buildable, PropName_NodeCreated, Stash.bNodeCreated);
	}

	if (Stash.bHasWellNodes)
	{
		WriteObjectProperty(Buildable, PropName_NativeCore, Stash.NativeCore.Get());
		WriteObjectProperty(Buildable, PropName_NativeSatellite, Stash.NativeSatellite.Get());
	}
	if (Stash.bHasWellCreatedFlag)
	{
		WriteBoolProperty(Buildable, PropName_WellCreated, Stash.bWellCreated);
	}

	if (Stash.bHasToxicSource)
	{
		WriteObjectProperty(Buildable, PropName_NativeSource, Stash.NativeSource.Get());
	}
	if (Stash.bHasSourceCreatedFlag)
	{
		WriteBoolProperty(Buildable, PropName_SourceCreated, Stash.bSourceCreated);
	}
}

void FPEPScienceHardDrivesModule::HandleDesignerBeforeSaveBlueprint(
	TCallScope<void(*)(AFGBuildableBlueprintDesigner*, FBlueprintRecord, AFGPlayerController*, bool)>& Scope,
	AFGBuildableBlueprintDesigner* Designer,
	FBlueprintRecord BlueprintRecord,
	AFGPlayerController* Controller,
	bool bUpdateLastEditedBy)
{
	(void)Scope;
	(void)BlueprintRecord;
	(void)Controller;
	(void)bUpdateLastEditedBy;

	if (!IsValid(Designer) || !Designer->HasAuthority())
	{
		return;
	}

	PruneTrackedMaps();
	for (AFGBuildable* Buildable : Designer->GetBuildablesInBlueprintDesigner())
	{
		StashAndClearBuildableForBlueprintSave(Buildable);
	}
}

void FPEPScienceHardDrivesModule::HandleDesignerAfterSaveBlueprint(
	AFGBuildableBlueprintDesigner* Designer,
	FBlueprintRecord BlueprintRecord,
	AFGPlayerController* Controller,
	bool bUpdateLastEditedBy)
{
	(void)BlueprintRecord;
	(void)Controller;
	(void)bUpdateLastEditedBy;

	if (!IsValid(Designer) || !Designer->HasAuthority())
	{
		return;
	}

	for (AFGBuildable* Buildable : Designer->GetBuildablesInBlueprintDesigner())
	{
		RestoreBuildableAfterBlueprintSave(Buildable);
	}
}

void FPEPScienceHardDrivesModule::HandleDesignerBeforeDismantleCurrentBuildables(
	TCallScope<void(*)(AFGBuildableBlueprintDesigner*, AFGPlayerController*)>& Scope,
	AFGBuildableBlueprintDesigner* Designer,
	AFGPlayerController* Controller)
{
	(void)Scope;
	if (!IsValid(Designer) || !Designer->HasAuthority() || !Controller)
	{
		return;
	}

	PruneTrackedMaps();

	const TArray<AFGBuildable*>& Buildables = Designer->GetBuildablesInBlueprintDesigner();
	TArray<TWeakObjectPtr<AFGBuildable>> Snapshot;
	Snapshot.Reserve(Buildables.Num());

	for (AFGBuildable* Buildable : Buildables)
	{
		if (!IsValid(Buildable) || Buildable->IsActorBeingDestroyed())
		{
			continue;
		}
		Snapshot.Add(Buildable);

		if (AFGBuildableResourceExtractorBase* Extractor = Cast<AFGBuildableResourceExtractorBase>(Buildable))
		{
			Extractor->DisconnectExtractableResource();
		}

		if (IsSFPPEPINTClass(Buildable->GetClass()))
		{
			for (const TCHAR* PropName : { PropName_NativeNode, PropName_NativeCore, PropName_NativeSatellite, PropName_NativeSource })
			{
				UObject* NodeObj = nullptr;
				if (ReadObjectProperty(Buildable, PropName, NodeObj) && IsValid(NodeObj))
				{
					if (IFGExtractableResourceInterface* Extractable = Cast<IFGExtractableResourceInterface>(NodeObj))
					{
						if (Extractable->IsOccupied())
						{
							Extractable->SetIsOccupied(false);
						}
					}
				}
			}
		}
	}

	PendingClearDesignerBuildables.Add(TObjectKey<AFGBuildableBlueprintDesigner>(Designer), MoveTemp(Snapshot));
}

void FPEPScienceHardDrivesModule::HandleDesignerAfterDismantleCurrentBuildables(
	AFGBuildableBlueprintDesigner* Designer,
	AFGPlayerController* Controller)
{
	if (!IsValid(Designer) || !Designer->HasAuthority() || !Controller)
	{
		return;
	}

	TArray<TWeakObjectPtr<AFGBuildable>> Snapshot;
	if (!PendingClearDesignerBuildables.RemoveAndCopyValue(TObjectKey<AFGBuildableBlueprintDesigner>(Designer), Snapshot))
	{
		return;
	}

	for (const TWeakObjectPtr<AFGBuildable>& WeakBuildable : Snapshot)
	{
		AFGBuildable* Survivor = WeakBuildable.Get();
		if (IsValid(Survivor) && !Survivor->IsActorBeingDestroyed())
		{
			UE_LOG(LogPEPScienceHardDrives, Log,
				TEXT("Finishing dismantle of remaining buildable %s (%s) after Blueprint Designer clear."),
				*Survivor->GetName(),
				*Survivor->GetClass()->GetName());
			IFGDismantleInterface::Execute_Dismantle(Survivor);
		}
	}
}

void FPEPScienceHardDrivesModule::HandleBuildablePostSerializedFromBlueprint(
	AFGBuildable* Buildable,
	bool bIsBlueprintWorld)
{
	if (!IsValid(Buildable))
	{
		return;
	}

	PruneTrackedMaps();

	if (bIsBlueprintWorld)
	{
		BlueprintPreviewActors.Add(TObjectKey<AFGBuildable>(Buildable));
		if (AFGBuildableResourceExtractorBase* Extractor = Cast<AFGBuildableResourceExtractorBase>(Buildable))
		{
			ClearExtractorReferences(Extractor);
		}
		if (IsSFPPEPINTClass(Buildable->GetClass()))
		{
			// Mark node creation flags true with null pointers in the hologram preview world so
			// BeginPlay keeps visual meshes without spawning orphan AFGResourceNode actors.
			ClearSkyblockRuntimeNodeRefs(Buildable, /*bCreatedFlagValue=*/true);
		}
		return;
	}

	if (AFGBuildableResourceExtractorBase* Extractor = Cast<AFGBuildableResourceExtractorBase>(Buildable))
	{
		ClearExtractorReferences(Extractor);
		if (Extractor->HasAuthority())
		{
			PendingBlueprintExtractors.Add(TObjectKey<AFGBuildableResourceExtractorBase>(Extractor));
		}
	}

	// SF+ / KLib Modular Miner modules store mMasterBuilding -> clear if null/invalid or
	// pointing back to the Blueprint Designer so AKLMMBuildableModule::BeginPlay re-registers.
	UObject* MasterObj = nullptr;
	if (ReadObjectProperty(Buildable, PropName_MasterBuilding, MasterObj) && MasterObj)
	{
		AActor* MasterActor = Cast<AActor>(MasterObj);
		if (!IsValid(MasterActor) || IsDistFromActorBeyond(Buildable, MasterActor, PEPSHD::kStaleModularMasterDistanceCm))
		{
			WriteObjectProperty(Buildable, PropName_MasterBuilding, nullptr);
		}
	}

	if (IsSFPPEPINTClass(Buildable->GetClass()))
	{
		ClearSkyblockRuntimeNodeRefs(Buildable, /*bCreatedFlagValue=*/false);
	}
}

bool FPEPScienceHardDrivesModule::TryRebindExtractorToLocalNode(
	AFGBuildableResourceExtractorBase* Extractor,
	bool bBeforeBeginPlay)
{
	if (!IsValid(Extractor) || Extractor->IsActorBeingDestroyed() || !Extractor->HasAuthority())
	{
		return false;
	}

	if (IsValid(Extractor->mExtractableResource))
	{
		return true;
	}

	UWorld* World = Extractor->GetWorld();
	if (!World)
	{
		return false;
	}

	const FVector ExtractorLoc = Extractor->GetActorLocation();
	TScriptInterface<IFGExtractableResourceInterface> BestTarget;

	// 1. Check FactoryGame's own fallback lookup first (handles water volumes, fracking, etc.).
	if (AActor* MissingActor = Extractor->TryFindMissingResource())
	{
		if (IsValid(MissingActor)
			&& MissingActor->GetClass()->ImplementsInterface(UFGExtractableResourceInterface::StaticClass()))
		{
			const FVector MissingLoc = MissingActor->GetActorLocation();
			const FVector Delta = MissingLoc - ExtractorLoc;
			if (!MissingActor->IsA<AFGResourceNodeBase>()
				|| PEPSHD::IsWithinExtractorRebindRange(Delta.X, Delta.Y, Delta.Z))
			{
				TScriptInterface<IFGExtractableResourceInterface> Candidate(MissingActor);
				if (Extractor->CanOccupyResource(Candidate))
				{
					BestTarget = Candidate;
				}
			}
		}
	}

	// 2. Fall back to scanning nearby AFGResourceNodeBase actors directly beneath the extractor.
	if (!BestTarget)
	{
		double BestDistSq = std::numeric_limits<double>::max();
		AFGResourceNodeBase* BestNode = nullptr;

		for (TActorIterator<AFGResourceNodeBase> It(World); It; ++It)
		{
			AFGResourceNodeBase* Node = *It;
			if (!IsValid(Node) || Node->IsActorBeingDestroyed())
			{
				continue;
			}

			const FVector Delta = Node->GetActorLocation() - ExtractorLoc;
			if (!PEPSHD::IsWithinExtractorRebindRange(Delta.X, Delta.Y, Delta.Z))
			{
				continue;
			}

			if (Node->IsOccupied() && Node->CanBecomeOccupied())
			{
				continue;
			}

			TScriptInterface<IFGExtractableResourceInterface> Candidate(Node);
			if (!Extractor->IsAllowedOnResource(Candidate))
			{
				continue;
			}

			const double DistSq = PEPSHD::ComputeDistanceSq3d(Delta.X, Delta.Y, Delta.Z);
			if (DistSq < BestDistSq)
			{
				BestDistSq = DistSq;
				BestNode = Node;
			}
		}

		if (BestNode)
		{
			BestTarget = TScriptInterface<IFGExtractableResourceInterface>(BestNode);
		}
	}

	if (!BestTarget)
	{
		return false;
	}

	Extractor->SetExtractableResource(BestTarget);

	if (!bBeforeBeginPlay)
	{
		UClass* CurrentProduce = nullptr;
		if (ReadClassProperty(Extractor, PropName_ResourceToProduce, CurrentProduce) && CurrentProduce == nullptr)
		{
			if (TSubclassOf<UFGResourceDescriptor> ResClass = BestTarget->GetResourceClass())
			{
				WriteClassProperty(Extractor, PropName_ResourceToProduce, ResClass.Get());
			}
		}
		Extractor->ForceNetUpdate();
	}

	UObject* TargetObj = BestTarget.GetObject();
	UE_LOG(LogPEPScienceHardDrives, Log,
		TEXT("Rebound extractor %s (%s) to local node %s."),
		*Extractor->GetName(),
		*Extractor->GetClass()->GetName(),
		TargetObj ? *TargetObj->GetName() : TEXT("<null>"));
	return true;
}

void FPEPScienceHardDrivesModule::ScheduleDeferredExtractorRebind(AFGBuildableResourceExtractorBase* Extractor)
{
	if (!IsValid(Extractor) || Extractor->IsActorBeingDestroyed() || !Extractor->HasAuthority())
	{
		return;
	}

	UWorld* World = Extractor->GetWorld();
	if (!World)
	{
		return;
	}

	const TWeakObjectPtr<AFGBuildableResourceExtractorBase> WeakExtractor(Extractor);
	const TSharedRef<int32> Attempts = MakeShared<int32>(0);
	const TSharedRef<FTimerHandle> TimerHandle = MakeShared<FTimerHandle>();

	FTimerDelegate TimerDelegate = FTimerDelegate::CreateLambda([WeakExtractor, Attempts, TimerHandle]()
	{
		AFGBuildableResourceExtractorBase* Target = WeakExtractor.Get();
		if (!IsValid(Target) || Target->IsActorBeingDestroyed())
		{
			if (Target && Target->GetWorld())
			{
				Target->GetWorld()->GetTimerManager().ClearTimer(*TimerHandle);
			}
			return;
		}

		UWorld* TargetWorld = Target->GetWorld();
		if (!TargetWorld)
		{
			return;
		}

		++(*Attempts);
		const bool bResolved = FPEPScienceHardDrivesModule::TryRebindExtractorToLocalNode(Target, /*bBeforeBeginPlay=*/false);
		if (bResolved || *Attempts >= 16)
		{
			if (!bResolved)
			{
				UE_LOG(LogPEPScienceHardDrives, Warning,
					TEXT("Timed out trying to rebind extractor %s (%s) to a local resource node after %d attempts."),
					*Target->GetName(),
					*Target->GetClass()->GetName(),
					*Attempts);
			}
			TargetWorld->GetTimerManager().ClearTimer(*TimerHandle);
		}
	});

	World->GetTimerManager().SetTimer(*TimerHandle, MoveTemp(TimerDelegate), 0.05f, /*inbLoop=*/true);
}

void FPEPScienceHardDrivesModule::HandleExtractorBeforeBeginPlay(
	TCallScope<void(*)(AFGBuildableResourceExtractorBase*)>& Scope,
	AFGBuildableResourceExtractorBase* Extractor)
{
	(void)Scope;
	if (!IsValid(Extractor) || !Extractor->HasAuthority())
	{
		return;
	}

	if (BlueprintPreviewActors.Contains(TObjectKey<AFGBuildable>(Extractor)))
	{
		return;
	}

	const TObjectKey<AFGBuildableResourceExtractorBase> ExtractorKey(Extractor);
	const bool bFromBlueprintStamp = PendingBlueprintExtractors.Remove(ExtractorKey) > 0;

	AActor* CurrentResource = Extractor->mExtractableResource.Get();
	const bool bInvalidResource = CurrentResource != nullptr && !IsValid(CurrentResource);
	const bool bDistantNode = CurrentResource != nullptr
		&& IsValid(CurrentResource)
		&& CurrentResource->IsA<AFGResourceNodeBase>()
		&& IsDistFromActorBeyond(Extractor, CurrentResource, PEPSHD::kStaleNodeDistanceCm);

	if (bInvalidResource || bDistantNode)
	{
		UE_LOG(LogPEPScienceHardDrives, Log,
			TEXT("Clearing stale resource pointer on extractor %s before BeginPlay."),
			*Extractor->GetName());
		ClearExtractorReferences(Extractor);
		CurrentResource = nullptr;
	}

	if (bFromBlueprintStamp || CurrentResource == nullptr)
	{
		if (!TryRebindExtractorToLocalNode(Extractor, /*bBeforeBeginPlay=*/true))
		{
			ScheduleDeferredExtractorRebind(Extractor);
		}
	}
}

void FPEPScienceHardDrivesModule::HandleBuildableAfterBeginPlay(AFGBuildable* Buildable)
{
	if (!IsValid(Buildable))
	{
		return;
	}

	const bool bIsPreviewActor = BlueprintPreviewActors.Contains(TObjectKey<AFGBuildable>(Buildable));
	if (!bIsPreviewActor)
	{
		ClearStaleSkyblockNodeRefsInBeginPlay(Buildable);
	}

	if (!IsCompactNodeClass(Buildable->GetClass()))
	{
		return;
	}

	if (UStaticMeshComponent* DirtMesh = FindDirtMeshComponent(Buildable))
	{
		CompactHologramMeshComponent(DirtMesh);
	}

	CompactClearanceArray(Buildable->mClearanceData);

	TInlineComponentArray<UBoxComponent*> Boxes(Buildable);
	for (UBoxComponent* BoxComp : Boxes)
	{
		if (!BoxComp)
		{
			continue;
		}
		const FString BoxName = BoxComp->GetFName().ToString();
		if (BoxName.Contains(TEXT("Clearance"), ESearchCase::IgnoreCase)
			&& !BoxName.Equals(CompName_AlgalPlacementTarget, ESearchCase::IgnoreCase))
		{
			ClampBoxComponentHorizAndZ(
				BoxComp,
				/*MinHorizCm=*/0.0,
				PEPSHD::kCompactTargetHalfExtentCm,
				PEPSHD::kCompactMaxHeightCm);
		}
	}

	if (!bIsPreviewActor)
	{
		if (UWorld* World = Buildable->GetWorld())
		{
			const TWeakObjectPtr<AFGBuildable> WeakBuildable(Buildable);
			World->GetTimerManager().SetTimerForNextTick(FTimerDelegate::CreateLambda([WeakBuildable]()
			{
				FPEPScienceHardDrivesModule::CompactSpawnedNativeNode(WeakBuildable.Get());
			}));
		}
	}
}

void FPEPScienceHardDrivesModule::HandleHologramAfterBeginPlay(AFGBuildableHologram* Hologram)
{
	if (!IsValid(Hologram) || !IsCompactNodeClass(Hologram->GetBuildClass().Get()))
	{
		return;
	}

	UStaticMeshComponent* SnapVis = Hologram->mClearanceSnapMeshVisualization.Get();
	UStaticMeshComponent* GuidelineVis = Hologram->mInstancedGuidelineMeshComponent.Get();

	TInlineComponentArray<UStaticMeshComponent*> MeshComps(Hologram);
	for (UStaticMeshComponent* MeshComp : MeshComps)
	{
		if (!MeshComp || MeshComp == SnapVis || MeshComp == GuidelineVis)
		{
			continue;
		}
		CompactHologramMeshComponent(MeshComp);
	}

	CompactClearanceArray(Hologram->mClearanceData);

	if (UBoxComponent* Detector = Hologram->GetClearanceDetector())
	{
		ClampBoxComponentHorizAndZ(
			Detector,
			/*MinHorizCm=*/0.0,
			PEPSHD::kCompactTargetHalfExtentCm,
			PEPSHD::kCompactMaxHeightCm);
	}
}

void FPEPScienceHardDrivesModule::HandleFactoryGetProducingPowerConsumptionBase(
	TCallScope<float(*)(const AFGBuildableFactory*)>& Scope,
	const AFGBuildableFactory* Factory)
{
	if (!Factory || Name_AtmoCollectorClass.IsNone())
	{
		return;
	}

	const UClass* FactoryClass = Factory->GetClass();
	if (!FactoryClass || FactoryClass->GetFName() != Name_AtmoCollectorClass)
	{
		return;
	}

	const AFGBuildableManufacturer* Manufacturer = Cast<AFGBuildableManufacturer>(Factory);
	if (!Manufacturer)
	{
		return;
	}

	const UClass* RecipeClass = Manufacturer->GetCurrentRecipe().Get();
	if (!RecipeClass)
	{
		return;
	}

	const FName RecipeName = RecipeClass->GetFName();
	if (RecipeName == Name_HarvestWaterLowRecipe)
	{
		Scope.Override(PEPSHD::kAtmoCollectorLowPowerMw * Factory->GetPowerConsumptionMultiplier());
	}
	else if (RecipeName == Name_HarvestWaterHighRecipe)
	{
		Scope.Override(PEPSHD::kAtmoCollectorHighPowerMw * Factory->GetPowerConsumptionMultiplier());
	}
}

bool FPEPScienceHardDrivesModule::IsRemovedRecipe(const UClass* RecipeClass)
{
	if (!RecipeClass || RecipeClass->HasAnyClassFlags(CLASS_Abstract) || !RecipeClass->IsChildOf(UFGRecipe::StaticClass()))
	{
		return false;
	}

	const FString RecipeName = RecipeClass->GetName();
	const auto RecipeNameUtf8 = StringCast<UTF8CHAR>(*RecipeName);
	const std::string_view RecipeNameView(
		reinterpret_cast<const char*>(RecipeNameUtf8.Get()),
		RecipeNameUtf8.Length());
	if (PEPSHD::IsKnownWaterPumpRecipeName(RecipeNameView)
		|| PEPSHD::IsRemovedPepScienceUploaderRecipeName(RecipeNameView)
		|| PEPSHD::IsRemovedSkyblockChlorineWellRecipeName(RecipeNameView))
	{
		return true;
	}

	const UFGRecipe* DefaultRecipe = Cast<UFGRecipe>(RecipeClass->GetDefaultObject(false));
	if (!DefaultRecipe)
	{
		return false;
	}

	for (const FItemAmount& Product : DefaultRecipe->GetProducts())
	{
		const UClass* ItemClass = Product.ItemClass.Get();
		if (!ItemClass || !ItemClass->IsChildOf(UFGBuildingDescriptor::StaticClass()))
		{
			continue;
		}
		const TSubclassOf<AFGBuildable> BuildableClass =
			UFGBuildingDescriptor::GetBuildableClass(TSubclassOf<UFGBuildingDescriptor>(const_cast<UClass*>(ItemClass)));
		if (!BuildableClass)
		{
			continue;
		}

		const FString BuildableName = BuildableClass->GetName();
		const auto BuildableNameUtf8 = StringCast<UTF8CHAR>(*BuildableName);
		const std::string_view BuildableNameView(
			reinterpret_cast<const char*>(BuildableNameUtf8.Get()),
			BuildableNameUtf8.Length());

		if (const UPackage* BuildablePkg = BuildableClass->GetOuterUPackage())
		{
			const FString BuildablePkgName = BuildablePkg->GetName();
			const auto BuildablePkgUtf8 = StringCast<UTF8CHAR>(*BuildablePkgName);
			if (PEPSHD::IsRemovedSkyblockChlorineWellBuildable(
				std::string_view(reinterpret_cast<const char*>(BuildablePkgUtf8.Get()), BuildablePkgUtf8.Length()),
				BuildableNameView))
			{
				return true;
			}
		}

		if (!BuildableClass->IsChildOf(AFGBuildableWaterPump::StaticClass()))
		{
			continue;
		}
		if (PEPSHD::ShouldRemoveWaterPumpBuildable(true, BuildableNameView))
		{
			return true;
		}
	}

	return false;
}

void FPEPScienceHardDrivesModule::StripRemovedRecipesFromSchematics(AFGSchematicManager* SchematicManager)
{
	if (!IsValid(SchematicManager))
	{
		return;
	}

	FArrayProperty* RecipesProp = FindFProperty<FArrayProperty>(UFGUnlockRecipe::StaticClass(), TEXT("mRecipes"));
	if (!RecipesProp)
	{
		return;
	}

	TArray<TSubclassOf<UFGSchematic>> AllSchematics;
	SchematicManager->GetAllSchematics(AllSchematics);

	int32 TotalStripped = 0;
	for (const TSubclassOf<UFGSchematic>& SchematicClass : AllSchematics)
	{
		if (!SchematicClass)
		{
			continue;
		}
		for (UFGUnlock* Unlock : UFGSchematic::GetUnlocks(SchematicClass))
		{
			UFGUnlockRecipe* UnlockRecipe = Cast<UFGUnlockRecipe>(Unlock);
			if (!UnlockRecipe)
			{
				continue;
			}
			TArray<TSubclassOf<UFGRecipe>>* RecipesArray =
				RecipesProp->ContainerPtrToValuePtr<TArray<TSubclassOf<UFGRecipe>>>(UnlockRecipe);
			if (!RecipesArray)
			{
				continue;
			}
			TotalStripped += RecipesArray->RemoveAll([](const TSubclassOf<UFGRecipe>& Entry)
			{
				return IsRemovedRecipe(Entry.Get());
			});
		}
	}

	if (TotalStripped > 0)
	{
		UE_LOG(LogPEPScienceHardDrives, Log,
			TEXT("Stripped %d surface-water extractor / PEP Science Kiosk & Uploader / Skyblock Chlorine Gas Well recipe unlock(s) from HUB/MAM schematics."),
			TotalStripped);
	}
}

void FPEPScienceHardDrivesModule::HandleSchematicManagerAfterBeginPlay(AFGSchematicManager* SchematicManager)
{
	if (!IsValid(SchematicManager))
	{
		return;
	}

	StripRemovedRecipesFromSchematics(SchematicManager);

	if (UWorld* World = SchematicManager->GetWorld())
	{
		const TWeakObjectPtr<AFGSchematicManager> WeakManager(SchematicManager);
		World->GetTimerManager().SetTimerForNextTick(FTimerDelegate::CreateLambda([WeakManager]()
		{
			FPEPScienceHardDrivesModule::StripRemovedRecipesFromSchematics(WeakManager.Get());
		}));
	}
}

void FPEPScienceHardDrivesModule::HandleRecipeManagerBeforeAddAvailableRecipe(
	TCallScope<void(*)(AFGRecipeManager*, TSubclassOf<UFGRecipe>)>& Scope,
	AFGRecipeManager* RecipeManager,
	TSubclassOf<UFGRecipe> Recipe)
{
	if (IsRemovedRecipe(Recipe.Get()))
	{
		Scope.Cancel();
	}
}

void FPEPScienceHardDrivesModule::HandleRecipeManagerBeforeAddAvailableRecipes(
	TCallScope<void(*)(AFGRecipeManager*, TArray<TSubclassOf<UFGRecipe>>)>& Scope,
	AFGRecipeManager* RecipeManager,
	TArray<TSubclassOf<UFGRecipe>> Recipes)
{
	TArray<TSubclassOf<UFGRecipe>> Filtered;
	Filtered.Reserve(Recipes.Num());
	for (const TSubclassOf<UFGRecipe>& Recipe : Recipes)
	{
		if (!IsRemovedRecipe(Recipe.Get()))
		{
			Filtered.Add(Recipe);
		}
	}

	if (Filtered.Num() != Recipes.Num())
	{
		if (Filtered.Num() == 0)
		{
			Scope.Cancel();
		}
		else
		{
			Scope(RecipeManager, MoveTemp(Filtered));
		}
	}
}

void FPEPScienceHardDrivesModule::StartupModule()
{
#if !WITH_EDITOR
	if (!GIsEditor && !IsRunningCommandlet())
	{
		DesignerBeforeSaveBlueprintHandle = SUBSCRIBE_METHOD(
			AFGBuildableBlueprintDesigner::SaveBlueprint,
			&FPEPScienceHardDrivesModule::HandleDesignerBeforeSaveBlueprint);

		DesignerAfterSaveBlueprintHandle = SUBSCRIBE_METHOD_AFTER(
			AFGBuildableBlueprintDesigner::SaveBlueprint,
			&FPEPScienceHardDrivesModule::HandleDesignerAfterSaveBlueprint);

		DesignerBeforeDismantleHandle = SUBSCRIBE_METHOD(
			AFGBuildableBlueprintDesigner::DismantleCurrentBuildables,
			&FPEPScienceHardDrivesModule::HandleDesignerBeforeDismantleCurrentBuildables);

		DesignerAfterDismantleHandle = SUBSCRIBE_METHOD_AFTER(
			AFGBuildableBlueprintDesigner::DismantleCurrentBuildables,
			&FPEPScienceHardDrivesModule::HandleDesignerAfterDismantleCurrentBuildables);

		BuildablePostSerializeFromBlueprintHandle = SUBSCRIBE_UOBJECT_METHOD_AFTER(
			AFGBuildable,
			PostSerializedFromBlueprint,
			&FPEPScienceHardDrivesModule::HandleBuildablePostSerializedFromBlueprint);

		ExtractorBeginPlayHandle = SUBSCRIBE_UOBJECT_METHOD(
			AFGBuildableResourceExtractorBase,
			BeginPlay,
			&FPEPScienceHardDrivesModule::HandleExtractorBeforeBeginPlay);

		BuildableBeginPlayHandle = SUBSCRIBE_UOBJECT_METHOD_AFTER(
			AFGBuildable,
			BeginPlay,
			&FPEPScienceHardDrivesModule::HandleBuildableAfterBeginPlay);

		HologramBeginPlayHandle = SUBSCRIBE_UOBJECT_METHOD_AFTER(
			AFGBuildableHologram,
			BeginPlay,
			&FPEPScienceHardDrivesModule::HandleHologramAfterBeginPlay);

		Name_AtmoCollectorClass = FName(TEXT("SKBK_Build_AtmosphereCollector_MK1_C"));
		Name_HarvestWaterLowRecipe = FName(TEXT("SKBK_Recipe_HarvestWater_C"));
		Name_HarvestWaterHighRecipe = FName(TEXT("Gen_PEPScienceHardDrives_Recipe_HarvestWater_HighOutput"));

		FactoryGetProducingPowerBaseHandle = SUBSCRIBE_UOBJECT_METHOD(
			AFGBuildableFactory,
			GetProducingPowerConsumptionBase,
			&FPEPScienceHardDrivesModule::HandleFactoryGetProducingPowerConsumptionBase);

		SchematicManagerBeginPlayHandle = SUBSCRIBE_UOBJECT_METHOD_AFTER(
			AFGSchematicManager,
			BeginPlay,
			&FPEPScienceHardDrivesModule::HandleSchematicManagerAfterBeginPlay);

		RecipeManagerAddAvailableRecipeHandle = SUBSCRIBE_METHOD(
			AFGRecipeManager::AddAvailableRecipe,
			&FPEPScienceHardDrivesModule::HandleRecipeManagerBeforeAddAvailableRecipe);

		RecipeManagerAddAvailableRecipesHandle = SUBSCRIBE_METHOD(
			AFGRecipeManager::AddAvailableRecipes,
			&FPEPScienceHardDrivesModule::HandleRecipeManagerBeforeAddAvailableRecipes);

		UE_LOG(LogPEPScienceHardDrives, Log,
			TEXT("PEPScienceHardDrives runtime hooks installed (Blueprint node/extractor serialization + 1x1 compact Soil/Algal nodes + tiered Atmosphere Collector water power + water extractor, PEP Science Kiosk/Uploader & Chlorine Well recipe removal)."));
	}
#endif
}

void FPEPScienceHardDrivesModule::ShutdownModule()
{
#if !WITH_EDITOR
	if (RecipeManagerAddAvailableRecipesHandle.IsValid())
	{
		UNSUBSCRIBE_METHOD(AFGRecipeManager::AddAvailableRecipes, RecipeManagerAddAvailableRecipesHandle);
	}
	if (RecipeManagerAddAvailableRecipeHandle.IsValid())
	{
		UNSUBSCRIBE_METHOD(AFGRecipeManager::AddAvailableRecipe, RecipeManagerAddAvailableRecipeHandle);
	}
	if (SchematicManagerBeginPlayHandle.IsValid())
	{
		UNSUBSCRIBE_UOBJECT_METHOD(AFGSchematicManager, BeginPlay, SchematicManagerBeginPlayHandle);
	}
	if (FactoryGetProducingPowerBaseHandle.IsValid())
	{
		UNSUBSCRIBE_UOBJECT_METHOD(
			AFGBuildableFactory,
			GetProducingPowerConsumptionBase,
			FactoryGetProducingPowerBaseHandle);
	}
	if (DesignerBeforeSaveBlueprintHandle.IsValid())
	{
		UNSUBSCRIBE_METHOD(AFGBuildableBlueprintDesigner::SaveBlueprint, DesignerBeforeSaveBlueprintHandle);
	}
	if (DesignerAfterSaveBlueprintHandle.IsValid())
	{
		UNSUBSCRIBE_METHOD(AFGBuildableBlueprintDesigner::SaveBlueprint, DesignerAfterSaveBlueprintHandle);
	}
	if (DesignerBeforeDismantleHandle.IsValid())
	{
		UNSUBSCRIBE_METHOD(AFGBuildableBlueprintDesigner::DismantleCurrentBuildables, DesignerBeforeDismantleHandle);
	}
	if (DesignerAfterDismantleHandle.IsValid())
	{
		UNSUBSCRIBE_METHOD(AFGBuildableBlueprintDesigner::DismantleCurrentBuildables, DesignerAfterDismantleHandle);
	}
	if (BuildablePostSerializeFromBlueprintHandle.IsValid())
	{
		UNSUBSCRIBE_UOBJECT_METHOD(AFGBuildable, PostSerializedFromBlueprint, BuildablePostSerializeFromBlueprintHandle);
	}
	if (ExtractorBeginPlayHandle.IsValid())
	{
		UNSUBSCRIBE_UOBJECT_METHOD(AFGBuildableResourceExtractorBase, BeginPlay, ExtractorBeginPlayHandle);
	}
	if (BuildableBeginPlayHandle.IsValid())
	{
		UNSUBSCRIBE_UOBJECT_METHOD(AFGBuildable, BeginPlay, BuildableBeginPlayHandle);
	}
	if (HologramBeginPlayHandle.IsValid())
	{
		UNSUBSCRIBE_UOBJECT_METHOD(AFGBuildableHologram, BeginPlay, HologramBeginPlayHandle);
	}
#endif

	SerializationStashes.Empty();
	BlueprintPreviewActors.Empty();
	PendingBlueprintExtractors.Empty();
	PendingClearDesignerBuildables.Empty();
}

IMPLEMENT_MODULE(FPEPScienceHardDrivesModule, PEPScienceHardDrives)
