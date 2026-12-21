"""Animación de revelado de cada bala en la mesa (16/12/2026).

Crea tres materiales que usa AHookBulletRevealFX (Source/HookOrCrook/HookBulletRevealFX.cpp):
- M_BulletRevealArt: la carta de mesa (T_Bullet_XX) viva encima de la carta física; Kind elige la animación.
- M_BulletRevealWave: aro de luz que se expande, del color de la bala.
- M_BulletRevealSpark: chispa sin luz propia del color que se le pase (Tint).
La explosión ilustrada de @#$%! (create_illustrated_explosion.py) no cambia.

Ejecutar con el editor cerrado:
UnrealEditor-Cmd.exe unreal.uproject -run=pythonscript -script="Scripts/create_bullet_reveal_fx.py"
"""
import unreal

assets = unreal.AssetToolsHelpers.get_asset_tools()
lib = unreal.MaterialEditingLibrary
folder = '/Game/HookOrCrook/Materials/IllustratedBullets'

ART = r"""
float a=max(Age,0);
int k=(int)round(Kind);
float env=smoothstep(0,0.08,a)*(1-smoothstep(0.95,1.3,a));
float pulse=exp(-pow((a-0.22)/0.14,2));
float2 c=UV-0.5;
float2 uv=UV;
if(k==0){uv+=float2(sin(a*93),cos(a*71))*0.008*exp(-a*3.5);}
else if(k==3){uv.x+=0.014*sin(UV.y*22-a*15)*sin(saturate(a/1.2)*3.14159);}
else if(k==4){float s=1+0.05*sin(a*13)*exp(-a*1.6);uv=0.5+c/s;}
else if(k==6){uv.y+=0.012*sin(a*7)*(1-saturate(a/1.3));}
else if(k==7){uv.x-=0.06*smoothstep(0.25,1.25,a);}
else if(k==8){float r=0.09*sin(a*11)*exp(-a*2.2);uv=0.5+float2(c.x*cos(r)-c.y*sin(r),c.x*sin(r)+c.y*cos(r));}
else if(k==9){uv.x+=0.012*(step(0.5,frac(a*13))*2-1)*exp(-a*1.8);}
float4 s=Texture2DSample(Artwork,ArtworkSampler,saturate(uv));
float3 col=pow(max(s.rgb,0),2.2);
float alpha=s.a;
float3 t=Tint.rgb;
if(k==1){float band=exp(-pow(((UV.x+UV.y)*0.5-(a*1.5-0.25))/0.05,2));col+=t*band*2.2;}
if(k==5){float edge=max(abs(c.x),abs(c.y))*2;float n=frac(sin(dot(floor(UV*36),float2(12.9898,78.233)))*43758.5453);float frost=smoothstep(1-saturate(a*1.25),1,edge+0.22*n);col=lerp(col,float3(0.82,0.94,1),frost*0.8);}
if(k==6){float rise=frac(UV.y*3+a*1.4);col+=t*exp(-pow((rise-0.5)/0.06,2))*0.35*(1-saturate(a/1.3));}
if(k==7){float g=dot(col,float3(0.3,0.59,0.11));col=lerp(col,g.xxx,smoothstep(0.15,0.9,a));alpha*=1-0.55*smoothstep(0.3,1.25,a);}
if(k==9){col+=t*step(0.62,frac(a*11))*exp(-a*2)*1.1;}
col=col*(1+0.32*pulse)+t*pulse*0.4;
return float4(col,alpha*env);
"""

WAVE = r"""
float t=saturate((Age-0.08)/1.0);
int k=(int)round(Kind);
float2 c=(UV-0.5)*2;
float r=length(c);
float ang=atan2(c.y,c.x);
float w=k==1?0.025:0.035;
float ring=exp(-pow((r-0.78)/w,2));
float glow=exp(-pow((r-0.78)/0.12,2))*0.25;
if(k==5)ring*=0.35+0.65*step(0.5,frac(ang*12/6.2831853));
if(k==9)ring*=0.3+0.7*abs(sin(ang*9+Age*35));
if(k==3||k==7)ring*=0.55+0.45*sin(ang*5+Age*4);
float env=smoothstep(0,0.05,t)*pow(1-t,2)*(k==7?0.35:0.75);
return float4(Tint.rgb*1.5,saturate(ring+glow)*env);
"""


def custom(m, code, keys):
    c = lib.create_material_expression(m, unreal.MaterialExpressionCustom)
    c.set_editor_property('code', code)
    c.set_editor_property('output_type', unreal.CustomMaterialOutputType.CMOT_FLOAT4)
    inputs = []
    for key in keys:
        i = unreal.CustomInput()
        i.set_editor_property('input_name', key)
        inputs.append(i)
    c.set_editor_property('inputs', inputs)
    return c


def scalar(m, name, value):
    e = lib.create_material_expression(m, unreal.MaterialExpressionScalarParameter)
    e.set_editor_property('parameter_name', name)
    e.set_editor_property('default_value', value)
    return e


def vector(m, name, value):
    e = lib.create_material_expression(m, unreal.MaterialExpressionVectorParameter)
    e.set_editor_property('parameter_name', name)
    e.set_editor_property('default_value', value)
    return e


def material(name, translucent):
    path = folder + '/' + name
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        m = unreal.load_asset(path)
    else:
        m = assets.create_asset(name, folder, unreal.Material, unreal.MaterialFactoryNew())
    lib.delete_all_material_expressions(m)
    m.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_UNLIT)
    m.set_editor_property('blend_mode', unreal.BlendMode.BLEND_TRANSLUCENT if translucent else unreal.BlendMode.BLEND_OPAQUE)
    m.set_editor_property('two_sided', False)
    return m


def finish(m, c):
    rgb = lib.create_material_expression(m, unreal.MaterialExpressionComponentMask)
    for ch, on in (('r', True), ('g', True), ('b', True), ('a', False)):
        rgb.set_editor_property(ch, on)
    alpha = lib.create_material_expression(m, unreal.MaterialExpressionComponentMask)
    for ch, on in (('r', False), ('g', False), ('b', False), ('a', True)):
        alpha.set_editor_property(ch, on)
    assert lib.connect_material_expressions(c, '', rgb, '')
    assert lib.connect_material_expressions(c, '', alpha, '')
    assert lib.connect_material_property(rgb, '', unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    assert lib.connect_material_property(alpha, '', unreal.MaterialProperty.MP_OPACITY)
    lib.recompile_material(m)
    assert unreal.EditorAssetLibrary.save_loaded_asset(m)


tint = unreal.LinearColor(1, 0.5, 0.1, 1)

# Carta viva.
m = material('M_BulletRevealArt', True)
uv = lib.create_material_expression(m, unreal.MaterialExpressionTextureCoordinate)
c = custom(m, ART, ['UV', 'Age', 'Kind', 'Tint', 'Artwork'])
tex = lib.create_material_expression(m, unreal.MaterialExpressionTextureObjectParameter)
tex.set_editor_property('parameter_name', 'Artwork')
tex.set_editor_property('texture', unreal.load_asset('/Game/HookOrCrook/Textures/Bullets/T_Bullet_00'))
tex.set_editor_property('sampler_type', unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
assert lib.connect_material_expressions(uv, '', c, 'UV')
assert lib.connect_material_expressions(scalar(m, 'Age', 0.0), '', c, 'Age')
assert lib.connect_material_expressions(scalar(m, 'Kind', 0.0), '', c, 'Kind')
assert lib.connect_material_expressions(vector(m, 'Tint', tint), '', c, 'Tint')
assert lib.connect_material_expressions(tex, '', c, 'Artwork')
finish(m, c)

# Aro.
m = material('M_BulletRevealWave', True)
uv = lib.create_material_expression(m, unreal.MaterialExpressionTextureCoordinate)
c = custom(m, WAVE, ['UV', 'Age', 'Kind', 'Tint'])
assert lib.connect_material_expressions(uv, '', c, 'UV')
assert lib.connect_material_expressions(scalar(m, 'Age', 0.0), '', c, 'Age')
assert lib.connect_material_expressions(scalar(m, 'Kind', 0.0), '', c, 'Kind')
assert lib.connect_material_expressions(vector(m, 'Tint', tint), '', c, 'Tint')
finish(m, c)

# Chispa.
m = material('M_BulletRevealSpark', False)
v = vector(m, 'Tint', tint)
mul = lib.create_material_expression(m, unreal.MaterialExpressionMultiply)
mul.set_editor_property('const_b', 2.0)
assert lib.connect_material_expressions(v, '', mul, 'A')
assert lib.connect_material_property(mul, '', unreal.MaterialProperty.MP_EMISSIVE_COLOR)
lib.recompile_material(m)
assert unreal.EditorAssetLibrary.save_loaded_asset(m)

unreal.log('HOC_BULLET_REVEAL_FX_ASSETS_READY')
