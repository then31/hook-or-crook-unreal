import unreal, json, os
roots=['/Game/AutomotiveMaterials','/Game/NiagaraExamples']
registry=unreal.AssetRegistryHelpers.get_asset_registry()
registry.search_all_assets(True)
report={'engine':unreal.SystemLibrary.get_engine_version(),'packages':{},'loaded':[],'failures':[]}
for root in roots:
    data=registry.get_assets_by_path(root, recursive=True)
    counts={}
    for item in data:
        cls=str(item.asset_class_path.asset_name)
        counts[cls]=counts.get(cls,0)+1
    report['packages'][root]=counts
wanted=['MI_Leather_Black','MI_TextilePlain_Black','MI_Metal_Chrome_Black','NS_Spark_Burst']
for root in roots:
    for item in registry.get_assets_by_path(root,recursive=True):
        if str(item.asset_name) not in wanted: continue
        try:
            obj=item.get_asset()
            assert obj, 'Load returned null'
            info={'path':obj.get_path_name(),'class':obj.get_class().get_name()}
            if isinstance(obj,unreal.MaterialInstanceConstant):
                parent=obj.get_editor_property('parent')
                info['parent']=parent.get_path_name() if parent else None
                info['scalar_parameters']=[str(v.parameter_info.name) for v in obj.get_editor_property('scalar_parameter_values')]
                unreal.MaterialEditingLibrary.update_material_instance(obj)
            if isinstance(obj,unreal.NiagaraSystem):
                info['compile_methods']=[n for n in dir(obj) if 'compil' in n or 'valid' in n]
            report['loaded'].append(info)
        except Exception as e: report['failures'].append(str(e))
levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
assert levels.load_level('/Game/HookOrCrook/Maps/MainTable')
report['table']=[]
for actor in unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors():
    if isinstance(actor,unreal.StaticMeshActor):
        c=actor.static_mesh_component
        report['table'].append({'name':actor.get_actor_label(),'position':str(actor.get_actor_location()),'scale':str(actor.get_actor_scale3d()),'materials':[m.get_path_name() if m else None for m in c.get_materials()]})
path=os.path.join(unreal.Paths.project_saved_dir(),'FabCompatibility.json')
with open(path,'w') as f: json.dump(report,f,indent=2)
unreal.log('HOC_FAB_AUDIT_COMPLETE '+path)
