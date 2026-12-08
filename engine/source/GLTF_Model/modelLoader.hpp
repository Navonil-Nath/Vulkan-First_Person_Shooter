#ifndef GLTF_MODEL_LOADER
#define GLTF_MODEL_LOADER

#include<vulkan/vulkan.hpp>
#include<glm/glm.hpp>
#include<vector>
#include<string>
#include"tiny_gltf.h"
#include<memory>
#include<filesystem>
#include<iostream>
#include<stdexcept>
#include"vertex.hpp"
#include"Vertexbuffer.hpp"
#include"Indexbuffer.hpp"
#include"Stagingbuffer.hpp"
#include"pushConstant.hpp"
#include"TextureImages.hpp"
#include"makeimages_and_views.hpp"
#include"command.hpp"
#include"DescriptorSet.hpp"
#include"GLTF_TextureDescriptor.hpp"
#include<stdexcept>
#include<glm/gtc/matrix_transform.hpp>
#include<glm/gtc/quaternion.hpp>
#include<glm/gtc/type_ptr.hpp> //includes our glm::make_mat4()



struct GltfPrimitive{
//this shall hold per primitive data it holds the entire "mesh" represented by a single node
//in gltf a primitive is a mesh 
//and a model is made up of many meshes
//each mesh has its own vertex buffer,index buffer and textures
std::unique_ptr<VertexBuffer> mesh_vertices;
std::unique_ptr<IndexBuffer>mesh_indices;

std::unique_ptr<DescriptorSet>model_textures_set;
glm::mat4 local_node_transform{1.0f};
glm::vec4 baseColorFactor{1.0f};

//these two factors let the renderer know how stronglly to deflect the enviroment map
//y default it is diffuse

//---------------metallic roughness and roughness factor is required to know how stronglly to reflect light by the surfaces's texture
//to give realistic results
float metallicFactor{0.0f};
float roughnessFactor{1.0f};


};

struct GltfNodeData{
    //this struct shall represent per node data in the gltf 

};

struct GltfAnimationClip{
    //this shall one full anaimation clip like : "walking animation clip" etc etc


};

struct GltfAnimationChannel{

    //this shall hold data either translation or rotation of one bone animation clip ie one GltfAnimationClip


};

struct CollisionTriangle{
    /*
    now the GltfPrimitive contains the whole mesh data,and the CollisionTriangle struct creates a trightlly binding box around the 
    per triangle of the mesh<all the calcuations done here are by the cpu>,this helps to analyse whether the colison happened or not

    */
   glm::vec3 a{0.0f};
   glm::vec3 b{0.0f};
   glm::vec3 c{0.0f};


   glm::vec3 maxBounds{0.0f}; // maxBounds.x=max(a.x,b.x,c.x),maxBounds.y=max(a.y,b.y,c.y),maxBounds.z=max(a.z,b.z,c.z)

   glm::vec3 minBounds{0.0f}; // minBounds.x=min(a.x,b.x,c.x),minBounds.y=min(a.y,b.y,c.y),minBounds.z=min(a.z,b.z,c.z)


   /*
   now thwe maxBounds nand the minBounds is caculated only once when the model is frst loaded
   */
};






class GltfModel{

    public:
    GltfModel(VkDevice device,VkPhysicalDevice physicalDevice,const std::string& filePath,CommandBuffer& cmdHandle,VkQueue queue,VkDescriptorPool setpool,VkDescriptorSetLayout descriptor_layout,VkSampler sampler);
    ~GltfModel();
     //load the model struct-->this shalll hold the gltf model

   std::unique_ptr<tinygltf::Model>model; //RAII to prevent the object copy
    
   std::unique_ptr<tinygltf::TinyGLTF>loader; //this is the loader
    
   std::string err,warn;
   VkSampler m_sampler;

   bool loaded=false; //default;
   void Draw(VkCommandBuffer& cmdBuffer,VkPipelineLayout pipelineLayout,glm::mat4 worldMatrix); //this would draw the model's meshes to the gpu space
    //the world matrix determines the position of the mesh in the game world
   glm::vec3 getmodelLocalMin() const {return m_modelLocalMin;}
   glm::vec3 getmodelLocalMax() const {return m_modelLocalMax;}
   void LoadFallbackTextures(CommandBuffer& cmdHandle,VkQueue queue,CreateImage& image_creator);

   glm::mat4 localTransformMat{1.0f};
   TextureDescriptor gltf_texture_descriptor;
   std::vector<GltfPrimitive>& get_all_meshes(){return all_model_meshes;}

    private:

    void ProcessNode(int nodeId,VkSampler sampler,VkDescriptorSetLayout set_layout,VkDescriptorPool set_pool,glm::mat4 worldmatrix); //this function runs per node processing it's vertices, indices andtextures of the mesh linked to the whole model
    //it runs through all the meshes of the model and  fills in the all_model_meshes
    
    VkDevice m_device{VK_NULL_HANDLE};
    VkPhysicalDevice m_physicalDevice{VK_NULL_HANDLE};
    glm::vec3 m_modelLocalMin{1e9f};  //here the m_modelLocalMin.y tells us the point on which our model should rest
    glm::vec3 m_modelLocalMax{-1e9f}; //the 1e9f and -1e9f hepls us to capture the value of the vertice of a model ie its lowes t and highest value
   //the m_modelLocalMin and m_modelLocalMax forms the bounding box across the whole model .it helps us to pick and place the model somewhere
    std::vector<std::unique_ptr<Texture_Image>>m_model_textures;
    std::unique_ptr<Texture_Image>m_model_white_albedo_texture;
    std::unique_ptr<Texture_Image>m_model_normal_texture;
    std::vector<GltfPrimitive>all_model_meshes;

};

#endif