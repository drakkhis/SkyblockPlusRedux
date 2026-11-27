#include "NodeCompactionMath.h"

#include <cassert>
#include <cmath>
#include <iostream>
#include <limits>
#include <string_view>

namespace
{
	bool NearlyEqual(double A, double B, double Eps = 1e-6)
	{
		return std::fabs(A - B) <= Eps;
	}

	void TestClassAllowlist()
	{
		constexpr std::string_view Pkg = "/Script/SFPPEPINT";

		// Exact 12 classes allowed (Algal Mass, Dirt, Loam, Peat)
		assert(PEPSHD::IsCompactSkyblockNodeClass(Pkg, "SFPAlgalImpureBuildable"));
		assert(PEPSHD::IsCompactSkyblockNodeClass(Pkg, "SFPAlgalNormalBuildable"));
		assert(PEPSHD::IsCompactSkyblockNodeClass(Pkg, "SFPAlgalPureBuildable"));
		assert(PEPSHD::IsCompactSkyblockNodeClass(Pkg, "SFPDirtProofBuildable"));
		assert(PEPSHD::IsCompactSkyblockNodeClass(Pkg, "SFPDirtNormalBuildable"));
		assert(PEPSHD::IsCompactSkyblockNodeClass(Pkg, "SFPDirtPureBuildable"));
		assert(PEPSHD::IsCompactSkyblockNodeClass(Pkg, "SFPLoamImpureBuildable"));
		assert(PEPSHD::IsCompactSkyblockNodeClass(Pkg, "SFPLoamNormalBuildable"));
		assert(PEPSHD::IsCompactSkyblockNodeClass(Pkg, "SFPLoamPureBuildable"));
		assert(PEPSHD::IsCompactSkyblockNodeClass(Pkg, "SFPPeatImpureBuildable"));
		assert(PEPSHD::IsCompactSkyblockNodeClass(Pkg, "SFPPeatNormalBuildable"));
		assert(PEPSHD::IsCompactSkyblockNodeClass(Pkg, "SFPPeatPureBuildable"));

		// Wrong package path rejected
		assert(!PEPSHD::IsCompactSkyblockNodeClass("/Script/PEP_Mod", "SFPDirtProofBuildable"));
		assert(!PEPSHD::IsCompactSkyblockNodeClass("/Game/Somewhere", "SFPAlgalImpureBuildable"));

		// Kerr Crystal, Crude Oil, Resource Wells, and PEP ore nodes explicitly excluded
		assert(!PEPSHD::IsCompactSkyblockNodeClass(Pkg, "SFPKerrImpureBuildable"));
		assert(!PEPSHD::IsCompactSkyblockNodeClass(Pkg, "SFPKerrNormalBuildable"));
		assert(!PEPSHD::IsCompactSkyblockNodeClass(Pkg, "SFPKerrPureBuildable"));
		assert(!PEPSHD::IsCompactSkyblockNodeClass(Pkg, "SFPOilImpureBuildable"));
		assert(!PEPSHD::IsCompactSkyblockNodeClass(Pkg, "SFPOilNormalBuildable"));
		assert(!PEPSHD::IsCompactSkyblockNodeClass(Pkg, "SFPOilPureBuildable"));
		assert(!PEPSHD::IsCompactSkyblockNodeClass(Pkg, "SFPNitrogenWellProofBuildable"));
		assert(!PEPSHD::IsCompactSkyblockNodeClass(Pkg, "SFPNitrogenWellNormalBuildable"));
		assert(!PEPSHD::IsCompactSkyblockNodeClass(Pkg, "SFPNitrogenWellPureBuildable"));
		assert(!PEPSHD::IsCompactSkyblockNodeClass(Pkg, "SFPChlorineWellProofBuildable"));
		assert(!PEPSHD::IsCompactSkyblockNodeClass(Pkg, "SFPToxicAirSourceBuildable"));
		assert(!PEPSHD::IsCompactSkyblockNodeClass("/PEP_Mod/BuildableResourceNodes", "SKBK_Node_Iron_Impure_C"));
	}

	void TestComputeUniformCompactFactor()
	{
		// Oversized 750 cm half-extent shrinks cleanly to 340 cm
		const double Factor750 = PEPSHD::ComputeUniformCompactFactor(750.0, 600.0);
		assert(NearlyEqual(Factor750, 340.0 / 750.0));
		assert(NearlyEqual(750.0 * Factor750, 340.0));

		// Idempotency: re-evaluating after scaling by Factor750 returns 1.0
		assert(NearlyEqual(PEPSHD::ComputeUniformCompactFactor(750.0 * Factor750, 600.0 * Factor750), 1.0));

		// Huge mesh clamps to kCompactMinScale (0.20)
		assert(NearlyEqual(PEPSHD::ComputeUniformCompactFactor(2000.0, 2000.0), PEPSHD::kCompactMinScale));

		// Already-compact mesh (<= 340 cm + 1 cm epsilon) stays unscaled
		assert(NearlyEqual(PEPSHD::ComputeUniformCompactFactor(340.0, 300.0), 1.0));
		assert(NearlyEqual(PEPSHD::ComputeUniformCompactFactor(340.5, 250.0), 1.0));
		assert(NearlyEqual(PEPSHD::ComputeUniformCompactFactor(120.0, 120.0), 1.0));

		// Zero / NaN / Inf safely return 1.0
		assert(NearlyEqual(PEPSHD::ComputeUniformCompactFactor(0.0, 0.0), 1.0));
		assert(NearlyEqual(PEPSHD::ComputeUniformCompactFactor(std::numeric_limits<double>::quiet_NaN(), 500.0), 1.0));
		assert(NearlyEqual(PEPSHD::ComputeUniformCompactFactor(std::numeric_limits<double>::infinity(), 500.0), 1.0));
	}

	void TestCompactClearanceBox()
	{
		const PEPSHD::FBox3d Oversized{ -650.0, -500.0, -25.0, 750.0, 700.0, 350.0 };
		const PEPSHD::FBox3d Compacted = PEPSHD::CompactClearanceBox(Oversized);

		// Center X = 50, Center Y = 100; MinZ anchored at -25; Z height clamped to 220
		assert(NearlyEqual(Compacted.MinX, 50.0 - 340.0));
		assert(NearlyEqual(Compacted.MaxX, 50.0 + 340.0));
		assert(NearlyEqual(Compacted.MinY, 100.0 - 340.0));
		assert(NearlyEqual(Compacted.MaxY, 100.0 + 340.0));
		assert(NearlyEqual(Compacted.MinZ, -25.0));
		assert(NearlyEqual(Compacted.MaxZ, 195.0));

		// Already-compact box remains unchanged
		const PEPSHD::FBox3d Small{ -200.0, -200.0, 0.0, 200.0, 200.0, 150.0 };
		const PEPSHD::FBox3d SmallOut = PEPSHD::CompactClearanceBox(Small);
		assert(NearlyEqual(SmallOut.MinX, Small.MinX));
		assert(NearlyEqual(SmallOut.MaxX, Small.MaxX));
		assert(NearlyEqual(SmallOut.MinY, Small.MinY));
		assert(NearlyEqual(SmallOut.MaxY, Small.MaxY));
		assert(NearlyEqual(SmallOut.MinZ, Small.MinZ));
		assert(NearlyEqual(SmallOut.MaxZ, Small.MaxZ));
	}

	void TestClampAimBoxHalfExtent()
	{
		assert(NearlyEqual(PEPSHD::ClampAimBoxHalfExtent(700.0), PEPSHD::kCompactTargetHalfExtentCm));
		assert(NearlyEqual(PEPSHD::ClampAimBoxHalfExtent(250.0), 250.0));
		assert(NearlyEqual(PEPSHD::ClampAimBoxHalfExtent(80.0), 80.0));
		assert(NearlyEqual(PEPSHD::ClampAimBoxHalfExtent(0.0), PEPSHD::kCompactMinAimBoxHalfExtentCm));
		assert(NearlyEqual(PEPSHD::ClampAimBoxHalfExtent(-50.0), PEPSHD::kCompactMinAimBoxHalfExtentCm));
	}

	void TestDistanceThresholds()
	{
		// Stale external distance threshold (default 500 cm)
		assert(!PEPSHD::IsStaleExternalDistance(300.0, 400.0, 0.0));   // exact 500 cm -> not > 500
		assert(PEPSHD::IsStaleExternalDistance(300.0, 400.0, 10.0));   // > 500 cm -> stale
		assert(PEPSHD::IsStaleExternalDistance(std::numeric_limits<double>::quiet_NaN(), 0.0, 0.0));

		// Extractor rebind envelope (XY <= 450 cm, |Z| <= 350 cm)
		assert(PEPSHD::IsWithinExtractorRebindRange(0.0, 0.0, 0.0));
		assert(PEPSHD::IsWithinExtractorRebindRange(300.0, 300.0, 350.0));   // sqrt(180000)=424.26 <= 450
		assert(!PEPSHD::IsWithinExtractorRebindRange(451.0, 0.0, 0.0));      // XY too far
		assert(!PEPSHD::IsWithinExtractorRebindRange(0.0, 0.0, -351.0));     // |Z| too far
		assert(NearlyEqual(PEPSHD::ComputeDistanceSq3d(3.0, 4.0, 12.0), 169.0));
	}

	void TestAtmosphereCollectorPowerResolution()
	{
		assert(NearlyEqual(
			PEPSHD::ResolveAtmosphereCollectorBasePowerMw(
				PEPSHD::kAtmoCollectorClassName,
				PEPSHD::kHarvestWaterLowRecipeName),
			5.0));
		assert(NearlyEqual(
			PEPSHD::ResolveAtmosphereCollectorBasePowerMw(
				PEPSHD::kAtmoCollectorClassName,
				PEPSHD::kHarvestWaterHighRecipeName),
			15.0));
		assert(PEPSHD::ResolveAtmosphereCollectorBasePowerMw(
			PEPSHD::kAtmoCollectorClassName,
			"SKBK_Recipe_HarvestAtmosphere_C") < 0.0f);
		assert(PEPSHD::ResolveAtmosphereCollectorBasePowerMw(
			PEPSHD::kAtmoCollectorClassName,
			"") < 0.0f);
		assert(PEPSHD::ResolveAtmosphereCollectorBasePowerMw(
			"Build_ConstructorMk1_C",
			PEPSHD::kHarvestWaterLowRecipeName) < 0.0f);
	}

	void TestWaterExtractorRemovalFilters()
	{
		assert(PEPSHD::IsKnownWaterPumpRecipeName("Recipe_AB_MiniExtractor_C"));
		assert(PEPSHD::IsKnownWaterPumpRecipeName("Recipe_WaterPump_C"));
		assert(PEPSHD::IsKnownWaterPumpRecipeName("Recipe_WaterPump_Mk2_C"));
		assert(PEPSHD::IsKnownWaterPumpRecipeName("Recipe_AB_MiniExMk2_C"));
		assert(!PEPSHD::IsKnownWaterPumpRecipeName("Recipe_BioWaterExtractor_SF+_C"));
		assert(!PEPSHD::IsKnownWaterPumpRecipeName("Recipe_OilPump_C"));
		assert(!PEPSHD::IsKnownWaterPumpRecipeName("Recipe_PipelinePump_C"));
		assert(!PEPSHD::IsKnownWaterPumpRecipeName("SKBK_BuildRecipe_AtmosphereExtractor_MK1_C"));
		assert(!PEPSHD::IsKnownWaterPumpRecipeName("SKBK_Recipe_HarvestWater_C"));

		assert(PEPSHD::ShouldRemoveWaterPumpBuildable(true, "Build_WaterPump_C"));
		assert(PEPSHD::ShouldRemoveWaterPumpBuildable(true, "Build_AB_MiniEx_C"));
		assert(PEPSHD::ShouldRemoveWaterPumpBuildable(true, "Build_WaterPump_Mk3_C"));
		assert(!PEPSHD::ShouldRemoveWaterPumpBuildable(true, "Build_BioWaterExtractor_SF+_C"));
		assert(!PEPSHD::ShouldRemoveWaterPumpBuildable(true, "Build_AlgalExtractor_C"));
		assert(!PEPSHD::ShouldRemoveWaterPumpBuildable(false, "Build_BioWaterExtractor_SF+_C"));
		assert(!PEPSHD::ShouldRemoveWaterPumpBuildable(false, "Build_OilPump_C"));
	}

	void TestPepScienceUploaderRemovalFilters()
	{
		for (const std::string_view RemovedName : {
			     "SKBK_BuildRecipe_ScienceKiosk_C",
			     "SKBK_BuildRecipe_MatSciProcessor_C",
			     "SKBK_BuildRecipe_MfgSciProcessor_C",
			     "SKBK_BuildRecipe_ElecSciProcessor_C",
			     "SKBK_BuildRecipe_ChemSciProcessor_C",
			     "SKBK_ProcessRecipe_MatSci_C",
			     "SKBK_ProcessRecipe_MfgSci_C",
			     "SKBK_ProcessRecipe_ElecSci_C",
			     "SKBK_ProcessRecipe_ChemSci_C",
		     })
		{
			assert(PEPSHD::IsRemovedPepScienceUploaderRecipeName(RemovedName));
		}

		for (const std::string_view KeptName : {
			     "SKBK_Recipe_UnkSci_C",
			     "SKBK_Recipe_HeavyUnkSci_C",
			     "SKBK_Recipe_InsulatedUnkSci_C",
			     "SKBK_Recipe_CoatedUnkSci_C",
			     "SKBK_Recipe_MatSci_Raw_Iron_C",
			     "SKBK_Recipe_MatSci_Raw_Copper_C",
			     "SKBK_Recipe_MatSci_Raw_Limestone_C",
			     "SKBK_Recipe_MfgSci_Raw_C",
			     "SKBK_Recipe_ElecSci_Raw_C",
			     "SKBK_Recipe_ChemSci_Raw_C",
			     "SKBK_Recipe_MatSci_Cooked_C",
			     "SKBK_Recipe_MfgSci_Cooked_C",
			     "SKBK_Recipe_ElecSci_Cooked_C",
			     "SKBK_Recipe_ChemSci_Cooked_C",
		     })
		{
			assert(!PEPSHD::IsRemovedPepScienceUploaderRecipeName(KeptName));
		}
	}

	void TestSkyblockChlorineWellRemovalFilters()
	{
		for (const std::string_view RemovedRecipe : {
			     "Gen_PEPSFPlusIntegrated07_Recipe_Build_Chlorine_Well_Impure_029",
			     "Gen_PEPSFPlusIntegrated07_Recipe_Build_Chlorine_Well_Normal_029",
			     "Gen_PEPSFPlusIntegrated07_Recipe_Build_Chlorine_Well_Pure_029",
		     })
		{
			assert(PEPSHD::IsRemovedSkyblockChlorineWellRecipeName(RemovedRecipe));
		}

		assert(!PEPSHD::IsRemovedSkyblockChlorineWellRecipeName(
			"Gen_PEPSFPlusIntegrated07_Recipe_Build_ToxicAir_Source_028"));
		assert(!PEPSHD::IsRemovedSkyblockChlorineWellRecipeName(
			"Gen_PEPScienceHardDrives_Recipe_Chem_Deacon_Chlorine"));

		for (const std::string_view RemovedClass : {
			     "SFPChlorineWellImpureBuildable",
			     "SFPChlorineWellNormalBuildable",
			     "SFPChlorineWellPureBuildable",
		     })
		{
			assert(PEPSHD::IsRemovedSkyblockChlorineWellBuildable("/Script/SFPPEPINT", RemovedClass));
			assert(!PEPSHD::IsRemovedSkyblockChlorineWellBuildable("/Script/OtherMod", RemovedClass));
		}

		assert(!PEPSHD::IsRemovedSkyblockChlorineWellBuildable("/Script/SFPPEPINT", "SFPToxicAirSourceBuildable"));
		assert(!PEPSHD::IsRemovedSkyblockChlorineWellBuildable("/Script/SFPPEPINT", "SFPNitrogenWellNormalBuildable"));
		assert(!PEPSHD::IsRemovedSkyblockChlorineWellBuildable("/Script/SFPPEPINT", "SFPAlgalNormalBuildable"));
	}
} // namespace

int main()
{
	TestClassAllowlist();
	TestComputeUniformCompactFactor();
	TestCompactClearanceBox();
	TestClampAimBoxHalfExtent();
	TestDistanceThresholds();
	TestAtmosphereCollectorPowerResolution();
	TestWaterExtractorRemovalFilters();
	TestPepScienceUploaderRemovalFilters();
	TestSkyblockChlorineWellRemovalFilters();

	std::cout << "[PASS] All PEPScienceHardDrives C++20 node compaction & Blueprint math tests passed.\n";
	return 0;
}
