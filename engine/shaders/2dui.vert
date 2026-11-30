#version 450
layout(location=0) in vec3 inPosition;
layout(location=1) in vec3 inNormal;

layout(location=0) out vec4 fragColor;


layout(push_constant) uniform pushConstantObject{
    mat4 model;
    int isReflective;
    int cubeMapIndex;
    float metallicFactor;
    float roughnessFactor;
    vec4 baseColorFactor;

}pc;

void main(){
    vec4 pos=pc.model*vec4(inPosition,1.0);
    gl_Position=vec4(pos.x,-pos.y,0.0f,1.0f);
    fragColor=pc.baseColorFactor;

}

