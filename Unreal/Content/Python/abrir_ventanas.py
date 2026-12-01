import unreal


paths = (
    "/Game/AR/BP_ARGameMode",
    "/Game/AR/BP_ARPawn",
    "/Game/AR/BP_CuboPruebaAR",
    "/Game/AR/ARSession_Mesa",
    "/Game/Monumento/M_BanderaAzulViento",
    "/Game/Monumento/SM_MonumentoPaz_Bandera",
)
library = unreal.EditorAssetLibrary
assets = [library.load_asset(path) for path in paths]
assert all(assets), [path for path, asset in zip(paths, assets) if not asset]
editors = unreal.get_editor_subsystem(unreal.AssetEditorSubsystem)
assert editors.open_editor_for_assets(assets)
unreal.log("VENTANAS_ABIERTAS: " + ", ".join(asset.get_name() for asset in assets))
