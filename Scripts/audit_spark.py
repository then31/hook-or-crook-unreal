import unreal,json,os
s=unreal.load_asset('/Game/NiagaraExamples/FX_Sparks/NS_Spark_Burst')
r={}
for n in ['effect_type','scalability_overrides','fixed_bounds','warmup_time']:
    try:r[n]=str(s.get_editor_property(n))
    except Exception as e:r[n]=str(e)
e=s.get_editor_property('effect_type')
if e:
    for n in ['system_scalability_settings','emitter_scalability_settings','cull_reaction']:
        try:r[n]=str(e.get_editor_property(n))
        except Exception as ex:r[n]=str(ex)
with open(os.path.join(unreal.Paths.project_saved_dir(),'SparkDiagnostics.json'),'w') as f:json.dump(r,f,indent=2)
