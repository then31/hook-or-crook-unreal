import unreal, os
root='/Game/HookOrCrook'
source=os.path.join(unreal.Paths.project_dir(),'SourceArt','TableUI','rendered')
assets=unreal.AssetToolsHelpers.get_asset_tools()
lib=unreal.MaterialEditingLibrary
names=['TableBackground','TableBulletDeck','TableActionDeck','TableDie']+['TableCard_'+str(i) for i in range(5)]
mats={}
for name in names:
    task=unreal.AssetImportTask();task.filename=os.path.join(source,name+'.png')
    task.destination_path=root+'/Textures/TableUI';task.destination_name='T_'+name
    task.automated=True;task.replace_existing=True;task.save=True
    assets.import_asset_tasks([task])
    tex=unreal.load_asset(root+'/Textures/TableUI/T_'+name)
    tex.set_editor_property('compression_settings',unreal.TextureCompressionSettings.TC_EDITOR_ICON)
    tex.set_editor_property('mip_gen_settings',unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
    # Render source sRGB values through the camera's gamma-only output unchanged.
    tex.set_editor_property('srgb',False)
    unreal.EditorAssetLibrary.save_loaded_asset(tex)
    path=root+'/Materials/TableUI/M_'+name
    mat=unreal.load_asset(path) if unreal.EditorAssetLibrary.does_asset_exist(path) else assets.create_asset('M_'+name,root+'/Materials/TableUI',unreal.Material,unreal.MaterialFactoryNew())
    lib.delete_all_material_expressions(mat)
    mat.set_editor_property('shading_model',unreal.MaterialShadingModel.MSM_UNLIT)
    mat.set_editor_property('blend_mode',unreal.BlendMode.BLEND_MASKED)
    mat.set_editor_property('two_sided',True)
    sample=lib.create_material_expression(mat,unreal.MaterialExpressionTextureSample);sample.texture=tex
    sample.set_editor_property('sampler_type',unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
    power=lib.create_material_expression(mat,unreal.MaterialExpressionPower)
    power.set_editor_property('const_exponent',2.2)
    lib.connect_material_expressions(sample,'RGB',power,'Base')
    lib.connect_material_property(power,'',unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    lib.connect_material_property(sample,'A',unreal.MaterialProperty.MP_OPACITY_MASK)
    lib.recompile_material(mat);unreal.EditorAssetLibrary.save_loaded_asset(mat);mats[name]=mat
levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
assert levels.load_level(root+'/Maps/MainTable')
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
for actor in actors.get_all_level_actors():
    if isinstance(actor,unreal.StaticMeshActor):actors.destroy_actor(actor)
    elif isinstance(actor,unreal.CameraActor):
        actor.set_actor_location(unreal.Vector(0,0,5000),False,False)
        actor.set_actor_rotation(unreal.Rotator(pitch=-90,yaw=0,roll=0),False)
        camera=actor.camera_component
        camera.set_editor_property('projection_mode',unreal.CameraProjectionMode.ORTHOGRAPHIC)
        camera.set_editor_property('ortho_width',3840.)
        camera.set_editor_property('aspect_ratio',3840./2160.)
        camera.set_editor_property('constrain_aspect_ratio',True)
        camera.set_editor_property('auto_calculate_ortho_planes',False)
        camera.set_editor_property('ortho_near_clip_plane',1.)
        camera.set_editor_property('ortho_far_clip_plane',10000.)
        unreal.EditorLevelLibrary.set_level_viewport_camera_info(actor.get_actor_location(),actor.get_actor_rotation())
def plane(name,x,y,w,h,z):
    a=actors.spawn_actor_from_class(unreal.StaticMeshActor,unreal.Vector(1080-y-h/2,x+w/2-1920,z),unreal.Rotator(pitch=0,yaw=90,roll=0))
    a.set_actor_label(name);a.set_folder_path('TableUI')
    a.static_mesh_component.set_static_mesh(unreal.load_asset('/Engine/BasicShapes/Plane'))
    a.static_mesh_component.set_material(0,mats[name]);a.static_mesh_component.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
    a.set_actor_scale3d(unreal.Vector(w/100,h/100,1))
plane('TableBackground',0,0,3840,2160,0)
plane('TableBulletDeck',1149.415,1032.568,240.585,343.693,12)
plane('TableActionDeck',2450,1032.568,240.585,343.693,12)
plane('TableDie',1167,802,223,223,14)
assert levels.save_current_level()
unreal.log('HOC_TABLE_UI_IMPORTED')
