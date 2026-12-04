#version 450
layout(location=0)in vec3 inPosition;
layout(location=1)in vec3 inNormal;
layout(location=2)in vec3 inUv;

layout(location=0)out vec2 fragUv;

layout(set=1,binding=0)uniform uniformBufferObject{
    mat4 view;
    mat4  projection;
    mat4 MainCameraSpace;
}ubo;

layout(push_constant) uniform PushConstantObject{
    mat4 model;
}pc;

void  main(){
    gl_Position=ubo.MainCameraSpace*pc.model*vec4(inPosition,1.0f);
    fragUv=inUv;
}