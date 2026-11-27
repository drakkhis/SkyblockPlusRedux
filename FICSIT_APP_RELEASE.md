# `ficsit.app` Release Package Guide — `PEPScienceHardDrives` `1.0.0`

Use the fields and Markdown below when creating/uploading the mod page on `ficsit.app`.

---

## Mod Page Fields

- **Mod Reference:** `PEPScienceHardDrives`
- **Mod Name:** `PEP Science Hard Drives (SF+ x PEP Patch)`
- **Short Description** *(110 chars — `ficsit.app` limit is 128 chars)*:

```text
Direct PEP Science progression for SF+ (2026.3.489 & 2026.4+), Vegan Inhaler, Toxic Air/Chlorine & Skyblock fixes.
```

---

## Full Mod Page Description (Markdown)

```markdown
A clean, combined **C++20 SML + KDataForge** companion patch for **Platform Expansion Program (`PEP_Mod`)** + **Satisfactory Plus (`>=2026.3.489`, dual-compatible with `2026.3.489` via SMM and `2026.4.651+`)**, with automatic optional compatibility patches and runtime fixes when **Skyblock Plus: SF+ x PEP** (`SkyblockPlus`) is also loaded.

Published as a temporary community companion patch **with permission from Garlic Sauce** (*Skyblock Plus* author) until he returns to modding. It contains **100% original C++20 code and KDataForge YAML** and zero binaries or assets copied from *Skyblock Plus*, *PEP*, or *Satisfactory Plus*.

---

### What It Fixes

1. **Direct PEP Cooked Science Integration Across All 42 SF+ MAM & Delivery Unlocks**
   In Skyblock there are no Crash Sites or Drop Pods, while SF+ `2026.4+` unlocks alternate recipes exclusively through the MAM and Delivery Research contracts (and gates AWESOME Shop Hard Drives behind Tier 9). Rather than synthesizing generic Hard Drives from one early recipe, this patch replaces **all 42** `Desc_HardDrive` costs directly with **`20×` tier-matched PEP Cooked Science per Hard Drive** (requiring all 4 PEP Science tracks across progression):

   | PEP Science Track | Tier Band | MAM Nodes (`20×` per Hard Drive) | Delivery Research Contracts (`20×` each) |
   | :--- | :--- | :--- | :--- |
   | **Cooked Materials Science** | Tiers 2–4 | Alternate Recipes Phase 0 & Phase 1 (`40×` each; MfgSci needs T5 Oil) | `DT_T02_Research_01..02`, `DT_T03_Research_01..07` (`9` contracts) |
   | **Cooked Manufacturing Science** | Tier 5 | Alternate Recipes Phase 2 (`80×`) & Sulfur Turbofuel (`20×`) | `DT_T05_Research_01..08` (`8` contracts) |
   | **Cooked Electrical Science** | Tiers 6–7 | Alternate Recipes Phase 3 (`80×`) | `DT_T06_Research_01..05`, `DT_T07_Research_01..06` (`11` contracts) |
   | **Cooked Chemical Science** | Tiers 8–10 | Alternate Recipes Phase 4 & Phase 5 (`120×` each) | `DT_T08_Research_01..02`, `DT_T09_Research_01..04`, `DT_T10_Research_01` (`7` contracts) |

   All 4 Cooked Science items are pinned to `20` in `KPCLDeliveryTaskSubsystem.mFixedItemCosts` so SF+'s Delivery cost multiplier curve never rescales them.

2. **Removes & Hides PEP's Conflicting Vanilla Alt Trees, Unused Hard Drive UI & Obsolete Science Kiosk / Uploaders**
   - Clears and hides PEP's 8 vanilla alternate-recipe MAM trees (`SKBK_BPD_ResearchTree_Alt_*`) so vanilla alternate recipes do not clash with SF+ overhaul recipes.
   - Removes all `9` recipes for PEP's obsolete **Science Kiosk** & **4 Science Processors/Uploaders** (`SKBK_BuildRecipe_ScienceKiosk`, `SKBK_BuildRecipe_{Mat,Mfg,Elec,Chem}SciProcessor`, `SKBK_ProcessRecipe_{Mat,Mfg,Elec,Chem}Sci`) from HUB milestone rewards, the Build Menu, Codex, and existing saves via KDataForge + C++20 hooks, while keeping all 4 PEP Science HUB milestones and all 14 Science-crafting recipes intact (and keeping existing placed buildings safely dismantlable).
   - Removes/hides the unused `BPD_ResearchTree_HardDrive` MAM tab, disables `Research_HardDrive_0` and `ResourceSink_Purchasable_HardDrive` (`EST_Cheat`), updates `ResearchTree_AlternateRecipes` descriptions to reference processed PEP Science and K-MOD Coupons, and polishes the 4 Cooked Science item descriptions (`SKBK_ItemDesc_*Sci_Cooked`).

3. **Restores PEP's Skyblock Biomass Inhaler (`Vegan Inhaler`)**
   - Removing PEP's `Alt_OilBased` MAM tree also removed `SKBK_T5_Schematic_PPE` (`SKBK_Recipie_BiomassInhaler`).
   - This patch attaches **Vegan Inhaler** (`42× Raw Biomass → 3× Medicinal Inhaler`) to SF+'s **Evolution** MAM **Gas Mask Filter** node (`100× Fabric`), matching PEP's original `100× Fabric` cost without bypassing SF+'s Parachute, Gas Mask, or Tier 7 Hazmat Suit progression.

4. **Adds Tier 2 Aurovite (Caterium) Starter HUB Milestone (`Skyblock Aurovite Starter`)**
   - SF+ unlocks Aurovite Ore (`Desc_OreGold`) in Tier 2 (`Schematic_SF+_T2_1`) and requires `50× Quickwire` (`Desc_HighSpeedWire`) in `Schematic_SF+_T2_3`, whereas PEP keeps Impure Caterium nodes in Tier 3 (`SKBK_Tier3_IntermediateResourceNodes`).
   - Adds a dedicated Tier 2 HUB milestone (`Milestone_Aurovite_Impure_T2`, works on fresh & existing saves even without `SkyblockPlus`) costing `100× Iron Plate`, `150× Wire`, `100× Concrete`, and `15× Reinforced Iron Plate`: unlocks **Impure Aurovite (Caterium) Ore Nodes**, the Constructor **Aurovite Ore Node Fragment** recipe, Aurovite node scanning, and delivers a non-repeating **`20× Aurovite Ore Node Fragments`** starter pack (exact cost for 1 Impure node) via `BP_GiveToPlayersUnlock` (`bCanRepeat: false`).

5. **Optional Skyblock Plus Kerr Crystal Delivery Bridge (`hasMod: SkyblockPlus`)**
   - Replaces SF+'s `DT_Tutorial_09` Kerr Crystal deposit scanner unlock (terrain deposits do not exist in Skyblock Orbit) with `/Script/SFPPEPINT.SFPKerrStarterMilestone`: unlocks **Kerr Crystal Node (Impure)**, the Constructor **Kerr Crystal Node Fragment** recipe, and delivers **`20× Kerr Crystal Node Fragments`** to the HUB Personal Storage Box (or a crate beside the HUB if full) via `BP_GiveToPlayersUnlock` (`bCanRepeat: false`).
   - Works **retroactively once per save** if `DT_Tutorial_09` was already completed, without ever duplicating the 20 starter fragments on reload (`AFGSchematicManager::mPurchasedSchematics` tracks completion).
   - Moves **Normal & Pure Kerr Crystal** node buildables and Kerr Crystal node scanning to a new Tier 8 HUB milestone (`Skyblock Kerr Crystal: Normal & Pure Nodes`).

6. **Optional Skyblock Plus Algal Mass Build Menu GC Crash Fix (`hasMod: SkyblockPlus`)**
   - Assigns a permanently GC-rooted `UFGResourceNodeData` asset (`AlgalNodeData_Rooted`) to `RuntimeAlgalData` on `SFPAlgalImpureBuildable`, `SFPAlgalNormalBuildable`, and `SFPAlgalPureBuildable`.
   - Prevents a mid-session `EXCEPTION_ACCESS_VIOLATION` crash when re-selecting Algal Mass nodes in the Build Menu after UE5 Garbage Collection runs.

7. **Blueprint Designer Support & Serialization Fix for Resource Nodes & Extractors (`Windows` / `WindowsServer` / `LinuxServer`)**
   - Unblocks all `19` vanilla and SF+ miners, extractors, and Modular Miner modules inside the Blueprint Designer (`BP_BlueprintSusbystem.mBlacklistedDesignerBuildables`).
   - Runtime C++ hooks stash & restore live Designer node/extractor links (`mExtractableResource`, `mExtractResourceNode`, `mResourceToProduce`, and Skyblock Plus `NativeNode` / `NativeCore` / `NativeSatellite` / `NativeSource` pointers) when saving a Blueprint, strip stale Designer references on stamp/load (including existing `.sbp` blueprints and Modular Miner module `mMasterBuilding` pointers), ensure Skyblock Plus nodes spawn fresh local `AFGResourceNode` actors (fixing empty Algal Mass shells, `999 Nuclear Uranium Waste`, and unplaceable-after-dismantle extractors), and rebind stamped extractors onto the local resource node directly underneath — working whether or not you clear the Blueprint Designer first.

8. **Compact 1×1 Foundation Footprint for Skyblock Plus Algal Mass, Dirt, Loam & Peat Nodes**
   - Scales visual meshes, holograms, clearance boxes, and aim/placement targets down to fit inside a single `1×1` (`8 m × 8 m`) foundation **only** for the 12 Skyblock Plus Algal Mass, Dirt, Loam, and Peat node classes (`<= 340 cm` half-extent), leaving Kerr Crystal, Crude Oil, Resource Wells, and all PEP ore nodes untouched.

9. **Tiered Atmosphere Collector Water Progression (`75 m³/min` @ Tier 2 → `180 m³/min` @ Tier 4) & Surface-Water Extractor Removal**
   - Unlocks PEP's `Atmosphere Collector` early in Tier 2 (`Schematic_SF+_T2_6`) with `Harvest Water (Low Output)` rebalanced to `75 m³/min` at `5 MW` via a lock-free C++ power hook.
   - Unlocks `Harvest Water (High Output)` (`180 m³/min` at `15 MW`) in Tier 4 (`Schematic_SF+_T4_3`) so existing collectors upgrade via recipe switch without rebuilding, while Tier 8 Atmosphere/Nitrogen recipes keep `20 MW`.
   - Removes surface-water extractors (`Mini Water Extractor`, vanilla `Water Extractor`, and any optional modded `AFGBuildableWaterPump`) from HUB/MAM milestones, the Build Menu, and existing saves since Skyblock has no water to pump — while keeping the Algal Mass Extractor (`BioWaterExtractor`), Oil Extractor, Resource Well Extractor, and Pipeline Pumps intact.

10. **Toxic Air Composting, Deacon Process Chlorine Gas & Conditional Chlorine Well Removal**
    - **Tier 6 (`Schematic_SF+_T6_2`):** Adds two `4.0 s` fermentation recipes in `FicsitFarming`'s **Composter** (`Toxic Air (Mycelia)`: `30/min Mycelia + 90 m³/min Air → 90 m³/min Toxic Air`; `Toxic Air (Biomass)`: `90/min Biomass + 90 m³/min Air → 90 m³/min Toxic Air`).
    - **Tier 8 (`Schematic_SF+_T8_0`):** Adds the **Deacon Process** (`Deacon Process - Chlorine Gas` in `Chemical Reactor`: `120 m³/min Hydrochloric Acid + 90 m³/min Air → 90 m³/min Chlorine Gas + 60 m³/min Water`) alongside SF+'s built-in `Electrolysis - Chlorine Gas`.
    - **Optional `SkyblockPlus` Cleanup (`hasMod: SkyblockPlus`):** Hides/removes Skyblock Plus's buildable **Chlorine Gas Wells** (`Impure/Normal/Pure`, keeping already-placed wells dismantlable) while leaving Skyblock Plus's **Toxic Air Source** enabled.

---

### Compatibility & Tested Stack (`SF+ 2026.3.489` & `2026.4.651+`)

- **Dual Compatibility (`modVersion`-guarded):**
  - Dependency bounds (`SatisfactoryPlus >=2026.3.489`, `KDataForge >=2026.4.582`, `KLib >=2026.3.512`) load directly alongside SMM's unmodified `SkyblockPlus 0.41.2` (`SF+ 2026.3.489`), applying `18` shared YAMLs + all C++20 hooks while cleanly skipping the `3` `>=2026.4.0` FaxIT Delivery YAMLs (`31_`, `50_`, `51_`) via `conditions.modVersion`.
  - When paired with `SatisfactoryPlus 2026.4.651+`, all `21` YAMLs apply automatically.
- **Tested Versions** *(newer Satisfactory updates can break older `SatisfactoryPlus` releases — check compatibility before updating)*:
  - **Satisfactory:** `CL 513885` – `CL 520140` (`1.2.6`, `GameVersion: >=513885`, UE `5.6.1-CSS`)
  - **SML:** `3.12.0` – `3.12.1` (`^3.12.0`)
  - **Satisfactory Plus (Option A — SMM Default):** `2026.3.489` (`KLib 2026.3.512`, `KDataForge 2026.4.582`, `KPrivateCodeLib 2026.3.514`, `KAPI 2026.3.506`, `KBFL 2026.4.661`, `KUI 2026.3.511`, `KPatchwork 2026.4.97`)
  - **Satisfactory Plus (Option B — `2026.4+`):** `2026.4.651` (`KLib 2026.4.651`, `KDataForge/KPrivateCodeLib/KAPI/KBFL/KUI 2026.4.650`)
  - **Shared Deps:** `FicsitFarming 2026.3.18`, `RefinedPower 2026.3.28`, `RefinedRDLib 2026.3.44`, `RefinedRDApi 2026.3.12`, `ModularUI 2026.3.8`, `AB_FluidExtras 1.0.13`
  - **Platform Expansion Program (`PEP_Mod`):** `1.1.4`
  - **Skyblock Plus (`SkyblockPlus`, optional):** `0.41.2`
- `PEPScienceHardDrives` **does not hard-require `SkyblockPlus` in its `.uplugin`**, so it loads cleanly both on standalone **PEP + SF+** and automatically enables its `SkyblockPlus` patches whenever **`SkyblockPlus`** is active.

---

### Save-File Notes

- Safe to add to existing saves (`DT_Tutorial_09` rewards replay cleanly once on load if already completed).
- Existing blueprints containing buildable resource nodes + miners/extractors are fixed automatically on stamp/load without needing to recreate `.sbp` files.
- Note that the custom Tier 2 (`Milestone_Aurovite_Impure_T2`) and Tier 8 (`Milestone_Kerr_NormalPure`) milestones and `Recipe_HarvestWater_HighOutput` are added by this mod via KDataForge; if removed later, unlock entries from removed DataForge packs follow normal KDataForge save behavior.
- Built with `debug: false` for clean `FactoryGame.log` output (`0 error(s), 0 warning(s)`).

---

### Credits & Attribution

- **Garlic Sauce** — Creator of *Skyblock Plus: SF+ x PEP* (`SkyblockPlus`), whose C++ integration and resource progression inspired this companion patch (published with permission).
- **maker_dude** — Creator of *Platform Expansion Program* (`PEP_Mod`).
- **Kyri123 / Kyrium** — Creator of *Satisfactory Plus*, *KDataForge*, *KLib*, and *KAPI*.
```

---

## `v1.0.0` Changelog

```markdown
### 1.0.0 — Initial Community Companion Release
- **Direct PEP Science Unlocks Across All 42 SF+ Hard Drive Sites:** Replaced every `Desc_HardDrive` requirement across all 7 SF+ MAM unlocks (`AlternateRecipes` Phase 0–5 padlocks at `40/40/80/80/120/120` + Sulfur Turbofuel at `20`) and all 35 SF+ Delivery Research contracts (`9` MatSci / `8` MfgSci / `11` ElecSci / `7` ChemSci at `20×` each, pinned in `KPCLDeliveryTaskSubsystem.mFixedItemCosts`) directly with tier-matched PEP Cooked Science.
- **MAM, Science Kiosk/Uploader & AWESOME Shop Cleanup:** Removed/hid PEP's 8 conflicting vanilla alternate-recipe MAM trees plus the unused `BPD_ResearchTree_HardDrive` MAM tab, disabled `Research_HardDrive_0` and `ResourceSink_Purchasable_HardDrive`, removed all 9 recipes for PEP's obsolete Science Kiosk & 4 Science Uploaders/Processors via KDataForge + C++20 hooks (preserving all 4 Science HUB milestones, all 14 Science-crafting recipes, and safe dismantling on existing saves), and updated `ResearchTree_AlternateRecipes` and Cooked Science descriptions.
- **Vegan Inhaler Restored:** Attached PEP's `SKBK_Recipie_BiomassInhaler` (`42× Raw Biomass → 3× Medicinal Inhaler`) to SF+'s Evolution MAM `Gas Mask Filter` node (`100× Fabric`).
- **Tier 2 Aurovite (Caterium) Starter HUB Milestone:** Added `Skyblock Aurovite Starter` (`Milestone_Aurovite_Impure_T2`) in HUB Tier 2 unlocking Impure Aurovite (Caterium) Ore nodes, the Constructor fragment recipe, Aurovite node scanning, and a non-repeating `20×` starter fragment reward via `BP_GiveToPlayersUnlock` (`bCanRepeat: false`), closing SF+'s Tier 2 Quickwire gap on fresh & existing saves (works with or without `SkyblockPlus`).
- **Skyblock Plus Kerr Crystal Bridge (`hasMod: SkyblockPlus`):** Replaced `DT_Tutorial_09`'s terrain deposit scanner unlock with `SFPKerrStarterMilestone` (Impure node, Fragment Constructor recipe, and non-repeating `20×` starter fragments — works retroactively on existing saves) and moved Normal/Pure Kerr Crystal nodes + scanning to a Tier 8 HUB milestone.
- **Algal Mass Build Menu GC Crash Fix (`hasMod: SkyblockPlus`):** Pre-populated `RuntimeAlgalData` on `SFPAlgal*Buildable` CDOs with a permanently GC-rooted `UFGResourceNodeData` asset so re-selecting Algal Mass nodes after UE5 GC no longer crashes.
- **Blueprint Designer Node & Extractor Fix:** Re-enabled 19 miners/extractors/modules in `BP_BlueprintSusbystem` paired with C++20 SML serialization & local node rebinding hooks, fixing invalid miners when stamping before clearing the Designer and fixing Algal Mass empty shells / `999 Nuclear Uranium Waste` / unplaceable extractors after dismantle.
- **Compact 1×1 Algal Mass, Dirt, Loam & Peat Nodes:** Compacted meshes, holograms, clearances, and aim targets ONLY for those 12 Skyblock Plus classes to fit inside 1×1 foundations.
- **Tiered Atmosphere Collector Water Progression & Surface-Water Extractor Removal:** Unlocks `Atmosphere Collector` + `Harvest Water (Low Output)` (`75 m³/min` @ `5 MW`) in Tier 2 (`Schematic_SF+_T2_6`), upgrades via `Harvest Water (High Output)` (`180 m³/min` @ `15 MW`) in Tier 4 (`Schematic_SF+_T4_3`), and removes unused surface-water extractors (`Mini Water Extractor`, `Water Extractor`, and any `AFGBuildableWaterPump`) from milestones, the Build Menu, and existing saves while keeping Algal Mass Extractor intact.
- **Toxic Air Composting & Deacon Process Chlorine Gas:** Adds Tier 6 (`Schematic_SF+_T6_2`) Composter recipes for Toxic Air (`Mycelia` & `Biomass` + `Air`) and a Tier 8 (`Schematic_SF+_T8_0`) Chemical Reactor `Deacon Process - Chlorine Gas` recipe alongside SF+'s built-in `Electrolysis - Chlorine Gas`, while conditionally removing Skyblock Plus's buildable Chlorine Gas Wells (`hasMod: SkyblockPlus`, leaving Toxic Air Sources intact).
- **Multi-Target Release Packaging:** Compiled C++20 SML + DataForge `.smod` across `Windows` (Steam + EGS), `WindowsServer`, and `LinuxServer` with `debug: false` in `DataForge/pack.yml`.
```

---

## Pre-Upload Checklist

1. *(Optional)* Update `"CreatedBy"` in [PEPScienceHardDrives.uplugin](PEPScienceHardDrives/PEPScienceHardDrives.uplugin) to your `ficsit.app` author name, then rebuild and re-verify:
   ```bash
   ./scripts/package_release.sh
   python3 scripts/build_and_verify.py
   ```
2. **Upload ONLY** `dist/PEPScienceHardDrives-1.0.0-ficsit-multi-target.smod` to `ficsit.app` (contains `Windows/`, `WindowsServer/`, and `LinuxServer/` targets with 100% original C++20 binaries and KDataForge YAML).
3. **If testing locally before/outside SMM**, delete any previous `FactoryGame/Mods/PEPScienceHardDrives/` directory first before extracting `dist/PEPScienceHardDrives-1.0.0.smod`.
4. **NEVER upload** `dist/LOCAL_ONLY_Skyblock_Plus_0.41.2_SFP2026.4_compat.smod` — that archive is strictly for personal local testing and contains third-party binaries/assets.
