#!/usr/bin/env python3
"""Validate PEPScienceHardDrives manifest/DataForge files and audit packaged .smod archives."""

from __future__ import annotations

import argparse
import ctypes
import hashlib
import json
import re
import struct
import sys
import zipfile
from pathlib import Path
from typing import Any

import yaml

ROOT = Path(__file__).resolve().parent.parent
ADDON_DIR = ROOT / "PEPScienceHardDrives"
DIST_DIR = ROOT / "dist"

PEP_SMOD = ROOT / "Platform_Expansion_Program-1.1.4.smod"
SFP_ZIP = ROOT / "SatisfactoryPlus-Windows.2026.4.651.zip"
SB_SMOD = ROOT / "Skyblock_Plus__SF+_x_PEP-Windows-0.41.2.smod"

ADDON_SMOD_OUT = DIST_DIR / "PEPScienceHardDrives-1.0.0.smod"
MULTI_TARGET_SMOD_OUT = DIST_DIR / "PEPScienceHardDrives-1.0.0-ficsit-multi-target.smod"
MULTI_TARGETS = ("Windows", "WindowsServer", "LinuxServer")
COMPAT_SMOD_OUT = DIST_DIR / "LOCAL_ONLY_Skyblock_Plus_0.41.2_SFP2026.4_compat.smod"

EXPECTED_PACK_REF = "PEPScienceHardDrives"
EXPECTED_BLACKLIST_REMOVALS = [
    "/KLib/Assets/Buildings/ModularExtractor/Build_ModularMiner_01.Build_ModularMiner_01_C",
    "/KLib/Assets/Buildings/ModularExtractor/Modules/Crusher/Build_Module_Crusher.Build_Module_Crusher_C",
    "/KLib/Assets/Buildings/ModularExtractor/Modules/Batta/Build_Module_Energy_Tier1.Build_Module_Energy_Tier1_C",
    "/KLib/Assets/Buildings/ModularExtractor/Modules/Batta/Build_Module_Energy_Tier2.Build_Module_Energy_Tier2_C",
    "/KLib/Assets/Buildings/ModularExtractor/Modules/Fluid/Build_Module_Fluid.Build_Module_Fluid_C",
    "/KLib/Assets/Buildings/ModularExtractor/Modules/MiningHead/BP_MiningHead.BP_MiningHead_C",
    "/KLib/Assets/Buildings/ModularExtractor/Modules/MiningHead/Build_MiningHead_Mk1.Build_MiningHead_Mk1_C",
    "/KLib/Assets/Buildings/ModularExtractor/Modules/MiningHead/Build_MiningHead_Mk2.Build_MiningHead_Mk2_C",
    "/KLib/Assets/Buildings/ModularExtractor/Modules/MiningHead/Build_MiningHead_Mk3.Build_MiningHead_Mk3_C",
    "/KLib/Assets/Buildings/ModularExtractor/Modules/Smelter/Build_SmelterModule.Build_SmelterModule_C",
    "/KLib/Assets/Buildings/BioWaterExtractor/Build_BioWaterExtractor_SF+.Build_BioWaterExtractor_SF+_C",
    "/KLib/Assets/Buildings/AirCollector/Build_AirCollector.Build_AirCollector_C",
    "/Game/FactoryGame/Buildable/Factory/MinerMK1/Build_MinerMk1.Build_MinerMk1_C",
    "/Game/FactoryGame/Buildable/Factory/MinerMk2/Build_MinerMk2.Build_MinerMk2_C",
    "/Game/FactoryGame/Buildable/Factory/MinerMk3/Build_MinerMk3.Build_MinerMk3_C",
    "/Game/FactoryGame/Buildable/Factory/OilPump/Build_OilPump.Build_OilPump_C",
    "/Game/FactoryGame/Buildable/Factory/WaterPump/Build_WaterPump.Build_WaterPump_C",
    "/Game/FactoryGame/Buildable/Factory/FrackingSmasher/Build_FrackingSmasher.Build_FrackingSmasher_C",
    "/Game/FactoryGame/Buildable/Factory/FrackingExtractor/Build_FrackingExtractor.Build_FrackingExtractor_C",
]

STALE_ENTRY_NAMES = (
    "21_hard_drive_mam_text.cdo.yml",
    "30_hard_drive_synthesis.recipe.yml",
    "40_hard_drive_unlocks.schematic.yml",
    "52_compact_skyblock_nodes.cdo.yml",
    "52_compact_skyblock_nodes.class.yml",
    "53_compact_skyblock_nodes_bind.cdo.yml",
)

OODLE_SO_PATH = Path(
    "/mnt/Workspace/UnrealEngineCSS/Engine/Source/Runtime/OodleDataCompression/Sdks/2.9.13/lib/Linux/liboo2corelinux64.so.9"
)

MAT_SCI_COOKED = "/PEP_Mod/Science/Items/MaterialsScience/Cooked/SKBK_ItemDesc_MatSci_Cooked.SKBK_ItemDesc_MatSci_Cooked_C"
MFG_SCI_COOKED = "/PEP_Mod/Science/Items/ManufacturingScience/Cooked/SKBK_ItemDesc_MfgSci_Cooked.SKBK_ItemDesc_MfgSci_Cooked_C"
ELEC_SCI_COOKED = "/PEP_Mod/Science/Items/ElectricalScience/Cooked/SKBK_ItemDesc_ElecSci_Cooked.SKBK_ItemDesc_ElecSci_Cooked_C"
CHEM_SCI_COOKED = "/PEP_Mod/Science/Items/ChemicalScience/Cooked/SKBK_ItemDesc_ChemSci_Cooked.SKBK_ItemDesc_ChemSci_Cooked_C"

EXPECTED_MAM_HARD_DRIVE_REPLACEMENTS: dict[str, tuple[str, str, int]] = {
    "/SatisfactoryPlus/Content/SchematicManager/MAM/Schematics/AlternateRecipes/Schematic_AlternateRecipe_Tree_3_0.Schematic_AlternateRecipe_Tree_3_0_C": (
        "mCost[0]",
        MAT_SCI_COOKED,
        40,
    ),
    "/SatisfactoryPlus/Content/SchematicManager/MAM/Schematics/AlternateRecipes/Schematic_AlternateRecipe_Tree_3_3.Schematic_AlternateRecipe_Tree_3_3_C": (
        "mCost[0]",
        MAT_SCI_COOKED,
        40,
    ),
    "/SatisfactoryPlus/Content/SchematicManager/MAM/Schematics/AlternateRecipes/Schematic_AlternateRecipe_Tree_3_6.Schematic_AlternateRecipe_Tree_3_6_C": (
        "mCost[0]",
        MFG_SCI_COOKED,
        80,
    ),
    "/SatisfactoryPlus/Content/SchematicManager/MAM/Schematics/Sulfur/U6/Schematic_Trees_Sulfur_5_5.Schematic_Trees_Sulfur_5_5_C": (
        "mCost[2]",
        MFG_SCI_COOKED,
        20,
    ),
    "/SatisfactoryPlus/Content/SchematicManager/MAM/Schematics/AlternateRecipes/Schematic_AlternateRecipe_Tree_3_9.Schematic_AlternateRecipe_Tree_3_9_C": (
        "mCost[0]",
        ELEC_SCI_COOKED,
        80,
    ),
    "/SatisfactoryPlus/Content/SchematicManager/MAM/Schematics/AlternateRecipes/Schematic_AlternateRecipe_Tree_3_12.Schematic_AlternateRecipe_Tree_3_12_C": (
        "mCost[0]",
        CHEM_SCI_COOKED,
        120,
    ),
    "/SatisfactoryPlus/Content/SchematicManager/MAM/Schematics/AlternateRecipes/Schematic_AlternateRecipe_Tree_3_15.Schematic_AlternateRecipe_Tree_3_15_C": (
        "mCost[0]",
        CHEM_SCI_COOKED,
        120,
    ),
}

EXPECTED_DELIVERY_HARD_DRIVE_REPLACEMENTS: dict[str, str] = {
    "/SatisfactoryPlus/Content/Delivery/T02_BronzeSolar/DT_T02_Research_01.DT_T02_Research_01": MAT_SCI_COOKED,
    "/SatisfactoryPlus/Content/Delivery/T02_BronzeSolar/DT_T02_Research_02.DT_T02_Research_02": MAT_SCI_COOKED,
    "/SatisfactoryPlus/Content/Delivery/T03_SteelFoundry/DT_T03_Research_01.DT_T03_Research_01": MAT_SCI_COOKED,
    "/SatisfactoryPlus/Content/Delivery/T03_SteelFoundry/DT_T03_Research_02.DT_T03_Research_02": MAT_SCI_COOKED,
    "/SatisfactoryPlus/Content/Delivery/T03_SteelFoundry/DT_T03_Research_03.DT_T03_Research_03": MAT_SCI_COOKED,
    "/SatisfactoryPlus/Content/Delivery/T03_SteelFoundry/DT_T03_Research_04.DT_T03_Research_04": MAT_SCI_COOKED,
    "/SatisfactoryPlus/Content/Delivery/T03_SteelFoundry/DT_T03_Research_05.DT_T03_Research_05": MAT_SCI_COOKED,
    "/SatisfactoryPlus/Content/Delivery/T03_SteelFoundry/DT_T03_Research_06.DT_T03_Research_06": MAT_SCI_COOKED,
    "/SatisfactoryPlus/Content/Delivery/T03_SteelFoundry/DT_T03_Research_07.DT_T03_Research_07": MAT_SCI_COOKED,
    "/SatisfactoryPlus/Content/Delivery/T05_OilRefinery/DT_T05_Research_01.DT_T05_Research_01": MFG_SCI_COOKED,
    "/SatisfactoryPlus/Content/Delivery/T05_OilRefinery/DT_T05_Research_02.DT_T05_Research_02": MFG_SCI_COOKED,
    "/SatisfactoryPlus/Content/Delivery/T05_OilRefinery/DT_T05_Research_03.DT_T05_Research_03": MFG_SCI_COOKED,
    "/SatisfactoryPlus/Content/Delivery/T05_OilRefinery/DT_T05_Research_04.DT_T05_Research_04": MFG_SCI_COOKED,
    "/SatisfactoryPlus/Content/Delivery/T05_OilRefinery/DT_T05_Research_05.DT_T05_Research_05": MFG_SCI_COOKED,
    "/SatisfactoryPlus/Content/Delivery/T05_OilRefinery/DT_T05_Research_06.DT_T05_Research_06": MFG_SCI_COOKED,
    "/SatisfactoryPlus/Content/Delivery/T05_OilRefinery/DT_T05_Research_07.DT_T05_Research_07": MFG_SCI_COOKED,
    "/SatisfactoryPlus/Content/Delivery/T05_OilRefinery/DT_T05_Research_08.DT_T05_Research_08": MFG_SCI_COOKED,
    "/SatisfactoryPlus/Content/Delivery/T06_MagneticEngineering/DT_T06_Research_01.DT_T06_Research_01": ELEC_SCI_COOKED,
    "/SatisfactoryPlus/Content/Delivery/T06_MagneticEngineering/DT_T06_Research_02.DT_T06_Research_02": ELEC_SCI_COOKED,
    "/SatisfactoryPlus/Content/Delivery/T06_MagneticEngineering/DT_T06_Research_03.DT_T06_Research_03": ELEC_SCI_COOKED,
    "/SatisfactoryPlus/Content/Delivery/T06_MagneticEngineering/DT_T06_Research_04.DT_T06_Research_04": ELEC_SCI_COOKED,
    "/SatisfactoryPlus/Content/Delivery/T06_MagneticEngineering/DT_T06_Research_05.DT_T06_Research_05": ELEC_SCI_COOKED,
    "/SatisfactoryPlus/Content/Delivery/T07_AluminumCooling/DT_T07_Research_01.DT_T07_Research_01": ELEC_SCI_COOKED,
    "/SatisfactoryPlus/Content/Delivery/T07_AluminumCooling/DT_T07_Research_02.DT_T07_Research_02": ELEC_SCI_COOKED,
    "/SatisfactoryPlus/Content/Delivery/T07_AluminumCooling/DT_T07_Research_03.DT_T07_Research_03": ELEC_SCI_COOKED,
    "/SatisfactoryPlus/Content/Delivery/T07_AluminumCooling/DT_T07_Research_04.DT_T07_Research_04": ELEC_SCI_COOKED,
    "/SatisfactoryPlus/Content/Delivery/T07_AluminumCooling/DT_T07_Research_05.DT_T07_Research_05": ELEC_SCI_COOKED,
    "/SatisfactoryPlus/Content/Delivery/T07_AluminumCooling/DT_T07_Research_06.DT_T07_Research_06": ELEC_SCI_COOKED,
    "/SatisfactoryPlus/Content/Delivery/T08_NuclearPower/DT_T08_Research_01.DT_T08_Research_01": CHEM_SCI_COOKED,
    "/SatisfactoryPlus/Content/Delivery/T08_NuclearPower/DT_T08_Research_02.DT_T08_Research_02": CHEM_SCI_COOKED,
    "/SatisfactoryPlus/Content/Delivery/T09_QuantumProduction/DT_T09_Research_01.DT_T09_Research_01": CHEM_SCI_COOKED,
    "/SatisfactoryPlus/Content/Delivery/T09_QuantumProduction/DT_T09_Research_02.DT_T09_Research_02": CHEM_SCI_COOKED,
    "/SatisfactoryPlus/Content/Delivery/T09_QuantumProduction/DT_T09_Research_03.DT_T09_Research_03": CHEM_SCI_COOKED,
    "/SatisfactoryPlus/Content/Delivery/T09_QuantumProduction/DT_T09_Research_04.DT_T09_Research_04": CHEM_SCI_COOKED,
    "/SatisfactoryPlus/Content/Delivery/T10_ProjectAssembly/DT_T10_Research_01.DT_T10_Research_01": CHEM_SCI_COOKED,
}

CLASS_REF_RE = re.compile(r"/(?:PEP_Mod|SatisfactoryPlus|KLib|KAPI|AB_FluidExtras|Game|Script|KDataForge|FicsitFarming)/[^\s\"'\''`,}\])]+")

VERIFIED_FF_REFS: set[str] = {
    "/FicsitFarming/Buildings/Composter/Build_FF_Composter",
    "/FicsitFarming/Resources/RC_FF_Compost",
}
EXTRA_VERIFIED_GAME_REFS = {
    "/Game/FactoryGame/Resource/RawResources/FrackingNode/SM_FrackingNode_Mid_01.SM_FrackingNode_Mid_01",
    "/Game/FactoryGame/-Shared/Blueprint/BP_BlueprintSusbystem.BP_BlueprintSusbystem_C",
    "/Game/FactoryGame/Resource/ItemCategories/Cat_AdvancedRefinement.Cat_AdvancedRefinement_C",
    "/Game/FactoryGame/Buildable/Factory/MinerMK1/Build_MinerMk1.Build_MinerMk1_C",
    "/Game/FactoryGame/Buildable/Factory/MinerMk2/Build_MinerMk2.Build_MinerMk2_C",
    "/Game/FactoryGame/Buildable/Factory/MinerMk3/Build_MinerMk3.Build_MinerMk3_C",
    "/Game/FactoryGame/Buildable/Factory/OilPump/Build_OilPump.Build_OilPump_C",
    "/Game/FactoryGame/Buildable/Factory/WaterPump/Build_WaterPump.Build_WaterPump_C",
    "/Game/FactoryGame/Buildable/Factory/FrackingSmasher/Build_FrackingSmasher.Build_FrackingSmasher_C",
    "/Game/FactoryGame/Buildable/Factory/FrackingExtractor/Build_FrackingExtractor.Build_FrackingExtractor_C",
}
EXTRA_VERIFIED_SCRIPT_REFS = {
    "/Script/FactoryGame.FGResearchTree",
    "/Script/FactoryGame.FGResourceNodeData",
}


def read_utoc_paths(data: bytes, mount_prefix: str) -> set[str]:
    """Parse UE5 IoStore .utoc DirectoryIndex and return mounted virtual asset paths."""
    mp_pos = data.find(b"../../../FactoryGame/")
    if mp_pos < 0:
        raise ValueError("DirectoryIndex mount point not found in .utoc")
    pos = mp_pos - 4

    def read_fstr(buf: bytes, offset: int) -> tuple[str, int]:
        ln = struct.unpack_from("<i", buf, offset)[0]
        offset += 4
        if ln == 0:
            return "", offset
        if ln > 0:
            return buf[offset : offset + ln - 1].decode("utf-8", "replace"), offset + ln
        ln = -ln
        return buf[offset : offset + ln * 2 - 2].decode("utf-16le", "replace"), offset + ln * 2

    mount, pos = read_fstr(data, pos)
    dir_cnt = struct.unpack_from("<I", data, pos)[0]
    pos += 4
    dirs = [struct.unpack_from("<IIII", data, pos + i * 16) for i in range(dir_cnt)]
    pos += dir_cnt * 16

    file_cnt = struct.unpack_from("<I", data, pos)[0]
    pos += 4
    files = [struct.unpack_from("<III", data, pos + i * 12) for i in range(file_cnt)]
    pos += file_cnt * 12

    str_cnt = struct.unpack_from("<I", data, pos)[0]
    pos += 4
    strs: list[str] = []
    for _ in range(str_cnt):
        s, pos = read_fstr(data, pos)
        strs.append(s)

    assets: set[str] = set()
    none_idx = 0xFFFFFFFF

    def walk(didx: int, prefix: str) -> None:
        name_i, first_child, _, first_file = dirs[didx]
        cur = prefix if name_i == none_idx else f"{prefix}{strs[name_i]}/"
        fidx = first_file
        while fidx != none_idx:
            fn_i, next_f, _ = files[fidx]
            full = f"{mount}{cur}{strs[fn_i]}"
            if full.startswith("../../../FactoryGame/"):
                rel = full[len("../../../FactoryGame/") :]
                # Strip Mods/<Plugin>/Content/ or Mods/GameFeatures/<Plugin>/Content/
                if "/Content/" in rel:
                    asset_rel = rel.split("/Content/", 1)[1]
                    if asset_rel.endswith(".uasset") or asset_rel.endswith(".umap"):
                        stem = asset_rel.rsplit(".", 1)[0]
                        assets.add(f"{mount_prefix}{stem}")
            fidx = next_f
        cidx = first_child
        while cidx != none_idx:
            walk(cidx, cur)
            cidx = dirs[cidx][2]

    walk(0, "")
    return assets


def collect_known_references() -> tuple[set[str], set[str], set[str], set[str], set[str]]:
    """Collect verified asset package paths from PEP, SF+, and Skyblock Plus archives."""
    with zipfile.ZipFile(PEP_SMOD) as zpep:
        pep_assets = read_utoc_paths(
            zpep.read("LinuxServer/Content/Paks/LinuxServer/PEP_ModFactoryGame-LinuxServer.utoc"),
            "/PEP_Mod/",
        )

    sfp_assets: set[str] = set()
    game_refs: set[str] = set()
    script_refs: set[str] = set()
    sb_gen_refs: set[str] = set()

    with zipfile.ZipFile(SFP_ZIP) as zsfp:
        for name in zsfp.namelist():
            if name.endswith(".utoc"):
                if "SatisfactoryPlus/" in name:
                    prefix = "/SatisfactoryPlus/"
                elif "/KLib/" in name:
                    prefix = "/KLib/"
                elif "/KAPI/" in name:
                    prefix = "/KAPI/"
                elif "/KPrivateCodeLib/" in name:
                    prefix = "/KPrivateCodeLib/"
                elif "/KDataForge/" in name:
                    prefix = "/KDataForge/"
                else:
                    continue
                sfp_assets.update(read_utoc_paths(zsfp.read(name), prefix))
            elif name.endswith(".yml"):
                txt = zsfp.read(name).decode("utf-8", "replace")
                for ref in CLASS_REF_RE.findall(txt):
                    pkg = ref.split(".", 1)[0]
                    if ref.startswith("/Game/"):
                        game_refs.add(ref)
                        game_refs.add(pkg)
                    elif ref.startswith("/Script/"):
                        script_refs.add(ref)
                    elif ref.startswith("/AB_FluidExtras/"):
                        sfp_assets.add(pkg)

    sb_gen_map = {
        "asset": ("GenAssets", "assets"),
        "item": ("Gen", "items"),
        "building": ("Gen", "buildings"),
        "recipe": ("Gen", "recipes"),
        "schematic": ("Gen", "schematics"),
    }
    with zipfile.ZipFile(SB_SMOD) as zsb:
        sb_pack = yaml.safe_load(zsb.read("DataForge/pack.yml").decode("utf-8", "replace"))
        sb_ref = sb_pack["ref"]
        for name in zsb.namelist():
            if name.endswith(".yml"):
                txt = zsb.read(name).decode("utf-8", "replace")
                for ref in CLASS_REF_RE.findall(txt):
                    pkg = ref.split(".", 1)[0]
                    if ref.startswith("/Game/"):
                        game_refs.add(ref)
                        game_refs.add(pkg)
                    elif ref.startswith("/Script/"):
                        script_refs.add(ref)
                parsed = yaml.safe_load(txt)
                if isinstance(parsed, dict) and parsed.get("type") in sb_gen_map:
                    ns, seq_key = sb_gen_map[parsed["type"]]
                    for entry in parsed.get(seq_key, []) or []:
                        if isinstance(entry, dict) and "id" in entry:
                            sb_gen_refs.add(f"/KDataForge/{ns}/{sb_ref}.Gen_{sb_ref}_{entry['id']}")

    return pep_assets, sfp_assets, game_refs, script_refs, sb_gen_refs


def validate_uplugin() -> None:
    """Validate PEPScienceHardDrives.uplugin JSON, runtime module, and SemVersion bounds."""
    uplugin_path = ADDON_DIR / "PEPScienceHardDrives.uplugin"
    data = json.loads(uplugin_path.read_text(encoding="utf-8"))
    assert data["VersionName"] == "1.0.0"
    assert data["SemVersion"] == "1.0.0"
    assert re.fullmatch(r"\d+\.\d+\.\d+", data["SemVersion"]), (
        f"SemVersion must match Major.Minor.Patch, got {data['SemVersion']!r}"
    )
    assert data["CanContainContent"] is True
    assert data["GameFeatures"] is False
    assert data["AcceptsAnyRemoteVersion"] is False
    assert data["GameVersion"].startswith(">="), (
        f"GameVersion must use >= range, got {data['GameVersion']!r}"
    )

    modules = {m["Name"]: m for m in data.get("Modules", [])}
    assert "PEPScienceHardDrives" in modules, "Missing C++ runtime module PEPScienceHardDrives in .uplugin"
    assert modules["PEPScienceHardDrives"]["Type"] == "Runtime"
    assert modules["PEPScienceHardDrives"]["LoadingPhase"] == "Default"

    plugins = {p["Name"]: p for p in data["Plugins"]}
    for required in ("SML", "PEP_Mod", "SatisfactoryPlus", "KDataForge", "KLib"):
        assert required in plugins, f"Missing plugin dependency {required}"
        sv = plugins[required]["SemVersion"]
        assert sv.startswith(">=") or sv.startswith("^"), (
            f"Plugin {required} must use >= or ^ range, got {sv!r}"
        )
    assert "SkyblockPlus" not in plugins, "Addon should not hard-require SkyblockPlus in .uplugin"
    assert plugins["SatisfactoryPlus"]["SemVersion"] == ">=2026.3.489"
    assert plugins["KDataForge"]["SemVersion"] == ">=2026.4.582"
    assert plugins["KLib"]["SemVersion"] == ">=2026.3.512"
    print(f"[OK] Validated {uplugin_path.name} ({len(modules)} module, {len(plugins)} plugin dependencies)")


def validate_yaml_and_refs(
    pep_assets: set[str],
    sfp_assets: set[str],
    game_refs: set[str],
    script_refs: set[str],
    sb_gen_refs: set[str],
) -> None:
    """Validate all DataForge YAML syntax, schemas, slot limits, and asset references."""
    df_dir = ADDON_DIR / "DataForge"
    yml_files = sorted(df_dir.glob("*.yml"))
    assert len(yml_files) == 21, f"Expected 21 .yml files in DataForge/, got {len(yml_files)}"

    generated_ids: set[str] = set()
    generated_asset_ids: set[str] = set()
    docs: dict[str, tuple[str, dict[str, Any]]] = {}

    for path in yml_files:
        raw = path.read_text(encoding="utf-8")
        parsed = yaml.safe_load(raw)
        assert isinstance(parsed, dict), f"{path.name}: root must be a YAML map"
        docs[path.name] = (raw, parsed)

    # Check pack.yml
    pack_doc = docs["pack.yml"][1]
    assert pack_doc["ref"] == EXPECTED_PACK_REF
    assert pack_doc["enabled"] is True
    assert pack_doc["debug"] is False, "Release builds must set debug: false in DataForge/pack.yml"
    assert pack_doc["priority"] == -1000, "priority must be -1000 so addon runs last"
    assert set(pack_doc["conditions"]["hasMod"]) == {"PEP_Mod", "SatisfactoryPlus", "KDataForge", "KLib"}

    # First pass: collect generated recipe, schematic & class IDs from our pack
    for fname, (_, doc) in docs.items():
        if fname == "pack.yml":
            continue
        expected_type = fname.split(".")[-2]
        assert doc.get("type") == expected_type, f"{fname}: expected type={expected_type}, got {doc.get('type')}"
        if expected_type == "recipe":
            for r in doc.get("recipes", []):
                if "id" in r:
                    generated_ids.add(f"/KDataForge/Gen/{EXPECTED_PACK_REF}.Gen_{EXPECTED_PACK_REF}_{r['id']}")
        elif expected_type == "schematic":
            for s in doc.get("schematics", []):
                if "id" in s:
                    generated_ids.add(f"/KDataForge/Gen/{EXPECTED_PACK_REF}.Gen_{EXPECTED_PACK_REF}_{s['id']}")
        elif expected_type == "class":
            for c in doc.get("classes", []):
                if "id" in c:
                    generated_ids.add(f"/KDataForge/Gen/{EXPECTED_PACK_REF}.Gen_{EXPECTED_PACK_REF}_{c['id']}")
        elif expected_type == "dataasset":
            for a in doc.get("assets", []):
                if "id" in a:
                    generated_asset_ids.add(
                        f"/KDataForge/GenAssets/{EXPECTED_PACK_REF}.Gen_{EXPECTED_PACK_REF}_{a['id']}"
                    )

    # Validate MAM research tree removal & hiding (8 PEP vanilla alt trees + BPD_ResearchTree_HardDrive)
    remove_trees_doc = docs["10_remove_pep_vanilla_alt_trees.research.yml"][1]
    assert remove_trees_doc["type"] == "research"
    expected_removed_trees = [
        "/PEP_Mod/CollectableReplacements/HardDriveResearch/SKBK_BPD_ResearchTree_Alt_Circuits.SKBK_BPD_ResearchTree_Alt_Circuits_C",
        "/PEP_Mod/CollectableReplacements/HardDriveResearch/SKBK_BPD_ResearchTree_Alt_Ingots.SKBK_BPD_ResearchTree_Alt_Ingots_C",
        "/PEP_Mod/CollectableReplacements/HardDriveResearch/SKBK_BPD_ResearchTree_Alt_Intermediates.SKBK_BPD_ResearchTree_Alt_Intermediates_C",
        "/PEP_Mod/CollectableReplacements/HardDriveResearch/SKBK_BPD_ResearchTree_Alt_Motors.SKBK_BPD_ResearchTree_Alt_Motors_C",
        "/PEP_Mod/CollectableReplacements/HardDriveResearch/SKBK_BPD_ResearchTree_Alt_OilBased.SKBK_BPD_ResearchTree_Alt_OilBased_C",
        "/PEP_Mod/CollectableReplacements/HardDriveResearch/SKBK_BPD_ResearchTree_Alt_Project_Assembly.SKBK_BPD_ResearchTree_Alt_Project_Assembly_C",
        "/PEP_Mod/CollectableReplacements/HardDriveResearch/SKBK_BPD_ResearchTree_Alt_Radioactive.SKBK_BPD_ResearchTree_Alt_Radioactive_C",
        "/PEP_Mod/CollectableReplacements/HardDriveResearch/SKBK_BPD_ResearchTree_Alt_Rocks.SKBK_BPD_ResearchTree_Alt_Rocks_C",
        "/Game/FactoryGame/Schematics/Research/BPD_ResearchTree_HardDrive.BPD_ResearchTree_HardDrive_C",
    ]
    assert remove_trees_doc["remove"] == expected_removed_trees, (
        f"Unexpected removed MAM trees: {remove_trees_doc['remove']}"
    )

    hide_trees_doc = docs["11_hide_pep_vanilla_alt_trees.cdo.yml"][1]
    hide_patches = hide_trees_doc["patches"]
    assert len(hide_patches) == 2
    assert hide_patches[0]["target"] == expected_removed_trees[:8]
    hd_hide_patch = hide_patches[1]
    assert hd_hide_patch["target"] == "/Game/FactoryGame/Schematics/Research/BPD_ResearchTree_HardDrive.BPD_ResearchTree_HardDrive_C"
    hd_hide_props = {p["path"]: p["value"] for p in hd_hide_patch["properties"]}
    assert hd_hide_props["mDisplayName"] == ""
    assert hd_hide_props["mNodes"] == []
    for dep_key in ("mUnlockDependencies", "mVisibilityDependencies"):
        deps = hd_hide_props[dep_key]
        assert len(deps) == 1
        assert deps[0]["class"] == "/Game/FactoryGame/AvailabilityDependencies/BP_ItemPickedUpDependency.BP_ItemPickedUpDependency_C"
        dep_props = {p["path"]: p["value"] for p in deps[0]["properties"]}
        assert dep_props["mItems"] == {"/Game/FactoryGame/Resource/FilteringRules/Desc_None.Desc_None_C": 45245}
        assert dep_props["mRequireAllItemsToBePickedUp"] is False
    print("[OK] Verified removal & hiding of PEP's 8 vanilla alt trees + BPD_ResearchTree_HardDrive")

    # Validate Hard Drive UI cleanup (ResearchTree_AlternateRecipes text + AWESOME Shop & Research_HardDrive_0 disabled + Cooked Science descriptions)
    ui_cleanup_doc = docs["21_hard_drive_ui_cleanup.cdo.yml"][1]
    assert {"PEP_Mod", "SatisfactoryPlus", "KDataForge", "KLib"} <= set(ui_cleanup_doc["conditions"]["hasMod"])
    ui_patches = {p["target"]: p["properties"] for p in ui_cleanup_doc["patches"]}
    alt_tree_target = "/SatisfactoryPlus/Content/SchematicManager/MAM/NewTrees/ResearchTree_AlternateRecipes.ResearchTree_AlternateRecipes_C"
    rs_hd_target = "/Game/FactoryGame/Schematics/ResourceSink/Parts/ResourceSink_Purchasable_HardDrive.ResourceSink_Purchasable_HardDrive_C"
    mam_hd_target = "/Game/FactoryGame/Schematics/Research/HardDrive_RS/Research_HardDrive_0.Research_HardDrive_0_C"
    cooked_sci_targets = {MAT_SCI_COOKED, MFG_SCI_COOKED, ELEC_SCI_COOKED, CHEM_SCI_COOKED}
    assert set(ui_patches) == {alt_tree_target, rs_hd_target, mam_hd_target} | cooked_sci_targets
    alt_tree_props = {p["path"]: p["value"] for p in ui_patches[alt_tree_target]}
    assert "PEP Science" in alt_tree_props["mPreUnlockDescription"]
    assert "Hard Drives" not in alt_tree_props["mPreUnlockDescription"]
    assert "PEP Science" in alt_tree_props["mPostUnlockDescription"]
    assert "Hard Drives" not in alt_tree_props["mPostUnlockDescription"]
    rs_props = {p["path"]: p for p in ui_patches[rs_hd_target]}
    assert rs_props["mCost"]["value"] == []
    assert rs_props["mDisplayName"]["value"] == ""
    assert rs_props["mDescription"]["value"] == ""
    assert rs_props["mType"]["value"] == "EST_Cheat"
    assert rs_props["mUnlocks"]["op"] == "clear"
    mam_hd_props = {p["path"]: p["value"] for p in ui_patches[mam_hd_target]}
    assert mam_hd_props["mCost"] == []
    assert mam_hd_props["mDisplayName"] == ""
    assert mam_hd_props["mDescription"] == ""
    assert mam_hd_props["mType"] == "EST_Cheat"
    for sci_target in cooked_sci_targets:
        sci_props = {p["path"]: p["value"] for p in ui_patches[sci_target]}
        desc = sci_props["mDescription"]
        assert "ready to be processed" not in desc.lower()
        assert "M.A.M." in desc and "Delivery" in desc
    print("[OK] Verified Alternate Recipes MAM text, AWESOME Shop/Research_HardDrive_0 cleanup & Cooked Science descriptions")

    # Validate removal of PEP's obsolete Science Kiosk & 4 Science Uploaders/Processors
    kiosk_rm_doc = docs["22_remove_pep_science_kiosk_and_uploaders.recipe.yml"][1]
    assert kiosk_rm_doc["type"] == "recipe"
    assert {"PEP_Mod", "SatisfactoryPlus", "KDataForge", "KLib"} <= set(kiosk_rm_doc["conditions"]["hasMod"])
    expected_removed_kiosk_recipes = [
        "/PEP_Mod/Science/Buildings/ScienceKiosk/SKBK_BuildRecipe_ScienceKiosk.SKBK_BuildRecipe_ScienceKiosk_C",
        "/PEP_Mod/Science/Buildings/MatSciProcessor/SKBK_BuildRecipe_MatSciProcessor.SKBK_BuildRecipe_MatSciProcessor_C",
        "/PEP_Mod/Science/Buildings/MfgSciProcessor/SKBK_BuildRecipe_MfgSciProcessor.SKBK_BuildRecipe_MfgSciProcessor_C",
        "/PEP_Mod/Science/Buildings/ElecSciProcessor/SKBK_BuildRecipe_ElecSciProcessor.SKBK_BuildRecipe_ElecSciProcessor_C",
        "/PEP_Mod/Science/Buildings/ChemSciProcessor/SKBK_BuildRecipe_ChemSciProcessor.SKBK_BuildRecipe_ChemSciProcessor_C",
        "/PEP_Mod/Science/Items/MaterialsScience/SKBK_ProcessRecipe_MatSci.SKBK_ProcessRecipe_MatSci_C",
        "/PEP_Mod/Science/Items/ManufacturingScience/SKBK_ProcessRecipe_MfgSci.SKBK_ProcessRecipe_MfgSci_C",
        "/PEP_Mod/Science/Items/ElectricalScience/SKBK_ProcessRecipe_ElecSci.SKBK_ProcessRecipe_ElecSci_C",
        "/PEP_Mod/Science/Items/ChemicalScience/SKBK_ProcessRecipe_ChemSci.SKBK_ProcessRecipe_ChemSci_C",
    ]
    assert kiosk_rm_doc["remove"] == expected_removed_kiosk_recipes, (
        f"Unexpected removed PEP Science Kiosk/Uploader recipes: {kiosk_rm_doc['remove']}"
    )
    print(f"[OK] Verified removal of PEP's Science Kiosk & 4 Science Uploaders/Processors ({len(expected_removed_kiosk_recipes)} recipes)")

    # Validate direct PEP Cooked Science replacement on all 7 SF+ MAM Hard Drive nodes
    mam_doc = docs["30_replace_mam_hard_drives.cdo.yml"][1]
    assert {"PEP_Mod", "SatisfactoryPlus", "KDataForge", "KLib"} <= set(mam_doc["conditions"]["hasMod"])
    observed_mam: dict[str, tuple[str, str, int]] = {}
    for patch in mam_doc["patches"]:
        targets = patch["target"] if isinstance(patch["target"], list) else [patch["target"]]
        props = {p["path"]: p["value"] for p in patch["properties"]}
        item_paths = [k for k in props if k.endswith(".ItemClass")]
        amt_paths = [k for k in props if k.endswith(".Amount")]
        assert len(item_paths) == 1 and len(amt_paths) == 1
        idx_prefix = item_paths[0].rsplit(".", 1)[0]
        assert amt_paths[0] == f"{idx_prefix}.Amount"
        for t in targets:
            assert t not in observed_mam, f"Duplicate MAM target {t}"
            observed_mam[t] = (idx_prefix, props[item_paths[0]], props[amt_paths[0]])
    assert observed_mam == EXPECTED_MAM_HARD_DRIVE_REPLACEMENTS, (
        f"MAM Hard Drive replacements mismatch: {observed_mam}"
    )
    print(f"[OK] Verified all {len(observed_mam)} SF+ MAM Hard Drive node replacements (40/40/80/20/80/120/120 Cooked Science)")

    # Validate direct PEP Cooked Science replacement across all 35 SF+ Delivery Research contracts + mFixedItemCosts
    deliv_doc = docs["31_replace_delivery_hard_drives.cdo.yml"][1]
    assert {"PEP_Mod", "SatisfactoryPlus", "KDataForge", "KLib"} <= set(deliv_doc["conditions"]["hasMod"])
    assert deliv_doc["conditions"].get("modVersion") == {"SatisfactoryPlus": ">=2026.4.0"}
    deliv_patches = deliv_doc["patches"]
    fixed_patch = deliv_patches[0]
    assert fixed_patch["target"] == "/Script/KPrivateCodeLib.KPCLDeliveryTaskSubsystem"
    assert fixed_patch["applyToSubclasses"] is True
    assert fixed_patch["applyToSpawnedActors"] is True
    assert fixed_patch["properties"] == [
        {
            "path": "mFixedItemCosts",
            "op": "append",
            "value": {
                MAT_SCI_COOKED: 20,
                MFG_SCI_COOKED: 20,
                ELEC_SCI_COOKED: 20,
                CHEM_SCI_COOKED: 20,
            },
        }
    ]
    observed_deliv: dict[str, str] = {}
    for patch in deliv_patches[1:]:
        targets = patch["target"] if isinstance(patch["target"], list) else [patch["target"]]
        props = {p["path"]: p["value"] for p in patch["properties"]}
        assert props["mCosts[0].Amount"] == 20
        sci_class = props["mCosts[0].ItemClass"]
        for t in targets:
            assert t not in observed_deliv, f"Duplicate Delivery contract target {t}"
            observed_deliv[t] = sci_class
    assert observed_deliv == EXPECTED_DELIVERY_HARD_DRIVE_REPLACEMENTS, (
        f"Delivery Hard Drive replacements mismatch: {observed_deliv}"
    )
    sci_counts = {
        sci: sum(1 for v in observed_deliv.values() if v == sci)
        for sci in (MAT_SCI_COOKED, MFG_SCI_COOKED, ELEC_SCI_COOKED, CHEM_SCI_COOKED)
    }
    assert sci_counts == {
        MAT_SCI_COOKED: 9,
        MFG_SCI_COOKED: 8,
        ELEC_SCI_COOKED: 11,
        CHEM_SCI_COOKED: 7,
    }, f"Unexpected Delivery science tier distribution: {sci_counts}"
    print(f"[OK] Verified all {len(observed_deliv)} Delivery Research contract replacements (9/8/11/7 split) + KPCLDeliveryTaskSubsystem.mFixedItemCosts")

    # Validate Biomass Inhaler restoration in SF+'s Evo MAM tree
    inhaler_doc = docs["41_biomass_inhaler_unlock.schematic.yml"][1]
    inhaler_schems = inhaler_doc["schematics"]
    assert len(inhaler_schems) == 1
    inhaler_patch = inhaler_schems[0]
    assert (
        inhaler_patch["class"]
        == "/SatisfactoryPlus/Content/SchematicManager/MAM/Schematics/Evo/Schematic_Trees_Evo_Mush_4_0.Schematic_Trees_Evo_Mush_4_0_C"
    )
    assert inhaler_patch["register"] is False
    assert inhaler_patch["recipes"] == [
        "/PEP_Mod/BuildableResourceNodes/NodeBuildables/Biomass/SKBK_Recipie_BiomassInhaler.SKBK_Recipie_BiomassInhaler_C"
    ]
    print("[OK] Verified Biomass Inhaler (Vegan Inhaler) unlock on Evo Gas Mask Filter node")

    # Validate Tier 2 Aurovite (Caterium) Impure starter HUB milestone
    aurovite_doc = docs["42_aurovite_tier2_unlock.schematic.yml"][1]
    aurovite_mods = set(aurovite_doc["conditions"]["hasMod"])
    assert {"PEP_Mod", "SatisfactoryPlus", "KDataForge", "KLib"} <= aurovite_mods
    assert "SkyblockPlus" not in aurovite_mods
    aurovite_schems = aurovite_doc["schematics"]
    assert len(aurovite_schems) == 1
    aurovite_s = aurovite_schems[0]
    assert aurovite_s["id"] == "Milestone_Aurovite_Impure_T2"
    assert aurovite_s["parent"] == "/Script/FactoryGame.FGSchematic"
    assert aurovite_s["register"] is True
    aurovite_props = {p["path"]: p["value"] for p in aurovite_s["properties"]}
    assert aurovite_props["mType"] == "EST_Milestone"
    assert aurovite_props["mTechTier"] == 2
    assert aurovite_props["mTimeToComplete"] == 180.0
    assert aurovite_props["mMenuPriority"] == 52.0
    assert aurovite_props["mIsPlayerSpecific"] is False
    assert aurovite_props["mHiddenUntilDependenciesMet"] is False
    assert aurovite_props["mDependenciesBlocksSchematicAccess"] is False
    aurovite_cost_items = {c["ItemClass"] for c in aurovite_props["mCost"]}
    assert aurovite_cost_items == {
        "/Game/FactoryGame/Resource/Parts/IronPlate/Desc_IronPlate.Desc_IronPlate_C",
        "/Game/FactoryGame/Resource/Parts/Wire/Desc_Wire.Desc_Wire_C",
        "/Game/FactoryGame/Resource/Parts/Cement/Desc_Cement.Desc_Cement_C",
        "/Game/FactoryGame/Resource/Parts/IronPlateReinforced/Desc_IronPlateReinforced.Desc_IronPlateReinforced_C",
    }, f"Unexpected Tier 2 Aurovite milestone cost items: {aurovite_cost_items}"
    aurovite_unlocks = {u["class"]: u for u in aurovite_s["unlocks"]}
    assert len(aurovite_unlocks) == 3
    aurovite_rec_props = {
        p["path"]: p["value"]
        for p in aurovite_unlocks["/Game/FactoryGame/Unlocks/BP_UnlockRecipe.BP_UnlockRecipe_C"]["properties"]
    }
    assert aurovite_rec_props["mRecipes"] == [
        "/PEP_Mod/BuildableResourceNodes/NodeBuildables/CateriumOre/Impure/SKBK_BuildRecipe_CateriumOreNode_Impure.SKBK_BuildRecipe_CateriumOreNode_Impure_C",
        "/PEP_Mod/BuildableResourceNodes/Items/Recipies/SKBK_ItemRecipe_CateriumNodeFragment.SKBK_ItemRecipe_CateriumNodeFragment_C",
    ]
    aurovite_scan_props = {
        p["path"]: p["value"]
        for p in aurovite_unlocks["/Game/FactoryGame/Unlocks/BP_UnlockScannableResource.BP_UnlockScannableResource_C"][
            "properties"
        ]
    }
    assert aurovite_scan_props["mResourcePairsToAddToScanner"] == [
        {
            "ResourceDescriptor": "/Game/FactoryGame/Resource/RawResources/OreGold/Desc_OreGold.Desc_OreGold_C",
            "ResourceNodeType": "Node",
        }
    ]
    aurovite_give_props = {
        p["path"]: p["value"]
        for p in aurovite_unlocks["/KLib/Unlocks/BP_GiveToPlayersUnlock.BP_GiveToPlayersUnlock_C"]["properties"]
    }
    assert aurovite_give_props["bCanRepeat"] is False
    assert aurovite_give_props["mAmounts"] == [
        {
            "ItemClass": "/PEP_Mod/BuildableResourceNodes/Items/SKBK_ItemDesc_CateriumNodeFragment.SKBK_ItemDesc_CateriumNodeFragment_C",
            "Amount": 20,
        }
    ]
    print("[OK] Verified Tier 2 Aurovite (Caterium) Impure starter milestone")

    # Validate Kerr Crystal delivery tutorial & Normal/Pure milestone patches
    kerr_cdo = docs["50_kerr_delivery_tutorial.cdo.yml"][1]
    assert "SkyblockPlus" in kerr_cdo["conditions"]["hasMod"]
    assert kerr_cdo["conditions"].get("modVersion") == {"SatisfactoryPlus": ">=2026.4.0"}
    assert len(kerr_cdo["patches"]) == 1
    dt9_patch = kerr_cdo["patches"][0]
    assert dt9_patch["target"] == "/SatisfactoryPlus/Content/Delivery/Tutorial_Checkmark/DT_Tutorial_09.DT_Tutorial_09"
    dt9_props = {p["path"]: p["value"] for p in dt9_patch["properties"]}
    assert len(dt9_props["mUnlocks"]) == 1
    dt9_unlock = dt9_props["mUnlocks"][0]
    assert dt9_unlock["class"] == "/Game/FactoryGame/Unlocks/BP_UnlockSchematic.BP_UnlockSchematic_C"
    dt9_unlock_props = {p["path"]: p["value"] for p in dt9_unlock["properties"]}
    assert dt9_unlock_props["mSchematics"] == ["/Script/SFPPEPINT.SFPKerrStarterMilestone"]

    kerr_schem_doc = docs["51_kerr_delivery_impure.schematic.yml"][1]
    assert "SkyblockPlus" in kerr_schem_doc["conditions"]["hasMod"]
    assert kerr_schem_doc["conditions"].get("modVersion") == {"SatisfactoryPlus": ">=2026.4.0"}
    kerr_schematics = kerr_schem_doc["schematics"]
    assert len(kerr_schematics) == 2

    starter_patch = kerr_schematics[0]
    assert starter_patch["class"] == "/Script/SFPPEPINT.SFPKerrStarterMilestone"
    assert starter_patch["register"] is False
    starter_props = {p["path"]: p["value"] for p in starter_patch["properties"]}
    assert starter_props["mType"] == "EST_Custom"
    assert starter_props["mUnlocks"] == []
    starter_unlocks = {u["class"]: u for u in starter_patch["unlocks"]}
    assert "/Game/FactoryGame/Unlocks/BP_UnlockRecipe.BP_UnlockRecipe_C" in starter_unlocks
    assert "/KLib/Unlocks/BP_GiveToPlayersUnlock.BP_GiveToPlayersUnlock_C" in starter_unlocks
    assert "/Script/SFPPEPINT.SFPUnlockSoilMilestoneOnce" in starter_unlocks
    give_props = {
        p["path"]: p["value"]
        for p in starter_unlocks["/KLib/Unlocks/BP_GiveToPlayersUnlock.BP_GiveToPlayersUnlock_C"]["properties"]
    }
    assert give_props["bCanRepeat"] is False
    assert give_props["mAmounts"] == [
        {
            "ItemClass": "/KDataForge/Gen/PEPSFPlusIntegrated07.Gen_PEPSFPlusIntegrated07_Frag_Kerr_024",
            "Amount": 20,
        }
    ]

    normal_pure = kerr_schematics[1]
    assert normal_pure["id"] == "Milestone_Kerr_NormalPure"
    assert normal_pure["register"] is True
    np_props = {p["path"]: p["value"] for p in normal_pure["properties"]}
    assert np_props["mType"] == "EST_Milestone"
    assert np_props["mTechTier"] == 8
    np_unlocks = {u["class"]: u for u in normal_pure["unlocks"]}
    assert "/Game/FactoryGame/Unlocks/BP_UnlockRecipe.BP_UnlockRecipe_C" in np_unlocks
    assert "/Game/FactoryGame/Unlocks/BP_UnlockScannableResource.BP_UnlockScannableResource_C" in np_unlocks
    assert "/Script/SFPPEPINT.SFPUnlockSoilMilestoneOnce" in np_unlocks
    print("[OK] Verified Kerr Crystal delivery tutorial & Normal/Pure milestone patches")

    # Validate Algal Mass CDO GC-crash workaround
    algal_da_doc = docs["52_fix_algal_gc_crash.dataasset.yml"][1]
    assert {"SkyblockPlus", "PEP_Mod", "SatisfactoryPlus", "KDataForge", "KLib"} <= set(
        algal_da_doc["conditions"]["hasMod"]
    )
    algal_assets = algal_da_doc["assets"]
    assert len(algal_assets) == 1
    algal_asset = algal_assets[0]
    assert algal_asset["id"] == "AlgalNodeData_Rooted"
    assert algal_asset["class"] == "/Script/FactoryGame.FGResourceNodeData"
    algal_props = {p["path"]: p["value"] for p in algal_asset["properties"]}
    assert algal_props["mResourceDescriptor"] == (
        "/KLib/Assets/Ressources/Raw/Ores/Fluids/BioWater/Res_LiquidBioWater.Res_LiquidBioWater_C"
    )
    mt_node = algal_props["mNodeMeshOverrides"]["MT_Node"]
    assert mt_node["mMesh"] == (
        "/Game/FactoryGame/Resource/RawResources/FrackingNode/SM_FrackingNode_Mid_01.SM_FrackingNode_Mid_01"
    )
    assert mt_node["mMaterials"] == [
        "/KLib/Assets/Ressources/Raw/Nodes/BioWater/Mesh/MI_FrackingNode_Mid_Water_01_Inst.MI_FrackingNode_Mid_Water_01_Inst",
        "/KLib/Assets/Ressources/Raw/Nodes/BioWater/Mesh/MI_FrackingNode_Mid_Water_01_Inst.MI_FrackingNode_Mid_Water_01_Inst",
    ]

    algal_cdo_doc = docs["53_fix_algal_gc_crash.cdo.yml"][1]
    assert {"SkyblockPlus", "PEP_Mod", "SatisfactoryPlus", "KDataForge", "KLib"} <= set(
        algal_cdo_doc["conditions"]["hasMod"]
    )
    assert len(algal_cdo_doc["patches"]) == 1
    algal_cdo_patch = algal_cdo_doc["patches"][0]
    assert algal_cdo_patch["target"] == [
        "/Script/SFPPEPINT.SFPAlgalImpureBuildable",
        "/Script/SFPPEPINT.SFPAlgalNormalBuildable",
        "/Script/SFPPEPINT.SFPAlgalPureBuildable",
    ]
    assert algal_cdo_patch["properties"] == [
        {
            "path": "RuntimeAlgalData",
            "value": "/KDataForge/GenAssets/PEPScienceHardDrives.Gen_PEPScienceHardDrives_AlgalNodeData_Rooted",
        }
    ]
    print("[OK] Verified Algal Mass rooted RuntimeAlgalData GC-crash workaround")

    # Validate Blueprint Designer extractor blacklist removal
    bp_cdo_doc = docs["54_allow_extractors_in_blueprints.cdo.yml"][1]
    assert {"PEP_Mod", "SatisfactoryPlus", "KDataForge", "KLib"} <= set(bp_cdo_doc["conditions"]["hasMod"])
    assert len(bp_cdo_doc["patches"]) == 1
    bp_patch = bp_cdo_doc["patches"][0]
    assert bp_patch["target"] == "/Game/FactoryGame/-Shared/Blueprint/BP_BlueprintSusbystem.BP_BlueprintSusbystem_C"
    assert bp_patch["applyToSubclasses"] is True
    assert bp_patch["applyToSpawnedActors"] is True
    assert len(bp_patch["properties"]) == 1
    bp_prop = bp_patch["properties"][0]
    assert bp_prop["path"] == "mBlacklistedDesignerBuildables"
    assert bp_prop["op"] == "remove"
    assert bp_prop["value"] == EXPECTED_BLACKLIST_REMOVALS, (
        f"Unexpected mBlacklistedDesignerBuildables removal list: {bp_prop['value']}"
    )
    print(f"[OK] Verified Blueprint Designer blacklist removal ({len(EXPECTED_BLACKLIST_REMOVALS)} extractor/miner/module classes)")

    # Validate Tier 2 (75 m3/min) -> Tier 4 (180 m3/min) Atmosphere Collector water progression
    water_t2_doc = docs["43_atmosphere_water_tier2.cdo.yml"][1]
    assert {"PEP_Mod", "SatisfactoryPlus", "KDataForge", "KLib"} <= set(water_t2_doc["conditions"]["hasMod"])
    assert len(water_t2_doc["patches"]) == 1
    water_t2_patch = water_t2_doc["patches"][0]
    assert water_t2_patch["target"] == (
        "/PEP_Mod/BuildableResourceNodes/Fluids/SKBK_Recipe_HarvestWater.SKBK_Recipe_HarvestWater_C"
    )
    water_t2_props = {p["path"]: p["value"] for p in water_t2_patch["properties"]}
    assert water_t2_props["mDisplayName"] == "Harvest Water (Low Output)"
    assert water_t2_props["mDisplayNameOverride"] is True
    assert water_t2_props["mManufactoringDuration"] == 2.0
    assert water_t2_props["mProduct"] == [
        {
            "ItemClass": "/Game/FactoryGame/Resource/RawResources/Water/Desc_Water.Desc_Water_C",
            "Amount": 2500,
        }
    ]

    water_t4_doc = docs["44_atmosphere_water_recipes.recipe.yml"][1]
    assert water_t4_doc["type"] == "recipe"
    assert {"PEP_Mod", "SatisfactoryPlus", "KDataForge", "KLib"} <= set(water_t4_doc["conditions"]["hasMod"])
    assert len(water_t4_doc["recipes"]) == 1
    water_high_recipe = water_t4_doc["recipes"][0]
    assert water_high_recipe["id"] == "Recipe_HarvestWater_HighOutput"
    water_high_props = {p["path"]: p["value"] for p in water_high_recipe["properties"]}
    assert water_high_props["mDisplayName"] == "Harvest Water (High Output)"
    assert water_high_props["mDisplayNameOverride"] is True
    assert water_high_props["mManufactoringDuration"] == 1.0
    assert water_high_props["mIngredients"] == []
    assert water_high_props["mProducedIn"] == [
        "/PEP_Mod/BuildableResourceNodes/Buildings/AtmoExtractor/SKBK_Build_AtmosphereCollector_MK1.SKBK_Build_AtmosphereCollector_MK1_C"
    ]
    assert water_high_props["mProduct"] == [
        {
            "ItemClass": "/Game/FactoryGame/Resource/RawResources/Water/Desc_Water.Desc_Water_C",
            "Amount": 3000,
        }
    ]

    water_unlocks_doc = docs["45_atmosphere_water_unlocks.schematic.yml"][1]
    assert water_unlocks_doc["type"] == "schematic"
    assert {"PEP_Mod", "SatisfactoryPlus", "KDataForge", "KLib"} <= set(water_unlocks_doc["conditions"]["hasMod"])
    assert len(water_unlocks_doc["schematics"]) == 2
    t2_schem, t4_schem = water_unlocks_doc["schematics"]
    assert t2_schem["class"] == (
        "/SatisfactoryPlus/Content/SchematicManager/Schematics/Milestones/T2/Schematic_SF+_T2_6.Schematic_SF+_T2_6_C"
    )
    assert t2_schem["register"] is False
    assert t2_schem["recipes"] == [
        "/PEP_Mod/BuildableResourceNodes/Buildings/AtmoExtractor/SKBK_BuildRecipe_AtmosphereExtractor_MK1.SKBK_BuildRecipe_AtmosphereExtractor_MK1_C",
        "/PEP_Mod/BuildableResourceNodes/Fluids/SKBK_Recipe_HarvestWater.SKBK_Recipe_HarvestWater_C",
    ]
    assert t4_schem["class"] == (
        "/SatisfactoryPlus/Content/SchematicManager/Schematics/Milestones/T4/Schematic_SF+_T4_3.Schematic_SF+_T4_3_C"
    )
    assert t4_schem["register"] is False
    assert t4_schem["recipes"] == [
        "/KDataForge/Gen/PEPScienceHardDrives.Gen_PEPScienceHardDrives_Recipe_HarvestWater_HighOutput",
    ]
    print("[OK] Verified Tier 2 (75 m³/min) -> Tier 4 (180 m³/min) Atmosphere Collector water progression")

    # Validate surface-water extractor recipe removals (Mini Water Extractor + Water Extractor)
    water_rm_doc = docs["46_remove_water_extractors.recipe.yml"][1]
    assert water_rm_doc["type"] == "recipe"
    assert {"PEP_Mod", "SatisfactoryPlus", "KDataForge", "KLib"} <= set(water_rm_doc["conditions"]["hasMod"])
    assert water_rm_doc["remove"] == [
        "/AB_FluidExtras/MiniExtractor/Recipe_AB_MiniExtractor.Recipe_AB_MiniExtractor_C",
        "/Game/FactoryGame/Recipes/Buildings/Recipe_WaterPump.Recipe_WaterPump_C",
    ]
    print("[OK] Verified surface-water extractor recipe removals (Mini Water Extractor + Water Extractor)")

    # Validate Toxic Air (Composter) and Chlorine Gas (Deacon Process) recipes + unlocks
    tx_cl_recipes_doc = docs["47_toxic_air_and_chlorine_recipes.recipe.yml"][1]
    assert tx_cl_recipes_doc["type"] == "recipe"
    assert {"PEP_Mod", "SatisfactoryPlus", "FicsitFarming", "KDataForge", "KLib"} <= set(
        tx_cl_recipes_doc["conditions"]["hasMod"]
    )
    tx_cl_recipes = {r["id"]: r for r in tx_cl_recipes_doc["recipes"]}
    assert set(tx_cl_recipes.keys()) == {
        "Recipe_Compost_ToxicAir_Mycelia",
        "Recipe_Compost_ToxicAir_Biomass",
        "Recipe_Chem_Deacon_Chlorine",
    }

    mycelia_props = {p["path"]: p["value"] for p in tx_cl_recipes["Recipe_Compost_ToxicAir_Mycelia"]["properties"]}
    assert mycelia_props["mDisplayName"] == "Toxic Air (Mycelia)"
    assert mycelia_props["mOverriddenCategory"] == "/FicsitFarming/Resources/RC_FF_Compost.RC_FF_Compost_C"
    assert mycelia_props["mManufactoringDuration"] == 4.0
    assert mycelia_props["mProducedIn"] == ["/FicsitFarming/Buildings/Composter/Build_FF_Composter.Build_FF_Composter_C"]
    assert mycelia_props["mIngredients"] == [
        {"ItemClass": "/Game/FactoryGame/Resource/Parts/GenericBiomass/Desc_Mycelia.Desc_Mycelia_C", "Amount": 2},
        {"ItemClass": "/KLib/Assets/Ressources/Raw/Gas/Desc_Air.Desc_Air_C", "Amount": 6000},
    ]
    assert mycelia_props["mProduct"] == [
        {"ItemClass": "/KLib/Assets/Ressources/Raw/Gas/Desc_ToxicAir.Desc_ToxicAir_C", "Amount": 6000}
    ]

    biomass_props = {p["path"]: p["value"] for p in tx_cl_recipes["Recipe_Compost_ToxicAir_Biomass"]["properties"]}
    assert biomass_props["mDisplayName"] == "Toxic Air (Biomass)"
    assert biomass_props["mOverriddenCategory"] == "/FicsitFarming/Resources/RC_FF_Compost.RC_FF_Compost_C"
    assert biomass_props["mManufactoringDuration"] == 4.0
    assert biomass_props["mProducedIn"] == ["/FicsitFarming/Buildings/Composter/Build_FF_Composter.Build_FF_Composter_C"]
    assert biomass_props["mIngredients"] == [
        {"ItemClass": "/Game/FactoryGame/Resource/Parts/GenericBiomass/Desc_GenericBiomass.Desc_GenericBiomass_C", "Amount": 6},
        {"ItemClass": "/KLib/Assets/Ressources/Raw/Gas/Desc_Air.Desc_Air_C", "Amount": 6000},
    ]
    assert biomass_props["mProduct"] == [
        {"ItemClass": "/KLib/Assets/Ressources/Raw/Gas/Desc_ToxicAir.Desc_ToxicAir_C", "Amount": 6000}
    ]

    deacon_props = {p["path"]: p["value"] for p in tx_cl_recipes["Recipe_Chem_Deacon_Chlorine"]["properties"]}
    assert deacon_props["mDisplayName"] == "Deacon Process - Chlorine Gas"
    assert (
        deacon_props["mOverriddenCategory"]
        == "/Game/FactoryGame/Resource/ItemCategories/Cat_AdvancedRefinement.Cat_AdvancedRefinement_C"
    )
    assert deacon_props["mManufactoringDuration"] == 4.0
    assert deacon_props["mProducedIn"] == ["/KLib/Assets/Buildings/ChemReactor/Build_ChemReactor.Build_ChemReactor_C"]
    assert deacon_props["mIngredients"] == [
        {"ItemClass": "/KLib/Assets/Ressources/Raw/Fluids/Desc_LiquidHydrochloricAcid.Desc_LiquidHydrochloricAcid_C", "Amount": 8000},
        {"ItemClass": "/KLib/Assets/Ressources/Raw/Gas/Desc_Air.Desc_Air_C", "Amount": 6000},
    ]
    assert deacon_props["mProduct"] == [
        {"ItemClass": "/KLib/Assets/Ressources/Raw/Gas/Desc_Gas_Chlor.Desc_Gas_Chlor_C", "Amount": 6000},
        {"ItemClass": "/Game/FactoryGame/Resource/RawResources/Water/Desc_Water.Desc_Water_C", "Amount": 4000},
    ]

    tx_cl_unlocks_doc = docs["48_toxic_air_and_chlorine_unlocks.schematic.yml"][1]
    assert tx_cl_unlocks_doc["type"] == "schematic"
    assert {"PEP_Mod", "SatisfactoryPlus", "FicsitFarming", "KDataForge", "KLib"} <= set(
        tx_cl_unlocks_doc["conditions"]["hasMod"]
    )
    assert len(tx_cl_unlocks_doc["schematics"]) == 2
    t6_2_schem, t8_0_schem = tx_cl_unlocks_doc["schematics"]
    assert t6_2_schem["class"] == "/SatisfactoryPlus/Content/SchematicManager/Schematics/Milestones/T6/Schematic_SF+_T6_2.Schematic_SF+_T6_2_C"
    assert t6_2_schem["register"] is False
    assert t6_2_schem["recipes"] == [
        "/KDataForge/Gen/PEPScienceHardDrives.Gen_PEPScienceHardDrives_Recipe_Compost_ToxicAir_Mycelia",
        "/KDataForge/Gen/PEPScienceHardDrives.Gen_PEPScienceHardDrives_Recipe_Compost_ToxicAir_Biomass",
    ]
    assert t8_0_schem["class"] == "/SatisfactoryPlus/Content/SchematicManager/Schematics/Milestones/T8/Schematic_SF+_T8_0.Schematic_SF+_T8_0_C"
    assert t8_0_schem["register"] is False
    assert t8_0_schem["recipes"] == [
        "/KDataForge/Gen/PEPScienceHardDrives.Gen_PEPScienceHardDrives_Recipe_Chem_Deacon_Chlorine",
    ]

    cl_well_rm_doc = docs["49_remove_skyblock_chlorine_wells.recipe.yml"][1]
    assert cl_well_rm_doc["type"] == "recipe"
    assert {"SkyblockPlus", "PEP_Mod", "SatisfactoryPlus", "KDataForge", "KLib"} <= set(
        cl_well_rm_doc["conditions"]["hasMod"]
    )
    expected_cl_well_removals = [
        "/KDataForge/Gen/PEPSFPlusIntegrated07.Gen_PEPSFPlusIntegrated07_Recipe_Build_Chlorine_Well_Impure_029",
        "/KDataForge/Gen/PEPSFPlusIntegrated07.Gen_PEPSFPlusIntegrated07_Recipe_Build_Chlorine_Well_Normal_029",
        "/KDataForge/Gen/PEPSFPlusIntegrated07.Gen_PEPSFPlusIntegrated07_Recipe_Build_Chlorine_Well_Pure_029",
    ]
    assert cl_well_rm_doc["remove"] == expected_cl_well_removals
    assert (
        "/KDataForge/Gen/PEPSFPlusIntegrated07.Gen_PEPSFPlusIntegrated07_Recipe_Build_ToxicAir_Source_028"
        not in cl_well_rm_doc["remove"]
    )
    print(
        "[OK] Verified Toxic Air Composter (Mycelia/Biomass @ T6_2), Deacon Chlorine (@ T8_0), "
        "and conditional SkyblockPlus Chlorine Well removal"
    )

    # Verify every asset reference across all YAML files
    checked_refs: set[str] = set()
    for fname, (raw, _) in docs.items():
        for ref in CLASS_REF_RE.findall(raw):
            checked_refs.add(ref)
            pkg = ref.split(".", 1)[0]
            if ref.startswith("/PEP_Mod/"):
                assert pkg in pep_assets, f"{fname}: unverified PEP asset {ref}"
            elif ref.startswith(("/SatisfactoryPlus/", "/KLib/", "/KAPI/", "/AB_FluidExtras/")):
                assert pkg in sfp_assets, f"{fname}: unverified SF+/KLib asset {ref}"
            elif ref.startswith("/FicsitFarming/"):
                assert pkg in VERIFIED_FF_REFS, f"{fname}: unverified FicsitFarming asset {ref}"
            elif ref.startswith("/KDataForge/Gen/"):
                assert ref in generated_ids or ref in sb_gen_refs, f"{fname}: unknown generated ref {ref}"
            elif ref.startswith("/KDataForge/GenAssets/"):
                assert ref in generated_asset_ids or ref in sb_gen_refs, f"{fname}: unknown generated asset ref {ref}"
            elif ref.startswith("/Game/"):
                assert ref in game_refs or pkg in game_refs or ref in EXTRA_VERIFIED_GAME_REFS, (
                    f"{fname}: unverified /Game/ ref {ref}"
                )
            elif ref.startswith("/Script/"):
                assert ref in script_refs or ref in EXTRA_VERIFIED_SCRIPT_REFS, (
                    f"{fname}: unverified /Script/ ref {ref}"
                )
            else:
                raise AssertionError(f"{fname}: unexpected ref namespace {ref}")
    print(f"[OK] Verified 100% of {len(checked_refs)} asset/class references across {len(yml_files)} YAML files")


def verify_sfp_hard_drive_coverage() -> None:
    """When Oodle is available, assert 100% of SF+ MAM/Delivery Desc_HardDrive assets are covered."""
    if not OODLE_SO_PATH.is_file():
        print(f"[SKIP] Oodle library not found at {OODLE_SO_PATH}; skipping binary SF+ Desc_HardDrive coverage audit")
        return

    oodle = ctypes.CDLL(str(OODLE_SO_PATH))
    oodle.OodleLZ_Decompress.argtypes = [
        ctypes.c_void_p,
        ctypes.c_ssize_t,
        ctypes.c_void_p,
        ctypes.c_ssize_t,
        ctypes.c_int,
        ctypes.c_int,
        ctypes.c_int,
        ctypes.c_void_p,
        ctypes.c_ssize_t,
        ctypes.c_void_p,
        ctypes.c_void_p,
        ctypes.c_void_p,
        ctypes.c_ssize_t,
        ctypes.c_int,
    ]
    oodle.OodleLZ_Decompress.restype = ctypes.c_ssize_t

    with zipfile.ZipFile(SFP_ZIP) as zsfp:
        toc_bytes = zsfp.read(
            "Windows/GameFeatures/SatisfactoryPlus/Content/Paks/Windows/SatisfactoryPlusFactoryGame-Windows.utoc"
        )
        cas_bytes = zsfp.read(
            "Windows/GameFeatures/SatisfactoryPlus/Content/Paks/Windows/SatisfactoryPlusFactoryGame-Windows.ucas"
        )

    (
        _ver,
        _r0,
        _r1,
        hdr_sz,
        entry_cnt,
        cblk_cnt,
        _cblk_sz,
        cm_cnt,
        cm_len,
        blk_sz,
        dir_sz,
        _part_cnt,
        _cont_id,
        _enc_guid,
        _flags,
        _r3,
        _r4,
        ph_cnt,
        _part_sz,
        noph_cnt,
        _r7,
    ) = struct.unpack_from("<BBHIIIIIIIIIQ16sBBHIQII", toc_bytes, 16)

    pos = hdr_sz + entry_cnt * 12
    offs = [
        (
            int.from_bytes(toc_bytes[pos + i * 10 : pos + i * 10 + 5], "big"),
            int.from_bytes(toc_bytes[pos + i * 10 + 5 : pos + i * 10 + 10], "big"),
        )
        for i in range(entry_cnt)
    ]
    pos += entry_cnt * 10 + ph_cnt * 4 + noph_cnt * 4
    cblks = []
    for i in range(cblk_cnt):
        w0, w1, w2 = struct.unpack_from("<III", toc_bytes, pos + i * 12)
        cblks.append((w0 | ((w1 & 0xFF) << 32), (w1 >> 8) & 0xFFFFFF, w2 & 0xFFFFFF, (w2 >> 24) & 0xFF))
    pos += cblk_cnt * 12
    cmethods = ["None"] + [
        toc_bytes[pos + i * cm_len : pos + (i + 1) * cm_len].split(b"\x00", 1)[0].decode("ascii", "replace")
        for i in range(cm_cnt)
    ]
    pos += cm_cnt * cm_len

    db = toc_bytes[pos : pos + dir_sz]
    dp = 0

    def rstr() -> str:
        nonlocal dp
        ln = struct.unpack_from("<i", db, dp)[0]
        dp += 4
        if ln == 0:
            return ""
        if ln > 0:
            s = db[dp : dp + ln - 1].decode("utf-8", "replace")
            dp += ln
            return s
        ln = -ln
        s = db[dp : dp + ln * 2 - 2].decode("utf-16le", "replace")
        dp += ln * 2
        return s

    mount = rstr()
    dcnt = struct.unpack_from("<I", db, dp)[0]
    dp += 4
    dirs = [struct.unpack_from("<IIII", db, dp + i * 16) for i in range(dcnt)]
    dp += dcnt * 16
    fcnt = struct.unpack_from("<I", db, dp)[0]
    dp += 4
    fls = [struct.unpack_from("<III", db, dp + i * 12) for i in range(fcnt)]
    dp += fcnt * 12
    scnt = struct.unpack_from("<I", db, dp)[0]
    dp += 4
    strs = [rstr() for _ in range(scnt)]

    files: dict[str, int] = {}
    none_idx = 0xFFFFFFFF

    def walk(di: int, pref: str) -> None:
        ni, fc, _, ff = dirs[di]
        cur = pref if ni == none_idx else f"{pref}{strs[ni]}/"
        fi = ff
        while fi != none_idx:
            fni, nf, tidx = fls[fi]
            files[f"{mount}{cur}{strs[fni]}"] = tidx
            fi = nf
        ci = fc
        while ci != none_idx:
            walk(ci, cur)
            ci = dirs[ci][2]

    walk(0, "")

    def read_chunk(tidx: int) -> bytes:
        off, length = offs[tidx]
        if length == 0:
            return b""
        fb, lb = off // blk_sz, (off + length - 1) // blk_sz
        out = bytearray()
        for bi in range(fb, lb + 1):
            boff, csz, usz, cm = cblks[bi]
            raw = cas_bytes[boff : boff + csz]
            if cm == 0:
                out.extend(raw[:usz])
            else:
                assert cmethods[cm] == "Oodle", f"Unsupported IoStore compression method {cmethods[cm]}"
                dst = ctypes.create_string_buffer(usz)
                ret = oodle.OodleLZ_Decompress(raw, csz, dst, usz, 1, 0, 0, None, 0, None, None, None, 0, 3)
                assert ret == usz, f"Oodle decompress failed ({ret} != {usz})"
                out.extend(dst.raw)
        start = off - fb * blk_sz
        return bytes(out[start : start + length])

    # CDO helper assets (e.g., CDORequirement_Item*) filter/reference Desc_HardDrive globally without consuming it.
    allowed_non_cost_assets = {
        "AssetDatas/IconLib_SatisfactoryPlus.uasset",
        "CDO/Items/Common/CDORequirement_ItemNoCategory.uasset",
        "CDO/Items/Common/CDORequirement_ItemSolid.uasset",
        "SFP_GameWorld.uasset",
        "ST_SatisfactoryPlus.uasset",
    }
    covered_mam_pkgs = {t.split(".", 1)[0] for t in EXPECTED_MAM_HARD_DRIVE_REPLACEMENTS}
    covered_deliv_pkgs = {t.split(".", 1)[0] for t in EXPECTED_DELIVERY_HARD_DRIVE_REPLACEMENTS}

    found_mam_pkgs: set[str] = set()
    found_deliv_pkgs: set[str] = set()
    unexpected_desc_assets: list[str] = []

    for path, tidx in sorted(files.items()):
        if not path.endswith(".uasset"):
            continue
        data = read_chunk(tidx)
        if b"Desc_HardDrive" not in data:
            continue
        rel = path.split("/Content/", 1)[-1]
        if rel in allowed_non_cost_assets:
            continue
        pkg = "/SatisfactoryPlus/" + rel.removesuffix(".uasset")
        if rel.startswith("Content/SchematicManager/MAM/"):
            found_mam_pkgs.add(pkg)
        elif rel.startswith("Content/Delivery/"):
            found_deliv_pkgs.add(pkg)
        else:
            unexpected_desc_assets.append(rel)

    assert not unexpected_desc_assets, f"Uncovered SF+ Desc_HardDrive assets: {unexpected_desc_assets}"
    assert found_mam_pkgs == covered_mam_pkgs, (
        f"SF+ MAM Desc_HardDrive mismatch: found={sorted(found_mam_pkgs - covered_mam_pkgs)} "
        f"extra={sorted(covered_mam_pkgs - found_mam_pkgs)}"
    )
    assert found_deliv_pkgs == covered_deliv_pkgs, (
        f"SF+ Delivery Desc_HardDrive mismatch: found={sorted(found_deliv_pkgs - covered_deliv_pkgs)} "
        f"extra={sorted(covered_deliv_pkgs - found_deliv_pkgs)}"
    )
    print(
        f"[OK] Verified 100% SF+ Desc_HardDrive coverage via IoStore scan "
        f"({len(found_mam_pkgs)} MAM + {len(found_deliv_pkgs)} Delivery = {len(found_mam_pkgs) + len(found_deliv_pkgs)} sites)"
    )


def build_compat_smod() -> None:
    """Create local-only SemVersion compatibility repack of Skyblock Plus 0.41.2."""
    DIST_DIR.mkdir(parents=True, exist_ok=True)
    relax_targets = {
        "PEP_Mod",
        "SatisfactoryPlus",
        "FicsitFarming",
        "RefinedRDLib",
        "KDataForge",
        "KAPI",
        "KLib",
    }

    with zipfile.ZipFile(SB_SMOD, "r") as zin, zipfile.ZipFile(
        COMPAT_SMOD_OUT, "w", compression=zipfile.ZIP_DEFLATED
    ) as zout:
        entries = zin.infolist()
        for info in entries:
            payload = zin.read(info.filename)
            if info.filename == "SkyblockPlus.uplugin":
                manifest = json.loads(payload.decode("utf-8"))
                for dep in manifest.get("Plugins", []):
                    name = dep.get("Name")
                    sv = dep.get("SemVersion", "")
                    if name in relax_targets and sv and not sv.startswith((">=", "^", "~")):
                        dep["SemVersion"] = f">={sv}"
                payload = (json.dumps(manifest, indent=2) + "\n").encode("utf-8")
            zi = zipfile.ZipInfo(filename=info.filename, date_time=info.date_time)
            zi.compress_type = info.compress_type
            zi.external_attr = info.external_attr
            zout.writestr(zi, payload)

    with zipfile.ZipFile(SB_SMOD, "r") as zorig, zipfile.ZipFile(COMPAT_SMOD_OUT, "r") as znew:
        orig_names = zorig.namelist()
        new_names = znew.namelist()
        assert orig_names == new_names, "Archive entry list mismatch"
        assert len(new_names) == 71, f"Expected 71 entries, got {len(new_names)}"
        changed: list[str] = []
        for name in orig_names:
            h_orig = hashlib.sha256(zorig.read(name)).hexdigest()
            h_new = hashlib.sha256(znew.read(name)).hexdigest()
            if h_orig != h_new:
                changed.append(name)
        assert changed == ["SkyblockPlus.uplugin"], f"Unexpected modified entries: {changed}"
        compat_manifest = json.loads(znew.read("SkyblockPlus.uplugin").decode("utf-8"))
        for dep in compat_manifest["Plugins"]:
            if dep["Name"] in relax_targets:
                assert dep["SemVersion"].startswith(">="), f"{dep['Name']} not relaxed: {dep}"
    print(
        f"[OK] Built {COMPAT_SMOD_OUT.relative_to(ROOT)} (71 files; only SkyblockPlus.uplugin modified)"
    )


def expected_yaml_hashes() -> dict[str, str]:
    """Return relative DataForge/*.yml paths mapped to source SHA-256 digests."""
    hashes: dict[str, str] = {}
    for p in sorted((ADDON_DIR / "DataForge").glob("*.yml")):
        hashes[f"DataForge/{p.name}"] = hashlib.sha256(p.read_bytes()).hexdigest()
    assert len(hashes) == 21
    return hashes


def verify_target_contents(zf: zipfile.ZipFile, prefix: str, required_bins: tuple[str, ...], yaml_hashes: dict[str, str]) -> None:
    """Assert a single target (or target subdir inside multi-target zip) has .uplugin, DataForge/*.yml, and compiled binaries."""
    names = set(zf.namelist())
    p = f"{prefix}/" if prefix else ""

    for stale in STALE_ENTRY_NAMES:
        for n in names:
            assert stale not in n, f"Unexpected stale file in {zf.filename}: {n}"

    assert f"{p}PEPScienceHardDrives.uplugin" in names, f"Missing {p}PEPScienceHardDrives.uplugin in {zf.filename}"
    for bin_rel in required_bins:
        assert f"{p}{bin_rel}" in names, f"Missing compiled binary/module descriptor {p}{bin_rel} in {zf.filename}"

    for yml_rel, expected_hash in yaml_hashes.items():
        arcname = f"{p}{yml_rel}"
        assert arcname in names, f"Missing DataForge file {arcname} in {zf.filename}"
        actual_hash = hashlib.sha256(zf.read(arcname)).hexdigest()
        assert actual_hash == expected_hash, f"Checksum mismatch for {arcname} in {zf.filename}"


def verify_dist_archives() -> None:
    """Verify compiled single-target Windows and multi-target .smod release archives in dist/."""
    yaml_hashes = expected_yaml_hashes()
    target_bins: dict[str, tuple[str, ...]] = {
        "Windows": (
            "Binaries/Win64/FactoryGameSteam-PEPScienceHardDrives-Win64-Shipping.dll",
            "Binaries/Win64/FactoryGameEGS-PEPScienceHardDrives-Win64-Shipping.dll",
            "Binaries/Win64/FactoryGameSteam-Win64-Shipping.modules",
            "Binaries/Win64/FactoryGameEGS-Win64-Shipping.modules",
        ),
        "WindowsServer": (
            "Binaries/Win64/FactoryServer-PEPScienceHardDrives-Win64-Shipping.dll",
            "Binaries/Win64/FactoryServer-Win64-Shipping.modules",
        ),
        "LinuxServer": (
            "Binaries/Linux/libFactoryServer-PEPScienceHardDrives-Linux-Shipping.so",
            "Binaries/Linux/FactoryServer-Linux-Shipping.modules",
        ),
    }

    for archive in (ADDON_SMOD_OUT, MULTI_TARGET_SMOD_OUT):
        if not archive.is_file():
            raise FileNotFoundError(
                f"Missing packaged archive {archive.relative_to(ROOT)}; run ./scripts/package_release.sh first."
            )

    with zipfile.ZipFile(ADDON_SMOD_OUT, "r") as zsingle:
        verify_target_contents(zsingle, "", target_bins["Windows"], yaml_hashes)
        print(
            f"[OK] Verified {ADDON_SMOD_OUT.relative_to(ROOT)} "
            f"({len(zsingle.namelist())} files; Steam + EGS Win64 DLLs + 21 DataForge YAMLs)"
        )

    with zipfile.ZipFile(MULTI_TARGET_SMOD_OUT, "r") as zmulti:
        for target in MULTI_TARGETS:
            verify_target_contents(zmulti, target, target_bins[target], yaml_hashes)
        print(
            f"[OK] Verified {MULTI_TARGET_SMOD_OUT.relative_to(ROOT)} "
            f"({len(zmulti.namelist())} files across {', '.join(MULTI_TARGETS)}; all binaries + 21 DataForge YAMLs)"
        )


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser(description=__doc__)
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument(
        "--validate-only",
        action="store_true",
        help="Validate .uplugin, DataForge YAML/refs, and rebuild LOCAL_ONLY compat .smod without checking compiled dist archives.",
    )
    mode.add_argument(
        "--verify-dist",
        action="store_true",
        help="Verify packaged single-target and multi-target .smod archives in dist/.",
    )
    return parser.parse_args()


def main() -> int:
    args = parse_args()
    if args.verify_dist:
        verify_dist_archives()
        return 0

    pep_assets, sfp_assets, game_refs, script_refs, sb_gen_refs = collect_known_references()
    validate_uplugin()
    validate_yaml_and_refs(pep_assets, sfp_assets, game_refs, script_refs, sb_gen_refs)
    verify_sfp_hard_drive_coverage()
    build_compat_smod()

    if not args.validate_only:
        verify_dist_archives()
    return 0


if __name__ == "__main__":
    sys.exit(main())
