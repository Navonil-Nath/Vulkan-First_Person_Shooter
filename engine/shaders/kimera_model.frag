#version 450

layout(location=0)in vec4 vertexPos;
layout(location=1)in vec2 textureuv;
layout(location=2)in vec4 pixelNormal;

layout(location=0) out vec4 outFrag;


layout(set=3,binding=0) uniform sampler2D albedoTexture;

layout(push_constant) uniform PushConstantObject{

    mat4 model;
    int isReflective;
    int cubeMapIndex; 
    float metallicFactor;
    float roughnessFactor;
    vec4 baseColorFactor;

}pc;
//including the model's textures 
layout(set=3,binding=2) uniform sampler2D metalliImage;
layout(set=3,binding=1) uniform sampler2D normal2Dtext;

layout(set=1,binding=0)uniform uniformBufferObject{
    mat4 view;
    mat4 projection;
    mat4 MainCameraSpace;
    vec4 camera_pos; 
    vec4 blinn_phongPosition;  
    vec4 blinn_phongColor;   
    mat4 pointlightView; 
    mat4 pointlightProj; 
    mat4 pointLightSpace; 
    vec4 dirlightDirection; 
    vec4 dirlightColor; 
    mat4 dirLightView; 
    mat4 dirLightProj; 
    mat4 dirLightSpace;
}ubo;

void main(){
    vec4 tex_color=texture(albedoTexture,textureuv)*pc.baseColorFactor;
    //now we would ignore those textures which has opacity less than 0.5
    if(tex_color.a<0.005){
        discard;
        //cool. this will save our computation by not rendering partially shaded pixels/textures

    }
    outFrag=vec4(tex_color.rgb,1.0); //setting rest of the opacity to be 1.0f<max>
}