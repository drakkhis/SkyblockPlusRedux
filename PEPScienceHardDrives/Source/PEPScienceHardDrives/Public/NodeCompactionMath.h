#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <string_view>

namespace PEPSHD
{
	/**
	 * Target half-extent (X/Y) for compacted Skyblock Plus buildable resource nodes.
	 * A Satisfactory 1x1 foundation is 800 cm x 800 cm (half-extent 400 cm);
	 * 340 cm gives a 6.8 m x 6.8 m node with 60 cm margin per side so extractors
	 * and belts can sit cleanly inside a single 1x1 foundation footprint.
	 */
	inline constexpr double kCompactTargetHalfExtentCm = 340.0;

	/** Maximum local Z height for compacted clearance boxes. */
	inline constexpr double kCompactMaxHeightCm = 220.0;

	/** Lower clamp for computed uniform visual mesh scale factor. */
	inline constexpr double kCompactMinScale = 0.20;

	/** Conservative fallback scale if a mesh component has no bound UStaticMesh yet. */
	inline constexpr double kCompactFallbackScale = 0.45;

	/** Minimum comfortable half-extent for node aim/placement trigger boxes. */
	inline constexpr double kCompactMinAimBoxHalfExtentCm = 140.0;

	/**
	 * Distance threshold (cm) beyond which a cached NativeNode / ExtractableResource
	 * pointer is treated as a stale Blueprint Designer reference.
	 */
	inline constexpr double kStaleNodeDistanceCm = 500.0;

	/**
	 * Distance threshold (cm) beyond which a KLib/KPCL module's cached
	 * mMasterBuilding pointer is treated as a stale Blueprint Designer reference.
	 */
	inline constexpr double kStaleModularMasterDistanceCm = 1200.0;

	/** Horizontal search radius (cm) and vertical tolerance (cm) for extractor rebinding. */
	inline constexpr double kExtractorRebindRadiusXYCm = 450.0;
	inline constexpr double kExtractorRebindMaxDeltaZCm = 350.0;

	/** Native package path housing Skyblock Plus's runtime node buildables. */
	inline constexpr std::string_view kSkyblockNativePackagePath = "/Script/SFPPEPINT";

	/**
	 * Exact C++ class allowlist for node-size compaction: ONLY Skyblock Plus's
	 * Algal Mass, Dirt, Loam, and Peat nodes (excluding Kerr Crystal, Crude Oil,
	 * Resource Wells, and all PEP ore nodes).
	 */
	inline constexpr std::array<std::string_view, 12> kCompactNodeClassNames = {
		"SFPAlgalImpureBuildable",
		"SFPAlgalNormalBuildable",
		"SFPAlgalPureBuildable",
		"SFPDirtProofBuildable",
		"SFPDirtNormalBuildable",
		"SFPDirtPureBuildable",
		"SFPLoamImpureBuildable",
		"SFPLoamNormalBuildable",
		"SFPLoamPureBuildable",
		"SFPPeatImpureBuildable",
		"SFPPeatNormalBuildable",
		"SFPPeatPureBuildable",
	};

	struct FBox3d
	{
		double MinX = 0.0;
		double MinY = 0.0;
		double MinZ = 0.0;
		double MaxX = 0.0;
		double MaxY = 0.0;
		double MaxZ = 0.0;
	};

	/**
	 * Returns true iff the given native UClass package and name identify one of the
	 * 12 Skyblock Plus Algal Mass, Dirt, Loam, or Peat node buildable classes.
	 */
	inline bool IsCompactSkyblockNodeClass(std::string_view PackagePath, std::string_view ClassName)
	{
		if (PackagePath != kSkyblockNativePackagePath)
		{
			return false;
		}
		for (const std::string_view Allowed : kCompactNodeClassNames)
		{
			if (ClassName == Allowed)
			{
				return true;
			}
		}
		return false;
	}

	/**
	 * Computes a uniform scale multiplier to shrink an oversized mesh's horizontal
	 * half-extent down to TargetHalfExtent. Returns 1.0 if invalid, tiny, or already compact.
	 */
	inline double ComputeUniformCompactFactor(
		double CurrentHalfExtentX,
		double CurrentHalfExtentY,
		double TargetHalfExtent = kCompactTargetHalfExtentCm)
	{
		if (!std::isfinite(CurrentHalfExtentX)
			|| !std::isfinite(CurrentHalfExtentY)
			|| !std::isfinite(TargetHalfExtent)
			|| TargetHalfExtent <= 1.0)
		{
			return 1.0;
		}

		const double MaxHoriz = std::max(std::fabs(CurrentHalfExtentX), std::fabs(CurrentHalfExtentY));
		if (MaxHoriz <= 1e-3 || MaxHoriz <= TargetHalfExtent + 1.0)
		{
			return 1.0;
		}

		return std::clamp(TargetHalfExtent / MaxHoriz, kCompactMinScale, 1.0);
	}

	/**
	 * Shrinks a local clearance box's X/Y half-extents around its horizontal center
	 * and caps total height while anchoring MinZ so bottom ground contact stays aligned.
	 */
	inline FBox3d CompactClearanceBox(
		const FBox3d& Box,
		double TargetHalfExtent = kCompactTargetHalfExtentCm,
		double MaxHeight = kCompactMaxHeightCm)
	{
		if (!std::isfinite(Box.MinX) || !std::isfinite(Box.MaxX)
			|| !std::isfinite(Box.MinY) || !std::isfinite(Box.MaxY)
			|| !std::isfinite(Box.MinZ) || !std::isfinite(Box.MaxZ))
		{
			return Box;
		}
		if (Box.MaxX < Box.MinX || Box.MaxY < Box.MinY || Box.MaxZ < Box.MinZ)
		{
			return Box;
		}

		const double CenterX = 0.5 * (Box.MinX + Box.MaxX);
		const double CenterY = 0.5 * (Box.MinY + Box.MaxY);
		const double HalfX = std::min(0.5 * (Box.MaxX - Box.MinX), TargetHalfExtent);
		const double HalfY = std::min(0.5 * (Box.MaxY - Box.MinY), TargetHalfExtent);
		const double Height = std::min(Box.MaxZ - Box.MinZ, MaxHeight);

		return FBox3d{
			CenterX - HalfX,
			CenterY - HalfY,
			Box.MinZ,
			CenterX + HalfX,
			CenterY + HalfY,
			Box.MinZ + Height,
		};
	}

	/**
	 * Clamps aim/placement trigger half-extents down to [MinHalfExtent, MaxHalfExtent]
	 * when oversized or non-positive, preserving smaller positive boxes as-is.
	 */
	inline double ClampAimBoxHalfExtent(
		double HalfExtent,
		double MinHalfExtent = kCompactMinAimBoxHalfExtentCm,
		double MaxHalfExtent = kCompactTargetHalfExtentCm)
	{
		if (!std::isfinite(HalfExtent) || HalfExtent <= 0.0)
		{
			return MinHalfExtent;
		}
		if (HalfExtent > MaxHalfExtent)
		{
			return std::clamp(MaxHalfExtent, MinHalfExtent, MaxHalfExtent);
		}
		return HalfExtent;
	}

	/** Computes squared 3D Euclidean distance for overflow-free threshold checks. */
	inline double ComputeDistanceSq3d(double Dx, double Dy, double Dz)
	{
		return (Dx * Dx) + (Dy * Dy) + (Dz * Dz);
	}

	/**
	 * Returns true if the vector between a buildable and a referenced actor exceeds
	 * ThresholdCm (used to catch stale Blueprint Designer pointers).
	 */
	inline bool IsStaleExternalDistance(
		double Dx,
		double Dy,
		double Dz,
		double ThresholdCm = kStaleNodeDistanceCm)
	{
		if (!std::isfinite(Dx) || !std::isfinite(Dy) || !std::isfinite(Dz)
			|| !std::isfinite(ThresholdCm) || ThresholdCm < 0.0)
		{
			return true;
		}
		return ComputeDistanceSq3d(Dx, Dy, Dz) > (ThresholdCm * ThresholdCm);
	}

	/**
	 * Returns true iff a candidate resource node sits directly beneath/within
	 * the extractor's snap envelope in XY and Z.
	 */
	inline bool IsWithinExtractorRebindRange(double Dx, double Dy, double Dz)
	{
		if (!std::isfinite(Dx) || !std::isfinite(Dy) || !std::isfinite(Dz))
		{
			return false;
		}
		const double DistSqXY = (Dx * Dx) + (Dy * Dy);
		return DistSqXY <= (kExtractorRebindRadiusXYCm * kExtractorRebindRadiusXYCm)
			&& std::fabs(Dz) <= kExtractorRebindMaxDeltaZCm;
	}

	/** Base producing power (MW) for Atmosphere Collector Tier 2 Low-Output Water (75 m3/min). */
	inline constexpr float kAtmoCollectorLowPowerMw = 5.0f;

	/** Base producing power (MW) for Atmosphere Collector Tier 4 High-Output Water (180 m3/min). */
	inline constexpr float kAtmoCollectorHighPowerMw = 15.0f;

	inline constexpr std::string_view kAtmoCollectorClassName =
		"SKBK_Build_AtmosphereCollector_MK1_C";
	inline constexpr std::string_view kHarvestWaterLowRecipeName =
		"SKBK_Recipe_HarvestWater_C";
	inline constexpr std::string_view kHarvestWaterHighRecipeName =
		"Gen_PEPScienceHardDrives_Recipe_HarvestWater_HighOutput";

	/**
	 * Returns recipe-specific base power (MW) for PEP's Atmosphere Collector when
	 * running one of the tiered Water recipes, or < 0.0f to leave default power unchanged.
	 */
	inline float ResolveAtmosphereCollectorBasePowerMw(
		std::string_view BuildingClassName,
		std::string_view RecipeClassName)
	{
		if (BuildingClassName != kAtmoCollectorClassName)
		{
			return -1.0f;
		}
		if (RecipeClassName == kHarvestWaterLowRecipeName)
		{
			return kAtmoCollectorLowPowerMw;
		}
		if (RecipeClassName == kHarvestWaterHighRecipeName)
		{
			return kAtmoCollectorHighPowerMw;
		}
		return -1.0f;
	}

	template <size_t N>
	inline bool ContainsExactName(
		const std::array<std::string_view, N>& Names,
		std::string_view Candidate)
	{
		for (const std::string_view Entry : Names)
		{
			if (Candidate == Entry)
			{
				return true;
			}
		}
		return false;
	}

	/** Exact recipe class names for known surface-water extractors (vanilla, SF+ Fluid Extras, optional Mk++). */
	inline constexpr std::array<std::string_view, 4> kRemovedWaterPumpRecipeNames = {
		"Recipe_AB_MiniExtractor_C",
		"Recipe_WaterPump_C",
		"Recipe_WaterPump_Mk2_C",
		"Recipe_AB_MiniExMk2_C",
	};

	inline bool IsKnownWaterPumpRecipeName(std::string_view RecipeClassName)
	{
		return ContainsExactName(kRemovedWaterPumpRecipeNames, RecipeClassName);
	}

	/** Exact recipe class names for PEP's obsolete Science Kiosk & 4 Science Uploaders/Processors. */
	inline constexpr std::array<std::string_view, 9> kRemovedPepScienceUploaderRecipeNames = {
		"SKBK_BuildRecipe_ScienceKiosk_C",
		"SKBK_BuildRecipe_MatSciProcessor_C",
		"SKBK_BuildRecipe_MfgSciProcessor_C",
		"SKBK_BuildRecipe_ElecSciProcessor_C",
		"SKBK_BuildRecipe_ChemSciProcessor_C",
		"SKBK_ProcessRecipe_MatSci_C",
		"SKBK_ProcessRecipe_MfgSci_C",
		"SKBK_ProcessRecipe_ElecSci_C",
		"SKBK_ProcessRecipe_ChemSci_C",
	};

	/**
	 * Returns true if RecipeClassName is one of PEP's 9 Kiosk/Uploader build or processing
	 * recipes (leaving all 14 Science-crafting recipes untouched).
	 */
	inline bool IsRemovedPepScienceUploaderRecipeName(std::string_view RecipeClassName)
	{
		return ContainsExactName(kRemovedPepScienceUploaderRecipeNames, RecipeClassName);
	}

	/** Exact generated recipe class names for Skyblock Plus's buildable Chlorine Gas Wells. */
	inline constexpr std::array<std::string_view, 3> kRemovedSkyblockChlorineWellRecipeNames = {
		"Gen_PEPSFPlusIntegrated07_Recipe_Build_Chlorine_Well_Impure_029",
		"Gen_PEPSFPlusIntegrated07_Recipe_Build_Chlorine_Well_Normal_029",
		"Gen_PEPSFPlusIntegrated07_Recipe_Build_Chlorine_Well_Pure_029",
	};

	/** Returns true if RecipeClassName is one of Skyblock Plus's Chlorine Gas Well build recipes. */
	inline bool IsRemovedSkyblockChlorineWellRecipeName(std::string_view RecipeClassName)
	{
		return ContainsExactName(kRemovedSkyblockChlorineWellRecipeNames, RecipeClassName);
	}

	/** Exact C++ buildable class names for Skyblock Plus's Chlorine Gas Wells (Toxic Air Sources stay enabled). */
	inline constexpr std::array<std::string_view, 3> kRemovedSkyblockChlorineWellBuildableNames = {
		"SFPChlorineWellImpureBuildable",
		"SFPChlorineWellNormalBuildable",
		"SFPChlorineWellPureBuildable",
	};

	/**
	 * Returns true iff the given native UClass package and name identify one of Skyblock Plus's
	 * 3 Chlorine Gas Well buildable classes under /Script/SFPPEPINT (Toxic Air Sources excluded).
	 */
	inline bool IsRemovedSkyblockChlorineWellBuildable(
		std::string_view PackagePath,
		std::string_view BuildableClassName)
	{
		if (PackagePath != kSkyblockNativePackagePath)
		{
			return false;
		}
		return ContainsExactName(kRemovedSkyblockChlorineWellBuildableNames, BuildableClassName);
	}

	/**
	 * Returns true if a buildable class should be removed as a body-of-water extractor.
	 * Matches any AFGBuildableWaterPump subclass while explicitly preserving BioWater /
	 * Algal Mass node extractors.
	 */
	inline bool ShouldRemoveWaterPumpBuildable(
		bool bIsWaterPumpSubclass,
		std::string_view BuildableClassName)
	{
		if (!bIsWaterPumpSubclass)
		{
			return false;
		}
		if (BuildableClassName.find("BioWater") != std::string_view::npos
			|| BuildableClassName.find("Algal") != std::string_view::npos)
		{
			return false;
		}
		return true;
	}
} // namespace PEPSHD
