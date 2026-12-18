#version 450
layout(location=0)in vec3 inPosition;
layout(location=1)in vec3 inNormal;
layout(location=2)in vec2 inUv;

//now we need to know each of the pixels position for that we need vectors for the following
//1. containig all the vertexe's positions
layout(location=0)out vec4 vertexPos;
//2. each of the uv to each vetexe's positions
layout(location=1)out vec2 textureuv;
//3. caculated normals to each of the pixels
layout(location=2)out vec4 pixelNormal;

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

layout(push_constant) uniform PushConstantObject{
    mat4 model;
}pc;

void  main(){
    vec4 vertexWorlPos=pc.model*vec4(inPosition,1.0); 
    vertexPos=vertexWorlPos.xyzw;
    textureuv=inUv;
    pixelNormal=mat4(transpose(inverse(pc.model)))*vec4(inNormal,0.0f); //the gpu state function then replaces the pixelNormal vector with the vector of each pixels standardised notmal value whose magnitude is <1 for each pixels
    //0.0f bacuse normal is a direction not a point in 3D space
    gl_Position=ubo.MainCameraSpace*vertexWorlPos; //this is the clipspace vertex position of each mesh


}