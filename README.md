# Skyblock Plus Redux — `PEPScienceHardDrives` (`PEP` × `Satisfactory Plus 2026.3.489 / 2026.4.651+` × `Skyblock Plus`)

A **100% original C++20 SML + KDataForge** companion integration and bugfix repository for playing **Platform Expansion Program (`PEP_Mod 1.1.4`)** + **Satisfactory Plus (`2026.3.489` or `2026.4.651+`)** (and optionally **Skyblock Plus: SF+ × PEP `0.41.2`**).

> **Note for Garlic Sauce (Original *Skyblock Plus* Author):**  
> This repository is structured as a transparent, cherry-pickable **author handoff & upstream merge catalog** alongside a standalone drop-in SML companion mod (`PEPScienceHardDrives`). Every progression bridge, recipe, DataForge patch, UE5 runtime crash fix, Blueprint Designer serialization hook, and node-compaction rule lives cleanly in small, self-contained YAML files and documented C++20 modules so you can inspect any change and merge whichever parts you want directly into `SkyblockPlus` (`PEPSFPlusIntegrated07` / `SFPPEPINT`) with zero guesswork.

---

## Tested & Verified Versions (Dual `2026.3.489` + `2026.4.651+` Support)

> **Dual Compatibility (`SMM` + Newer Builds):** `PEPScienceHardDrives` sets dependency bounds `SatisfactoryPlus >=2026.3.489`, `KDataForge >=2026.4.582`, and `KLib >=2026.3.512` and gates the 3 `2026.4`-only FaxIT Delivery YAMLs (`31_`, `50_`, `51_`) with `conditions.modVersion: { SatisfactoryPlus: ">=2026.4.0" }`.
> - **Via SMM with unmodified `SkyblockPlus 0.41.2` (`SF+ 2026.3.489`):** Applies all `18` shared DataForge YAMLs + all C++20 runtime hooks cleanly while skipping the `3` `>=2026.4.0` Delivery YAMLs.
> - **With `SatisfactoryPlus 2026.4.651+` (`KDataForge >=2026.4.650`, `KLib >=2026.4.650`):** Applies all `21` DataForge YAMLs including the `35` Delivery Research contracts and `DT_Tutorial_09` Kerr Crystal bridge.
> - *Note:* Newer Satisfactory updates can break older `SatisfactoryPlus` releases — check SF+ compatibility before updating the base game.

| Component / Mod | Tested Version(s) | Notes & Manifest Pins |
| :--- | :--- | :--- |
| **Satisfactory (Base Game)** | **`CL 513885` – `CL 520140` (`1.2.6`)** | `GameVersion: >=513885` · Unreal Engine `5.6.1-CSS` (compiled against SML SDK headers `CL 517554`). |
| **Satisfactory Mod Loader (`SML`)** | **`3.12.0` – `3.12.1`** | Required range `^3.12.0`. |
| **Satisfactory Plus (Option A — SMM Default)** | **`2026.3.489`** | Matched with `KLib 2026.3.512`, `KDataForge 2026.4.582`, `KPrivateCodeLib 2026.3.514`, `KAPI 2026.3.506`, `KBFL 2026.4.661`, `KUI 2026.3.511`, `KPatchwork 2026.4.97`, `FicsitFarming 2026.3.18`, `RefinedPower 2026.3.28`, `RefinedRDLib 2026.3.44`, `RefinedRDApi 2026.3.12`, `ModularUI 2026.3.8`, `AB_FluidExtras 1.0.13` (`18` shared YAMLs active). |
| **Satisfactory Plus (Option B — `2026.4+`)** | **`2026.4.651`** | Matched with `KLib 2026.4.651`, `KDataForge 2026.4.650`, `KPrivateCodeLib / KAPI / KBFL / KUI 2026.4.650` (all `21` YAMLs active, including `35` Delivery contracts & `DT_Tutorial_09`). |
| **Platform Expansion Program (`PEP_Mod`)** | **`1.1.4`** | `GameVersion: >=502094`, `SML ^3.12.0`. |
| **Skyblock Plus (`SkyblockPlus`, optional)** | **`0.41.2`** | `GameVersion: >=513885` · Unmodified `0.41.2` pins `SatisfactoryPlus 2026.3.489` / `KDataForge 2026.4.582` / `KLib 2026.3.512`, which works directly out of SMM with Option A. |
| **Companion Patch (`PEPScienceHardDrives`)** | **`1.0.0`** | Multi-target build (`Windows`, `WindowsServer`, `LinuxServer`), `debug: false`. |

---

## Credits & Modding Attribution

- **Garlic Sauce** — Creator of *Skyblock Plus: SF+ x PEP* (`SkyblockPlus`), whose C++ resource nodes, soil progression, and `SFPPEPINT` integration make SF+ on PEP Skyblock possible.
- **maker_dude** — Creator of *Platform Expansion Program* (`PEP_Mod`).
- **Kyri123 / Kyrium** — Creator of *Satisfactory Plus*, *KDataForge*, *KLib*, *KAPI*, and *KPatchwork*.

---

## Complete Change & Upstream Merge Map (At a Glance)

All **11** change groups below are verified across `Windows`, `WindowsServer`, and `LinuxServer` targets and audited against `PEP_Mod 1.1.4`, `SatisfactoryPlus 2026.4.651`, `KLib`, `FicsitFarming`, and `SkyblockPlus 0.41.2`.

| # | Area / Change | Implementation Files | Scope | Upstream Merge Note for `SkyblockPlus` |
| :---: | :--- | :--- | :--- | :--- |
| **1** | Direct **PEP Cooked Science** across all **42** SF+ Hard Drive unlocks (`7` MAM + `35` Delivery) | [`30_replace_mam_hard_drives.cdo.yml`](PEPScienceHardDrives/DataForge/30_replace_mam_hard_drives.cdo.yml), [`31_replace_delivery_hard_drives.cdo.yml`](PEPScienceHardDrives/DataForge/31_replace_delivery_hard_drives.cdo.yml) | `PEP` + `SF+` | Copy CDO patches directly into `SkyblockPlus/DataForge/` |
| **2** | Remove **PEP's 8 vanilla Alt MAM trees**, Hard Drive UI, AWESOME Shop Hard Drive, and **Science Kiosk & 4 Uploaders** (`9` recipes) + polish Cooked Science tooltips | [`10_remove_pep_vanilla_alt_trees.research.yml`](PEPScienceHardDrives/DataForge/10_remove_pep_vanilla_alt_trees.research.yml), [`11_hide_pep_vanilla_alt_trees.cdo.yml`](PEPScienceHardDrives/DataForge/11_hide_pep_vanilla_alt_trees.cdo.yml), [`21_hard_drive_ui_cleanup.cdo.yml`](PEPScienceHardDrives/DataForge/21_hard_drive_ui_cleanup.cdo.yml), [`22_remove_pep_science_kiosk_and_uploaders.recipe.yml`](PEPScienceHardDrives/DataForge/22_remove_pep_science_kiosk_and_uploaders.recipe.yml), [`PEPScienceHardDrivesModule.cpp`](PEPScienceHardDrives/Source/PEPScienceHardDrives/Private/PEPScienceHardDrivesModule.cpp#L1137-L1383) | `PEP` + `SF+` | Copy YAML files + merge recipe-stripping filter into `SFPPEPINT` (keeps `SKBK_ResearchTree_Overclocking`, all 4 Science HUB milestones, and all 14 Science-crafting recipes intact) |
| **3** | Restore PEP's **Vegan Inhaler** (`42× Raw Biomass → 3× Medicinal Inhaler`) on SF+ **Gas Mask Filter** MAM node | [`41_biomass_inhaler_unlock.schematic.yml`](PEPScienceHardDrives/DataForge/41_biomass_inhaler_unlock.schematic.yml) | `PEP` + `SF+` | Copy schematic patch directly into `SkyblockPlus/DataForge/` |
| **4** | Add **Tier 2 Aurovite (Caterium) Starter HUB Milestone** (`Milestone_Aurovite_Impure_T2` + `20×` fragments) | [`42_aurovite_tier2_unlock.schematic.yml`](PEPScienceHardDrives/DataForge/42_aurovite_tier2_unlock.schematic.yml) | `PEP` + `SF+` | Copy schematic file directly into `SkyblockPlus/DataForge/` |
| **5** | Align **Atmosphere Collector Water** progression (`75 m³/min @ 5 MW` T2 → `180 m³/min @ 15 MW` T4) & remove **surface-water extractors** | [`43_atmosphere_water_tier2.cdo.yml`](PEPScienceHardDrives/DataForge/43_atmosphere_water_tier2.cdo.yml), [`44_atmosphere_water_recipes.recipe.yml`](PEPScienceHardDrives/DataForge/44_atmosphere_water_recipes.recipe.yml), [`45_atmosphere_water_unlocks.schematic.yml`](PEPScienceHardDrives/DataForge/45_atmosphere_water_unlocks.schematic.yml), [`46_remove_water_extractors.recipe.yml`](PEPScienceHardDrives/DataForge/46_remove_water_extractors.recipe.yml), [`NodeCompactionMath.h`](PEPScienceHardDrives/Source/PEPScienceHardDrives/Public/NodeCompactionMath.h#L220-L282), [`PEPScienceHardDrivesModule.cpp`](PEPScienceHardDrives/Source/PEPScienceHardDrives/Private/PEPScienceHardDrivesModule.cpp#L1099-L1383) | `PEP` + `SF+` | Copy YAML files + add `GetProducingPowerConsumptionBase` & `AFGBuildableWaterPump` recipe filter to `SFPPEPINT` (keeps `BioWaterExtractor` intact) |
| **6** | Add **Toxic Air Composting** (`Mycelia` & `Biomass`, T6), **Deacon Process Chlorine Gas** (T8), and remove **Skyblock Chlorine Gas Wells** (`Toxic Air Sources` kept) | [`47_toxic_air_and_chlorine_recipes.recipe.yml`](PEPScienceHardDrives/DataForge/47_toxic_air_and_chlorine_recipes.recipe.yml), [`48_toxic_air_and_chlorine_unlocks.schematic.yml`](PEPScienceHardDrives/DataForge/48_toxic_air_and_chlorine_unlocks.schematic.yml), [`49_remove_skyblock_chlorine_wells.recipe.yml`](PEPScienceHardDrives/DataForge/49_remove_skyblock_chlorine_wells.recipe.yml), [`NodeCompactionMath.h`](PEPScienceHardDrives/Source/PEPScienceHardDrives/Public/NodeCompactionMath.h#L306-L339), [`PEPScienceHardDrivesModule.cpp`](PEPScienceHardDrives/Source/PEPScienceHardDrives/Private/PEPScienceHardDrivesModule.cpp#L1149-L1192) | `PEP` + `SF+` + `FF` (+ `SkyblockPlus`) | Add recipes/unlocks `47_`/`48_` directly and retire `150_chlorine_wells.*`–`152_chlorine_wells.*` in `SkyblockPlus` (`140_toxic_air.*` untouched) |
| **7** | Bridge SF+ **`DT_Tutorial_09`** with **`SFPKerrStarterMilestone`** (`20×` fragments once) + move Normal/Pure to Tier 8 | [`50_kerr_delivery_tutorial.cdo.yml`](PEPScienceHardDrives/DataForge/50_kerr_delivery_tutorial.cdo.yml), [`51_kerr_delivery_impure.schematic.yml`](PEPScienceHardDrives/DataForge/51_kerr_delivery_impure.schematic.yml) | `hasMod: SkyblockPlus` | Apply both changes directly to `DT_Tutorial_09`, `SFPKerrStarterMilestone`, and `100_kerr_milestones.schematic.yml` |
| **8** | Fix **Algal Mass Build Menu UE5 GC Crash** (`RuntimeAlgalData` unrooted `RF_Transient` CDO pointer) | [`52_fix_algal_gc_crash.dataasset.yml`](PEPScienceHardDrives/DataForge/52_fix_algal_gc_crash.dataasset.yml), [`53_fix_algal_gc_crash.cdo.yml`](PEPScienceHardDrives/DataForge/53_fix_algal_gc_crash.cdo.yml) | `hasMod: SkyblockPlus` | Either ship the rooted `UFGResourceNodeData` asset or add `UPROPERTY()` / `AddToRoot()` inside `ASFPAlgalImpureBuildable::LoadNativeData()` |
| **9** | Enable **Blueprint Designer** for miners/extractors & fix stale node/extractor serialization + local rebinding | [`54_allow_extractors_in_blueprints.cdo.yml`](PEPScienceHardDrives/DataForge/54_allow_extractors_in_blueprints.cdo.yml), [`AccessTransformers.ini`](PEPScienceHardDrives/Config/AccessTransformers.ini), [`PEPScienceHardDrivesModule.h`](PEPScienceHardDrives/Source/PEPScienceHardDrives/Public/PEPScienceHardDrivesModule.h), [`PEPScienceHardDrivesModule.cpp`](PEPScienceHardDrives/Source/PEPScienceHardDrives/Private/PEPScienceHardDrivesModule.cpp), [`NodeCompactionMath.h`](PEPScienceHardDrives/Source/PEPScienceHardDrives/Public/NodeCompactionMath.h) | `PEP` + `SF+` (+ `SkyblockPlus`) | Add blacklist removal YAML + implement/port Designer stash/clear/rebase logic directly into `SFPPEPINT` node/extractor classes |
| **10** | Compact **Skyblock Plus Algal Mass, Dirt, Loam & Peat** nodes to `1×1` foundations (`<= 340 cm` half-extent) | [`NodeCompactionMath.h`](PEPScienceHardDrives/Source/PEPScienceHardDrives/Public/NodeCompactionMath.h#L49-L179), [`PEPScienceHardDrivesModule.cpp`](PEPScienceHardDrives/Source/PEPScienceHardDrives/Private/PEPScienceHardDrivesModule.cpp) | `hasMod: SkyblockPlus` | Scale meshes, holograms, clearance boxes, and aim boxes directly in those 12 `/Script/SFPPEPINT` node CDOs/classes |
| **11** | Automated **C++20 Unit Tests**, **IoStore Binary Verification**, and multi-target `.smod` builder | [`test_node_compaction.cpp`](PEPScienceHardDrives/Tests/test_node_compaction.cpp), [`build_and_verify.py`](scripts/build_and_verify.py), [`package_release.sh`](scripts/package_release.sh) | Tooling / QA | Reuse verification script / unit tests during `SkyblockPlus` releases |

---

## Detailed Changelog (Everything Done to Integrate the Ecosystem)

### 1. Direct PEP Cooked Science Integration Across All 42 SF+ Hard Drive Sites
- **Problem:** Skyblock has no terrain Crash Sites or Drop Pods, while Satisfactory Plus `2026.4.651` unlocks alternate recipes via the MAM and FaxIT Delivery Research contracts across **42** `Desc_HardDrive` consumption sites (and gates AWESOME Shop Hard Drives behind Tier 9). Converting science into generic Hard Drives restricts progression to a single science type.
- **Solution:** Replaced every `Desc_HardDrive` requirement directly with **`20×` tier-matched PEP Cooked Science per Hard Drive** (requiring all 4 PEP Science tracks across progression), keeping all non-Hard-Drive requirements untouched:

#### 1a. All 7 SF+ MAM Nodes ([`30_replace_mam_hard_drives.cdo.yml`](PEPScienceHardDrives/DataForge/30_replace_mam_hard_drives.cdo.yml))
| MAM Node | Original Hard Drives | PEP Cooked Science Cost (`mCost` index) | Progression Tier |
| :--- | :---: | :--- | :--- |
| `Schematic_AlternateRecipe_Tree_3_0` (Phase 0: Smart Plating) | `2×` | `40× SKBK_ItemDesc_MatSci_Cooked` (`mCost[0]`) | Tier 2 |
| `Schematic_AlternateRecipe_Tree_3_3` (Phase 1: Versatile Framework) | `2×` | `40× SKBK_ItemDesc_MatSci_Cooked` (`mCost[0]`) | Tier 4 *(MfgSci requires T5 Oil)* |
| `Schematic_AlternateRecipe_Tree_3_6` (Phase 2: Modular Engine) | `4×` | `80× SKBK_ItemDesc_MfgSci_Cooked` (`mCost[0]`) | Tier 5 |
| `Schematic_Trees_Sulfur_5_5` (Sulfur Tree: Turbofuel) | `1×` | `20× SKBK_ItemDesc_MfgSci_Cooked` (`mCost[2]`) | Tier 5 *(preserves SulfurPowder & Plastic)* |
| `Schematic_AlternateRecipe_Tree_3_9` (Phase 3: Assembly Director System) | `4×` | `80× SKBK_ItemDesc_ElecSci_Cooked` (`mCost[0]`) | Tier 7 |
| `Schematic_AlternateRecipe_Tree_3_12` (Phase 4: Magnetic Field Generator) | `6×` | `120× SKBK_ItemDesc_ChemSci_Cooked` (`mCost[0]`) | Tier 8 |
| `Schematic_AlternateRecipe_Tree_3_15` (Phase 5: Titanium Modular Frame) | `6×` | `120× SKBK_ItemDesc_ChemSci_Cooked` (`mCost[0]`) | Tiers 8–9 |

#### 1b. All 35 SF+ Delivery Research Contracts ([`31_replace_delivery_hard_drives.cdo.yml`](PEPScienceHardDrives/DataForge/31_replace_delivery_hard_drives.cdo.yml))
- Replaced `mCosts[0]` on all **35** `DT_*_Research_*` Delivery contracts and appended all 4 Cooked Science descriptors at `20` to `/Script/KPrivateCodeLib.KPCLDeliveryTaskSubsystem.mFixedItemCosts` so SF+'s dynamic Delivery cost multiplier never rescales them:

| Science Track | Delivery Contracts Covered | Contract Count |
| :--- | :--- | :---: |
| **Cooked Materials Science** (`SKBK_ItemDesc_MatSci_Cooked`) | `DT_T02_Research_01..02`, `DT_T03_Research_01..07` | `9` |
| **Cooked Manufacturing Science** (`SKBK_ItemDesc_MfgSci_Cooked`) | `DT_T05_Research_01..08` | `8` |
| **Cooked Electrical Science** (`SKBK_ItemDesc_ElecSci_Cooked`) | `DT_T06_Research_01..05`, `DT_T07_Research_01..06` | `11` |
| **Cooked Chemical Science** (`SKBK_ItemDesc_ChemSci_Cooked`) | `DT_T08_Research_01..02`, `DT_T09_Research_01..04`, `DT_T10_Research_01` | `7` |

---

### 2. PEP MAM Tree Cleanup, Hard Drive UI Cleanup & Obsolete Science Kiosk / Uploaders Removal
- **PEP's 8 Conflicting Vanilla Alternate-Recipe MAM Trees** ([`10_remove_pep_vanilla_alt_trees.research.yml`](PEPScienceHardDrives/DataForge/10_remove_pep_vanilla_alt_trees.research.yml), [`11_hide_pep_vanilla_alt_trees.cdo.yml`](PEPScienceHardDrives/DataForge/11_hide_pep_vanilla_alt_trees.cdo.yml)):
  - Removes and clears (`mDisplayName: ''`, `mNodes: []`, cleared descriptions) all 8 PEP vanilla alt trees (`SKBK_BPD_ResearchTree_Alt_Circuits`, `_Ingots`, `_Intermediates`, `_Motors`, `_OilBased`, `_Project_Assembly`, `_Radioactive`, `_Rocks`) so vanilla alternate recipes never clash with SF+ overhaul recipes.
  - PEP's Overclocking MAM tree (`SKBK_ResearchTree_Overclocking`) is intentionally left untouched.
- **Unused Hard Drive MAM & AWESOME Shop Cleanup** ([`10_`](PEPScienceHardDrives/DataForge/10_remove_pep_vanilla_alt_trees.research.yml), [`11_`](PEPScienceHardDrives/DataForge/11_hide_pep_vanilla_alt_trees.cdo.yml), [`21_hard_drive_ui_cleanup.cdo.yml`](PEPScienceHardDrives/DataForge/21_hard_drive_ui_cleanup.cdo.yml)):
  - Removes and hides vanilla `BPD_ResearchTree_HardDrive` (using a `BP_ItemPickedUpDependency` on `Desc_None` / `45245` matching SF+'s `hidden_vanilla_research_trees.cdo.yml` pattern).
  - Disables `ResourceSink_Purchasable_HardDrive` and `Research_HardDrive_0` (`mType: EST_Cheat`, cleared `mCost`/`mUnlocks`).
  - Updates `ResearchTree_AlternateRecipes` descriptions to reference processed **PEP Science** and **K-MOD Coupons**.
  - Updates the `mDescription` of all 4 Cooked Science descriptors (`SKBK_ItemDesc_{Mat,Mfg,Elec,Chem}Sci_Cooked`) to explain their direct use in Satisfactory Plus M.A.M. research, Delivery Research contracts, PEP HUB milestones, and the AWESOME Sink.
- **Science Kiosk & 4 Science Uploaders/Processors Removed** ([`22_remove_pep_science_kiosk_and_uploaders.recipe.yml`](PEPScienceHardDrives/DataForge/22_remove_pep_science_kiosk_and_uploaders.recipe.yml), [`NodeCompactionMath.h`](PEPScienceHardDrives/Source/PEPScienceHardDrives/Public/NodeCompactionMath.h#L284-L304), [`PEPScienceHardDrivesModule.cpp`](PEPScienceHardDrives/Source/PEPScienceHardDrives/Private/PEPScienceHardDrivesModule.cpp#L1137-L1383)):
  - Because SF+ alternate recipes no longer consume Hard Drives via PEP's Science Kiosk/Uploaders, removes all **9** recipes (`SKBK_BuildRecipe_ScienceKiosk`, `SKBK_BuildRecipe_{Mat,Mfg,Elec,Chem}SciProcessor`, and `SKBK_ProcessRecipe_{Mat,Mfg,Elec,Chem}Sci`) via KDataForge `remove` AND runtime C++ hooks on `AFGSchematicManager` + `AFGRecipeManager::AddAvailableRecipe{,s}` so HUB milestone reward cards, the Build Menu, and Codex stay clean even on existing saves.
  - Preserves all 4 PEP Science HUB milestones, all 14 Uncalibrated/Raw/Cooked Science-crafting recipes, and underlying building classes (so already-placed Kiosks/Processors in existing saves can still be dismantled safely).

---

### 3. Biomass Inhaler (`Vegan Inhaler`) Restored in SF+ Evolution MAM
- **Problem:** Removing PEP's `SKBK_BPD_ResearchTree_Alt_OilBased` tree also removed `SKBK_T5_Schematic_PPE`, which unlocked `SKBK_Recipie_BiomassInhaler` (`42× Raw Biomass → 3× Desc_Medkit`).
- **Solution** ([`41_biomass_inhaler_unlock.schematic.yml`](PEPScienceHardDrives/DataForge/41_biomass_inhaler_unlock.schematic.yml)):
  - Appends `/PEP_Mod/BuildableResourceNodes/NodeBuildables/Biomass/SKBK_Recipie_BiomassInhaler.SKBK_Recipie_BiomassInhaler_C` directly onto SF+'s **Gas Mask Filter** node in the Evolution MAM tree (`Schematic_Trees_Evo_Mush_4_0`), preserving PEP's original `100× Fabric` cost at Tier 5 without bypassing SF+'s Parachute, Gas Mask, or Tier 7 Hazmat Suit progression.

---

### 4. Tier 2 Aurovite (Caterium) Starter HUB Milestone (`Skyblock Aurovite Starter`)
- **Problem:** SF+ unlocks Aurovite Ore (`Desc_OreGold`) scanning in Tier 2 (`Schematic_SF+_T2_1`) and requires `50× Quickwire` (`Desc_HighSpeedWire`) in `Schematic_SF+_T2_3`, whereas PEP bundles Impure Caterium nodes into Tier 3 (`SKBK_Tier3_IntermediateResourceNodes`).
- **Solution** ([`42_aurovite_tier2_unlock.schematic.yml`](PEPScienceHardDrives/DataForge/42_aurovite_tier2_unlock.schematic.yml)):
  - Registers a standalone Tier 2 HUB milestone (`Milestone_Aurovite_Impure_T2`, works on both fresh & existing saves even without `SkyblockPlus`):
    - **Cost:** `100× Iron Plate`, `150× Wire`, `100× Concrete`, `15× Reinforced Iron Plate`.
    - **Unlocks:** `SKBK_BuildRecipe_CateriumOreNode_Impure`, Constructor fragment recipe `SKBK_ItemRecipe_CateriumNodeFragment`, `Desc_OreGold` node scanning, and a non-repeating `20× SKBK_ItemDesc_CateriumNodeFragment` starter pack (`BP_GiveToPlayersUnlock`, `bCanRepeat: false`, delivered to HUB Personal Storage Box or a crate beside the HUB if full).

---

### 5. Tiered Atmosphere Collector Water Progression & Surface-Water Extractor Removal
- **Problem:** Skyblock has no bodies of surface water, making SF+'s `Mini Water Extractor` (`Tier 2`) and vanilla `Water Extractor` (`Tier 4`) unplaceable, while PEP's `Atmosphere Collector` didn't match SF+'s Tier 2 → Tier 4 water scaling.
- **Solution** ([`43_atmosphere_water_tier2.cdo.yml`](PEPScienceHardDrives/DataForge/43_atmosphere_water_tier2.cdo.yml), [`44_atmosphere_water_recipes.recipe.yml`](PEPScienceHardDrives/DataForge/44_atmosphere_water_recipes.recipe.yml), [`45_atmosphere_water_unlocks.schematic.yml`](PEPScienceHardDrives/DataForge/45_atmosphere_water_unlocks.schematic.yml), [`46_remove_water_extractors.recipe.yml`](PEPScienceHardDrives/DataForge/46_remove_water_extractors.recipe.yml), [`NodeCompactionMath.h`](PEPScienceHardDrives/Source/PEPScienceHardDrives/Public/NodeCompactionMath.h#L220-L282), [`PEPScienceHardDrivesModule.cpp`](PEPScienceHardDrives/Source/PEPScienceHardDrives/Private/PEPScienceHardDrivesModule.cpp#L1099-L1383)):
  - **Tier 2 (`Schematic_SF+_T2_6`):** Unlocks `SKBK_Build_AtmosphereCollector_MK1` and rebalances `SKBK_Recipe_HarvestWater` (`"Harvest Water (Low Output)"`) to **`75 m³/min`** (`2500 mB / 2.0 s`) at **`5 MW`** via a lock-free `AFGBuildableFactory::GetProducingPowerConsumptionBase` C++ hook.
  - **Tier 4 (`Schematic_SF+_T4_3`):** Unlocks `Recipe_HarvestWater_HighOutput` (`"Harvest Water (High Output)"`: **`180 m³/min`** = `3000 mB / 1.0 s`) at **`15 MW`**, letting players upgrade existing Atmosphere Collectors by switching recipes without rebuilding.
  - **Tier 8 (`SKBK_Tier8_NitrogenGas`):** Atmosphere Harvesting, Water Condensing, and Nitrogen Extraction recipes remain untouched at `20 MW`.
  - **Removes Surface-Water Extractors:** Removes `Recipe_AB_MiniExtractor`, `Recipe_WaterPump`, known Mk2 variants, and any `AFGBuildableWaterPump` subclass (explicitly excluding `BioWater` / `Algal` extractors via `ShouldRemoveWaterPumpBuildable`) from HUB/MAM milestones, `AFGRecipeManager`, Build Menu, and saves, while keeping `Build_BioWaterExtractor_SF+`, `Build_OilPump`, `Build_FrackingExtractor`, and Pipeline Pumps intact.

---

### 6. Toxic Air Composting, Deacon Process Chlorine Gas & Conditional Chlorine Well Removal
- **Problem:** In SF+ `2026.4.651`, **Toxic Air (`Desc_ToxicAir`)** is required in Tier 6 (`Schematic_SF+_T6_2`) but has no terrain Air Collector nodes/pillars in Skyblock, and **Chlorine Gas (`Desc_Gas_Chlor`)** is only needed at Tier 8 (`T8_0`/`T8_1`) where `SkyblockPlus 0.41.2` resorts to synthetic buildable Chlorine Gas Wells (`150_chlorine_wells.*`).
- **Solution** ([`47_toxic_air_and_chlorine_recipes.recipe.yml`](PEPScienceHardDrives/DataForge/47_toxic_air_and_chlorine_recipes.recipe.yml), [`48_toxic_air_and_chlorine_unlocks.schematic.yml`](PEPScienceHardDrives/DataForge/48_toxic_air_and_chlorine_unlocks.schematic.yml), [`49_remove_skyblock_chlorine_wells.recipe.yml`](PEPScienceHardDrives/DataForge/49_remove_skyblock_chlorine_wells.recipe.yml), [`NodeCompactionMath.h`](PEPScienceHardDrives/Source/PEPScienceHardDrives/Public/NodeCompactionMath.h#L306-L339), [`PEPScienceHardDrivesModule.cpp`](PEPScienceHardDrives/Source/PEPScienceHardDrives/Private/PEPScienceHardDrivesModule.cpp#L1149-L1192)):
  - **Tier 6 (`Schematic_SF+_T6_2`) — Toxic Air via `Build_FF_Composter` (`FicsitFarming`):**
    - `Recipe_Compost_ToxicAir_Mycelia` (`"Toxic Air (Mycelia)"`, `4.0 s`): `2× Desc_Mycelia` (`30/min`) + `6 m³ Desc_Air` (`90 m³/min`) → **`6 m³ Desc_ToxicAir` (`90 m³/min`)** *(1:1 with Watered Mycelia Plot & Tier 6 consumers)*.
    - `Recipe_Compost_ToxicAir_Biomass` (`"Toxic Air (Biomass)"`, `4.0 s`): `6× Desc_GenericBiomass` (`90/min`) + `6 m³ Desc_Air` (`90 m³/min`) → **`6 m³ Desc_ToxicAir` (`90 m³/min`)** *(universal fallback via PEP Biomass nodes/leaves/wood even without Skyblock Plus soil nodes)*.
  - **Tier 8 (`Schematic_SF+_T8_0`) — Chlorine Gas via Industrial Chemistry:**
    - Preserves SF+'s built-in `Recipe_Chem_Muriatic_Chlorine` (`150 m³/min HCl + 12.5/min Copper Busbar → 100 m³/min Cl₂ + 100 m³/min H₂`).
    - Adds `Recipe_Chem_Deacon_Chlorine` (`"Deacon Process - Chlorine Gas"`, `4.0 s` in `Build_ChemReactor`): `8 m³ Desc_LiquidHydrochloricAcid` (`120 m³/min`) + `6 m³ Desc_Air` (`90 m³/min`) → **`6 m³ Desc_Gas_Chlor` (`90 m³/min`) + `4 m³ Desc_Water` (`60 m³/min`)**, providing a zero-metal closed-loop industrial alternative that feeds Water straight back into `Acid-Base Mix`.
  - **Conditional `SkyblockPlus` Chlorine Well Cleanup (`hasMod: SkyblockPlus`):**
    - Removes `Recipe_Build_Chlorine_Well_{Impure,Normal,Pure}_029` (and blocks any `/Script/SFPPEPINT` `SFPChlorineWell{Impure,Normal,Pure}Buildable` product recipe in C++) while keeping already-placed wells safely dismantlable and **leaving Skyblock Plus's `Recipe_Build_ToxicAir_Source_028` / `SFPToxicAirSourceBuildable` enabled**.

---

### 7. Kerr Crystal Delivery Tutorial Bridge (`hasMod: SkyblockPlus`)
- **Problem:** SF+'s `DT_Tutorial_09` Delivery contract unlocks terrain Kerr Crystal deposit scanning, which produces nothing on a Skyblock void world.
- **Solution** ([`50_kerr_delivery_tutorial.cdo.yml`](PEPScienceHardDrives/DataForge/50_kerr_delivery_tutorial.cdo.yml), [`51_kerr_delivery_impure.schematic.yml`](PEPScienceHardDrives/DataForge/51_kerr_delivery_impure.schematic.yml)):
  - Replaces `DT_Tutorial_09.mUnlocks` with `BP_UnlockSchematic` granting `/Script/SFPPEPINT.SFPKerrStarterMilestone`.
  - Reconfigures `SFPKerrStarterMilestone` (`EST_Custom`) to unlock `Recipe_Build_Kerr_Impure_024` + `Recipe_Fragment_Kerr_024`, deliver a non-repeating `20× Frag_Kerr_024` starter pack (`BP_GiveToPlayersUnlock`, `bCanRepeat: false`), and trigger `/Script/SFPPEPINT.SFPUnlockSoilMilestoneOnce`.
  - Safe retroactively on existing saves (`AKPCLDeliveryTaskSubsystem::PostLoadGame` replays `UFGUnlockSchematic::Apply` once while `AFGSchematicManager::mPurchasedSchematics` prevents duplicate fragment grants).
  - Moves `Recipe_Build_Kerr_Normal_024`, `Recipe_Build_Kerr_Pure_024`, and `Res_KerrCrystal` node scanning to `Milestone_Kerr_NormalPure` in HUB Tier 8 (`100× Motor`, `400× Steel Pipe`, `50× Computer`, `100× Circuit Board`).

---

### 8. Algal Mass Build Menu UE5 GC Crash Fix (`hasMod: SkyblockPlus`)
- **Root Cause (`SFPPEPINT`):** `ASFPAlgalImpureBuildable::LoadNativeData()` allocates a `UFGResourceNodeData` object marked `RF_Transient` without GC rooting (`UPROPERTY()` / `AddToRoot()`) and caches it on `RuntimeAlgalData` on the CDO. Once UE5's Garbage Collector sweeps that transient object mid-session, hovering/selecting an Algal Mass node in the Build Menu later triggers `EXCEPTION_ACCESS_VIOLATION (0xffffffffffffffff)` inside `TryResolveNodeMeshOverrides`.
- **Workaround / Fix** ([`52_fix_algal_gc_crash.dataasset.yml`](PEPScienceHardDrives/DataForge/52_fix_algal_gc_crash.dataasset.yml), [`53_fix_algal_gc_crash.cdo.yml`](PEPScienceHardDrives/DataForge/53_fix_algal_gc_crash.cdo.yml)):
  - Creates a permanently GC-rooted `UFGResourceNodeData` asset (`AlgalNodeData_Rooted` referencing `Res_LiquidBioWater`, `SM_FrackingNode_Mid_01`, and `MI_FrackingNode_Mid_Water_01_Inst`) and assigns it to `RuntimeAlgalData` on `SFPAlgalImpureBuildable`, `SFPAlgalNormalBuildable`, and `SFPAlgalPureBuildable`, causing `LoadNativeData()` to take its cached valid fast path every time.
  - *Upstream fix note for `SFPPEPINT`:* either mark `RuntimeAlgalData` with `UPROPERTY()` or call `AddToRoot()` on the created `UFGResourceNodeData` in C++.

---

### 9. Blueprint Designer Node & Extractor Support + Serialization / Rebinding Hooks
- **Problem:** Vanilla/SF+ blacklists miners and extractors inside the Blueprint Designer; when unblacklisted naively, saving a blueprint serializes live world/designer actor pointers (`mExtractableResource`, `mExtractResourceNode`, `NativeNode`, `NativeCore`, `NativeSatellite`, `NativeSource`, Modular Miner `mMasterBuilding`), breaking Clear Designer (`DismantleCurrentBuildables`), producing empty visual shells, resetting Algal Mass extractors to `999 Nuclear Uranium Waste`, or leaving stamped extractors unbound/unplaceable after dismantle.
- **Solution** ([`54_allow_extractors_in_blueprints.cdo.yml`](PEPScienceHardDrives/DataForge/54_allow_extractors_in_blueprints.cdo.yml), [`AccessTransformers.ini`](PEPScienceHardDrives/Config/AccessTransformers.ini), [`PEPScienceHardDrivesModule.h`](PEPScienceHardDrives/Source/PEPScienceHardDrives/Public/PEPScienceHardDrivesModule.h), [`PEPScienceHardDrivesModule.cpp`](PEPScienceHardDrives/Source/PEPScienceHardDrives/Private/PEPScienceHardDrivesModule.cpp)):
  - Removes all `19` vanilla and SF+ miner, extractor, Air Collector, BioWater Extractor, Fracking, and Modular Miner module classes from `BP_BlueprintSusbystem.mBlacklistedDesignerBuildables`.
  - Installs SML runtime hooks (`AFGBuildableBlueprintDesigner::SaveBlueprint`, `DismantleCurrentBuildables`, `AFGBuildable::PostSerializedFromBlueprint`, `AFGBuildableResourceExtractorBase::BeginPlay`, and `AFGBuildable::BeginPlay`) that:
    - Stash & clear live extractor/node references before `SaveBlueprint` writes the `.sbp` record, then immediately restore them in the live Blueprint Designer without disconnecting active buildings.
    - Safely disconnect extractors and finish dismantling occupied node buildables during `DismantleCurrentBuildables` (**Clear Designer**).
    - Strip stale distant Designer references (> `500 cm` for nodes, > `1200 cm` for Modular Miner `mMasterBuilding`) in `PostSerializedFromBlueprint` — repairing both newly saved and previously saved `.sbp` blueprints.
    - Force freshly stamped Skyblock Plus nodes (`bNodeCreated` / `bWellCreated` / `bSourceCreated` cleared alongside nulled native pointers) to spawn fresh local `AFGResourceNode` actors and rebind stamped extractors onto the local resource node directly underneath (`450 cm` XY radius, `350 cm` Z tolerance).

---

### 10. Compact `1×1` Foundation Footprint for Skyblock Plus Algal Mass, Dirt, Loam & Peat Nodes
- **Problem:** Default Skyblock Plus Algal Mass, Dirt, Loam, and Peat nodes exceed an `8 m × 8 m` (`800 cm`, half-extent `400 cm`) 1×1 foundation footprint and interfere with neighboring belted grid layouts.
- **Solution** ([`NodeCompactionMath.h`](PEPScienceHardDrives/Source/PEPScienceHardDrives/Public/NodeCompactionMath.h#L16-L180), [`PEPScienceHardDrivesModule.cpp`](PEPScienceHardDrives/Source/PEPScienceHardDrives/Private/PEPScienceHardDrivesModule.cpp)):
  - Applies an exact `/Script/SFPPEPINT` 12-class allowlist (`SFPAlgal{Impure,Normal,Pure}Buildable`, `SFPDirt{Proof,Normal,Pure}Buildable`, `SFPLoam{Impure,Normal,Pure}Buildable`, `SFPPeat{Impure,Normal,Pure}Buildable`) — explicitly leaving Kerr Crystal, Crude Oil, Nitrogen/Chlorine Wells, Toxic Air Sources, and all PEP ore nodes untouched.
  - Compacts visual `DirtMesh`, hologram meshes (`AFGBuildableHologram::BeginPlay`), local clearance boxes (`<= 340 cm` half-extent, `<= 220 cm` height anchored at `MinZ`), and aim/placement trigger boxes (`mBoxComponent`, `SFPAlgalPlacementTarget`, clamped to `[140, 340] cm`) so extractors and belts fit cleanly inside a `6.8 m × 6.8 m` envelope on a `1×1` foundation.

---

### 11. Automated Build, C++20 Unit Tests & IoStore Binary Verification
- [`test_node_compaction.cpp`](PEPScienceHardDrives/Tests/test_node_compaction.cpp): Standalone C++20 test suite verifying class allowlists, uniform scale math, clearance/aim box clamping, stale pointer distance thresholds, Atmosphere Collector MW resolution, water extractor removal filters, PEP Science Kiosk/Uploader recipe filters, and Skyblock Chlorine Well filters.
- [`build_and_verify.py`](scripts/build_and_verify.py): Decompresses `PEP_Mod`, `SatisfactoryPlus`/`KLib`, and `SkyblockPlus` UE5 IoStore `.utoc`/`.ucas` archives (via Oodle when present), verifies **100%** of `161` asset/class references across all **`21`** DataForge YAML files, asserts **100%** (`42/42`) `Desc_HardDrive` coverage across SF+ MAM and Delivery assets, validates exact schemas/ratios for all `21` YAMLs, and verifies multi-target `.smod` archive hashes/binaries.
- [`package_release.sh`](scripts/package_release.sh): End-to-end build pipeline running C++20 unit tests, YAML/ref validation, `FactoryEditor` Linux cook module, `RunUAT PackagePlugin` across `Windows`, `WindowsServer`, and `LinuxServer`, staging into `dist/`, and running post-package verification.

---

## Repository Structure

```text
SkyblockPlusRedux/
├── .gitignore
├── FICSIT_APP_RELEASE.md                 # Pre-formatted ficsit.app description & changelog
├── README.md                             # Complete integration overview & upstream handoff guide
├── PEPScienceHardDrives/
│   ├── PEPScienceHardDrives.uplugin      # Mod descriptor (requires SML, PEP_Mod, SF+, KDataForge, KLib; SkyblockPlus optional)
│   ├── Config/
│   │   ├── AccessTransformers.ini        # Friend access for Blueprint Designer node/extractor hooks
│   │   ├── Alpakit.ini                   # Targets: Windows, WindowsServer, LinuxServer
│   │   ├── Engine.ini
│   │   └── PluginSettings.ini            # Stages DataForge/ and Resources/
│   ├── DataForge/
│   │   ├── pack.yml                      # debug: false, priority: -1000
│   │   ├── 10_remove_pep_vanilla_alt_trees.research.yml
│   │   ├── 11_hide_pep_vanilla_alt_trees.cdo.yml
│   │   ├── 21_hard_drive_ui_cleanup.cdo.yml
│   │   ├── 22_remove_pep_science_kiosk_and_uploaders.recipe.yml
│   │   ├── 30_replace_mam_hard_drives.cdo.yml
│   │   ├── 31_replace_delivery_hard_drives.cdo.yml
│   │   ├── 41_biomass_inhaler_unlock.schematic.yml
│   │   ├── 42_aurovite_tier2_unlock.schematic.yml
│   │   ├── 43_atmosphere_water_tier2.cdo.yml
│   │   ├── 44_atmosphere_water_recipes.recipe.yml
│   │   ├── 45_atmosphere_water_unlocks.schematic.yml
│   │   ├── 46_remove_water_extractors.recipe.yml
│   │   ├── 47_toxic_air_and_chlorine_recipes.recipe.yml
│   │   ├── 48_toxic_air_and_chlorine_unlocks.schematic.yml
│   │   ├── 49_remove_skyblock_chlorine_wells.recipe.yml
│   │   ├── 50_kerr_delivery_tutorial.cdo.yml
│   │   ├── 51_kerr_delivery_impure.schematic.yml
│   │   ├── 52_fix_algal_gc_crash.dataasset.yml
│   │   ├── 53_fix_algal_gc_crash.cdo.yml
│   │   └── 54_allow_extractors_in_blueprints.cdo.yml
│   ├── Source/PEPScienceHardDrives/
│   │   ├── PEPScienceHardDrives.Build.cs
│   │   ├── Public/NodeCompactionMath.h
│   │   ├── Public/PEPScienceHardDrivesModule.h
│   │   └── Private/PEPScienceHardDrivesModule.cpp
│   └── Tests/
│       └── test_node_compaction.cpp
└── scripts/
    ├── build_and_verify.py
    └── package_release.sh
```

---

## Building, Verification & Installation

### Building from Source
```bash
./scripts/package_release.sh
python3 scripts/build_and_verify.py
```
*(Building compiled UE targets requires a local Satisfactory Mod Loader (`FactoryGame.uproject`) tree and Unreal Engine toolchain; running `./PEPScienceHardDrives/Tests/test_node_compaction.cpp` only requires `g++ -std=c++20`.)*

### Installing on Windows / Server
1. Ensure **PEP (`1.1.4`)**, **Satisfactory Plus (`>=2026.3.489`)**, **`KDataForge` (`>=2026.4.582`)**, **`KLib` (`>=2026.3.512`)**, and (optionally) **Skyblock Plus (`0.41.2`+)** are installed in `FactoryGame/Mods/`.
   - Note that `SkyblockPlus` is a GameFeature plugin (`"GameFeature": true`) installed under `FactoryGame/Mods/GameFeatures/SkyblockPlus/`.
   - `PEPScienceHardDrives` does **not** hard-require `SkyblockPlus` in `.uplugin`, works out of the box with SMM's default `SkyblockPlus 0.41.2` (`SF+ 2026.3.489`, applying `18` shared YAMLs and skipping `3` `>=2026.4.0`-only Delivery YAMLs via `modVersion`), and unlocks all `21` YAMLs automatically when `SF+ 2026.4.651+` is present.
2. Delete any prior `FactoryGame/Mods/PEPScienceHardDrives/` directory before updating so compiled binaries and `DataForge/` stay synchronized, then extract `PEPScienceHardDrives-1.0.0.smod` (or install `PEPScienceHardDrives-1.0.0-ficsit-multi-target.smod` via SMM across `Windows`, `WindowsServer`, `LinuxServer`).

### In-Game Verification Checklist
1. Check `FactoryGame.log` for `LogPEPScienceHardDrives: PEPScienceHardDrives runtime hooks installed` and KDataForge loading `PEPScienceHardDrives` with `0 error(s), 0 warning(s)`.
2. **MAM & AWESOME Shop:** PEP's 8 alt trees and vanilla Hard Drive tab are gone; SF+ `AlternateRecipes` nodes require `40/40/80/80/120/120` Cooked Science; Sulfur `Turbofuel` requires `20×` MfgSci; Hard Drives are removed from the AWESOME Shop.
3. **HUB Science & Kiosk/Uploaders:** PEP's 4 Science HUB milestones and 14 Science-crafting recipes work normally; Kiosk & 4 Processor build/upload recipes (`9` recipes) do not appear in milestones, Build Menu, or Codex; Cooked Science tooltips reflect direct use.
4. **Delivery / FaxIT:** All `35` `DT_*_Research_*` contracts require `20×` tier-matched Cooked Science pinned at `20` without multiplier scaling.
5. **Evolution MAM / Tier 2 HUB:** `Vegan Inhaler` unlocks on `Gas Mask Filter` (`100× Fabric`); `Skyblock Aurovite Starter` (`Milestone_Aurovite_Impure_T2`) unlocks Impure Aurovite nodes, Fragment crafting, scanning, and a non-repeating `20×` starter pack.
6. **Water / Toxic Air / Chlorine:**
   - `T2_6` unlocks Atmosphere Collector + `Harvest Water (Low Output)` (`75 m³/min` @ `5 MW`); `T4_3` unlocks `Harvest Water (High Output)` (`180 m³/min` @ `15 MW`); `Mini Water Extractor` & `Water Extractor` are hidden; `BioWaterExtractor` & Pumps stay intact.
   - `T6_2` unlocks `Toxic Air (Mycelia)` and `Toxic Air (Biomass)` in the Composter; `T8_0` unlocks `Deacon Process - Chlorine Gas` alongside SF+'s `Electrolysis - Chlorine Gas`, while Skyblock's Chlorine Gas Wells are hidden (`Toxic Air Source` remains enabled).
7. **Skyblock Plus Integrations (`hasMod: SkyblockPlus`):** `DT_Tutorial_09` grants Impure Kerr Crystal + non-repeating `20×` fragments (Normal/Pure in Tier 8); Algal Mass Build Menu re-selection after GC never crashes; Algal/Dirt/Loam/Peat nodes fit `1×1` foundations; Blueprints containing extractors/nodes stamp & clear cleanly.

---

## Original Content & Redistribution Notice

- **This repository and its `PEPScienceHardDrives` release `.smod` packages contain 100% original C++20 source code, UE configs, KDataForge YAML, and build/test scripts.** Zero binaries, assets, or YAML from *Skyblock Plus*, *PEP*, or *Satisfactory Plus* are committed or redistributed.
- Release builds set `debug: false` in `PEPScienceHardDrives/DataForge/pack.yml` and are packaged via `.smod` archives containing only `PEPScienceHardDrives` artifacts.
