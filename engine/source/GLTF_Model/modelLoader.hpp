#ifndef GLTF_MODEL_LOADER
#define GLTF_MODEL_LOADER

#include<vulkan/vulkan.hpp>
#include<glm/glm.hpp>
#include<vector>
#include<string>
#include"tiny_gltf.h"


struct GltfPrimitive{
//this shall hold per primitive data it holds the entire "mesh" represented by a single node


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



    private:


    

};
#endif