/*
                                    Theory---
now i will create the structures which describes what each vertex is ,what attributes it contains and a function that describes how tomap the 
vertex attribute data of each vertex from this c++ struct to the vertex input attributes of the shader modules.

Then we will create a shadermodule c++ struct which first retrieves the raw spv data fromthe disk stores them in a vector and then wraps them
into VkShaderModule so that our pipeline can use the vertex and fragment shader

also i will try to gove a proper theory explanations of the vertex shader inputs like the descriptor sets and binding nos etc \
but only when we reach to that topic later , so hang on....

*/

#ifndef VERTEX_CLASS
#define VERTEX_CLASS
#include<iostream>
#include<stdexcept>
#include<vulkan/vulkan.h>
#include<glm/glm.hpp>
#include<algorithm>
#include<array>
/*
    to enable loading the animated gltf models we have to add bones and weights to those bones to the loaded mesh
    this step will alos be required for adding physics feature to our objects

*/

struct Vertex{
    glm::vec3 position;
    glm::vec3 normal;
    glm::vec2 uv;
    float texture_index;
    //by default the bonesId and weights will be o until the pushConstantObject.isSkinned=0
    glm::ivec4 bonesId{0,0,0,0}; 
    glm::vec4 weights{0.0f,0.0f,0.0f,0.0f};

    static VkVertexInputBindingDescription getBindingDescription(){
        VkVertexInputBindingDescription inputBindingDescription{};
        inputBindingDescription.binding=0; //this is the slot where this particular vertex buffer is binded in the vram
        inputBindingDescription.stride=sizeof(Vertex);
        inputBindingDescription.inputRate = VK_VERTEX_INPUT_RATE_VERTEX ;// this tells the gpu to move forward by one 'vertex' each time for this particular buffer

        return inputBindingDescription;

    }
    //now we will set the locations for each attribute n that binding position
    static std::array<VkVertexInputAttributeDescription,6> getAllAttributes(){ //one VkVertexInputAttributeDescription for each attribute
        std::array<VkVertexInputAttributeDescription,6> description;

        //location=0 description[0]-->position attribute of the vertex
        description[0].binding=0;
        description[0].location=0;
        description[0].format=VK_FORMAT_R32G32B32_SFLOAT;
        description[0].offset=offsetof(Vertex,position);

        //location=1, description[1]-->normal attribute of the Vertex struct also normal is a face value ie caculated for each face and then stored per vertex of each face
        description[1].binding=0;
        description[1].location=1;
        description[1].format=VK_FORMAT_R32G32B32_SFLOAT;
        description[1].offset=offsetof(Vertex,normal);


        //location=2
        //descripton[2]-->uv attribute of the vertex struct
        description[2].binding=0;
        description[2].location=2;
        description[2].format=VK_FORMAT_R32G32_SFLOAT;
        description[2].offset=offsetof(Vertex,uv); 
        //an uv of a vertex is the locationon the texture image to which that vertex must get connected to..

        //location=3
        //description[3] -->texture index of the texture form the array containing all the texture images(will be defining later)
        description[3].binding=0;
        description[3].location=3;
        description[3].format=VK_FORMAT_R32_SFLOAT;
        description[3].offset=offsetof(Vertex,texture_index);

        //locatiom=4 bones Id
        description[4].binding=0;
        description[4].location=4;
        description[4].format=VK_FORMAT_R32G32B32A32_SINT;
        description[4].offset=offsetof(Vertex,bonesId);


        //location=5 weights
        description[5].binding=0;
        description[5].location=5;
        description[5].format=VK_FORMAT_R32G32B32A32_SFLOAT;
        description[5].offset=offsetof(Vertex,weights);

        return description;

    }


};

#endif

