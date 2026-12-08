#version 450

layout(location=0)in vec2 vertexPos;
layout(location=0)in vec4 textureuv;
layout(location=0)in vec4 pixelNormal;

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

void main(){
    vec4 tex_color=texture(albedoTexture,fragUv)*pc.baseColorFactor;
    //now we would ignore those textures which has opacity less than 0.5
    if(tex_color.a<0.005){
        discard;
        //cool. this will save our computation by not rendering partially shaded pixels/textures

    }
    outFrag=vec4(tex_color.rgb,1.0); //setting rest of the opacity to be 1.0f<max>
}