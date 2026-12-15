import unreal, math, json, os

assets = unreal.AssetToolsHelpers.get_asset_tools()
editor = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
root = '/Game/HookOrCrook'
map_path = root + '/Maps/MainTable'
if unreal.EditorAssetLibrary.does_asset_exist(map_path):
    raise RuntimeError('MainTable already exists; refusing to overwrite')
assert levels.new_level(map_path)

def material(name, color, texture=None):
    mat = assets.create_asset(name, root+'/Materials', unreal.Material, unreal.MaterialFactoryNew())
    lib = unreal.MaterialEditingLibrary
    if texture:
        node = lib.create_material_expression(mat, unreal.MaterialExpressionTextureSample)
        node.set_editor_property('texture', texture)
        lib.connect_material_property(node, 'RGB', unreal.MaterialProperty.MP_BASE_COLOR)
    else:
        node = lib.create_material_expression(mat, unreal.MaterialExpressionConstant3Vector)
        node.set_editor_property('constant', unreal.LinearColor(*color))
        lib.connect_material_property(node, '', unreal.MaterialProperty.MP_BASE_COLOR)
    rough = lib.create_material_expression(mat, unreal.MaterialExpressionConstant)
    rough.set_editor_property('r', 0.72)
    lib.connect_material_property(rough, '', unreal.MaterialProperty.MP_ROUGHNESS)
    lib.recompile_material(mat)
    unreal.EditorAssetLibrary.save_loaded_asset(mat)
    return mat

wood = material('M_Walnut', (0.085,0.035,0.018,1))
felt = material('M_DeepTeal', (0.018,0.075,0.062,1))
brass = material('M_Brass', (0.48,0.28,0.085,1))
paper = material('M_CardEdges', (0.78,0.70,0.52,1))
dark = material('M_Backdrop', (0.012,0.018,0.023,1))

def mesh(name, shape, loc, scale, mat, folder='Table'):
    actor = editor.spawn_actor_from_class(unreal.StaticMeshActor, unreal.Vector(*loc))
    actor.set_actor_label(name)
    actor.set_folder_path(folder)
    actor.static_mesh_component.set_static_mesh(unreal.load_asset('/Engine/BasicShapes/'+shape))
    actor.static_mesh_component.set_material(0, mat)
    actor.set_actor_scale3d(unreal.Vector(*scale))
    return actor

mesh('Table_Walnut_Rim','Cube',(0,0,72),(10,6.3,0.28),wood)
mesh('Table_Brass_Inlay','Cube',(0,0,86.5),(9.65,5.95,0.025),brass)
mesh('Table_Play_Surface','Cube',(0,0,88),(9.5,5.8,0.025),felt)
mesh('Studio_Floor','Cube',(0,0,-12),(100,100,0.2),dark,'Environment')
for x in (-400,400):
    for y in (-220,220):
        mesh('Table_Leg','Cube',(x,y,30),(0.3,0.3,0.8),wood)

art_root = 'C:/WORK/Video Game/Hook or Crook/by my assets'
def card_material(name, file):
    task=unreal.AssetImportTask()
    task.filename=file
    task.destination_path=root+'/Textures'
    task.destination_name=name
    task.automated=True
    task.save=True
    assets.import_asset_tasks([task])
    tex=unreal.load_asset(task.imported_object_paths[0])
    return material('M_'+name, (1,1,1,1), tex)

action_back=card_material('T_ActionBack',art_root+'/actions_deck/back.png')
bullet_back=card_material('T_BulletBack',art_root+'/bullets_deck/back.png')
for name,x,mat in [('Actions',-100,action_back),('Bullets',100,bullet_back)]:
    mesh(name+'_Deck','Cube',(x,30,96),(0.63,0.88,0.13),paper,'Cards')
    mesh(name+'_Back','Plane',(x,30,103),(0.63,0.88,1),mat,'Cards')
    mesh(name+'_Discard_Outline','Cube',(x+90,30,90),(0.66,0.91,0.01),brass,'Cards')
    mesh(name+'_Discard_Empty','Cube',(x+90,30,90.7),(0.63,0.88,0.01),felt,'Cards')

for i,(x,y) in enumerate([(-310,-205),(0,-225),(310,-205),(-310,205),(0,225),(310,205)]):
    mesh('Seat_%02d_Marker'%(i+1),'Cylinder',(x,y,91),(0.40,0.40,0.025),brass,'Seats')
    mesh('Seat_%02d_Inset'%(i+1),'Cylinder',(x,y,92.4),(0.34,0.34,0.015),dark,'Seats')

for i,filename in enumerate(['Bullseyes[face,5].png','Docs_Remedy[face,10].png','Guns_Down[face,9].png','High_Noon[face,8].png']):
    mat=card_material('T_PreviewCard_%02d'%i,art_root+'/actions_deck/'+filename)
    actor=mesh('Preview_Hand_%02d'%i,'Plane',(-112+i*75,-150,94),(0.63,0.88,1),mat,'Cards/PreviewHand')

camera=editor.spawn_actor_from_class(unreal.CameraActor,unreal.Vector(0,-780,1050))
camera.set_actor_label('Camera_MainTable')
rotation=unreal.MathLibrary.find_look_at_rotation(camera.get_actor_location(),unreal.Vector(0,0,85))
camera.set_actor_rotation(rotation,False)
camera.camera_component.set_editor_property('field_of_view',55.0)
camera.set_editor_property('auto_activate_for_player',unreal.AutoReceiveInput.PLAYER0)
camera.set_folder_path('Camera')
unreal.EditorLevelLibrary.set_level_viewport_camera_info(camera.get_actor_location(),rotation)

for name,pos,intensity,color,size in [('Key_Warm',(-250,-180,700),18000,(1.0,0.82,0.62),650),('Fill_Cool',(280,160,500),10000,(0.65,0.82,1.0),500)]:
    light=editor.spawn_actor_from_class(unreal.RectLight,unreal.Vector(*pos))
    light.set_actor_label(name)
    light.set_folder_path('Lighting')
    light.set_actor_rotation(unreal.Rotator(-90,0,0),False)
    comp=light.get_component_by_class(unreal.RectLightComponent)
    comp.set_editor_property('intensity',intensity)
    comp.set_editor_property('source_width',size)
    comp.set_editor_property('source_height',size)
    comp.set_editor_property('attenuation_radius',2500)
    comp.set_light_color(unreal.LinearColor(*color,1))

game=assets.create_asset('BP_TableGameMode',root+'/Blueprints',unreal.Blueprint,unreal.BlueprintFactory()) if False else None
factory=unreal.BlueprintFactory()
factory.set_editor_property('parent_class',unreal.GameModeBase)
game=assets.create_asset('BP_TableGameMode',root+'/Blueprints',unreal.Blueprint,factory)
cdo=unreal.get_default_object(game.generated_class())
cdo.set_editor_property('default_pawn_class',None)
unreal.EditorAssetLibrary.save_loaded_asset(game)
world=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
world.get_world_settings().set_editor_property('default_game_mode',game.generated_class())
assert levels.save_current_level()
unreal.EditorAssetLibrary.save_directory(root,only_if_is_dirty=False,recursive=True)
report={'map':map_path,'actors':len(editor.get_all_level_actors()),'camera':camera.get_path_name(),'status':'created','note':'Visual scene only; preview cards are not interactive.'}
with open(os.path.join(unreal.Paths.project_saved_dir(),'scene_creation_report.json'),'w') as out:
    json.dump(report,out,indent=2)
unreal.log('HOOK_OR_CROOK_SCENE_SUCCESS '+json.dumps(report))
