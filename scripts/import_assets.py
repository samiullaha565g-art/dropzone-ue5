import os
import unreal

cache_dir = os.environ.get("ASSETS_CACHE", "/www/Ue5/assets_cache")
asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
eal = unreal.EditorAssetLibrary
mel = unreal.MaterialEditingLibrary

def import_files(files_and_dests, is_mesh=False, is_normal=False):
    tasks = []
    for src, dest_path, dest_name in files_and_dests:
        if not os.path.exists(src):
            unreal.log_warning(f"Missing source asset: {src}")
            continue
        if eal.does_asset_exist(f"{dest_path}/{dest_name}"):
            continue
        task = unreal.AssetImportTask()
        task.filename = src
        task.destination_path = dest_path
        task.destination_name = dest_name
        task.replace_existing = True
        task.automated = True
        task.save = True
        if is_mesh:
            opts = unreal.FbxImportUI()
            opts.import_mesh = True
            opts.import_as_skeletal = False
            opts.import_animations = False
            opts.import_materials = True
            opts.import_textures = True
            opts.static_mesh_import_data.combine_meshes = True
            opts.static_mesh_import_data.auto_generate_collision = True
            task.options = opts
        tasks.append(task)
    if tasks:
        asset_tools.import_asset_tasks(tasks)

def make_pbr_mat(mat_name, diff_path, norm_path=None, rough_path=None, tile=4.0, fallback_col=(0.4, 0.4, 0.4, 1.0)):
    full_path = f"/Game/DropZoneAssets/Materials/{mat_name}"
    if eal.does_asset_exist(full_path):
        return eal.load_asset(full_path)

    mat = asset_tools.create_asset(mat_name, "/Game/DropZoneAssets/Materials", unreal.Material, unreal.MaterialFactoryNew())
    if not mat:
        return None

    tex_coord = mel.create_material_expression(mat, unreal.MaterialExpressionTextureCoordinate, -600, 0)
    tex_coord.u_tiling = tile
    tex_coord.v_tiling = tile

    if diff_path and eal.does_asset_exist(diff_path):
        t_diff = eal.load_asset(diff_path)
        s_diff = mel.create_material_expression(mat, unreal.MaterialExpressionTextureSample, -300, -150)
        s_diff.texture = t_diff
        mel.connect_material_expressions(tex_coord, "", s_diff, "UVs")
        mel.connect_material_property(s_diff, "RGB", unreal.MaterialProperty.MP_BASE_COLOR)
    else:
        c = mel.create_material_expression(mat, unreal.MaterialExpressionConstant4Vector, -300, -150)
        c.constant = unreal.LinearColor(*fallback_col)
        mel.connect_material_property(c, "", unreal.MaterialProperty.MP_BASE_COLOR)

    if norm_path and eal.does_asset_exist(norm_path):
        t_norm = eal.load_asset(norm_path)
        t_norm.compression_settings = unreal.TextureCompressionSettings.TC_NORMALMAP
        t_norm.srgb = False
        eal.save_loaded_asset(t_norm)
        s_norm = mel.create_material_expression(mat, unreal.MaterialExpressionTextureSample, -300, 100)
        s_norm.texture = t_norm
        s_norm.sampler_type = unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL
        mel.connect_material_expressions(tex_coord, "", s_norm, "UVs")
        mel.connect_material_property(s_norm, "RGB", unreal.MaterialProperty.MP_NORMAL)

    if rough_path and eal.does_asset_exist(rough_path):
        t_rough = eal.load_asset(rough_path)
        t_rough.srgb = False
        eal.save_loaded_asset(t_rough)
        s_rough = mel.create_material_expression(mat, unreal.MaterialExpressionTextureSample, -300, 320)
        s_rough.texture = t_rough
        s_rough.sampler_type = unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_GRAYSCALE
        mel.connect_material_expressions(tex_coord, "", s_rough, "UVs")
        mel.connect_material_property(s_rough, "R", unreal.MaterialProperty.MP_ROUGHNESS)

    eal.save_loaded_asset(mat)
    return mat

# 1. Weapons (.glb)
import_files([
    (f"{cache_dir}/weapons/SM_M416.glb",  "/Game/DropZoneAssets/Weapons", "SM_M416"),
    (f"{cache_dir}/weapons/SM_AKM.glb",   "/Game/DropZoneAssets/Weapons", "SM_AKM"),
    (f"{cache_dir}/weapons/SM_UMP45.glb", "/Game/DropZoneAssets/Weapons", "SM_UMP45"),
    (f"{cache_dir}/weapons/SM_K98k.glb",  "/Game/DropZoneAssets/Weapons", "SM_K98k"),
    (f"{cache_dir}/weapons/SM_S1897.glb", "/Game/DropZoneAssets/Weapons", "SM_S1897"),
], is_mesh=True)

# 2. Environment (.glb / .fbx)
crate_src = f"{cache_dir}/env/SM_WoodenCrate.glb" if os.path.exists(f"{cache_dir}/env/SM_WoodenCrate.glb") else f"{cache_dir}/env/SM_WoodenCrate.fbx"
import_files([
    (f"{cache_dir}/env/SM_PineTree.glb",    "/Game/DropZoneAssets/Environment", "SM_PineTree"),
    (f"{cache_dir}/env/SM_OakTree.glb",     "/Game/DropZoneAssets/Environment", "SM_OakTree"),
    (f"{cache_dir}/env/SM_PalmTree.glb",    "/Game/DropZoneAssets/Environment", "SM_PalmTree"),
    (f"{cache_dir}/env/SM_IslandRock.glb",  "/Game/DropZoneAssets/Environment", "SM_IslandRock"),
    (crate_src,                             "/Game/DropZoneAssets/Environment", "SM_WoodenCrate"),
    (f"{cache_dir}/env/SM_SUV.glb",         "/Game/DropZoneAssets/Environment", "SM_SUV"),
    (f"{cache_dir}/env/SM_Truck.glb",       "/Game/DropZoneAssets/Environment", "SM_Truck"),
], is_mesh=True)

# 3. Audio (.wav & .ogg)
import_files([
    (f"{cache_dir}/audio/SFX_M416.wav",      "/Game/DropZoneAssets/Audio", "SFX_M416"),
    (f"{cache_dir}/audio/SFX_AKM.wav",       "/Game/DropZoneAssets/Audio", "SFX_AKM"),
    (f"{cache_dir}/audio/SFX_UMP45.wav",     "/Game/DropZoneAssets/Audio", "SFX_UMP45"),
    (f"{cache_dir}/audio/SFX_K98k.wav",      "/Game/DropZoneAssets/Audio", "SFX_K98k"),
    (f"{cache_dir}/audio/SFX_S1897.wav",     "/Game/DropZoneAssets/Audio", "SFX_S1897"),
    (f"{cache_dir}/audio/SFX_Reload.wav",    "/Game/DropZoneAssets/Audio", "SFX_Reload"),
    (f"{cache_dir}/audio/SFX_StepSand.ogg",  "/Game/DropZoneAssets/Audio", "SFX_StepSand"),
    (f"{cache_dir}/audio/SFX_StepStone.ogg", "/Game/DropZoneAssets/Audio", "SFX_StepStone"),
], is_mesh=False)

# 4. Textures (.jpg & .png)
tex_list = []
for name in ["T_Grass_D", "T_Grass_N", "T_Grass_R", "T_Asphalt_D", "T_Asphalt_N", "T_Asphalt_R",
             "T_Concrete_D", "T_Concrete_N", "T_Concrete_R", "T_Wood_D", "T_Wood_N", "T_Wood_R"]:
    tex_list.append((f"{cache_dir}/textures/{name}.jpg", "/Game/DropZoneAssets/Textures", name))
tex_list.append((f"{cache_dir}/textures/T_Camo_D.png", "/Game/DropZoneAssets/Textures", "T_Camo_D"))
tex_list.append((f"{cache_dir}/textures/T_MuzzleFlash.png", "/Game/DropZoneAssets/Textures", "T_MuzzleFlash"))
import_files(tex_list, is_mesh=False)

# 5. Build PBR Materials
make_pbr_mat("M_GrassTerrain", "/Game/DropZoneAssets/Textures/T_Grass_D", "/Game/DropZoneAssets/Textures/T_Grass_N", "/Game/DropZoneAssets/Textures/T_Grass_R", tile=24.0)
make_pbr_mat("M_AsphaltRoad",  "/Game/DropZoneAssets/Textures/T_Asphalt_D", "/Game/DropZoneAssets/Textures/T_Asphalt_N", "/Game/DropZoneAssets/Textures/T_Asphalt_R", tile=8.0)
make_pbr_mat("M_ConcreteWall", "/Game/DropZoneAssets/Textures/T_Concrete_D", "/Game/DropZoneAssets/Textures/T_Concrete_N", "/Game/DropZoneAssets/Textures/T_Concrete_R", tile=3.0)
make_pbr_mat("M_WoodCrate",    "/Game/DropZoneAssets/Textures/T_Wood_D", "/Game/DropZoneAssets/Textures/T_Wood_N", "/Game/DropZoneAssets/Textures/T_Wood_R", tile=2.0)
make_pbr_mat("M_TacticalCamo", "/Game/DropZoneAssets/Textures/T_Camo_D", None, None, tile=2.0)

eal.save_directory("/Game/DropZoneAssets", only_if_is_dirty=False, recursive=True)

# 6. Create clean mobile-optimized Island Level /Game/Maps/L_DropZoneIsland
if not eal.does_asset_exist("/Game/Maps/L_DropZoneIsland"):
    unreal.EditorLevelLibrary.new_level("/Game/Maps/L_DropZoneIsland")
    unreal.EditorLevelLibrary.spawn_actor_from_class(unreal.PlayerStart, unreal.Vector(0.0, 0.0, 260.0), unreal.Rotator(0.0, 0.0, 0.0))
    unreal.EditorLevelLibrary.save_current_level()

unreal.log("=== DropZoneUE5 Real Assets & L_DropZoneIsland Ready ===")
