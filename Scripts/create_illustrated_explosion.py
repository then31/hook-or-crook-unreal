import unreal
assets=unreal.AssetToolsHelpers.get_asset_tools();lib=unreal.MaterialEditingLibrary
root='/Game/HookOrCrook';folder=root+'/Materials/IllustratedBullets'
t=unreal.AssetImportTask();t.filename=r'C:\WORK\Video Game\Hook or Crook\by my assets\images\@#$%!.jpg';t.destination_path=root+'/Textures/IllustratedBullets';t.destination_name='T_ExplosionOriginal';t.automated=True;t.replace_existing=True;t.save=True
assets.import_asset_tasks([t]);tex=unreal.load_asset(root+'/Textures/IllustratedBullets/T_ExplosionOriginal');assert tex
tex.set_editor_property('srgb',False);tex.set_editor_property('compression_settings',unreal.TextureCompressionSettings.TC_EDITOR_ICON);unreal.EditorAssetLibrary.save_loaded_asset(tex)
art_code="""
float a=max(Age,0);
float pulse=exp(-pow((a-0.31)/0.17,2));
float tail=sin(saturate(a/1.15)*3.14159265);
float2 center=float2(0.50,0.36);
float top=1-smoothstep(0.52,0.83,UV.y);
float2 warp=center+(UV-center)/(1+0.17*tail*top);
warp.x+=0.010*sin(UV.y*32-a*17)*top*tail;
warp.y+=0.006*sin(UV.x*25-a*12)*top*tail;
// Lower silhouettes separate gently; this is deformation of the original artwork.
warp.x-=sign(UV.x-0.5)*0.018*tail*smoothstep(0.55,0.90,UV.y);
warp+=float2(sin(a*81),cos(a*67))*0.0025*pulse;
float3 c=pow(max(Texture2DSample(Artwork,ArtworkSampler,saturate(warp)).rgb,0),2.2);
float core=exp(-dot((UV-center)*float2(2.5,3.4),(UV-center)*float2(2.5,3.4))*3);
c=c*(1+0.28*pulse)+float3(1,0.33,0.04)*core*pulse*0.65;
// Match the mini card's 20px rounded silhouette in physical aspect ratio.
float2 q=abs((UV-0.5)*float2(280,400))-float2(120,180);
float d=length(max(q,0))+min(max(q.x,q.y),0)-20;
float mask=1-smoothstep(-0.8,0.8,d);
float envelope=smoothstep(0,0.08,a)*(1-smoothstep(1.02,1.45,a));
return float4(c,mask*envelope);
"""
wave_code="""
float t=saturate((Age-0.18)/1.10);
float r=length((UV-0.5)*2);
float ring=exp(-pow((r-0.78)/0.035,2));
float glow=exp(-pow((r-0.78)/0.11,2))*0.23;
float env=smoothstep(0,0.05,t)*pow(1-t,2)*0.7;
return float4(float3(1,0.32,0.045),(ring+glow)*env);
"""
for name,code in [('M_ExplosionArt',art_code),('M_ExplosionWave',wave_code)]:
    path=folder+'/'+name
    m=unreal.load_asset(path) if unreal.EditorAssetLibrary.does_asset_exist(path) else assets.create_asset(name,folder,unreal.Material,unreal.MaterialFactoryNew())
    lib.delete_all_material_expressions(m);m.set_editor_property('shading_model',unreal.MaterialShadingModel.MSM_UNLIT);m.set_editor_property('blend_mode',unreal.BlendMode.BLEND_TRANSLUCENT);m.set_editor_property('two_sided',False)
    uv=lib.create_material_expression(m,unreal.MaterialExpressionTextureCoordinate)
    age=lib.create_material_expression(m,unreal.MaterialExpressionScalarParameter);age.set_editor_property('parameter_name','Age');age.set_editor_property('default_value',0.0)
    c=lib.create_material_expression(m,unreal.MaterialExpressionCustom);c.set_editor_property('code',code);c.set_editor_property('output_type',unreal.CustomMaterialOutputType.CMOT_FLOAT4)
    inputs=[]
    for key in (['UV','Age','Artwork'] if name=='M_ExplosionArt' else ['UV','Age']):
        i=unreal.CustomInput();i.set_editor_property('input_name',key);inputs.append(i)
    c.set_editor_property('inputs',inputs)
    assert lib.connect_material_expressions(uv,'',c,'UV');assert lib.connect_material_expressions(age,'',c,'Age')
    if name=='M_ExplosionArt':
        obj=lib.create_material_expression(m,unreal.MaterialExpressionTextureObject);obj.set_editor_property('texture',tex);obj.set_editor_property('sampler_type',unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR);assert lib.connect_material_expressions(obj,'',c,'Artwork')
    rgb=lib.create_material_expression(m,unreal.MaterialExpressionComponentMask);rgb.set_editor_property('r',True);rgb.set_editor_property('g',True);rgb.set_editor_property('b',True);rgb.set_editor_property('a',False)
    alpha=lib.create_material_expression(m,unreal.MaterialExpressionComponentMask);alpha.set_editor_property('r',False);alpha.set_editor_property('g',False);alpha.set_editor_property('b',False);alpha.set_editor_property('a',True)
    assert lib.connect_material_expressions(c,'',rgb,'');assert lib.connect_material_expressions(c,'',alpha,'')
    assert lib.connect_material_property(rgb,'',unreal.MaterialProperty.MP_EMISSIVE_COLOR);assert lib.connect_material_property(alpha,'',unreal.MaterialProperty.MP_OPACITY)
    lib.recompile_material(m);assert unreal.EditorAssetLibrary.save_loaded_asset(m)
unreal.log('HOC_ILLUSTRATED_EXPLOSION_ASSETS_READY')
